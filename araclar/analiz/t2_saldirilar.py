"""T2: Saldırı türlerine göre denenen ve reddedilen paketler (D7 deneyi)."""

from araclar.analiz.grafik import IKINCIL_METIN, Grafik, binlik, tablo_ciz, yuzde
from araclar.analiz.istatistik import wilson_araligi
from araclar.analiz.olcum_dosyasi import OlcumDosyasi

SALDIRILAR = (
    ("yuk", "Şifreli yükte bir bit değiştirildi"),
    ("etiket", "Etikette bir bit değiştirildi"),
    ("baslik", "Başlıkta bir bit değiştirildi"),
    ("yanlis_anahtar", "Yanlış anahtarla şifrelendi"),
    ("yansitma", "Paket gönderenine geri yollandı"),
    ("tekrar", "Eski paket yeniden gönderildi"),
    ("resetten_once", "Reset'ten önceki paket yeniden gönderildi"),
)
KONTROL = ("kontrol", "Kontrol: dokunulmamış paket")


class SaldiriTablosu(Grafik):
    kod = "T2"
    kaynak = "d7_saldirilar.csv"
    baslik = "Saldırı paketlerinin reddedilmesi"
    boyut_inc = (6.8, 3.4)

    def ciz(self, sekil, olcum: OlcumDosyasi) -> None:
        satirlar = [
            [ad, *(_hucre(olcum, yon, saldiri, "reddedildi", "reddedildi") for yon in ("uydu", "yer"))]
            for saldiri, ad in SALDIRILAR
        ]
        saldiri, ad = KONTROL
        satirlar.append([ad, *(_hucre(olcum, yon, saldiri, "kabul", "kabul edildi") for yon in ("uydu", "yer"))])
        basliklar = ["Paket", "Uyduya giden komut", "Yere inen telemetri"]
        tablo_ciz(sekil.add_subplot(), basliklar, satirlar, genislikler=(0.48, 0.26, 0.26))
        sekil.supxlabel(_dipnot(olcum), x=0.01, ha="left", fontsize=8, color=IKINCIL_METIN)


def _grup(olcum: OlcumDosyasi, yon: str, saldiri: str) -> list[dict[str, str]]:
    return [satir for satir in olcum.satirlar if (satir["yon"], satir["saldiri"]) == (yon, saldiri)]


def _hucre(olcum: OlcumDosyasi, yon: str, saldiri: str, beklenen: str, metin: str) -> str:
    grup = _grup(olcum, yon, saldiri)
    if not grup:
        return "denenmedi"
    return f"{sum(satir['sonuc'] == beklenen for satir in grup)}/{len(grup)} {metin}"


def _dipnot(olcum: OlcumDosyasi) -> str:
    """Tek bir hücre, hepsi reddedilse bile %100'ü kanıtlamaz."""
    saldirilar = [satir for satir in olcum.satirlar if satir["saldiri"] != KONTROL[0]]
    reddedilen = sum(satir["sonuc"] == "reddedildi" for satir in saldirilar)
    alt, _ = wilson_araligi(reddedilen, len(saldirilar))
    return (
        f"Toplam {binlik(reddedilen)}/{binlik(len(saldirilar))} saldırı reddedildi"
        f" (%95 güvenle en az {yuzde(round(alt, 3))}). Hepsinin CRC'si doğruydu."
    )
