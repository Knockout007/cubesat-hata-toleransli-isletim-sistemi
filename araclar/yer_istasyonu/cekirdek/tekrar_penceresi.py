"""Tekrarlanan telemetri paketlerinin reddi ve kayıp paketlerin sayımı."""

DONEM_BIT = 32
PENCERE = 64

_ILK_PAKET = 1  # Kart her dönemde paketleri 1'den saymaya başlar.


def donem(sayac: int) -> int:
    """Sayacın üst yarısı: kartın kaçıncı açılışı (K-036)."""
    return sayac >> DONEM_BIT


class TekrarPenceresi:
    """Her sayacı bir kez kabul eder.

    Sırası karışan paketler, en büyük sayaçtan en çok PENCERE kadar geride iseler kabul edilir. Seri portta sıra
    karışmaz; pencere, Faz 11'deki kablosuz bağlantı için hazırdır.

    Sınırlama: Kabul edilen sayaçlar program kapanınca unutulur. Yeni açılan programa, gerçek telemetri gelene kadar
    eski kayıtlar gösterilebilir.
    """

    def __init__(self) -> None:
        self.kayip = 0
        self.en_buyuk: int | None = None
        self._gorulen: set[int] = set()

    def kabul_et(self, sayac: int) -> bool:
        """Yalnızca etiketi doğrulanmış paketle çağrılır; yoksa sahte bir sayaç gerçek paketleri dışarıda bırakırdı."""
        if self.en_buyuk is None or sayac > self.en_buyuk:
            self.kayip += self._atlanan(sayac)
            self.en_buyuk = sayac
            self._gorulen = {s for s in self._gorulen if s > sayac - PENCERE}
        elif sayac <= self.en_buyuk - PENCERE or sayac in self._gorulen:
            return False
        elif self._sayildi_mi(sayac):
            self.kayip -= 1  # Kayıp sanılmıştı, geç geldi.
        self._gorulen.add(sayac)
        return True

    def _atlanan(self, sayac: int) -> int:
        if self.en_buyuk is None:
            self._ilk = sayac  # Öncekiler program açılmadan gönderildi, kayıp değildir.
            return 0
        if donem(sayac) == donem(self.en_buyuk):
            return sayac - self.en_buyuk - 1
        # Kart yeniden başladı: önceki dönemin sonunda kaç paket kaldığı bilinemez.
        return sayac - (donem(sayac) << DONEM_BIT) - _ILK_PAKET

    def _sayildi_mi(self, sayac: int) -> bool:
        return sayac > self._ilk and donem(sayac) == donem(self.en_buyuk)
