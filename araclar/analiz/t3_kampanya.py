"""T3: Kampanyanın özeti, korumasız ve korumalı (D9 deneyi)."""

from araclar.analiz.g9_kampanya import ayni_kosul_mu
from araclar.analiz.grafik import IKINCIL_METIN, Grafik, binlik, tablo_ciz
from araclar.analiz.olcum_dosyasi import OlcumDosyasi

KORUMASIZ_DOSYASI = "d9_ozet_korumasiz.csv"

SAYILAR = (
    ("enjeksiyon", "Enjekte edilen bellek hatası"),
    ("sefi", "Enjekte edilen kilitlenme (SEFI)"),
    ("ecc_duzeltilen", "ECC ile düzeltilen"),
    ("ecc_yeniden_yazilan", "ECC ile fark edilip yeniden yazılan"),
    ("tmr_maskelenen", "TMR ile maskelenen"),
    ("tmr_kayip", "TMR ile fark edilip güvenli değere geçilen"),
    ("gorev_kurtarma", "Watchdog'un yeniden başlattığı görev"),
    ("reset", "Kartın resetlenmesi"),
)


class KampanyaTablosu(Grafik):
    kod = "T3"
    kaynak = "d9_ozet_korumali.csv"
    ek_kaynaklar = (KORUMASIZ_DOSYASI,)
    baslik = "Kampanyanın özeti"
    boyut_inc = (6.8, 4.4)

    def ciz(self, sekil, olcum: OlcumDosyasi) -> None:
        kayitlar = (OlcumDosyasi(olcum.yol.parent / KORUMASIZ_DOSYASI), olcum)
        ayni_kosul_mu(self.kod, *kayitlar)
        korumasiz, korumali = (kayit.satirlar[0] for kayit in kayitlar)
        satirlar = [[ad, binlik(int(korumasiz[alan])), binlik(int(korumali[alan]))] for alan, ad in SAYILAR]
        satirlar.append(["Sessiz veri bozulması (SDC)", binlik(sdc(korumasiz)), binlik(sdc(korumali))])
        for ad, hesap in (("Kullanılabilirlik", kullanilabilirlik), ("Telemetri paketi başarısı", paket_basarisi)):
            satirlar.append([ad, _yuzde(hesap(korumasiz)), _yuzde(hesap(korumali))])
        tablo_ciz(sekil.add_subplot(), ["", "Korumasız", "Korumalı"], satirlar, genislikler=(0.56, 0.22, 0.22))
        sure = float(korumali["sure_s"]) / 60
        dipnot = f"Koşu başına {sure:.0f} dakika. Hata oranları hızlandırılmıştır, yörüngedeki gerçek oranlar değildir."
        sekil.supxlabel(dipnot, x=0.01, ha="left", fontsize=8, color=IKINCIL_METIN)


def sdc(ozet: dict[str, str]) -> int:
    return int(ozet["ecc_sdc"]) + int(ozet["tmr_sdc"])


def kullanilabilirlik(ozet: dict[str, str]) -> float:
    """Uydunun yer istasyonuna durum bildirebildiği sürenin oranı."""
    return 1 - float(ozet["kesinti_s"]) / float(ozet["sure_s"])


def paket_basarisi(ozet: dict[str, str]) -> float:
    alinan = int(ozet["alinan_paket"])
    return alinan / (alinan + int(ozet["kayip_paket"]))


def _yuzde(oran: float) -> str:
    return f"%{100 * oran:.2f}".replace(".", ",")
