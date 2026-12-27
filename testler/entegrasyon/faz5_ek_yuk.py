"""D6: Korumaların bellek, işlemci ve akım bedeli. Sonuçlar olcumler/ham klasörüne yazılır.

Proje kökünden:
    python -m testler.entegrasyon.faz5_ek_yuk bellek            iki ölçüm programını derler, kart gerekmez
    python -m testler.entegrasyon.faz5_ek_yuk kart              kartta yüklü ölçüm programından süreleri okur
    python -m testler.entegrasyon.faz5_ek_yuk akim              JP6'ya bağlı INA3221 ile kartın akımı (K-043)
kart ve akim, stm32-olcum-korumali ve stm32-olcum-korumasiz programlarının her biriyle ayrı çalıştırılır.
"""

import argparse
import statistics
import subprocess
import sys
from pathlib import Path

from araclar.analiz.g6a_bellek import BellekGrafigi
from araclar.analiz.g6b_islemci import KORUMASIZ_DOSYASI, IslemciGrafigi, grup_yukleri
from araclar.analiz.olcum_dosyasi import OlcumDosyasi
from araclar.ek_yuk import harita, kart_olcumu
from araclar.hata_enjeksiyonu.olcum_kaydi import DeneyKimligi, commit_kimligi, kaydet
from araclar.yer_istasyonu.cekirdek import anahtar, seri_hat
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import YerIstasyonu

PROJE_KOKU = Path(__file__).resolve().parents[2]
HAM_KLASOR = PROJE_KOKU / "olcumler" / "ham"
DERLEMELER = ("korumali", "korumasiz")
SEED_YOK = 0  # D6'da rastgelelik yok.
EN_COK_RAM = 0.30
EN_COK_ISLEMCI_PUANI = 20.0


def bellek(commit: str) -> bool:
    moduller = []
    for derleme in DERLEMELER:
        on_ayar = f"stm32-olcum-{derleme}"
        print(f"D6 {on_ayar} derleniyor", flush=True)
        for komut in (["cmake", "--preset", on_ayar], ["cmake", "--build", "--preset", on_ayar]):
            sonuc = subprocess.run(komut, cwd=PROJE_KOKU, capture_output=True, text=True, errors="replace")
            if sonuc.returncode:
                print(f"{sonuc.stdout[-2000:]}\n{sonuc.stderr[-2000:]}\nD6 derlenemedi: {' '.join(komut)}")
                return False
        moduller += harita.dosyadan_oku(PROJE_KOKU / "build" / on_ayar / "kupuydu_ucus.map", derleme)

    kimlik = DeneyKimligi("D6", "Modullerin Flash ve RAM kullanimi", SEED_YOK, {"derleme": "Release"})
    kaydet(HAM_KLASOR / BellekGrafigi.kaynak, kimlik, commit, moduller)
    for modul in (m for m in moduller if m.derleme == "korumali"):
        print(f"D6 {modul.modul:<30} Flash {modul.flash:>6}  RAM {modul.ram:>6}")
    ucus = [m for m in moduller if m.modul not in harita.UCUSTA_OLMAYAN]
    flash = {d: sum(m.flash for m in ucus if m.derleme == d) for d in DERLEMELER}
    print(f"D6 korumaları kapatınca Flash {flash['korumali'] - flash['korumasiz']} bayt azalıyor")
    koruma = sum(m.ram for m in ucus if m.derleme == "korumali" and m.modul in harita.HATA_TOLERANSI)
    kalan = sum(m.ram for m in ucus if m.derleme == "korumali") - koruma
    oran = koruma / harita.RAM_BOYU
    print(f"D6 hata toleransının RAM'i {koruma} bayt")
    print(f"D6 karttaki RAM'e oranı %{100 * oran:.1f}, programın kalanına oranı %{100 * koruma / kalan:.0f}")
    return oran < EN_COK_RAM


def kart(istasyon: YerIstasyonu, commit: str, pencere: int) -> bool:
    olcum = kart_olcumu.olc(istasyon, pencere, lambda metin: print(f"D6 {metin}", flush=True))
    derleme = olcum.derleme
    ayarlar = {
        "derleme": derleme.ad,
        "tmr": derleme.tmr,
        "ecc": derleme.ecc,
        "watchdog": derleme.watchdog,
        "saat_hz": derleme.saat_hz,
        "bolge_kelime": derleme.bolge_kelime,
        "pencere": pencere,
    }
    for ad, aciklama, satirlar in (
        ("cevrim", "Islem basina cevrim sayisi", olcum.cevrimler),
        ("yuk", "Task basina islemci suresi", olcum.yukler),
    ):
        kimlik = DeneyKimligi("D6", aciklama, SEED_YOK, ayarlar)
        kaydet(HAM_KLASOR / f"d6_{ad}_{derleme.ad}.csv", kimlik, commit, satirlar)
    print(f"D6 {derleme.ad} derlemesi kaydedildi")
    return _islemci_farki()


def _islemci_farki() -> bool:
    yollar = [HAM_KLASOR / ad for ad in (IslemciGrafigi.kaynak, KORUMASIZ_DOSYASI)]
    if not all(yol.exists() for yol in yollar):
        print("D6 işlemci farkı için öteki derleme de ölçülmeli")
        return True
    korumali, korumasiz = (sum(grup_yukleri(OlcumDosyasi(yol)).values()) for yol in yollar)
    print(f"D6 işlemci yükü korumasız %{korumasiz:.2f}, korumalı %{korumali:.2f}")
    return korumali - korumasiz < EN_COK_ISLEMCI_PUANI


def akim(istasyon: YerIstasyonu, commit: str, sure_s: int) -> bool:
    derleme, ornekler = kart_olcumu.akim_olc(istasyon, sure_s)
    kimlik = DeneyKimligi("D6", "Mikrodenetleyicinin akimi", SEED_YOK, {"derleme": derleme.ad, "sure_s": sure_s})
    kaydet(HAM_KLASOR / f"d6_akim_{derleme.ad}.csv", kimlik, commit, ornekler)
    akimlar = [ornek.akim_ua / 1000 for ornek in ornekler]
    ortalama, std = statistics.mean(akimlar), statistics.stdev(akimlar)
    print(f"D6 {derleme.ad} akım {ortalama:.2f} ± {std:.2f} mA, {len(akimlar)} örnek")
    return True


def main() -> int:
    secenekler = argparse.ArgumentParser(description="Korumaların ek yükü (D6)")
    secenekler.add_argument("olcum", choices=("bellek", "kart", "akim"))
    secenekler.add_argument("--pencere", type=int, default=3, help="kart: 30 saniyelik pencere sayısı")
    secenekler.add_argument("--sure", type=int, default=60, help="akim: saniye")
    secenekler.add_argument("--port", help="ör. COM5; verilmezse ST-LINK portu aranır")
    girdi = secenekler.parse_args()
    if girdi.pencere < 1 or girdi.sure < 10:
        secenekler.error("--pencere en az 1, --sure en az 10 olmalı")

    commit = commit_kimligi(PROJE_KOKU)
    if girdi.olcum == "bellek":
        gecti = bellek(commit)
    else:
        ortak_anahtar = anahtar.oku()
        hat = seri_hat.ac(girdi.port)
        try:
            istasyon = YerIstasyonu(hat, ortak_anahtar)
            if girdi.olcum == "kart":
                gecti = kart(istasyon, commit, girdi.pencere)
            else:
                gecti = akim(istasyon, commit, girdi.sure)
        except kart_olcumu.OlcumHatasi as neden:
            print(f"D6 sonuç kaydedilmedi: {neden}")
            gecti = False
        finally:
            hat.close()
    print("GEÇTİ" if gecti else "KALDI")
    return 0 if gecti else 1


if __name__ == "__main__":
    sys.exit(main())
