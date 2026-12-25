"""G1: Hamming SECDED kodunun 1, 2 ve 3 bitlik hatalarda verdiği sonuçlar (D1 deneyi)."""

from araclar.analiz.grafik import IKINCIL_METIN, MAVI, TURUNCU, YESIL, Grafik, binlik
from araclar.analiz.olcum_dosyasi import OlcumDosyasi

SINIFLAR = (
    ("duzeltildi", "Düzeltildi", MAVI),
    ("algilandi", "Algılandı, düzeltilemedi", YESIL),
    ("yanlis_duzeltildi", "Yanlış düzeltildi", TURUNCU),
)

SUTUN_GENISLIGI = 0.38


class EccGrafigi(Grafik):
    kod = "G1"
    kaynak = "d1_ecc.csv"
    baslik = "SECDED tek hatayı düzeltir, çift hatayı yakalar; üçlü hatada çoğunlukla yanılır"

    def ciz(self, sekil, olcum: OlcumDosyasi) -> None:
        eksen = sekil.add_subplot()
        etiketler = []
        for konum, satir in enumerate(olcum.satirlar):
            self._sutun_ciz(eksen, konum, satir)
            etiketler.append(f"{satir['cevrilen_bit']} bit\n{binlik(int(satir['deneme']))} deneme")

        eksen.set_xticks(range(len(etiketler)), etiketler)
        eksen.set_xlim(-0.6, len(etiketler) - 0.4)
        eksen.set_xlabel("Aynı kelimede bozulan bit sayısı")
        eksen.set_ylim(0, 100)
        eksen.set_yticks(range(0, 101, 25), [f"%{deger}" for deger in range(0, 101, 25)])
        eksen.set_ylabel("Denemelerin payı")
        eksen.grid(visible=False, axis="x")
        eksen.tick_params(length=0)
        self._baslik_notu(sekil, eksen, olcum)

    @staticmethod
    def _sutun_ciz(eksen, konum: int, satir: dict[str, str]) -> None:
        deneme = int(satir["deneme"])
        taban = 0.0
        for alan, _, renk in SINIFLAR:
            pay = 100 * int(satir[alan]) / deneme
            if pay == 0:
                continue
            # Beyaz kenar, üst üste gelen parçaları birbirinden ayırır.
            eksen.bar(konum, pay, SUTUN_GENISLIGI, bottom=taban, color=renk, edgecolor="white", linewidth=1.5)
            metin = "%100" if pay == 100 else f"%{pay:.1f}".replace(".", ",")
            orta = taban + pay / 2
            eksen.text(konum, orta, metin, ha="center", va="center", color="white", fontweight="semibold")
            taban += pay

    @staticmethod
    def _baslik_notu(sekil, eksen, olcum: OlcumDosyasi) -> None:
        kacan = sum(int(satir["fark_edilmedi"]) for satir in olcum.satirlar)
        eksen.set_title(f"Hatasız sanılan bozuk kelime sayısı: {binlik(kacan)}", color=IKINCIL_METIN)
        kutular = [eksen.bar(0, 0, color=renk, label=ad) for _, ad, renk in SINIFLAR]
        sekil.legend(handles=kutular, loc="outside lower center", ncols=len(SINIFLAR))
