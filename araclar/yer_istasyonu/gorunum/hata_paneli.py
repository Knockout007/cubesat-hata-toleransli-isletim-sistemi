"""Hata Toleransı sayfası: ECC, TMR, watchdog ve reset sayaçları, ek koruma kartı, altta sayaçların zaman içindeki artışı."""

from PySide6.QtWidgets import QGridLayout, QLabel, QWidget

from araclar.analiz.grafik import MAVI, TURUNCU
from araclar.yer_istasyonu.gorunum.durum_seridi import DurumKarti
from araclar.yer_istasyonu.gorunum.ek_koruma import EkKoruma
from araclar.yer_istasyonu.gorunum.ek_koruma_karti import EkKorumaKarti
from araclar.yer_istasyonu.gorunum.gecmis import Seri
from araclar.yer_istasyonu.gorunum.grafikler import YOK, GrafikKarti
from araclar.yer_istasyonu.gorunum.hata_sayaclari import HataOzeti
from araclar.yer_istasyonu.gorunum.kart import BEYAZ, KART_ARASI, SIYAH, VURGU_ZEMINI

VURGU_S = 3.0

RESET_NEDENLERI = {
    "guc acilisi": "güç açılışı",
    "reset dugmesi": "reset düğmesi",
    "donanim watchdog'u": "donanım watchdog'u",
    "yazilim": "yazılım",
    "dusuk gerilim": "düşük gerilim",
}


class SayacKarti(DurumKarti):
    """Sayaç artınca zemini kısa süre renklenir; hangi korumanın çalıştığı bakınca görülür."""

    def __init__(self, baslik: str):
        super().__init__(baslik)
        self.ayrinti = QLabel()
        self.ayrinti.setStyleSheet(f"font-size: 13px; color: {SIYAH};")
        self.layout().addWidget(self.ayrinti)
        self._sayi = 0
        self._vurgu_bitisi = 0.0
        self.vurgulu = False

    def goster(self, sayi: int, ayrinti: str, simdi: float) -> None:
        if sayi > self._sayi:
            self._vurgu_bitisi = simdi + VURGU_S
        self._sayi = sayi
        self.deger.setText(str(sayi))
        self.ayrinti.setText(ayrinti)
        if self.vurgulu != (simdi < self._vurgu_bitisi):
            self.vurgulu = not self.vurgulu
            self.zemini_boya(VURGU_ZEMINI if self.vurgulu else BEYAZ)


def sayac_grafikleri(bellek: Seri, gorev: Seri) -> tuple[GrafikKarti, GrafikKarti]:
    """Ayrı iki grafik: bellek hataları onlarca, kurtarma ve reset birkaç tanedir; aynı eksende düz çizgi olurlardı."""
    return (
        GrafikKarti(bellek, "ECC ve TMR", (("ECC", MAVI), ("TMR", TURUNCU)), (0, 10), basamak=0),
        GrafikKarti(gorev, "Watchdog ve reset", (("Kurtarma", MAVI), ("Reset", TURUNCU)), (0, 5), basamak=0),
    )


class HataPaneli(QWidget):
    def __init__(self) -> None:
        super().__init__()
        self.ecc = SayacKarti("ECC düzeltme")
        self.tmr = SayacKarti("TMR uyuşmazlık")
        self.watchdog = SayacKarti("Watchdog kurtarma")
        self.reset = SayacKarti("Reset")
        self.ek_koruma = EkKorumaKarti()
        self.bellek = Seri(2)  # ECC düzeltme ve TMR uyuşmazlık.
        self.gorev = Seri(2)  # Watchdog kurtarma ve reset.
        self.grafikler = sayac_grafikleri(self.bellek, self.gorev)
        duzen = QGridLayout(self)
        duzen.setContentsMargins(0, 0, 0, 0)
        duzen.setSpacing(KART_ARASI)
        for sutun, kart in enumerate((self.ecc, self.tmr, self.watchdog, self.reset)):
            duzen.addWidget(kart, 0, sutun)
            duzen.setColumnStretch(sutun, 1)
        duzen.addWidget(self.ek_koruma, 1, 0, 1, 4)
        for sira, grafik in enumerate(self.grafikler):
            duzen.addWidget(grafik, 2, 2 * sira, 1, 2)
        duzen.setRowStretch(2, 1)

    def ciz(self, simdi: float) -> None:
        for grafik in self.grafikler:
            grafik.ciz(simdi)

    def guncelle(self, ozet: HataOzeti, ek_koruma: EkKoruma, simdi: float) -> None:
        """Sayfa görünmese de her yenilemede çağrılır; grafiğin geçmişi eksik kalmaz."""
        self.ek_koruma.goster(ek_koruma)
        tmr = ozet.gorev_uyusmazligi + ozet.degisken_uyusmazligi
        self.bellek.ekle(simdi, (ozet.ecc_duzeltilen, tmr))
        self.gorev.ekle(simdi, (ozet.kurtarma, ozet.reset))
        self.ecc.goster(ozet.ecc_duzeltilen, f"Düzeltilemeyen: {ozet.ecc_kayip}", simdi)
        self.tmr.goster(
            tmr,
            f"Görev: {ozet.gorev_uyusmazligi}, değişken: {ozet.degisken_uyusmazligi}, kayıp: {ozet.tmr_kayip}",
            simdi,
        )
        son = f"Son görev: {ozet.son_kurtarilan or YOK}"
        if ozet.kurtarilamayan:
            son += f", başlatılamayan: {ozet.kurtarilamayan}"
        self.watchdog.goster(ozet.kurtarma, son, simdi)
        neden = RESET_NEDENLERI.get(ozet.reset_nedeni, ozet.reset_nedeni) or YOK
        self.reset.goster(ozet.reset, f"Son neden: {neden}", simdi)
