"""Güvenlik sayfası: paketlerin doğrulama sonucu, ret sayıları, nonce sayacı ve değiştirilmiş paket denemesi."""

from PySide6.QtCore import Signal
from PySide6.QtWidgets import QGridLayout, QLabel, QPushButton, QWidget

from araclar.analiz.grafik import MAVI, TURUNCU
from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek.tekrar_penceresi import DONEM_BIT, donem
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import Anlasilmayan, LogSatiri, Olay, Reddedilen
from araclar.yer_istasyonu.gorunum.gecmis import Seri
from araclar.yer_istasyonu.gorunum.grafikler import YOK, GrafikKarti
from araclar.yer_istasyonu.gorunum.hata_paneli import VURGU_S, SayacKarti
from araclar.yer_istasyonu.gorunum.kart import BEYAZ, KART_ARASI, KayitKarti, KontrolKarti
from araclar.yer_istasyonu.gorunum.saldiri_denemesi import HatOzeti, Karar, Yon

RET_ZEMINI = "#fbd9d6"
PAKET_ADLARI = {
    p.Durum: "durum",
    p.FaydaliYukOlcumu: "ölçüm",
    p.Cevap: "komut cevabı",
    p.YiginDurumu: "kalan yığın",
    p.YukKorumasi: "yük koruması",
    Anlasilmayan: "anlaşılmayan",
}


class DogrulamaKarti(SayacKarti):
    """Son paketin sonucu. Ret birkaç saniye ekranda kalır; yoksa sıradaki geçerli paket onu hemen silerdi."""

    def __init__(self) -> None:
        super().__init__("Son paket")
        self._ret_bitisi = 0.0

    def paketi_goster(self, olay: Olay) -> None:
        if isinstance(olay.icerik, Reddedilen):
            self._ret_bitisi = olay.an + VURGU_S
            self._yaz("Reddedildi", olay.icerik.neden.partition(":")[0].capitalize(), RET_ZEMINI)
        elif olay.an >= self._ret_bitisi:
            self._yaz("Doğrulandı", f"Tür: {PAKET_ADLARI[type(olay.icerik)]}", BEYAZ)

    def _yaz(self, sonuc: str, ayrinti: str, zemin: str) -> None:
        if self.deger.text() != sonuc:
            self.zemini_boya(zemin)
        self.deger.setText(sonuc)
        self.ayrinti.setText(ayrinti)


class GuvenlikPaneli(QWidget):
    deneme_istendi = Signal(object)  # Yon.

    def __init__(self) -> None:
        super().__init__()
        self._ozet = HatOzeti(None, 0, 0, 0)
        self._kartta_reddedilen = 0
        self._kartta_bozuk = 0
        self.son_paket = DogrulamaKarti()
        self.yerde = SayacKarti("Yerde reddedilen paket")
        self.kartta = SayacKarti("Kartta reddedilen komut")
        self.nonce = SayacKarti("Son nonce sayacı")
        self._retler = Seri(2)
        self.grafik = GrafikKarti(
            self._retler, "Reddedilen paketler", (("Yer", MAVI), ("Kart", TURUNCU)), (0, 5), basamak=0
        )
        self.kayitlar = KayitKarti("Deneme sonuçları")
        self.deneme_karti = self._deneme_karti()

        duzen = QGridLayout(self)
        duzen.setContentsMargins(0, 0, 0, 0)
        duzen.setSpacing(KART_ARASI)
        for sutun, kart in enumerate((self.son_paket, self.yerde, self.kartta, self.nonce)):
            duzen.addWidget(kart, 0, sutun)
            duzen.setColumnStretch(sutun, 1)
        duzen.addWidget(self.deneme_karti, 1, 0, 1, 2)
        duzen.addWidget(self.kayitlar, 2, 0, 1, 2)
        duzen.addWidget(self.grafik, 1, 2, 2, 2)
        duzen.setRowStretch(2, 1)

    def olayi_al(self, olay: Olay) -> None:
        if isinstance(olay.icerik, LogSatiri):
            return  # Log şifresizdir, doğrulanmaz.
        self.son_paket.paketi_goster(olay)
        if isinstance(olay.icerik, p.Durum):
            self._kartta_reddedilen = olay.icerik.reddedilen_paket
            self._kartta_bozuk = olay.icerik.bozuk_cerceve

    def ozeti_al(self, ozet: HatOzeti) -> None:
        self._ozet = ozet

    def guncelle(self, simdi: float) -> None:
        """Sayfa görünmese de her yenilemede çağrılır; grafiğin geçmişi eksik kalmaz."""
        ozet = self._ozet
        self._retler.ekle(simdi, (ozet.reddedilen, self._kartta_reddedilen))
        self.yerde.goster(ozet.reddedilen, f"Kayıp: {ozet.kayip}, hatta bozulan: {ozet.bozuk}", simdi)
        self.kartta.goster(self._kartta_reddedilen, f"Hatta bozulan: {self._kartta_bozuk}", simdi)
        if ozet.son_sayac is None:
            self.nonce.deger.setText(YOK)
            return
        # Üst yarı kartın kaçıncı açılışı, alt yarı o açılıştaki paketin numarasıdır (K-036).
        numara = ozet.son_sayac - (donem(ozet.son_sayac) << DONEM_BIT)
        self.nonce.deger.setText(f"{ozet.son_sayac:#x}")
        self.nonce.ayrinti.setText(f"Açılış: {donem(ozet.son_sayac)}, paket: {numara}")

    def ciz(self, simdi: float) -> None:
        self.grafik.ciz(simdi)

    def sonucu_yaz(self, yon: Yon, karar: Karar) -> None:
        self.kayitlar.ekle(f"{yon}: {karar}")

    def baglanti_koptu(self) -> None:
        self.deneme_karti.setEnabled(False)

    def _deneme_karti(self) -> KontrolKarti:
        kart = KontrolKarti("Değiştirilmiş paket gönder")
        aciklama = QLabel("Gerçek bir paketin tek biti değiştirilir. Anahtarı bilmeyen biri doğru etiketi üretemez.")
        aciklama.setWordWrap(True)
        kart.satir(None, aciklama)
        dugmeler = []
        for yazi, yon in (("Karta gönder", Yon.KARTA), ("Yer istasyonuna gönder", Yon.YERE)):
            dugme = QPushButton(yazi)
            dugme.clicked.connect(lambda _, yon=yon: self.deneme_istendi.emit(yon))
            dugmeler.append(dugme)
        kart.satir(None, *dugmeler)
        return kart
