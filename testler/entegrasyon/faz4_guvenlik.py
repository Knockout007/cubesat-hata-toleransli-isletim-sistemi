"""Faz 4 testi: sahte ve tekrarlanan paketlerin reddi (D7). Sonuçlar olcumler/ham klasörüne yazılır.

Proje kökünden: python -m testler.entegrasyon.faz4_guvenlik [--deneme 100]
Kartta, commit edilmiş kodla ve bu bilgisayardaki uydu.key ile derlenmiş deney programı yüklü olmalıdır.
"""

import argparse
import sys
from pathlib import Path

from araclar.analiz.t2_saldirilar import SaldiriTablosu
from araclar.hata_enjeksiyonu.olcum_kaydi import DeneyKimligi, commit_kimligi, kaydet
from araclar.senaryo.saldiri_deneyi import Deneme, DeneyHatasi, HatOzeti, Saldiri, SaldiriDeneyi, Yon
from araclar.yer_istasyonu.cekirdek import anahtar, seri_hat

PROJE_KOKU = Path(__file__).resolve().parents[2]
HAM_KLASOR = PROJE_KOKU / "olcumler" / "ham"
OZET_DOSYASI = "d7_hat.csv"
VARSAYILAN_SEED = 20261226
EN_AZ_PAKET = 1000  # DEGERLENDIRME, D7


def tabloyu_yaz(denemeler: list[Deneme]) -> None:
    for yon in Yon:
        for saldiri in Saldiri:
            grup = [deneme for deneme in denemeler if (deneme.yon, deneme.saldiri) == (yon, saldiri)]
            ne = "kabul edildi" if saldiri == Saldiri.KONTROL else "reddedildi"
            print(f"D7 {yon:<4} {saldiri:<15} {sum(d.basarili for d in grup)}/{len(grup)} {ne}")


def ozeti_yaz(ozet: HatOzeti) -> None:
    print(
        f"D7 alınan paket {ozet.alinan_paket}, kaybolan {ozet.kaybolan_paket}, bozuk çerçeve {ozet.bozuk_cerceve},"
        f" cevap süresi medyan {ozet.cevap_medyan_ms:.0f} ms"
    )
    print(f"D7 paket sayacının dönemi reset'te {ozet.resetten_onceki_donem} > {ozet.resetten_sonraki_donem} oldu")
    if ozet.alinan_paket < EN_AZ_PAKET:
        print(f"D7 UYARI: rapor ölçümü için en az {EN_AZ_PAKET} paket gerekir, --deneme sayısını artır")


def main() -> int:
    secenekler = argparse.ArgumentParser(description="Faz 4 testi (D7)")
    secenekler.add_argument("--deneme", type=int, default=100, help="her saldırı türü her yönde kaç kez denensin")
    secenekler.add_argument("--port", help="ör. COM5; verilmezse ST-LINK portu aranır")
    secenekler.add_argument("--seed", type=int, default=VARSAYILAN_SEED)
    girdi = secenekler.parse_args()
    if girdi.deneme < 1:
        secenekler.error("--deneme en az 1 olmalı")

    commit = commit_kimligi(PROJE_KOKU)
    ortak_anahtar = anahtar.oku()
    hat = seri_hat.ac(girdi.port)
    denemeler: list[Deneme] = []
    try:
        deney = SaldiriDeneyi(hat, ortak_anahtar, girdi.seed)
        for deneme in deney.yurut(girdi.deneme):
            denemeler.append(deneme)
            if not deneme.basarili:
                print(f"D7 {deneme.deneme} BAŞARISIZ: {deneme.yon} {deneme.saldiri} {deneme.sonuc} {deneme.aciklama}")
            elif deneme.deneme % 100 == 0:
                print(f"D7 {deneme.deneme} paket denendi", flush=True)
        ozet = deney.ozet()
    except DeneyHatasi as neden:
        print(f"D7 yarıda kaldı, sonuç kaydedilmedi: {neden}\nKALDI")
        return 1
    finally:
        hat.close()

    kimlik = DeneyKimligi("D7", "Sahte ve tekrarlanan paketlerin reddi", girdi.seed, {"deneme": girdi.deneme})
    kaydet(HAM_KLASOR / SaldiriTablosu.kaynak, kimlik, commit, denemeler)
    kaydet(HAM_KLASOR / OZET_DOSYASI, kimlik, commit, [ozet])
    tabloyu_yaz(denemeler)
    ozeti_yaz(ozet)
    gecti = all(deneme.basarili for deneme in denemeler) and ozet.resetten_sonraki_donem > ozet.resetten_onceki_donem
    print("GEÇTİ" if gecti else "KALDI")
    return 0 if gecti else 1


if __name__ == "__main__":
    sys.exit(main())
