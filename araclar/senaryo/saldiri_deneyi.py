"""D7: sahte, değiştirilmiş ve tekrarlanmış paketlerin reddedildiğini iki yönde de denetler.

Uyduya giden yönde saldırı paketleri gerçekten karta gönderilir. Yere inen yönde, karttan gelen gerçek paketler
bilgisayarda bozulup yer istasyonunun çekirdeğine verilir. Bütün saldırı paketlerinin CRC'si doğrudur; yanlış olsaydı
şifreleme değil, hattaki gürültü denetimi sınanmış olurdu.
"""

import random
from collections.abc import Iterator
from dataclasses import dataclass, replace
from enum import StrEnum

from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek import seri_hat
from araclar.yer_istasyonu.cekirdek.ayirici import AkisAyirici
from araclar.yer_istasyonu.cekirdek.muhur import UYDU_KIMLIGI, YER_KIMLIGI, Muhur
from araclar.yer_istasyonu.cekirdek.tekrar_penceresi import donem
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import Olay, Reddedilen, YerIstasyonu


class Saldiri(StrEnum):
    # Saldırı değildir: aynı yoldan giden dokunulmamış paket kabul edilmelidir. Edilmeseydi "hepsi reddedildi"
    # sonucu, paketlerin hiç ulaşmadığı anlamına da gelebilirdi.
    KONTROL = "kontrol"
    YUK = "yuk"
    ETIKET = "etiket"
    BASLIK = "baslik"
    YANLIS_ANAHTAR = "yanlis_anahtar"
    YANSITMA = "yansitma"
    TEKRAR = "tekrar"
    RESETTEN_ONCE = "resetten_once"  # Reset'ten önce kaydedilen paketin tekrarı; en sona kalır.


class Yon(StrEnum):
    UYDUYA = "uydu"
    YERE = "yer"


class Sonuc(StrEnum):
    REDDEDILDI = "reddedildi"
    KABUL = "kabul"
    BELIRSIZ = "belirsiz"


RESETSIZ_TURLAR = tuple(tur for tur in Saldiri if tur != Saldiri.RESETTEN_ONCE)

RESET_KOMUTU = "hata hardfault"
RESET_SURESI_S = 20.0
ARALIK_S = 0.05  # Kart bir komutu bundan kısa sürede işler ve cevaplar.
DURUM_BEKLEME_S = 2.5  # DURUM saniyede bir gelir; son saldırıdan sonra hazırlanmış olanı beklenir.

# Sürüm baytı değiştirilmez: o paket başka bir biçim sayılır ve etikete bakılmadan bozuk sayılır.
_BASLIK_ALANLARI = (("tur", 8), ("cihaz", 32), ("sayac", 64))


@dataclass(frozen=True)
class Deneme:
    deneme: int
    yon: Yon
    saldiri: Saldiri
    sonuc: Sonuc
    aciklama: str = ""

    @property
    def basarili(self) -> bool:
        return self.sonuc == (Sonuc.KABUL if self.saldiri == Saldiri.KONTROL else Sonuc.REDDEDILDI)


@dataclass(frozen=True)
class HatOzeti:
    """Deney boyunca karttan gelen gerçek paketler."""

    alinan_paket: int
    kaybolan_paket: int
    bozuk_cerceve: int
    resetten_onceki_donem: int
    resetten_sonraki_donem: int
    cevap_medyan_ms: float  # Durum isteğinin gönderilmesinden cevabın gelmesine kadar.


class DeneyHatasi(Exception):
    """Kart beklenen cevabı vermedi, deney sürdürülemez."""


class KaydedenHat:
    """Gerçek hattı sarar ve karttan gelen şifreli paketleri saklar; saldırgan da hattı böyle dinlerdi."""

    def __init__(self, hat: seri_hat.Hat):
        self.paketler: list[p.SifreliPaket] = []
        self._hat = hat
        self._ayirici = AkisAyirici()

    @property
    def in_waiting(self) -> int:
        return self._hat.in_waiting

    def read(self, size: int) -> bytes:
        baytlar = self._hat.read(size)
        olaylar = self._ayirici.ekle(baytlar) if baytlar else self._ayirici.hat_sustu()
        self.paketler += [olay for olay in olaylar if isinstance(olay, p.SifreliPaket)]
        return baytlar

    def write(self, veri: bytes) -> int | None:
        return self._hat.write(veri)

    def close(self) -> None:
        self._hat.close()


class _BellekHatti:
    """Verilen baytları bir kerede okutur."""

    def __init__(self, baytlar: bytes):
        self._baytlar = baytlar

    @property
    def in_waiting(self) -> int:
        return len(self._baytlar)

    def read(self, size: int) -> bytes:
        parca, self._baytlar = self._baytlar[:size], self._baytlar[size:]
        return parca

    def write(self, veri: bytes) -> int:
        return len(veri)

    def close(self) -> None:
        pass


class SaldiriDeneyi:
    def __init__(self, hat: seri_hat.Hat, anahtar: bytes, seed: int, **secenek):
        self._hat = KaydedenHat(hat)
        self._istasyon = YerIstasyonu(self._hat, anahtar, **secenek)
        self._anahtar = anahtar
        self._yer = Muhur(anahtar)
        self._uydu = Muhur(anahtar, UYDU_KIMLIGI, YER_KIMLIGI)
        self._rastgele = random.Random(seed)
        self._yabanci_anahtar = self._rastgele.randbytes(len(anahtar))
        self._kayitlar: list[p.SifreliPaket] = []  # Kartın bir kez kabul ettiği komutlar.
        self._cevap_ms: list[float] = []
        self._donemler: list[int] = []
        self._son: p.Durum | None = None
        self._no = 0

    def yurut(self, tekrar: int) -> Iterator[Deneme]:
        """Her tür `tekrar` kez denenir. Tür sırası her turda aynıdır, bir türün denemeleri deneye yayılır."""
        self._komut_ver(p.gunese_al(True))
        self._son, _ = self._durum_al()
        for _ in range(tekrar):
            for saldiri in RESETSIZ_TURLAR:
                yield self._uyduya_saldir(saldiri)
        self._karti_resetle()
        yield from self._eski_donemle_saldir()
        yield from self._yere_saldir(tekrar)

    def ozet(self) -> HatOzeti:
        sureler = sorted(self._cevap_ms)
        return HatOzeti(
            len(self._hat.paketler),
            self._istasyon.kayip_paket,
            self._istasyon.bozuk_cerceve,
            *self._donemler,
            round(sureler[len(sureler) // 2], 1),
        )

    # Uyduya giden yön

    def _uyduya_saldir(self, saldiri: Saldiri) -> Deneme:
        """Saldırı komutu uyduyu gölgeye almaya çalışır; başarırsa DURUM paketinde görünür."""
        komut = self._istasyon.komut_paketi(p.gunese_al(False))
        sifreli = self._yer.muhurle(komut)
        match saldiri:
            case Saldiri.YANLIS_ANAHTAR:
                sifreli = Muhur(self._yabanci_anahtar).muhurle(komut)
            case Saldiri.YANSITMA:
                sifreli = self._rastgele.choice(self._hat.paketler)
            case Saldiri.TEKRAR:
                self._gonder(sifreli)
                self._komut_ver(p.gunese_al(True))
                self._son, cevaplanan = self._durum_al()
                if sifreli.sayac not in cevaplanan:
                    raise DeneyHatasi("kaydedilecek komut karta ulaşmadı")
                self._kayitlar.append(sifreli)
            case Saldiri.YUK | Saldiri.ETIKET | Saldiri.BASLIK:
                sifreli = self._biti_cevir(sifreli, saldiri)
        return self._gonder_ve_bak(saldiri, sifreli)

    def _gonder_ve_bak(self, saldiri: Saldiri, sifreli: p.SifreliPaket) -> Deneme:
        """Paketten hemen sonra gönderilen gerçek durum isteği, kartın sayaçlarını geri getirir."""
        once = self._son
        self._gonder(sifreli)
        sonra, cevaplanan = self._durum_al()
        reddedilen = sonra.reddedilen_paket - once.reddedilen_paket
        bozuk = sonra.bozuk_cerceve - once.bozuk_cerceve
        if cevaplanan or not sonra.guneste:
            sonuc, aciklama = Sonuc.KABUL, ""
            self._komut_ver(p.gunese_al(True))
            sonra, _ = self._durum_al()
        elif (reddedilen, bozuk) == (1, 0):
            sonuc, aciklama = Sonuc.REDDEDILDI, ""
        else:
            sonuc = Sonuc.BELIRSIZ
            aciklama = f"kartta reddedilen {reddedilen}, bozuk {bozuk} arttı; 1 ve 0 bekleniyordu"
        self._son = sonra
        return self._kaydet(Yon.UYDUYA, saldiri, sonuc, aciklama)

    def _gonder(self, sifreli: p.SifreliPaket) -> None:
        self._hat.write(p.cerceve_yap(sifreli))

    def _durum_al(self) -> tuple[p.Durum, set[int]]:
        """Kartın şimdiki durumunu ister. İkinci değer: arada cevaplanan öteki komutların sayaçları."""
        istek_ani = self._istasyon.an()
        cevap = self._komut_ver(p.durum_iste())
        self._cevap_ms.append((self._istasyon.an() - istek_ani) * 1000)
        durum, cevaplanan = None, set()
        # Kart önce DURUM'u, sonra cevabı gönderir; cevaptan önceki son DURUM istediğimizdir.
        while (icerik := self._sonraki(self._istasyon.an()).icerik) != cevap:
            if isinstance(icerik, p.Durum):
                durum = icerik
            elif isinstance(icerik, p.Cevap) and icerik.komut_turu != p.PaketTuru.DURUM_ISTE:
                cevaplanan.add(icerik.komut_sayaci)
        if durum is None:
            raise DeneyHatasi("DURUM paketi kayboldu")
        return durum, cevaplanan

    def _komut_ver(self, komut: p.Komut) -> p.Cevap:
        cevap = self._istasyon.komut_ver(komut)
        if cevap is None or cevap.sonuc != p.Sonuc.BASARILI:
            neden = cevap.sonuc.name if cevap else "cevap gelmedi"
            raise DeneyHatasi(f"kart {komut.tur.name} komutunu yerine getirmedi: {neden}")
        return cevap

    def _sonraki(self, bitis: float) -> Olay:
        if (olay := self._istasyon.sonraki(bitis)) is None:
            raise DeneyHatasi("karttan beklenen paket gelmedi")
        return olay

    def _karti_resetle(self) -> None:
        """Kart gerçekten resetlenir: son komut sayacını unutur, yeni bir dönem açar (K-036)."""
        self._donemler.append(self._istasyon.donem)
        self._komut_ver(p.hata_enjekte_et(RESET_KOMUTU))
        bitis = self._istasyon.an() + RESET_SURESI_S
        while self._istasyon.donem == self._donemler[0]:
            self._sonraki(bitis)
        self._donemler.append(self._istasyon.donem)
        while not isinstance(durum := self._sonraki(bitis).icerik, p.Durum):
            pass
        self._son = durum

    def _eski_donemle_saldir(self) -> Iterator[Deneme]:
        """Reset'ten önce kabul edilmiş komutlar, uydu yeni bir komut almadan yeniden gönderilir.

        Arada gerçek komut verilseydi kart onun sayacını hatırlar, eskiler dönem denetimine kalmadan reddedilirdi.
        Bu yüzden sonuç, kartın kendiliğinden gönderdiği DURUM paketinden topluca okunur.
        """
        once = self._son
        icerikler = []
        for kayit in self._kayitlar:
            self._gonder(kayit)
            icerikler += self._topla(ARALIK_S)
        icerikler += self._topla(DURUM_BEKLEME_S)
        sonra = [icerik for icerik in icerikler if isinstance(icerik, p.Durum)][-1:]
        if not sonra:
            raise DeneyHatasi("reset'ten sonra DURUM paketi gelmedi")
        cevaplanan = {icerik.komut_sayaci for icerik in icerikler if isinstance(icerik, p.Cevap)}
        reddedilen = sonra[0].reddedilen_paket - once.reddedilen_paket
        bozuk = sonra[0].bozuk_cerceve - once.bozuk_cerceve
        tutarli = reddedilen + len(cevaplanan) == len(self._kayitlar) and bozuk == 0
        aciklama = "" if tutarli else f"{len(self._kayitlar)} paketten kartta reddedilen {reddedilen}, bozuk {bozuk}"
        for kayit in self._kayitlar:
            if kayit.sayac in cevaplanan:
                sonuc = Sonuc.KABUL
            else:
                sonuc = Sonuc.REDDEDILDI if tutarli else Sonuc.BELIRSIZ
            yield self._kaydet(Yon.UYDUYA, Saldiri.RESETTEN_ONCE, sonuc, aciklama)
        self._komut_ver(p.durum_iste())  # Gerçek komut hâlâ çalışıyor olmalıdır.

    def _topla(self, sure_s: float) -> list:
        bitis = self._istasyon.an() + sure_s
        icerikler = []
        while (olay := self._istasyon.sonraki(bitis)) is not None:
            icerikler.append(olay.icerik)
        return icerikler

    # Yere inen yön

    def _yere_saldir(self, tekrar: int) -> Iterator[Deneme]:
        gercekler = list(self._hat.paketler)
        eskiler = [paket for paket in gercekler if donem(paket.sayac) == self._donemler[0]]
        yeni = next(paket for paket in gercekler if donem(paket.sayac) == self._donemler[1])
        for _ in range(tekrar):
            gercek = self._rastgele.choice(gercekler)
            for saldiri in RESETSIZ_TURLAR:
                yield self._yerde_dene(saldiri, *self._yer_akisi(saldiri, gercek))
            yield self._yerde_dene(Saldiri.RESETTEN_ONCE, [yeni], self._rastgele.choice(eskiler), [])

    def _yer_akisi(self, saldiri: Saldiri, gercek: p.SifreliPaket) -> tuple[list, p.SifreliPaket, list]:
        """Dönüş: saldırıdan önceki paketler, saldırı, sonraki paketler."""
        match saldiri:
            case Saldiri.KONTROL:
                return [], gercek, []
            case Saldiri.TEKRAR:
                return [gercek], gercek, []
            case Saldiri.YANLIS_ANAHTAR:
                yabanci = Muhur(self._yabanci_anahtar, UYDU_KIMLIGI, YER_KIMLIGI)
                return [], yabanci.muhurle(self._yer.ac(gercek)), [gercek]
            case Saldiri.YANSITMA:
                return [], self._rastgele.choice(self._kayitlar), [gercek]
            case _:
                return [], self._biti_cevir(gercek, saldiri), [gercek]

    def _yerde_dene(self, saldiri: Saldiri, once: list, sahte: p.SifreliPaket, sonra: list) -> Deneme:
        """Saldırıdan önce ve sonra gelen gerçek paketler de kabul edilmelidir."""
        akis = b"".join(p.cerceve_yap(paket) for paket in [*once, sahte, *sonra])
        olaylar = YerIstasyonu(_BellekHatti(akis), self._anahtar).oku()
        kabuller = [not isinstance(olay.icerik, Reddedilen) for olay in olaylar]
        if len(kabuller) != len(once) + 1 + len(sonra):
            return self._kaydet(Yon.YERE, saldiri, Sonuc.BELIRSIZ, f"{len(kabuller)} olay çıktı")
        kabul = kabuller.pop(len(once))
        if not all(kabuller):
            return self._kaydet(Yon.YERE, saldiri, Sonuc.BELIRSIZ, "gerçek paket de reddedildi")
        return self._kaydet(Yon.YERE, saldiri, Sonuc.KABUL if kabul else Sonuc.REDDEDILDI)

    # Ortak

    def _biti_cevir(self, sifreli: p.SifreliPaket, yer: Saldiri) -> p.SifreliPaket:
        """Rastgele tek bir bit değişir. En küçük değişiklik, fark edilmesi en zor olandır."""
        if yer == Saldiri.BASLIK:
            bit = self._rastgele.randrange(sum(boy for _, boy in _BASLIK_ALANLARI))
            for alan, boy in _BASLIK_ALANLARI:
                if bit < boy:
                    return replace(sifreli, **{alan: getattr(sifreli, alan) ^ (1 << bit)})
                bit -= boy
        baytlar = bytearray(getattr(sifreli, yer))
        bit = self._rastgele.randrange(len(baytlar) * 8)
        baytlar[bit // 8] ^= 1 << (bit % 8)
        return replace(sifreli, **{yer: bytes(baytlar)})

    def _kaydet(self, yon: Yon, saldiri: Saldiri, sonuc: Sonuc, aciklama: str = "") -> Deneme:
        self._no += 1
        return Deneme(self._no, yon, saldiri, sonuc, aciklama)
