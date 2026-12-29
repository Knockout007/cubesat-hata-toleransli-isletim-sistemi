"""Ek koruma kartının verisi: kalan yığınlar, yakalanan bellek hataları ve aşırı akım yüzünden kesilen yükler. Qt bilmez."""

import re
from dataclasses import dataclass

from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import LogSatiri

TASMA = re.compile(r"\[denetim\] \w+ yiginini tasirdi")
YASAK_YAZMA = re.compile(r"\[denetim\] \w+ korunan bellege eristi")


@dataclass
class YukIzi:
    kesik: bool = False
    olay_sayisi: int = 0  # Kart resetlense de sıfırlanmaz.
    acilis_ms: int | None = None  # Koruma yükü en son ne zaman açtı, uydu saatiyle.


class EkKoruma:
    def __init__(self) -> None:
        self.yiginlar: dict[str, p.YiginDurumu] = {}
        self.tasma = 0
        self.yasak_yazma = 0
        self.yukler = (YukIzi(), YukIzi(), YukIzi())  # radyo, ısıtıcı, faydalı yük
        self._kartin_saydigi = [0, 0, 0]
        self._son_ms = 0

    def isle(self, icerik: object) -> None:
        """İlgisiz olayları atlar."""
        match icerik:
            case LogSatiri(metin):
                self.tasma += TASMA.search(metin) is not None
                self.yasak_yazma += YASAK_YAZMA.search(metin) is not None
            case p.Durum(zaman_ms=zaman):
                self._saati_izle(zaman)
            case p.YiginDurumu(zaman_ms=zaman, gorev=gorev):
                self._saati_izle(zaman)
                self.yiginlar[gorev] = icerik
            case p.YukKorumasi(zaman_ms=zaman, yukler=yukler):
                self._saati_izle(zaman)
                self._yukleri_isle(zaman, yukler)

    def _saati_izle(self, zaman_ms: int) -> None:
        """Uydu saati geri gittiyse kart resetlenmiştir: yükler açılır, kartın kendi sayaçları sıfırdan başlar."""
        if zaman_ms < self._son_ms:
            self.yiginlar.clear()
            self._kartin_saydigi = [0, 0, 0]
            for iz in self.yukler:
                iz.kesik = False
                iz.acilis_ms = None  # Eski açılışın saatiyle karışmasın.
        self._son_ms = zaman_ms

    def _yukleri_isle(self, zaman_ms: int, yukler: tuple[p.YukDurumu, ...]) -> None:
        for sira, (iz, yuk) in enumerate(zip(self.yukler, yukler, strict=True)):
            iz.olay_sayisi += yuk.olay_sayisi - self._kartin_saydigi[sira]
            if iz.kesik and not yuk.kesik:
                iz.acilis_ms = zaman_ms
            iz.kesik = yuk.kesik
            self._kartin_saydigi[sira] = yuk.olay_sayisi
