"""Grafiklerde kullanılan güven aralıkları ve D2 deneyinin teorik eğrisi."""

import math

Z_95 = 1.959964

# HammingSecded kod kelimesinin uzunluğu: 32 veri + 7 kontrol biti.
KOD_BIT = 39


def kumeli_wilson_araligi(oran: float, standart_hata: float) -> tuple[float, float]:
    """Birbirine bağlı örneklerden hesaplanmış bir oranın %95 güven aralığı.

    Standart hatadan, aynı belirsizliği verecek bağımsız örnek sayısı bulunur; Wilson yöntemi bu sayıyla
    uygulanır. Wilson aralığı sıfırın altına inmez; küçük oranlarda oran +- 1,96 x hata biçimindeki
    aralık inebilirdi.
    """
    if standart_hata <= 0 or not 0 < oran < 1:
        raise ValueError("Aralık yalnızca 0 ile 1 arasında ölçülmüş oranlar için hesaplanır.")
    etkin_ornek = oran * (1 - oran) / standart_hata**2
    payda = 1 + Z_95**2 / etkin_ornek
    merkez = (oran + Z_95**2 / (2 * etkin_ornek)) / payda
    yaricap = Z_95 / payda * math.sqrt(oran * (1 - oran) / etkin_ornek + Z_95**2 / (4 * etkin_ornek**2))
    return merkez - yaricap, merkez + yaricap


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


def wilson_araligi(basari: int, deneme: int) -> tuple[float, float]:
    """Bağımsız denemelerdeki başarı oranının %95 güven aralığı. 30/30 başarı bile %100'ü kanıtlamaz."""
    oran = basari / deneme
    z_kare = Z_95**2 / deneme
    merkez = (oran + z_kare / 2) / (1 + z_kare)
    yaricap = math.sqrt(z_kare * oran * (1 - oran) + z_kare**2 / 4) / (1 + z_kare)
    return max(0.0, merkez - yaricap), min(1.0, merkez + yaricap)
