"""Karta seri porttan bağlanan sınıf. Deney kodu yalnızca Kart arayüzünü bilir; testte sahte kart takılır."""

import time
from abc import ABC, abstractmethod
from dataclasses import dataclass

BAUD = 115200
ST_LINK_USB_URETICISI = 0x0483  # STMicroelectronics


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
    """Gerçek kart. pyserial yalnızca burada gerekir; sahte kartla çalışan testler onsuz da çalışır."""

    def __init__(self, port: str | None = None):
        import serial

        self._seri = serial.Serial(port or self._portu_bul(), BAUD, timeout=0.05)
        self._yarim = bytearray()

    def __enter__(self) -> "SeriKart":
        return self

    def __exit__(self, *_) -> None:
        self._seri.close()

    def an(self) -> float:
        return time.monotonic()

    def gonder(self, komut: str) -> None:
        self._seri.write(f"{komut}\n".encode("ascii"))

    def satir_oku(self, bitis: float) -> Satir | None:
        while True:
            self._yarim += self._seri.readline()
            if self._yarim.endswith(b"\n"):
                # Reset anında yarım kalan baytlar bozuk olabilir; deney onlar yüzünden durmasın.
                metin = self._yarim.decode("ascii", errors="replace").strip()
                self._yarim.clear()
                if metin:
                    return Satir(self.an(), metin)
            if self.an() >= bitis:
                return None

    @staticmethod
    def _portu_bul() -> str:
        from serial.tools import list_ports

        portlar = [p.device for p in list_ports.comports() if p.vid == ST_LINK_USB_URETICISI]
        if len(portlar) != 1:
            raise RuntimeError(f"Tek bir ST-LINK portu bekleniyordu, bulunan: {portlar}. --port ile belirt.")
        return portlar[0]
