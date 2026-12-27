"""G6b: Korumalar kapalı ve açıkken görevlerin işlemci kullanımı (D6 deneyi)."""

from collections import defaultdict

from araclar.analiz.grafik import EKSEN, IKINCIL_METIN, IZGARA, MAVI, TURUNCU, YESIL, Grafik, yuzde
from araclar.analiz.olcum_dosyasi import OlcumDosyasi
from araclar.ek_yuk.kart_olcumu import BOSTA

KORUMASIZ_DOSYASI = "d6_yuk_korumasiz.csv"

# Oylayıcı sensörleri de okur; bu yüzden güç birimi iki derlemede de tek grup olarak karşılaştırılır.
GRUPLAR = (
    ("Güç birimi ve oylama", MAVI, ("Guc1", "Guc2", "Guc3", "GucOylayici")),
    ("Bellek taraması", TURUNCU, ("BellekTarama",)),
    ("Denetleyici", YESIL, ("Denetleyici",)),
    ("Haberleşme ve faydalı yük", "#8a8a8a", ("Haberlesme", "FaydaliYuk")),
    ("Log ve deneme görevleri", EKSEN, ("Log", "Durum", "Led", "Olcum")),
)


class IslemciGrafigi(Grafik):
    kod = "G6b"
    kaynak = "d6_yuk_korumali.csv"
    ek_kaynaklar = (KORUMASIZ_DOSYASI,)
    baslik = "Korumaların işlemci yükü"
    boyut_inc = (6.8, 3.2)

    def ciz(self, sekil, olcum: OlcumDosyasi) -> None:
        olcumler = [("Korumasız", OlcumDosyasi(olcum.yol.parent / KORUMASIZ_DOSYASI)), ("Korumalı", olcum)]
        eksen = sekil.subplots()
        toplamlar = []
        for yer, (_, kayit) in enumerate(olcumler):
            yukler = grup_yukleri(kayit)
            sol = 0.0
            for ad, renk, _ in GRUPLAR:
                etiket = ad if yer == 0 else None
                eksen.barh(yer, yukler[ad], left=sol, color=renk, edgecolor="white", height=0.55, label=etiket)
                sol += yukler[ad]
            toplamlar.append(sol)
            eksen.annotate(
                yuzde(round(sol / 100, 4)), (sol, yer), xytext=(5, 0), textcoords="offset points", va="center"
            )
        eksen.set_yticks(range(len(olcumler)), [ad for ad, _ in olcumler])
        eksen.set_xlim(0, max(toplamlar) * 1.15)
        eksen.set_xlabel("İşlemcinin meşgul olduğu süre (%)")
        eksen.grid(axis="y", visible=False)
        eksen.grid(axis="x", color=IZGARA)
        sekil.legend(loc="outside lower center", ncols=3, fontsize=8.5)
        fark = f"{toplamlar[1] - toplamlar[0]:.2f}".replace(".", ",")
        eksen.set_title(f"Fark: {fark} yüzde puanı", color=IKINCIL_METIN)
        if olcumler[0][1].meta.get("commit") != olcum.meta.get("commit"):
            print("UYARI: G6b'nin iki ölçümü farklı commit'lerle alınmış, rapora girmemeli.")


def grup_yukleri(olcum: OlcumDosyasi) -> dict[str, float]:
    """Her grubun, bütün pencereler birlikte sayılınca kullandığı işlemci yüzdesi."""
    pencereler = {satir["pencere"]: int(satir["pencere_us"]) for satir in olcum.satirlar}
    sureler: dict[str, int] = defaultdict(int)
    for satir in olcum.satirlar:
        sureler[satir["task"]] += int(satir["sure_us"])
    if bilinmeyen := set(sureler) - {BOSTA} - {task for *_, tasklar in GRUPLAR for task in tasklar}:
        raise ValueError(f"G6b hangi gruba gireceğini bilmiyor: {', '.join(sorted(bilinmeyen))}")
    toplam = sum(pencereler.values())
    return {ad: 100 * sum(sureler[task] for task in tasklar) / toplam for ad, _, tasklar in GRUPLAR}
