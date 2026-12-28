"""Gürültülü telsiz kanalının taklidi: karttan gelen baytlarda, verilen oranda rastgele bit çevirir (K-049)."""

import math
import random

from araclar.yer_istasyonu.cekirdek.seri_hat import Hat

EN_BUYUK_BER = 0.5  # Bu oranda gelen bit yazı tura gibidir, hat hiç bilgi taşımaz.


class GurultuluHat:
    """Gerçek hattı sarar. Her bit, ötekilerden bağımsız olarak `ber` olasılıkla ters döner.

    Aynı seed aynı bitleri çevirir; baytların kaç parçada okunduğu sonucu değiştirmez.
    Karta giden komutlara dokunmaz.
    """

    def __init__(self, hat: Hat, ber: float, seed: int):
        if not 0 <= ber <= EN_BUYUK_BER:
            raise ValueError(f"BER 0 ile {EN_BUYUK_BER} arasında olmalı, gelen: {ber}")
        self.gecen_bit = 0
        self.cevrilen_bit = 0
        self._hat = hat
        self._ber = ber
        self._rastgele = random.Random(seed)
        self._siradaki_hata = self._saglam_bit_sayisi()  # Hattın başından sayılan bit numarası.

    @property
    def in_waiting(self) -> int:
        return self._hat.in_waiting

    def read(self, size: int) -> bytes:
        baytlar = bytearray(self._hat.read(size))
        son = self.gecen_bit + len(baytlar) * 8
        while self._siradaki_hata < son:
            yer = int(self._siradaki_hata) - self.gecen_bit
            baytlar[yer // 8] ^= 1 << (yer % 8)
            self.cevrilen_bit += 1
            self._siradaki_hata += 1 + self._saglam_bit_sayisi()
        self.gecen_bit = son
        return bytes(baytlar)

    def write(self, veri: bytes) -> int | None:
        return self._hat.write(veri)

    def close(self) -> None:
        self._hat.close()

    def _saglam_bit_sayisi(self) -> float:
        """Sıradaki hataya kadar bozulmadan geçecek bitler; geometrik dağılır.

        Her bit için ayrı zar atmakla aynı sonucu verir, ama BER 1e-6 iken milyon yerine tek zar yeter.
        """
        if self._ber == 0:
            return math.inf
        return math.floor(math.log(1 - self._rastgele.random()) / math.log1p(-self._ber))
