"""T1: Koruma işlemlerinin çevrim sayısı ve süresi (D6 deneyi)."""

from araclar.analiz.grafik import IKINCIL_METIN, Grafik, binlik, tablo_ciz
from araclar.analiz.olcum_dosyasi import OlcumDosyasi

BOS = "bos"


class CevrimTablosu(Grafik):
    kod = "T1"
    kaynak = "d6_cevrim_korumali.csv"
    baslik = "Koruma işlemlerinin süresi"
    boyut_inc = (6.8, 3.0)

    def ciz(self, sekil, olcum: OlcumDosyasi) -> None:
        kelime = int(olcum.yapilandirma["bolge_kelime"])
        adlar = {
            "tmr_yaz": "TMR yazma (32 bit)",
            "tmr_oku": "TMR okuma ve oylama (32 bit)",
            "ecc_kodla": "ECC kodlama (32 bit)",
            "ecc_coz": "ECC çözme (32 bit)",
            "ecc_tara": f"Bölgenin taranması ({binlik(kelime)} kelime)",
            "aes_sifrele": "AES-GCM ile şifreleme (64 bayt)",
            "aes_coz": "AES-GCM ile çözme (64 bayt)",
        }
        satirlar = [[adlar[ad], *hucreler] for ad, *hucreler in hesapla(olcum)]
        basliklar = ["İşlem", "Çevrim (ortalama ± std)", "Süre (µs)", "En uzun (µs)"]
        tablo_ciz(sekil.add_subplot(), basliklar, satirlar, genislikler=(0.42, 0.26, 0.16, 0.16))
        tekrar = binlik(int(olcum.satirlar[0]["adet"]))
        mhz = int(olcum.yapilandirma["saat_hz"]) // 1_000_000
        dipnot = (
            f"Her işlem {tekrar} kez, kesmeler kapalıyken ölçüldü. İşlemci {mhz} MHz."
            " Ölçümün kendi süresi çıkarıldı."
        )
        sekil.supxlabel(dipnot, x=0.01, ha="left", fontsize=8, color=IKINCIL_METIN)


def hesapla(olcum: OlcumDosyasi) -> list[tuple[str, str, str, str]]:
    """İşlem adı, çevrim, süre ve en uzun süre. Boş ölçümün çevrimi hepsinden çıkarılır."""
    cevrim_us = int(olcum.yapilandirma["saat_hz"]) / 1_000_000
    bos = next(float(satir["ortalama"]) for satir in olcum.satirlar if satir["islem"] == BOS)
    sonuc = []
    for satir in olcum.satirlar:
        if satir["islem"] == BOS:
            continue
        ortalama = float(satir["ortalama"]) - bos
        en_uzun = float(satir["en_cok"]) - bos
        std = f"{float(satir['std']):.1f}".replace(".", ",")
        cevrim = f"{binlik(round(ortalama))} ± {std}"
        sonuc.append((satir["islem"], cevrim, _us(ortalama / cevrim_us), _us(en_uzun / cevrim_us)))
    return sonuc


def _us(sure: float) -> str:
    return (f"{sure:.2f}" if sure < 100 else f"{sure:.0f}").replace(".", ",")
