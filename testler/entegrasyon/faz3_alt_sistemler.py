"""Faz 3 testi: görev TMR (D4) ve yörüngede güç yönetimi (D8). Sonuçlar olcumler/ham klasörüne yazılır.

Proje kökünden: python -m testler.entegrasyon.faz3_alt_sistemler [--tur 10] [--yorunge 3] [--yalniz d4|d8]
Kartta, commit edilmiş kodla derlenmiş program yüklü, sensörler ve LED'ler bağlı olmalıdır.
"""

import argparse
import statistics
import sys
from pathlib import Path

from araclar.analiz.g4_gorev_tmr import OYLAR_DOSYASI, GorevTmrGrafigi
from araclar.analiz.g8_yorunge import YorungeGrafigi
from araclar.analiz.istatistik import wilson_araligi
from araclar.hata_enjeksiyonu import gorev_tmr_deneyi as d4
from araclar.hata_enjeksiyonu.olcum_kaydi import DeneyKimligi, commit_kimligi, kaydet
from araclar.senaryo import yorunge_deneyi as d8
from araclar.senaryo.yorunge import GOLGE, SAA, YORUNGE_S
from araclar.yer_istasyonu.cekirdek import anahtar, seri_hat
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import YerIstasyonu

PROJE_KOKU = Path(__file__).resolve().parents[2]
HAM_KLASOR = PROJE_KOKU / "olcumler" / "ham"
VARSAYILAN_SEED = 20261226
EN_COK_YAZILAN_SORUN = 10


def gorev_tmr(istasyon: YerIstasyonu, tur_sayisi: int, seed: int, commit: str) -> bool:
    deney = d4.GorevTmrDeneyi(istasyon, seed)
    toplam = tur_sayisi * len(d4.HATALAR) * len(d4.KOPYALAR)
    denemeler = []
    for deneme in deney.yurut(tur_sayisi):
        denemeler.append(deneme)
        sonuc = f"maskelendi, uyum {deneme.uyum_ms} ms" if deneme.basarili else f"BAŞARISIZ: {deneme.aciklama}"
        print(f"D4 {deneme.deneme:>3}/{toplam} {deneme.hata:<6} kopya {deneme.kopya}  {sonuc}", flush=True)

    kimlik = DeneyKimligi(
        "D4",
        "Gorev TMR: tek kopya hatalari",
        seed,
        {"tur": tur_sayisi, "tur_ms": d4.TUR_MS, "zaman_asimi_ms": d4.ZAMAN_ASIMI_MS},
    )
    kaydet(HAM_KLASOR / GorevTmrGrafigi.kaynak, kimlik, commit, denemeler)
    if deney.oylar:
        kaydet(HAM_KLASOR / OYLAR_DOSYASI, kimlik, commit, deney.oylar)
    _d4_ozetle(denemeler)
    return all(deneme.basarili for deneme in denemeler)


def _d4_ozetle(denemeler: list[d4.Deneme]) -> None:
    for hata in d4.HATALAR:
        grup = [deneme for deneme in denemeler if deneme.hata == hata.ad]
        maskelenen = sum(deneme.maskelendi for deneme in grup)
        alt, _ = wilson_araligi(maskelenen, len(grup))
        satir = f"{hata.ad:<6} {maskelenen}/{len(grup)} maskelendi (%95 güvenle en az %{alt * 100:.0f})"
        if sureler := [deneme.kurtarma_ms for deneme in grup if deneme.kurtarma_ms is not None]:
            satir += f", yeniden başlatma medyan {statistics.median(sureler):.0f} ms"
        print(satir)


def yorunge(istasyon: YerIstasyonu, yorunge_sayisi: int, seed: int, commit: str) -> bool:
    try:
        sonuc = d8.YorungeDeneyi(istasyon, lambda metin: print(f"D8 {metin}", flush=True)).yurut(yorunge_sayisi)
    except d8.SenaryoHatasi as neden:
        print(f"D8 BAŞARISIZ: {neden}")
        return False
    kimlik = DeneyKimligi(
        "D8",
        "Yorungede guc modu gecisleri",
        seed,
        {
            "yorunge": yorunge_sayisi,
            "yorunge_s": YORUNGE_S,
            "golge_s": GOLGE.son - GOLGE.bas,
            "saa_s": SAA.son - SAA.bas,
            "kapasite_uj": d8.KAPASITE_UJ,
            "panel_uw": d8.PANEL_UW,
        },
    )
    kaydet(HAM_KLASOR / YorungeGrafigi.kaynak, kimlik, commit, sonuc.ornekler)
    for no, gecisler in sonuc.gecisler.items():
        print(f"D8 yörünge {no}: {' > '.join(gecisler) or 'geçiş yok'}")
    for sorun in sonuc.sorunlar[:EN_COK_YAZILAN_SORUN]:
        print(f"D8 SORUN: {sorun}")
    if (kalan := len(sonuc.sorunlar) - EN_COK_YAZILAN_SORUN) > 0:
        print(f"D8 ve {kalan} sorun daha")
    return not sonuc.sorunlar


def main() -> int:
    secenekler = argparse.ArgumentParser(description="Faz 3 testi (D4 ve D8)")
    secenekler.add_argument("--tur", type=int, default=10, help="D4: her hata her kopyada kaç kez denensin")
    secenekler.add_argument("--yorunge", type=int, default=3, help="D8: 90 saniyelik yörünge sayısı")
    secenekler.add_argument("--yalniz", choices=("d4", "d8"), help="yalnızca bir deneyi çalıştır")
    secenekler.add_argument("--port", help="ör. COM5; verilmezse ST-LINK portu aranır")
    secenekler.add_argument("--seed", type=int, default=VARSAYILAN_SEED)
    girdi = secenekler.parse_args()
    if girdi.tur < 1 or girdi.yorunge < 1:
        secenekler.error("--tur ve --yorunge en az 1 olmalı")

    commit = commit_kimligi(PROJE_KOKU)
    ortak_anahtar = anahtar.oku()
    hat = seri_hat.ac(girdi.port)
    try:
        istasyon = YerIstasyonu(hat, ortak_anahtar)
        gecti = True
        if girdi.yalniz != "d8":
            gecti = gorev_tmr(istasyon, girdi.tur, girdi.seed, commit) and gecti
        if girdi.yalniz != "d4":
            gecti = yorunge(istasyon, girdi.yorunge, girdi.seed, commit) and gecti
    finally:
        hat.close()
    print("GEÇTİ" if gecti else "KALDI")
    return 0 if gecti else 1


if __name__ == "__main__":
    sys.exit(main())
