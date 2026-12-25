"""Grafiklerde kullanılan güven aralıkları ve D2 deneyinin teorik eğrisi."""

import math

Z_95 = 1.959964

# HammingSecded kod kelimesinin uzunluğu: 32 veri + 7 kontrol biti.
KOD_BIT = 39


def poisson_yaricapi(olay: int) -> float:
    """Sayılan olay adedinin %95 güven yarıçapı. Normal yaklaşım kullanır, bu yüzden az olayda güvenilmez."""
    return Z_95 * math.sqrt(olay)


def teorik_kayip_orani(hata_orani: float, tarama_araligi_s: float, kelime_sayisi: int) -> float:
    """Taranan bellekte saniyede kaybedilen kelime sayısının beklenen değeri.

    Simülatördeki C++ hesabından bağımsız yazıldı: kayıp, bir kelimede iki tarama arasında en az iki farklı
    bitin bozuk kalmasıdır.
    """
    bozuk_bit = -0.5 * math.expm1(-2 * hata_orani * tarama_araligi_s)
    kayip = sum(
        math.comb(KOD_BIT, adet) * bozuk_bit**adet * (1 - bozuk_bit) ** (KOD_BIT - adet)
        for adet in range(2, KOD_BIT + 1)
    )
    return kelime_sayisi * kayip / tarama_araligi_s
