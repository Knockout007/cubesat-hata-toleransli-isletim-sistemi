"""G9: Kampanya boyunca biriken sistem hataları, korumasız ve korumalı (D9 deneyi)."""

from araclar.analiz.grafik import IKINCIL_METIN, MAVI, TURUNCU, Grafik, binlik
from araclar.analiz.olcum_dosyasi import OlcumDosyasi

KORUMASIZ_DOSYASI = "d9_zaman_korumasiz.csv"


class KampanyaGrafigi(Grafik):
    kod = "G9"
    kaynak = "d9_zaman_korumali.csv"
    ek_kaynaklar = (KORUMASIZ_DOSYASI,)
    baslik = "Yörüngede biriken sistem hataları"
    boyut_inc = (6.8, 3.8)

    def ciz(self, sekil, olcum: OlcumDosyasi) -> None:
        korumasiz = OlcumDosyasi(olcum.yol.parent / KORUMASIZ_DOSYASI)
        ayni_kosul_mu(self.kod, korumasiz, olcum)
        eksen = sekil.subplots()
        en_uzun = 0.0
        for ad, kayit, renk in (("Korumasız", korumasiz, TURUNCU), ("Korumalı", olcum, MAVI)):
            zaman = [float(satir["zaman_s"]) / 60 for satir in kayit.satirlar]
            hatalar = [sistem_hatasi(satir) for satir in kayit.satirlar]
            eksen.step(zaman, hatalar, where="post", color=renk)
            eksen.annotate(
                f"{ad}: {binlik(hatalar[-1])}",
                (zaman[-1], hatalar[-1]),
                xytext=(0, 7),
                textcoords="offset points",
                ha="right",
                color=renk,
                fontweight="semibold",
            )
            en_uzun = max(en_uzun, zaman[-1])
        eksen.set_xlim(0, en_uzun)
        eksen.set_ylim(bottom=0)
        eksen.margins(y=0.12)
        eksen.set_xlabel("Zaman (dakika)")
        eksen.set_ylabel("Toplam sistem hatası")
        dipnot = "Sistem hatası: sessizce yanlış okunan veri veya kartın resetlenmesi. İki koşu aynı seed'i kullandı."
        sekil.supxlabel(dipnot, x=0.01, ha="left", fontsize=8, color=IKINCIL_METIN)


def sistem_hatasi(satir: dict[str, str]) -> int:
    return int(satir["ecc_sdc"]) + int(satir["tmr_sdc"]) + int(satir["reset"])


def ayni_kosul_mu(kod: str, korumasiz: OlcumDosyasi, korumali: OlcumDosyasi) -> bool:
    """İki koşu yalnızca korumalarda farklı olmalı; değilse karşılaştırma yanıltır."""
    kosullar = [
        (o.meta.get("commit"), o.meta.get("seed"), *(o.yapilandirma[a] for a in ("yorunge", "optimize", "tamam")))
        for o in (korumasiz, korumali)
    ]
    uygun = kosullar[0] == kosullar[1] and kosullar[0][-1] == "1"
    if not uygun:
        print(f"UYARI: {kod} için iki koşunun commit, seed veya süresi farklı ya da yarıda kalmış; rapora girmemeli.")
    return uygun
