"""Kartın log satırlarından hata tolerans sayaçları (K-046). Qt bilmez.

Satırları tanıyan kod deney betikleriyle ortaktır; panel ile ölçümler aynı şeyi sayar.
"""

from dataclasses import dataclass

from araclar.hata_enjeksiyonu.oylama_logu import MERHABA, kurtarmayi_coz, turu_coz
from araclar.hata_enjeksiyonu.watchdog_deneyi import ACILIS
from araclar.senaryo.kampanya import HAKEM, TARAMA, ArtanSayac


@dataclass(frozen=True)
class HataOzeti:
    ecc_duzeltilen: int = 0
    ecc_kayip: int = 0
    gorev_uyusmazligi: int = 0  # Güç kararında bir kopyanın farklı veya eksik oy verdiği turlar.
    degisken_uyusmazligi: int = 0  # Üç kopyalı değişkenlerde maskelenen bit hataları.
    tmr_kayip: int = 0
    kurtarma: int = 0
    kurtarilamayan: int = 0
    son_kurtarilan: str | None = None
    reset: int = 0
    reset_nedeni: str | None = None


class HataSayaclari:
    def __init__(self) -> None:
        # Bu ikisini kart sayar ve resette sıfırlar; ArtanSayac önceki açılışları da toplar.
        self._tarama = ArtanSayac((0, 0))
        self._hakem = ArtanSayac((0, 0))
        self._gorev_uyusmazligi = 0
        self._kurtarma = 0
        self._kurtarilamayan = 0
        self._son_kurtarilan: str | None = None
        self._reset = 0
        self._reset_nedeni: str | None = None

    def isle(self, satir: str) -> None:
        """Sayaçlarla ilgisi olmayan satırları atlar."""
        if m := TARAMA.search(satir):
            self._tarama.guncelle(int(m[3]), (int(m[1]), int(m[2])))
        elif m := HAKEM.search(satir):
            *_, maske, kayip, zaman_ms = map(int, m.groups())
            self._hakem.guncelle(zaman_ms, (maske, kayip))
        elif tur := turu_coz(satir):
            self._gorev_uyusmazligi += tur.uyusmazlik
        elif kurtarma := kurtarmayi_coz(satir):
            if kurtarma.basarili:
                self._kurtarma += 1
                self._son_kurtarilan = kurtarma.gorev
            else:
                self._kurtarilamayan += 1
        elif MERHABA in satir:
            self._reset += 1
        elif m := ACILIS.search(satir):
            self._reset_nedeni = m[1]

    def ozet(self) -> HataOzeti:
        duzeltilen, ecc_kayip = self._tarama.toplam
        maske, tmr_kayip = self._hakem.toplam
        return HataOzeti(
            ecc_duzeltilen=duzeltilen,
            ecc_kayip=ecc_kayip,
            gorev_uyusmazligi=self._gorev_uyusmazligi,
            degisken_uyusmazligi=maske,
            tmr_kayip=tmr_kayip,
            kurtarma=self._kurtarma,
            kurtarilamayan=self._kurtarilamayan,
            son_kurtarilan=self._son_kurtarilan,
            reset=self._reset,
            reset_nedeni=self._reset_nedeni,
        )
