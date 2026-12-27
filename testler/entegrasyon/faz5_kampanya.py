"""D9: Yörüngede bir gün. Sonuçlar olcumler/ham klasörüne yazılır.

Proje kökünden: python -m testler.entegrasyon.faz5_kampanya [--yorunge 40]
stm32-korumasiz ve stm32-korumali programlarının her biriyle ayrı çalıştırılır; 40 yörünge bir saattir.
Hangi programın yüklü olduğunu kart söyler. Yarıda kesilen koşu da kaydedilir ama rapora girmez.
"""

import argparse
import sys
from pathlib import Path

from araclar.analiz.g9_kampanya import KampanyaGrafigi, ayni_kosul_mu
from araclar.analiz.olcum_dosyasi import OlcumDosyasi
from araclar.analiz.t3_kampanya import KORUMASIZ_DOSYASI, KampanyaTablosu, kullanilabilirlik, sdc
from araclar.hata_enjeksiyonu.olcum_kaydi import DeneyKimligi, commit_kimligi, kaydet
from araclar.senaryo.kampanya import SEFI_ARALIGI, Kampanya
from araclar.senaryo.oynatici import VARSAYILAN_SEED, Radyasyon, SenaryoHatasi
from araclar.senaryo.yorunge import YORUNGE_S
from araclar.yer_istasyonu.cekirdek import anahtar, seri_hat
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import YerIstasyonu

PROJE_KOKU = Path(__file__).resolve().parents[2]
HAM_KLASOR = PROJE_KOKU / "olcumler" / "ham"
EN_AZ_KULLANILABILIRLIK = 0.99
EN_AZ_AZALMA = 10  # Korumalıda sessiz hata en az bu kat az olmalı.


def kampanyayi_kaydet(kampanya: Kampanya, seed: int, yorunge: int, tamam: bool, commit: str, klasor: Path) -> None:
    derleme = kampanya.derleme
    radyasyon = Radyasyon(seed)
    ayarlar = {
        "derleme": derleme.ad,
        "optimize": derleme.optimize,
        "tamam": int(tamam),
        "yorunge": yorunge,
        "saa_kati": radyasyon.saa_kati,
        "sefi_araligi": SEFI_ARALIGI,
        **{f"{akis.tur}_{akis.bolge}": akis.oran for akis in radyasyon.akislar},
    }
    for ad, aciklama, satirlar in (
        ("ozet", "Kampanya ozeti", [kampanya.ozet()]),
        ("zaman", "Biriken sistem hatalari", kampanya.zaman_cizelgesi()),
    ):
        kaydet(klasor / f"d9_{ad}_{derleme.ad}.csv", DeneyKimligi("D9", aciklama, seed, ayarlar), commit, satirlar)


def degerlendir(klasor: Path) -> bool:
    """İki koşu da varsa DEGERLENDIRME'deki başarı ölçütlerine bakar."""
    yollar = [klasor / ad for ad in (KORUMASIZ_DOSYASI, KampanyaTablosu.kaynak)]
    if not all(yol.exists() for yol in yollar):
        print("D9 değerlendirme için öteki programla da koşulmalı")
        return True
    kayitlar = [OlcumDosyasi(yol) for yol in yollar]
    korumasiz, korumali = (kayit.satirlar[0] for kayit in kayitlar)
    print(f"D9 sessiz hata: korumasız {sdc(korumasiz)}, korumalı {sdc(korumali)}")
    oranlar = kullanilabilirlik(korumasiz), kullanilabilirlik(korumali)
    print(f"D9 kullanılabilirlik: korumasız %{100 * oranlar[0]:.2f}, korumalı %{100 * oranlar[1]:.2f}")
    return (
        ayni_kosul_mu("D9", *kayitlar)
        and sdc(korumasiz) > 0  # Korumasızda hiç hata çıkmadıysa deney bir şey göstermemiştir.
        and sdc(korumali) * EN_AZ_AZALMA <= sdc(korumasiz)
        and oranlar[1] >= EN_AZ_KULLANILABILIRLIK
    )


def main() -> int:
    secenekler = argparse.ArgumentParser(description="Bütünleşik kampanya (D9)")
    secenekler.add_argument("--yorunge", type=int, default=40, help="90 saniyelik yörünge sayısı; 40, bir saattir")
    secenekler.add_argument("--port", help="ör. COM5; verilmezse ST-LINK portu aranır")
    secenekler.add_argument("--seed", type=int, default=VARSAYILAN_SEED)
    girdi = secenekler.parse_args()
    if girdi.yorunge < 1:
        secenekler.error("--yorunge en az 1 olmalı")

    commit = commit_kimligi(PROJE_KOKU)
    ortak_anahtar = anahtar.oku()
    hat = seri_hat.ac(girdi.port)
    istasyon = YerIstasyonu(hat, ortak_anahtar)
    kampanya = Kampanya(istasyon, girdi.seed, girdi.yorunge, lambda metin: print(f"D9 {metin}", flush=True))
    print(f"D9 yaklaşık {girdi.yorunge * YORUNGE_S / 60:.0f} dakika sürecek; bilgisayar uykuya geçmemeli", flush=True)
    tamam = False
    try:
        kampanya.yurut()
        tamam = True
    except (SenaryoHatasi, OSError) as neden:  # OSError: USB kablosu çıktı.
        print(f"D9 yarıda kaldı: {neden}")
    except KeyboardInterrupt:
        print("D9 durduruldu")
    finally:
        hat.close()
    if kampanya.derleme is None:
        print("KALDI")
        return 1
    if not kampanya.derleme.optimize:
        print("D9 UYARI: kartta hızlı derleme yok; rapor için stm32-korumali veya stm32-korumasiz yüklenmeli")
    kampanyayi_kaydet(kampanya, girdi.seed, girdi.yorunge, tamam, commit, HAM_KLASOR)
    print(f"D9 {kampanya.derleme.ad} koşusu kaydedildi ({KampanyaGrafigi.kod} ve {KampanyaTablosu.kod} bunu kullanır)")
    gecti = tamam and degerlendir(HAM_KLASOR)
    print("GEÇTİ" if gecti else "KALDI")
    return 0 if gecti else 1


if __name__ == "__main__":
    sys.exit(main())
