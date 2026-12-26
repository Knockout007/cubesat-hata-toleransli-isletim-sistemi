"""Karta seri porttan bağlanan sınıf. Deney kodu yalnızca Kart arayüzünü bilir; testte sahte kart takılır."""

import time
from abc import ABC, abstractmethod
from collections import deque
from dataclasses import dataclass

from araclar.yer_istasyonu.cekirdek import seri_hat
from araclar.yer_istasyonu.cekirdek.ayirici import AkisAyirici


@dataclass(frozen=True)
class Satir:
    """Karttan gelen bir log satırı ve bilgisayara ulaştığı an (saniye)."""

    an: float
    metin: str


class Kart(ABC):
    @abstractmethod
    def an(self) -> float:
        """Şimdiki zaman, saniye. Yalnızca farkları anlamlıdır."""

    @abstractmethod
    def gonder(self, komut: str) -> None:
        """Komutu satır sonuyla birlikte gönderir."""

    @abstractmethod
    def satir_oku(self, bitis: float) -> Satir | None:
        """Sıradaki satırı döndürür; `bitis` anına kadar gelmezse None."""


class SeriKart(Kart):
    """Gerçek kart. Aynı porttan gelen telemetri paketleri ayıklanır, deneye yalnızca log satırları ulaşır."""

    def __init__(self, port: str | None = None, hat: seri_hat.Hat | None = None):
        self._hat = hat or seri_hat.ac(port)
        self._ayirici = AkisAyirici()
        self._satirlar: deque[Satir] = deque()

    def __enter__(self) -> "SeriKart":
        return self

    def __exit__(self, *_) -> None:
        self._hat.close()

    def an(self) -> float:
        return time.monotonic()

    def gonder(self, komut: str) -> None:
        self._hat.write(f"{komut}\n".encode("ascii"))

    def satir_oku(self, bitis: float) -> Satir | None:
        while not self._satirlar:
            baytlar = seri_hat.oku(self._hat)
            an = self.an()
            olaylar = self._ayirici.ekle(baytlar) if baytlar else self._ayirici.hat_sustu()
            self._satirlar += [Satir(an, olay) for olay in olaylar if isinstance(olay, str)]
            if not self._satirlar and an >= bitis:
                return None
        return self._satirlar.popleft()
