"""Grafiklerin beslendiği son telemetri. Qt ve matplotlib bilmez; zamanlar saniyedir, yalnızca farkları anlamlıdır."""

import math
from collections import deque

from araclar.yer_istasyonu.cekirdek import paket as p

PENCERE_S = 120.0  # Bir yörünge 90 saniye; grafikte tamamı görünür.
BOSLUK_S = 2.5  # Kart saniyede bir paket gönderir. Daha uzun sessizlik kesintidir (K-044).


class Seri:
    """Birlikte ölçülen değerlerin son PENCERE_S saniyesi."""

    def __init__(self, genislik: int):
        self._yok = (math.nan,) * genislik  # matplotlib bu noktada çizgiyi keser.
        self._noktalar: deque[tuple[float, tuple[float, ...]]] = deque()

    def ekle(self, an: float, degerler: tuple[float, ...] | None) -> None:
        """degerler None ise ölçüm yapılamamıştır."""
        if self._noktalar and an - self._noktalar[-1][0] > BOSLUK_S:
            # Kesinti düz bir çizgiyle birleştirilseydi veri gelmiş gibi görünürdü.
            self._noktalar.append((an, self._yok))
        self._noktalar.append((an, self._yok if degerler is None else degerler))
        while self._noktalar[0][0] < an - PENCERE_S:
            self._noktalar.popleft()

    def zamanlar(self, simdi: float) -> list[float]:
        """Noktaların şimdiye göre yeri; geçmiş eksidir."""
        return [an - simdi for an, _ in self._noktalar]

    def sutun(self, sira: int) -> list[float]:
        return [degerler[sira] for _, degerler in self._noktalar]

    def son(self, simdi: float) -> tuple[float, ...] | None:
        """Güncel değerler; ölçüm yapılamadıysa veya eskidiyse None."""
        if not self._noktalar:
            return None
        an, degerler = self._noktalar[-1]
        return None if simdi - an > BOSLUK_S or math.isnan(degerler[0]) else degerler


class TelemetriGecmisi:
    def __init__(self) -> None:
        self.akim_ma = Seri(3)  # Üç yük: radyo, ısıtıcı, faydalı yük.
        self.gerilim_v = Seri(3)
        self.batarya_yuzde = Seri(1)
        self.sicaklik_c = Seri(1)
        self._durum: tuple[float, p.Durum] | None = None

    def ekle(self, an: float, icerik: object) -> None:
        """Telemetri olmayan olayları atlar."""
        match icerik:
            case p.Durum() as durum:
                self._durum = (an, durum)
                olculdu = durum.olcum_sonucu == p.Sonuc.BASARILI
                self.akim_ma.ekle(an, tuple(k.akim_ua / 1000 for k in durum.kanallar) if olculdu else None)
                self.gerilim_v.ekle(an, tuple(k.gerilim_mv / 1000 for k in durum.kanallar) if olculdu else None)
                self.batarya_yuzde.ekle(an, (durum.doluluk_binde / 10,))
            case p.FaydaliYukOlcumu() as olcum:
                self.sicaklik_c.ekle(an, (olcum.sicaklik_c,) if olcum.sonuc == p.Sonuc.BASARILI else None)

    def durum(self, simdi: float) -> p.Durum | None:
        """Kartın son bildirdiği durum; eskidiyse None."""
        if self._durum is None or simdi - self._durum[0] > BOSLUK_S:
            return None
        return self._durum[1]
