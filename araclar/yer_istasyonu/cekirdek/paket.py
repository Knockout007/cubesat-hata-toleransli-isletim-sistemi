"""Uydu ile yer istasyonu arasındaki paketler (sürüm 2, şifreli; K-031, K-037).

Kart tarafı: kaynak/telemetri/paket.hpp ve kaynak/alt_sistemler/haberlesme/telemetri_paketleri.hpp.
Biçim değişirse iki taraf birlikte değişir. Bu modül anahtar bilmez; şifreleme muhur.py içindedir.
"""

import binascii
import struct
from dataclasses import dataclass
from enum import IntEnum

from araclar.yer_istasyonu.cekirdek import cobs

SURUM = 2
SINIR = b"\0"
EN_UZUN_YUK = 64
EN_UZUN_ENJEKSIYON = 32
ETIKET_BOYU = 16

# "<": küçük bayt önce ve alanların arasında boşluk yok.
_BASLIK = struct.Struct("<BBIQ")
_CRC = struct.Struct("<H")
_DURUM = struct.Struct("<IBBHBIII6i")
_FAYDALI_YUK = struct.Struct("<IBii")
_CEVAP = struct.Struct("<QBB")
_YIGIN = struct.Struct("<IHH")  # Ardından görevin adı gelir.
_YUK_KORUMASI = struct.Struct("<I" + 3 * "BIi")

DURUM_BOYU = _DURUM.size
EN_UZUN_KODLU = _BASLIK.size + EN_UZUN_YUK + ETIKET_BOYU + _CRC.size + 1

_GUNESTE_BITI = 0x01
_FAYDALI_YUK_BITI = 0x02


class PaketTuru(IntEnum):
    DURUM = 0x01
    FAYDALI_YUK = 0x02
    CEVAP = 0x03
    YIGIN = 0x04
    YUK_KORUMASI = 0x05
    DURUM_ISTE = 0x81
    MOD_SINIRLA = 0x82
    FAYDALI_YUKU_AC = 0x83
    GUNESE_AL = 0x84
    HATA_ENJEKTE_ET = 0x85


class GucModu(IntEnum):
    NORMAL = 0
    DUSUK_GUC = 1
    GUVENLI = 2


class Sonuc(IntEnum):
    BASARILI = 0
    DUZELTILDI = 1
    DUZELTILEMEDI = 2
    GECERSIZ_PARAMETRE = 3
    ZAMAN_ASIMI = 4
    DONANIM_HATASI = 5
    DOLU = 6


class PaketHatasi(ValueError):
    """Doğru anahtarla gelen ama içeriği anlaşılamayan paket: iki tarafın sürümü farklı olabilir."""


@dataclass(frozen=True)
class Paket:
    """Şifresi çözülmüş veya henüz şifrelenmemiş paket."""

    tur: int
    sayac: int
    yuk: bytes = b""


@dataclass(frozen=True)
class SifreliPaket:
    """Paketin hattaki hali. Yük dışındaki alanlar okunabilir ama değiştirilirse etiket tutmaz."""

    tur: int
    cihaz: int
    sayac: int
    yuk: bytes
    etiket: bytes


@dataclass(frozen=True)
class Kanal:
    gerilim_mv: int
    akim_ua: int


@dataclass(frozen=True)
class Durum:
    zaman_ms: int
    mod: GucModu
    guneste: bool
    faydali_yuk_acik: bool
    doluluk_binde: int
    olcum_sonucu: Sonuc  # BASARILI değilse kanallar eski değerlerdir.
    atilan_kayit: int
    bozuk_cerceve: int
    reddedilen_paket: int  # Karta sağlam ulaşan ama sahte, eski veya tekrarlanmış komutlar.
    kanallar: tuple[Kanal, Kanal, Kanal]  # radyo, ısıtıcı, faydalı yük


@dataclass(frozen=True)
class FaydaliYukOlcumu:
    zaman_ms: int
    sonuc: Sonuc
    sicaklik_c: float  # Bu ve basınç, yalnızca sonuç BASARILI ise anlamlıdır.
    basinc_pa: int


@dataclass(frozen=True)
class Cevap:
    komut_sayaci: int
    komut_turu: int
    sonuc: Sonuc


@dataclass(frozen=True)
class YiginDurumu:
    zaman_ms: int
    gorev: str
    kalan_bayt: int  # Görev başladığından beri görülen en küçük boş yer.
    toplam_bayt: int


@dataclass(frozen=True)
class YukDurumu:
    kesik: bool  # Yükün gücü aşırı akım yüzünden kapalı.
    olay_sayisi: int  # Kart açıldığından beri.
    son_akim_ua: int


@dataclass(frozen=True)
class YukKorumasi:
    """Yalnızca bir yük kesilince veya yeniden açılınca gelir."""

    zaman_ms: int
    yukler: tuple[YukDurumu, YukDurumu, YukDurumu]  # radyo, ısıtıcı, faydalı yük


Telemetri = Durum | FaydaliYukOlcumu | Cevap | YiginDurumu | YukKorumasi


@dataclass(frozen=True)
class Komut:
    tur: PaketTuru
    yuk: bytes = b""

    @property
    def tekrarlanabilir(self) -> bool:
        """Kart komutu iki kez alsa da sonuç aynı mı? Cevap kaybolunca yalnızca böyle komut yeniden gönderilir."""
        return self.tur != PaketTuru.HATA_ENJEKTE_ET


def durum_iste() -> Komut:
    return Komut(PaketTuru.DURUM_ISTE)


def mod_sinirla(en_serbest: GucModu) -> Komut:
    """Mod bundan daha serbest olamaz. NORMAL sınırı kaldırır; batarya boşsa mod yine de kısıtlı kalır."""
    return Komut(PaketTuru.MOD_SINIRLA, bytes([en_serbest]))


def faydali_yuku_ac(ac: bool) -> Komut:
    return Komut(PaketTuru.FAYDALI_YUKU_AC, bytes([ac]))


def gunese_al(guneste: bool) -> Komut:
    return Komut(PaketTuru.GUNESE_AL, bytes([guneste]))


def hata_enjekte_et(metin: str) -> Komut:
    """Enjektör komutu, ör. "hata girdi 1" (K-024, K-029)."""
    if not (metin.isascii() and metin.isprintable() and 0 < len(metin) <= EN_UZUN_ENJEKSIYON):
        raise ValueError(f"Enjektör komutu 1-{EN_UZUN_ENJEKSIYON} ASCII karakter olmalı: {metin!r}")
    return Komut(PaketTuru.HATA_ENJEKTE_ET, metin.encode("ascii"))


def baslik_baytlari(tur: int, cihaz: int, sayac: int) -> bytes:
    return _BASLIK.pack(SURUM, tur, cihaz, sayac)


def cerceve_yap(paket: SifreliPaket) -> bytes:
    """Paketi gönderilmeye hazır, iki ucunda sınır baytı olan çerçeveye çevirir."""
    if len(paket.yuk) > EN_UZUN_YUK:
        raise ValueError(f"Yük en çok {EN_UZUN_YUK} bayt olabilir, gelen: {len(paket.yuk)}")
    duz = baslik_baytlari(paket.tur, paket.cihaz, paket.sayac) + paket.yuk + paket.etiket
    return SINIR + cobs.kodla(duz + _CRC.pack(_crc16(duz))) + SINIR


def cerceve_coz(kodlu: bytes) -> SifreliPaket | None:
    """İki sınır baytının arasını çözer. Biçim veya CRC yanlışsa None. Etiketi denetlemez."""
    duz = cobs.coz(kodlu) if len(kodlu) <= EN_UZUN_KODLU else None
    if duz is None or len(duz) < _BASLIK.size + ETIKET_BOYU + _CRC.size:
        return None
    govde, crc = duz[: -_CRC.size], duz[-_CRC.size :]
    surum, tur, cihaz, sayac = _BASLIK.unpack_from(govde)
    if _CRC.pack(_crc16(govde)) != crc or surum != SURUM:
        return None
    return SifreliPaket(tur, cihaz, sayac, govde[_BASLIK.size : -ETIKET_BOYU], govde[-ETIKET_BOYU:])


def telemetriyi_coz(paket: Paket) -> Telemetri:
    """Uydudan gelen paketin yükünü anlamlı alanlara çevirir; çevrilemezse PaketHatasi."""
    try:
        match paket.tur:
            case PaketTuru.DURUM:
                return _durumu_coz(paket.yuk)
            case PaketTuru.FAYDALI_YUK:
                zaman, sonuc, onda_c, basinc = _FAYDALI_YUK.unpack(paket.yuk)
                return FaydaliYukOlcumu(zaman, Sonuc(sonuc), onda_c / 10, basinc)
            case PaketTuru.CEVAP:
                sayac, tur, sonuc = _CEVAP.unpack(paket.yuk)
                return Cevap(sayac, tur, Sonuc(sonuc))
            case PaketTuru.YIGIN:
                zaman, kalan, toplam = _YIGIN.unpack_from(paket.yuk)
                return YiginDurumu(zaman, paket.yuk[_YIGIN.size :].decode("ascii"), kalan, toplam)
            case PaketTuru.YUK_KORUMASI:
                zaman, *alanlar = _YUK_KORUMASI.unpack(paket.yuk)
                ucluler = (alanlar[i : i + 3] for i in range(0, len(alanlar), 3))
                return YukKorumasi(zaman, tuple(YukDurumu(bool(kesik), olay, akim) for kesik, olay, akim in ucluler))
    except (struct.error, ValueError) as neden:
        raise PaketHatasi(f"tür {paket.tur:#04x}, {len(paket.yuk)} bayt: {neden}") from neden
    raise PaketHatasi(f"bilinmeyen tür {paket.tur:#04x}")


def _durumu_coz(yuk: bytes) -> Durum:
    zaman, mod, bayraklar, doluluk, sonuc, atilan, bozuk, reddedilen, *olcum = _DURUM.unpack(yuk)
    return Durum(
        zaman_ms=zaman,
        mod=GucModu(mod),
        guneste=bool(bayraklar & _GUNESTE_BITI),
        faydali_yuk_acik=bool(bayraklar & _FAYDALI_YUK_BITI),
        doluluk_binde=doluluk,
        olcum_sonucu=Sonuc(sonuc),
        atilan_kayit=atilan,
        bozuk_cerceve=bozuk,
        reddedilen_paket=reddedilen,
        kanallar=tuple(Kanal(*olcum[i : i + 2]) for i in range(0, len(olcum), 2)),
    )


def _crc16(veri: bytes) -> int:
    return binascii.crc_hqx(veri, 0xFFFF)
