"""COBS kodlaması: veriyi içinde sıfır bayt kalmayacak biçime çevirir. Kart tarafı: kaynak/telemetri/cobs.cpp."""

EN_UZUN_VERI = 253  # Karttaki sınırla aynı; daha uzun veride ek bloklar gerekirdi.


def kodla(veri: bytes) -> bytes:
    if len(veri) > EN_UZUN_VERI:
        raise ValueError(f"En çok {EN_UZUN_VERI} bayt kodlanabilir, gelen: {len(veri)}")
    return b"".join(bytes([len(parca) + 1]) + parca for parca in veri.split(b"\0"))


def coz(kodlu: bytes) -> bytes | None:
    """Kodlu veri geçersizse None döndürür."""
    if not kodlu or 0 in kodlu:
        return None
    parcalar = []
    yer = 0
    while yer < len(kodlu):
        sonraki = yer + kodlu[yer]
        parcalar.append(kodlu[yer + 1 : sonraki])
        yer = sonraki
    # Son uzaklık tam verinin bitişini göstermelidir; göstermiyorsa bayt kaybolmuş veya bozulmuştur.
    return b"\0".join(parcalar) if yer == len(kodlu) else None
