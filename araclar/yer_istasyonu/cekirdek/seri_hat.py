"""Karta bağlı seri portun açılması. pyserial yalnızca burada gerekir; testler onsuz da çalışır."""

from typing import Protocol

BAUD = 115200
OKUMA_BEKLEMESI_S = 0.05
ST_LINK_USB_URETICISI = 0x0483  # STMicroelectronics


class Hat(Protocol):
    """Seri portun kullanılan kısmı. Testte sahtesi takılır."""

    @property
    def in_waiting(self) -> int: ...

    def read(self, size: int) -> bytes: ...

    def write(self, veri: bytes) -> int | None: ...

    def close(self) -> None: ...


def ac(port: str | None = None) -> Hat:
    """port verilmezse ST-LINK'in portu aranır."""
    import serial

    return serial.Serial(port or _portu_bul(), BAUD, timeout=OKUMA_BEKLEMESI_S)


def oku(hat: Hat) -> bytes:
    """Bekleyen baytların hepsini alır; hiç yoksa en çok OKUMA_BEKLEMESI_S kadar bekler."""
    return hat.read(max(1, hat.in_waiting))


def _portu_bul() -> str:
    from serial.tools import list_ports

    portlar = [p.device for p in list_ports.comports() if p.vid == ST_LINK_USB_URETICISI]
    if len(portlar) != 1:
        raise RuntimeError(f"Tek bir ST-LINK portu bekleniyordu, bulunan: {portlar}. --port ile belirt.")
    return portlar[0]
