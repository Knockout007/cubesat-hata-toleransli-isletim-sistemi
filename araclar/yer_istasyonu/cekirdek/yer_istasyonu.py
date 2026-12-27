"""Yer istasyonunun çekirdeği: kartı dinler, komut gönderir. Arayüz bilmez (K-014)."""

import time
from collections import deque
from collections.abc import Callable
from dataclasses import dataclass

from araclar.yer_istasyonu.cekirdek import seri_hat
from araclar.yer_istasyonu.cekirdek.ayirici import AkisAyirici
from araclar.yer_istasyonu.cekirdek.muhur import Muhur, RedHatasi
from araclar.yer_istasyonu.cekirdek.paket import (
    Cevap,
    Komut,
    Paket,
    PaketHatasi,
    SifreliPaket,
    Telemetri,
    cerceve_yap,
    telemetriyi_coz,
)
from araclar.yer_istasyonu.cekirdek.tekrar_penceresi import TekrarPenceresi, donem

CEVAP_SURESI_S = 0.5
EN_COK_GONDERME = 3
DONEM_BOYU = 4

# İlk komuttan önce telemetri beklenir; kart saniyede bir durum paketi gönderir.
DONEM_BEKLEME_S = 3.0


@dataclass(frozen=True)
class LogSatiri:
    metin: str


@dataclass(frozen=True)
class Anlasilmayan:
    """Doğru anahtarla gelen ama içeriği çözülemeyen paket."""

    neden: str


@dataclass(frozen=True)
class Reddedilen:
    """Yolda bozulmamış ama sahte, değiştirilmiş veya tekrarlanmış paket. İçeriği kullanılmaz."""

    neden: str


class DonemBilinmiyor(RuntimeError):
    """Karttan hiç geçerli telemetri gelmeden komut gönderilemez (K-037)."""


@dataclass(frozen=True)
class Olay:
    an: float  # Bilgisayara ulaştığı an, saniye. Yalnızca farkları anlamlıdır.
    icerik: Telemetri | LogSatiri | Anlasilmayan | Reddedilen


class YerIstasyonu:
    def __init__(self, hat: seri_hat.Hat, anahtar: bytes, saat: Callable[[], float] = time.monotonic):
        self.reddedilen_paket = 0
        self._hat = hat
        self._saat = saat
        self._ayirici = AkisAyirici()
        self._bekleyen: deque[Olay] = deque()
        self._muhur = Muhur(anahtar)
        self._pencere = TekrarPenceresi()
        self._komut_sayaci = 0

    @property
    def bozuk_cerceve(self) -> int:
        return self._ayirici.bozuk_cerceve

    @property
    def kayip_paket(self) -> int:
        return self._pencere.kayip

    @property
    def donem(self) -> int | None:
        """Kartın kaçıncı açılışı; geçerli telemetri gelene kadar None."""
        return None if self._pencere.en_buyuk is None else donem(self._pencere.en_buyuk)

    @property
    def son_sayac(self) -> int | None:
        """Kabul edilen en yeni paketin nonce sayacı."""
        return self._pencere.en_buyuk

    def oku(self) -> list[Olay]:
        """Yeni olayları döndürür. Hat boşsa kısa süre bekler ve boş liste dönebilir."""
        if not self._bekleyen:
            self._bekleyen += self._hatti_oku()
        olaylar = list(self._bekleyen)
        self._bekleyen.clear()
        return olaylar

    def an(self) -> float:
        """Olayların `an` alanıyla aynı saat."""
        return self._saat()

    def sonraki(self, bitis: float) -> Olay | None:
        """Sıradaki olayı döndürür; `bitis` anına kadar gelmezse None. Deney betikleri bunu kullanır."""
        while not self._bekleyen:
            self._bekleyen += self._hatti_oku()
            if not self._bekleyen and self._saat() >= bitis:
                return None
        return self._bekleyen.popleft()

    def gonder(self, komut: Komut) -> int:
        """Komutu bir kez gönderir, cevap beklemez. Dönüş: cevapta geri gelecek sayaç."""
        paket = self.komut_paketi(komut)
        self._hat.write(cerceve_yap(self._muhur.muhurle(paket)))
        return paket.sayac

    def komut_paketi(self, komut: Komut) -> Paket:
        """Komutun şifrelenmeye hazır hali. Her çağrı yeni bir sayaç kullanır."""
        if self.donem is None:
            raise DonemBilinmiyor("karttan henüz geçerli telemetri gelmedi")
        # Takvim saati, program yeniden açılınca da ilerlemiş olur; sayacı bir dosyada saklamak gerekmez.
        self._komut_sayaci = max(self._komut_sayaci + 1, time.time_ns() // 1000)
        yuk = self.donem.to_bytes(DONEM_BOYU, "little") + komut.yuk
        return Paket(komut.tur, self._komut_sayaci, yuk)

    def komut_ver(self, komut: Komut) -> Cevap | None:
        """Komutu gönderir ve cevabını bekler; cevap gelmezse None.

        Beklerken gelen diğer olaylar kaybolmaz, cevapla birlikte sonraki oku() çağrısında döner.
        """
        if not self._donemi_bekle():
            return None
        sayaclar = set()
        for _ in range(EN_COK_GONDERME if komut.tekrarlanabilir else 1):
            sayaclar.add(self.gonder(komut))
            bitis = self._saat() + CEVAP_SURESI_S
            while self._saat() < bitis:
                yeni = self._hatti_oku()
                self._bekleyen += yeni
                for olay in yeni:
                    # Önceki denemenin geç kalan cevabı da geçerlidir.
                    if isinstance(olay.icerik, Cevap) and olay.icerik.komut_sayaci in sayaclar:
                        return olay.icerik
        return None

    def _donemi_bekle(self) -> bool:
        bitis = self._saat() + DONEM_BEKLEME_S
        while self._pencere.en_buyuk is None and self._saat() < bitis:
            self._bekleyen += self._hatti_oku()
        return self._pencere.en_buyuk is not None

    def _hatti_oku(self) -> list[Olay]:
        baytlar = seri_hat.oku(self._hat)
        an = self._saat()
        ham = self._ayirici.ekle(baytlar) if baytlar else self._ayirici.hat_sustu()
        return [Olay(an, LogSatiri(h) if isinstance(h, str) else self._paketi_coz(h)) for h in ham]

    def _paketi_coz(self, sifreli: SifreliPaket) -> Telemetri | Anlasilmayan | Reddedilen:
        try:
            paket = self._muhur.ac(sifreli)
            if not self._pencere.kabul_et(paket.sayac):
                raise RedHatasi(f"tekrarlanan veya çok eski paket, sayaç {paket.sayac:#x}")
            return telemetriyi_coz(paket)
        except RedHatasi as neden:
            self.reddedilen_paket += 1
            return Reddedilen(str(neden))
        except PaketHatasi as neden:
            return Anlasilmayan(str(neden))
