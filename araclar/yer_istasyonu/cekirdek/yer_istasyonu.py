"""Yer istasyonunun çekirdeği: kartı dinler, komut gönderir. Arayüz bilmez (K-014)."""

import time
from collections import deque
from collections.abc import Callable
from dataclasses import dataclass

from araclar.yer_istasyonu.cekirdek import seri_hat
from araclar.yer_istasyonu.cekirdek.ayirici import AkisAyirici
from araclar.yer_istasyonu.cekirdek.paket import (
    SIRA_SAYISI,
    Cevap,
    Komut,
    Paket,
    PaketHatasi,
    Telemetri,
    cerceve_yap,
    telemetriyi_coz,
)

CEVAP_SURESI_S = 0.5
EN_COK_GONDERME = 3

# Sıra numarası bundan fazla atlarsa kart yeniden başlamıştır; bu kadar paketin kaybolması dakikalar sürerdi.
EN_BUYUK_ATLAMA = 1000


@dataclass(frozen=True)
class LogSatiri:
    metin: str


@dataclass(frozen=True)
class Anlasilmayan:
    """CRC'si doğru ama içeriği çözülemeyen paket."""

    neden: str


@dataclass(frozen=True)
class Olay:
    an: float  # Bilgisayara ulaştığı an, saniye. Yalnızca farkları anlamlıdır.
    icerik: Telemetri | LogSatiri | Anlasilmayan


class YerIstasyonu:
    def __init__(self, hat: seri_hat.Hat, saat: Callable[[], float] = time.monotonic):
        self.kayip_paket = 0
        self._hat = hat
        self._saat = saat
        self._ayirici = AkisAyirici()
        self._bekleyen: deque[Olay] = deque()
        self._beklenen_sira: int | None = None
        self._komut_sirasi = 0

    @property
    def bozuk_cerceve(self) -> int:
        return self._ayirici.bozuk_cerceve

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
        """Komutu bir kez gönderir, cevap beklemez. Dönüş: cevapta geri gelecek sıra numarası."""
        self._komut_sirasi = (self._komut_sirasi + 1) % SIRA_SAYISI
        self._hat.write(cerceve_yap(Paket(komut.tur, self._komut_sirasi, komut.yuk)))
        return self._komut_sirasi

    def komut_ver(self, komut: Komut) -> Cevap | None:
        """Komutu gönderir ve cevabını bekler; cevap gelmezse None.

        Beklerken gelen diğer olaylar kaybolmaz, cevapla birlikte sonraki oku() çağrısında döner.
        """
        siralar = set()
        for _ in range(EN_COK_GONDERME if komut.tekrarlanabilir else 1):
            siralar.add(self.gonder(komut))
            bitis = self._saat() + CEVAP_SURESI_S
            while self._saat() < bitis:
                yeni = self._hatti_oku()
                self._bekleyen += yeni
                for olay in yeni:
                    # Önceki denemenin geç kalan cevabı da geçerlidir.
                    if isinstance(olay.icerik, Cevap) and olay.icerik.komut_sirasi in siralar:
                        return olay.icerik
        return None

    def _hatti_oku(self) -> list[Olay]:
        baytlar = seri_hat.oku(self._hat)
        an = self._saat()
        ham = self._ayirici.ekle(baytlar) if baytlar else self._ayirici.hat_sustu()
        return [Olay(an, LogSatiri(h) if isinstance(h, str) else self._paketi_coz(h)) for h in ham]

    def _paketi_coz(self, paket: Paket) -> Telemetri | Anlasilmayan:
        if self._beklenen_sira is not None:
            atlama = (paket.sira - self._beklenen_sira) % SIRA_SAYISI
            self.kayip_paket += atlama if atlama <= EN_BUYUK_ATLAMA else 0
        self._beklenen_sira = (paket.sira + 1) % SIRA_SAYISI
        try:
            return telemetriyi_coz(paket)
        except PaketHatasi as neden:
            return Anlasilmayan(str(neden))
