"""Hata Toleransı sayfasındaki "Ek Koruma" kartı (K-054)."""

from PySide6.QtWidgets import QGridLayout, QHBoxLayout, QLabel, QVBoxLayout

from araclar.yer_istasyonu.gorunum.durum_seridi import sureyi_yaz
from araclar.yer_istasyonu.gorunum.ek_koruma import EkKoruma, YukIzi
from araclar.yer_istasyonu.gorunum.grafikler import YOK, YUK_CIZGILERI
from araclar.yer_istasyonu.gorunum.kart import SIYAH, Kart, baslik_yap

YIGIN_SATIRI = 5  # Görevler bu kadar satırdan sonra yandaki sütunda sürer.
YIGIN_SUTUNU = 3


class EkKorumaKarti(Kart):
    """Yan yana üç bölüm: kalan yığınlar, yakalanan bellek hataları, aşırı akım."""

    def __init__(self) -> None:
        super().__init__()
        self.baslik = baslik_yap("Ek Koruma")
        self.yiginlar = [_yazi() for _ in range(YIGIN_SATIRI * YIGIN_SUTUNU)]
        self.tasma = _yazi()
        self.yasak_yazma = _yazi()
        self.yukler = [_yazi() for _ in YUK_CIZGILERI]
        duzen = QVBoxLayout(self)
        duzen.setContentsMargins(14, 10, 14, 10)
        duzen.setSpacing(6)
        duzen.addWidget(self.baslik)
        bolumler = QHBoxLayout()
        bolumler.setSpacing(28)
        bolumler.addLayout(_bolum("Görevlerin kalan yığını (bayt)", self.yiginlar), stretch=5)
        bolumler.addLayout(_bolum("Yakalanan bellek hatası", [self.tasma, self.yasak_yazma]), stretch=2)
        bolumler.addLayout(_bolum("Aşırı akım", self.yukler), stretch=3)
        duzen.addLayout(bolumler)
        self.goster(EkKoruma())

    def goster(self, veri: EkKoruma) -> None:
        # En dar yığın başta: taşmaya en yakın görev ilk görülür.
        sirali = sorted(veri.yiginlar.values(), key=lambda yigin: yigin.kalan_bayt)
        yazilar = [f"{yigin.gorev}: {yigin.kalan_bayt} / {yigin.toplam_bayt}" for yigin in sirali] or [YOK]
        for sira, etiket in enumerate(self.yiginlar):
            etiket.setText(yazilar[sira] if sira < len(yazilar) else "")
        self.tasma.setText(f"Yığın taşması: {veri.tasma}")
        self.yasak_yazma.setText(f"Yasak yazma: {veri.yasak_yazma}")
        for etiket, (ad, _), iz in zip(self.yukler, YUK_CIZGILERI, veri.yukler, strict=True):
            etiket.setText(f"{ad}: {_yuku_yaz(iz)}")


def _yuku_yaz(iz: YukIzi) -> str:
    if iz.kesik:
        return f"kapatıldı ({iz.olay_sayisi}. olay)"
    if iz.acilis_ms is not None:
        return f"{sureyi_yaz(iz.acilis_ms // 1000)} anında yeniden açıldı ({iz.olay_sayisi}. olay)"
    return f"olay sayısı {iz.olay_sayisi}" if iz.olay_sayisi else "olay yok"


def _yazi() -> QLabel:
    etiket = QLabel()
    etiket.setStyleSheet(f"font-size: 13px; color: {SIYAH};")
    return etiket


def _bolum(baslik: str, etiketler: list[QLabel]) -> QVBoxLayout:
    """Başlığın altında, yukarıdan aşağı dolan sütunlar."""
    ust = QLabel(f"{baslik}:")
    ust.setStyleSheet(f"font-size: 13px; font-weight: bold; color: {SIYAH};")
    izgara = QGridLayout()
    izgara.setHorizontalSpacing(16)
    izgara.setVerticalSpacing(3)
    for sira, etiket in enumerate(etiketler):
        izgara.addWidget(etiket, sira % YIGIN_SATIRI, sira // YIGIN_SATIRI)
        izgara.setColumnStretch(sira // YIGIN_SATIRI, 1)
    duzen = QVBoxLayout()
    duzen.setSpacing(4)
    duzen.addWidget(ust)
    duzen.addLayout(izgara)
    duzen.addStretch()
    return duzen
