"""Seri portu arayüzden ayrı bir thread'de okur, komutları ve senaryoyu da oradan gönderir (K-014, K-047).

Port okunurken program bekler. Bu iş pencerenin thread'inde yapılsaydı pencere donar, pencere meşgulken de paket kaçardı.
"""

from collections.abc import Callable
from functools import partial
from queue import Empty, SimpleQueue

from PySide6.QtCore import QThread, Signal

from araclar.senaryo.oynatici import Konum, Radyasyon, SenaryoHatasi, SenaryoOynatici
from araclar.senaryo.yorunge import YORUNGE_S
from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import Olay, YerIstasyonu
from araclar.yer_istasyonu.gorunum.aradaki_hat import AradakiHat
from araclar.yer_istasyonu.gorunum.saldiri_denemesi import HatOzeti, SaldiriDenemesi, Yon

EN_UZUN_BEKLEME_S = 0.2


class _Durduruldu(Exception):
    """Senaryo kullanıcı isteğiyle veya pencere kapanırken kesildi."""


class _AraliIstasyon:
    """Senaryonun gördüğü istasyon. Uzun beklemeleri böler ve arada `ara` fonksiyonunu çağırır.

    Bölünmeseydi senaryo sürerken komut verilemez, kart susunca da senaryo durdurulamazdı.
    """

    def __init__(self, istasyon: YerIstasyonu, ara: Callable[[], None]):
        self._istasyon = istasyon
        self._ara = ara
        self.an = istasyon.an
        self.komut_ver = istasyon.komut_ver

    @property
    def donem(self) -> int | None:
        return self._istasyon.donem

    def sonraki(self, bitis: float) -> Olay | None:
        self._ara()
        return self._istasyon.sonraki(min(bitis, self.an() + EN_UZUN_BEKLEME_S))


class Okuyucu(QThread):
    """Başladıktan sonra portun tek sahibidir; istasyonu ve hattı başka thread kullanmaz.

    Sinyaller, alıcının thread'indeki olay kuyruğuna girer. Pencereden gelen istekler de bir kuyrukta bekler ve iki
    okuma arasında yerine getirilir; iki yönde de kilit gerekmez.
    """

    olaylar_geldi = Signal(list)  # list[Olay], geliş sırasıyla. Hiç boş olmaz.
    baglanti_koptu = Signal(str)  # Nedeni. durdur() ile kapanınca gönderilmez.
    hat_ozetlendi = Signal(object)  # HatOzeti; her olay listesinden sonra.
    komut_sonuclandi = Signal(str, object)  # Komutun adı ve Sonuc; kart cevap vermediyse None.
    senaryo_ilerledi = Signal(int, float)  # Kaçıncı yörünge ve yörüngenin saniyesi.
    senaryo_bitti = Signal(str)  # Nasıl bittiği.
    saldiri_sonuclandi = Signal(object, object)  # Yon ve Karar.

    def __init__(self, istasyon: YerIstasyonu, hat: AradakiHat):
        super().__init__()
        self._istasyon = istasyon
        self._hat = hat
        self._istekler: SimpleQueue[Callable[[], None]] = SimpleQueue()
        self._senaryoda = False
        self._saldiri = SaldiriDenemesi(istasyon, hat, self.saldiri_sonuclandi.emit)

    # Aşağıdaki dört metot pencerenin thread'inden çağrılır, beklemeden döner.

    def komut_ver(self, ad: str, komut: p.Komut) -> None:
        self._istekler.put(partial(self._komutu_uygula, ad, komut))

    def senaryoyu_baslat(self, yorunge_sayisi: int, seed: int) -> None:
        self._istekler.put(partial(self._senaryoyu_oynat, yorunge_sayisi, seed))

    def senaryoyu_durdur(self) -> None:
        self._istekler.put(self._senaryoyu_kes)

    def saldir(self, yon: Yon) -> None:
        self._istekler.put(partial(self._saldiri.baslat, yon))

    def run(self) -> None:
        """Yeni thread'de çalışan döngü. Doğrudan çağrılmaz, start() başlatır."""
        try:
            while not self.isInterruptionRequested():
                self._istekleri_uygula()
                if olaylar := self._istasyon.oku():
                    self._yayinla(olaylar)
        except OSError as neden:  # Kablo çekildi; pyserial'ın hataları da bu türdendir.
            self.baglanti_koptu.emit(str(neden))
        finally:
            self._hat.close()

    def durdur(self) -> None:
        """Döngüyü bitirir ve portun kapanmasını bekler. Çalışan bir QThread silinirse Qt programı çökertir."""
        self.requestInterruption()
        self.wait()

    def _yayinla(self, olaylar: list[Olay]) -> None:
        self.olaylar_geldi.emit(olaylar)
        istasyon = self._istasyon
        ozet = HatOzeti(istasyon.son_sayac, istasyon.reddedilen_paket, istasyon.kayip_paket, istasyon.bozuk_cerceve)
        self.hat_ozetlendi.emit(ozet)
        self._saldiri.izle(olaylar)

    def _istekleri_uygula(self) -> None:
        self._saldiri.okumadan_sonra()
        while True:
            try:
                istek = self._istekler.get_nowait()
            except Empty:
                return
            istek()

    def _komutu_uygula(self, ad: str, komut: p.Komut) -> None:
        cevap = self._istasyon.komut_ver(komut)
        self.komut_sonuclandi.emit(ad, cevap.sonuc if cevap else None)

    def _senaryoyu_oynat(self, yorunge_sayisi: int, seed: int) -> None:
        if self._senaryoda:
            return
        radyasyon = Radyasyon(seed)
        istasyon = _AraliIstasyon(self._istasyon, self._senaryo_arasi)
        # Sunumda senaryo sürerken kart bilerek resetlenebilir; senaryo bundan sonra da sürmelidir.
        oynatici = SenaryoOynatici(istasyon, self._senaryo_olayi, radyasyon, resete_dayan=True)
        self._senaryoda = True
        try:
            oynatici.oynat(yorunge_sayisi)
            sonuc = "Tamamlandı"
        except SenaryoHatasi as neden:
            sonuc = f"Yarıda kaldı: {neden}"
        except _Durduruldu:
            self._karti_sakinlestir(radyasyon)
            sonuc = "Durduruldu"
        finally:
            self._senaryoda = False
        self.senaryo_bitti.emit(sonuc)

    def _senaryo_arasi(self) -> None:
        if self.isInterruptionRequested():
            raise _Durduruldu
        self._istekleri_uygula()

    def _senaryo_olayi(self, konum: Konum, olay: Olay) -> None:
        self._yayinla([olay])
        if isinstance(olay.icerik, p.Durum) and 0 <= konum.saniye <= YORUNGE_S:
            self.senaryo_ilerledi.emit(konum.yorunge, konum.saniye)

    def _senaryoyu_kes(self) -> None:
        if self._senaryoda:
            raise _Durduruldu

    def _karti_sakinlestir(self, radyasyon: Radyasyon) -> None:
        """Yarıda kesilen senaryo kartı gölgede ve hata alırken bırakmasın."""
        for komut in (*map(p.hata_enjekte_et, radyasyon.durdur()), p.gunese_al(True)):
            if self._istasyon.komut_ver(komut) is None:
                return  # Kart cevap vermiyor; kalanları denemek pencerenin kapanmasını geciktirirdi.
