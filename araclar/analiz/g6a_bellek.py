"""G6a: Her modülün Flash ve RAM kullanımı (D6 deneyi)."""

from matplotlib.patches import Patch

from araclar.analiz.grafik import EKSEN, IKINCIL_METIN, MAVI, METIN, Grafik, binlik, yuzde
from araclar.analiz.olcum_dosyasi import OlcumDosyasi
from araclar.ek_yuk.harita import HATA_TOLERANSI, RAM_BOYU, UCUSTA_OLMAYAN

KIB = 1024


class BellekGrafigi(Grafik):
    kod = "G6a"
    kaynak = "d6_bellek.csv"
    baslik = "Modüllerin bellek kullanımı"
    boyut_inc = (6.8, 4.4)

    def ciz(self, sekil, olcum: OlcumDosyasi) -> None:
        moduller = _moduller(olcum, "korumali")
        # Korumalar üstte ve bitişik, ötekiler altta; her grup kendi içinde RAM'e göre sıralı.
        moduller.sort(key=lambda satir: (satir["modul"] not in HATA_TOLERANSI, -int(satir["ram"])))
        renkler = [MAVI if satir["modul"] in HATA_TOLERANSI else EKSEN for satir in moduller]
        eksenler = sekil.subplots(1, 2, sharey=True)
        for eksen, alan, ad in zip(eksenler, ("flash", "ram"), ("Flash (KB)", "RAM (KB)"), strict=True):
            degerler = [int(satir[alan]) / KIB for satir in moduller]
            cubuklar = eksen.barh(range(len(moduller)), degerler, color=renkler, height=0.62)
            etiketler = [f"{deger:.1f}".replace(".", ",") for deger in degerler]
            eksen.bar_label(cubuklar, etiketler, padding=3, fontsize=8.5, color=METIN)
            eksen.set_xlim(0, max(degerler) * 1.18)
            eksen.set_xlabel(ad)
            eksen.grid(axis="y", visible=False)
        eksenler[0].set_yticks(range(len(moduller)), [satir["modul"] for satir in moduller])
        eksenler[0].invert_yaxis()
        isaretler = [Patch(color=MAVI, label="Hata toleransı"), Patch(color=EKSEN, label="Diğer modüller")]
        sekil.legend(handles=isaretler, loc="outside upper right", ncols=2, fontsize=9)
        sekil.supxlabel(_dipnot(moduller), x=0.01, ha="left", fontsize=8, color=IKINCIL_METIN)


def _moduller(olcum: OlcumDosyasi, derleme: str) -> list[dict[str, str]]:
    return [s for s in olcum.satirlar if s["derleme"] == derleme and s["modul"] not in UCUSTA_OLMAYAN]


def _dipnot(moduller: list[dict[str, str]]) -> str:
    koruma = sum(int(satir["ram"]) for satir in moduller if satir["modul"] in HATA_TOLERANSI)
    kalan = sum(int(satir["ram"]) for satir in moduller) - koruma
    return (
        f"Hata toleransı {binlik(koruma)} bayt RAM kullanıyor."
        f" Karttaki RAM'e oranı {yuzde(round(koruma / RAM_BOYU, 3))},\n"
        f"programın kalanının kullandığı RAM'e oranı {yuzde(round(koruma / kalan, 2))}."
    )
