"""Faz 9 testi: gürültülü kanalda paket başarı oranı (D7, BER taraması). Kart gerekmez.

Proje kökünden: python -m testler.entegrasyon.faz9_kanal [--paket 1000]
Sonuç olcumler/ham klasörüne yazılır; ölçüm, kod commit edildikten sonra alınır.
"""

import argparse
import sys
from pathlib import Path

from araclar.analiz.istatistik import wilson_araligi
from araclar.hata_enjeksiyonu.olcum_kaydi import DeneyKimligi, commit_kimligi, kaydet
from araclar.senaryo.kanal_deneyi import BER_DEGERLERI, BerOzeti, Gonderim, ozetle, tara

PROJE_KOKU = Path(__file__).resolve().parents[2]
HAM_KLASOR = PROJE_KOKU / "olcumler" / "ham"
CIKTI_DOSYASI = "d7_ber_taramasi.csv"
VARSAYILAN_SEED = 20261228
RAPOR_PAKETI = 1000

# Şansla aşılması çok seyrektir (uçtaki BER değerlerinde bile binde birkaç); aşılırsa önce kodda hata aranır.
EN_COK_SAPMA = 4.0


def degerlendir(gonderimler: list[Gonderim]) -> bool:
    """Tabloyu ekrana basar. Dönüş: her paketin sonucu beklenen gibi mi ve oranlar teoriyle uyuşuyor mu?"""
    ozetler = ozetle(gonderimler)
    for ozet in ozetler:
        _satiri_yaz(ozet)
    beklenmeyen = [gonderim for gonderim in gonderimler if not gonderim.beklenen]
    for gonderim in beklenmeyen[:10]:
        print(f"D7 BEKLENMEYEN: {gonderim}")
    print(f"D7 {len(gonderimler)} paketin {len(beklenmeyen)} tanesinde sonuç beklenenden farklı")
    return not beklenmeyen and all(ozet.sapma < EN_COK_SAPMA for ozet in ozetler)


def _satiri_yaz(ozet: BerOzeti) -> None:
    alt, ust = wilson_araligi(ozet.ulasan, ozet.paket)
    print(
        f"D7 BER {ozet.ber:.0e}  ulaşan {ozet.ulasan}/{ozet.paket} (%{100 * ozet.oran:.1f},"
        f" güven aralığı %{100 * alt:.1f} - %{100 * ust:.1f})  teori %{100 * ozet.teorik_oran:.2f}"
        f"  sapma {ozet.sapma:.1f}"
    )


def main() -> int:
    secenekler = argparse.ArgumentParser(description="Faz 9 testi (D7, BER taraması)")
    secenekler.add_argument("--paket", type=int, default=RAPOR_PAKETI, help="her BER değeri için paket sayısı")
    secenekler.add_argument("--seed", type=int, default=VARSAYILAN_SEED)
    girdi = secenekler.parse_args()
    if girdi.paket < 1:
        secenekler.error("--paket en az 1 olmalı")

    commit = commit_kimligi(PROJE_KOKU)
    gonderimler = list(tara(girdi.paket, girdi.seed))
    ayarlar = {"paket": girdi.paket, "tur": "DURUM", "ber": " ".join(f"{ber:.0e}" for ber in BER_DEGERLERI)}
    kimlik = DeneyKimligi("D7", "Gurultulu kanalda paket basarisi", girdi.seed, ayarlar)
    kaydet(HAM_KLASOR / CIKTI_DOSYASI, kimlik, commit, gonderimler)
    if girdi.paket < RAPOR_PAKETI:
        print(f"D7 UYARI: rapor ölçümü için her BER değerinde en az {RAPOR_PAKETI} paket gerekir")
    gecti = degerlendir(gonderimler)
    print("GEÇTİ" if gecti else "KALDI")
    return 0 if gecti else 1


if __name__ == "__main__":
    sys.exit(main())
