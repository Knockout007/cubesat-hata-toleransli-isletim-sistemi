"""G7: Telsiz hattındaki gürültü arttıkça sağlam ulaşan paketlerin oranı (D7, BER taraması)."""

from matplotlib.ticker import FuncFormatter
from numpy import geomspace

from araclar.analiz.g2_scrubbing import bilimsel
from araclar.analiz.grafik import IKINCIL_METIN, MAVI, Grafik, binlik, yuzde
from araclar.analiz.istatistik import wilson_araligi
from araclar.analiz.olcum_dosyasi import OlcumDosyasi
from araclar.senaryo.kanal_deneyi import Sonuc, teorik_basari

EGRI_NOKTASI = 200
KENAR_PAYI = 2.3  # Uçtaki ölçümler eksenin kenarına yapışmasın.


class BerGrafigi(Grafik):
    kod = "G7"
    kaynak = "d7_ber_taramasi.csv"
    baslik = "Her 1.000 bitten biri bozulunca paketlerin yarısı kaybolur"

    def ciz(self, sekil, olcum: OlcumDosyasi) -> None:
        eksen = sekil.subplots()
        oranlar = basari_oranlari(olcum)
        berler = [ber for ber, _, _ in oranlar]
        bit = int(olcum.satirlar[0]["bit"])
        paket = int(olcum.yapilandirma["paket"])

        sinirlar = (min(berler) / KENAR_PAYI, max(berler) * KENAR_PAYI)
        egri = geomspace(*sinirlar, EGRI_NOKTASI)
        eksen.plot(
            egri,
            teorik_basari(egri, bit),
            color=IKINCIL_METIN,
            linewidth=1.4,
            label=rf"Teori: $(1 - \mathrm{{BER}})^{{{bit}}}$",
        )
        basari = [oran for _, oran, _ in oranlar]
        hata_payi = [
            [oran - alt for _, oran, (alt, _) in oranlar],
            [ust - oran for _, oran, (_, ust) in oranlar],
        ]
        eksen.errorbar(
            berler,
            basari,
            yerr=hata_payi,
            color=MAVI,
            marker="o",
            markersize=6,
            capsize=5,
            elinewidth=1.2,
            linestyle="",
            zorder=3,
            label=f"Ölçüm: her noktada {binlik(paket)} paket, %95 güven aralığı",
        )
        for ber, oran, _ in oranlar:
            # Yazı, sağa doğru inen eğrinin üst tarafında kalır.
            eksen.annotate(
                yuzde(oran), (ber, oran), xytext=(8, 7), textcoords="offset points", fontsize=9, color=MAVI
            )
        eksen.set_xscale("log")
        eksen.set_xlim(sinirlar)
        eksen.set_xticks(berler, [bilimsel(ber) for ber in berler])
        eksen.minorticks_off()
        eksen.set_ylim(-0.03, 1.1)
        eksen.set_yticks([0, 0.25, 0.5, 0.75, 1])
        eksen.yaxis.set_major_formatter(FuncFormatter(lambda oran, _: yuzde(oran)))
        eksen.set_xlabel("Bit hatası oranı (BER)")
        eksen.set_ylabel("Sağlam ulaşan paketler")
        eksen.legend(loc="lower left", fontsize=9)


def basari_oranlari(olcum: OlcumDosyasi) -> list[tuple[float, float, tuple[float, float]]]:
    """Her BER değeri için (BER, ulaşan paket oranı, %95 güven aralığı); küçük BER önce."""
    gruplar: dict[float, list[bool]] = {}
    for satir in olcum.satirlar:
        gruplar.setdefault(float(satir["ber"]), []).append(satir["sonuc"] == Sonuc.ULASTI)
    return [
        (ber, sum(ulasti) / len(ulasti), wilson_araligi(sum(ulasti), len(ulasti)))
        for ber, ulasti in sorted(gruplar.items())
    ]
