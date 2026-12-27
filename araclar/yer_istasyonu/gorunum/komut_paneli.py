"""Komutlar sayfası: uydu kontrolü, hata enjeksiyonu ve yörünge senaryosu. Komutu göndermez, sinyalle ister."""

import time

from PySide6.QtCore import Qt, Signal
from PySide6.QtWidgets import (
    QGridLayout,
    QHBoxLayout,
    QLabel,
    QListWidget,
    QPushButton,
    QSpinBox,
    QVBoxLayout,
    QWidget,
)

from araclar.senaryo.oynatici import EN_COK_ORAN, VARSAYILAN_SEED
from araclar.senaryo.yorunge import GOLGE, PENCERE, SAA
from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.gorunum.gecmis import Seri
from araclar.yer_istasyonu.gorunum.hata_paneli import sayac_grafikleri
from araclar.yer_istasyonu.gorunum.kart import DENETIM_STILI, KART_ARASI, Kart, SecimKutusu, baslik_yap

EN_COK_SEED = 2**31 - 1  # QSpinBox'ın sınırı.
EN_COK_KAYIT = 100

# Ekrandaki ad, enjektör komutu ve komutun kopya numarası isteyip istemediği (K-024, K-029).
GOREV_HATALARI = (
    ("Güç kopyası: girdisi bozulur", "hata girdi", True),
    ("Güç kopyası: durumu bozulur", "hata durum", True),
    ("Güç kopyası: kilitlenir", "hata kopya", True),
    ("Led görevi: sonsuz döngü", "hata dongu", False),
    ("Led görevi: takılı bekleme", "hata bloke", False),
    ("İşlemci: HardFault", "hata hardfault", False),
    ("Denetleyici durur", "hata denetleyici", False),
)


class KontrolKarti(Kart):
    """Başlığın altında etiketli satırlar; satırlar üstte toplanır."""

    def __init__(self, baslik: str):
        super().__init__()
        self.setStyleSheet(self.styleSheet() + DENETIM_STILI)
        self._duzen = QVBoxLayout(self)
        self._duzen.setContentsMargins(14, 10, 14, 14)
        self._duzen.setSpacing(8)
        self._duzen.addWidget(baslik_yap(baslik))
        self._duzen.addStretch()

    def satir(self, etiket: str | None, *parcalar: QWidget) -> None:
        satir = QHBoxLayout()
        satir.setSpacing(6)
        if etiket is not None:
            yazi = QLabel(etiket)
            yazi.setFixedWidth(62)
            satir.addWidget(yazi)
        for parca in parcalar:
            satir.addWidget(parca, stretch=1)
        self._duzen.insertLayout(self._duzen.count() - 1, satir)


class KomutPaneli(QWidget):
    komut_istendi = Signal(str, object)  # Ekranda görünecek ad ve Komut.
    senaryo_istendi = Signal(int, int)  # Yörünge sayısı ve seed.
    senaryo_durdurma_istendi = Signal()

    def __init__(self, bellek: Seri, gorev: Seri):
        super().__init__()
        self._yorunge_sayisi = 0
        self.kayitlar = QListWidget()
        self.kayitlar.setSelectionMode(QListWidget.SelectionMode.NoSelection)  # Yalnızca okunur.
        self.kayitlar.setFocusPolicy(Qt.FocusPolicy.NoFocus)
        self.grafikler = sayac_grafikleri(bellek, gorev)

        kontroller = QHBoxLayout()
        kontroller.setSpacing(KART_ARASI)
        kartlar = (self._uydu_karti(), self._bellek_karti(), self._gorev_karti(), self._senaryo_karti())
        for kart in kartlar:
            kontroller.addWidget(kart, stretch=1)
        kayit_karti = Kart()
        kayit_karti.setStyleSheet(kayit_karti.styleSheet() + DENETIM_STILI)
        kayit_duzeni = QVBoxLayout(kayit_karti)
        kayit_duzeni.setContentsMargins(14, 10, 14, 14)
        kayit_duzeni.addWidget(baslik_yap("Gönderilen komutlar"))
        kayit_duzeni.addWidget(self.kayitlar)

        duzen = QGridLayout(self)
        duzen.setContentsMargins(0, 0, 0, 0)
        duzen.setSpacing(KART_ARASI)
        duzen.addLayout(kontroller, 0, 0, 1, 3)
        for sutun, kart in enumerate((kayit_karti, *self.grafikler)):
            duzen.addWidget(kart, 1, sutun)
            duzen.setColumnStretch(sutun, 1)
        duzen.setRowStretch(1, 1)

    def ciz(self, simdi: float) -> None:
        for grafik in self.grafikler:
            grafik.ciz(simdi)

    def sonucu_yaz(self, ad: str, sonuc: p.Sonuc | None) -> None:
        if sonuc is None:
            metin = "cevap yok"
        else:
            metin = "kabul edildi" if sonuc == p.Sonuc.BASARILI else f"uygulanmadı ({sonuc.name})"
        self._kaydet(f"{ad}: {metin}")

    def senaryoyu_goster(self, yorunge: int, saniye: float) -> None:
        self.senaryo_durumu.setText(f"Yörünge {yorunge}/{self._yorunge_sayisi}, {int(saniye)}. saniye\n{_evre(saniye)}")

    def senaryo_bitti(self, sonuc: str) -> None:
        self._senaryo_suruyor(False)
        self.senaryo_durumu.setText(sonuc)
        self._kaydet(f"Senaryo: {sonuc[0].lower()}{sonuc[1:]}")

    def baglanti_koptu(self) -> None:
        self._senaryo_suruyor(False)
        self.senaryo_durumu.setText("Bağlantı koptu")
        self.setEnabled(False)

    def _uydu_karti(self) -> Kart:
        kart = KontrolKarti("Uydu kontrolü")
        kart.satir(
            "Güç modu",
            self._komut_dugmesi("Normal", "Mod sınırı kaldır", p.mod_sinirla(p.GucModu.NORMAL)),
            self._komut_dugmesi("Düşük", "Mod sınırı: düşük güç", p.mod_sinirla(p.GucModu.DUSUK_GUC)),
            self._komut_dugmesi("Güvenli", "Mod sınırı: güvenli", p.mod_sinirla(p.GucModu.GUVENLI)),
        )
        kart.satir(
            "Yük",
            self._komut_dugmesi("Aç", "Faydalı yükü aç", p.faydali_yuku_ac(True)),
            self._komut_dugmesi("Kapat", "Faydalı yükü kapat", p.faydali_yuku_ac(False)),
        )
        kart.satir(
            "Yörünge",
            self._komut_dugmesi("Güneş", "Güneşe al", p.gunese_al(True)),
            self._komut_dugmesi("Gölge", "Gölgeye al", p.gunese_al(False)),
        )
        return kart

    def _bellek_karti(self) -> Kart:
        self.bit_turu = SecimKutusu()
        self.bit_turu.addItem("SEU (1 bit)", "seu")
        self.bit_turu.addItem("MBU (2 bit)", "mbu")
        self.bolge = SecimKutusu()
        self.bolge.addItem("ECC'li bellek", "ecc")
        self.bolge.addItem("TMR'lı değişkenler", "tmr")
        self.oran = _sayi_kutusu(1, EN_COK_ORAN, 60)
        self.oran.setSuffix(" / dakika")
        self.bit_seed = _sayi_kutusu(0, EN_COK_SEED, VARSAYILAN_SEED)
        kart = KontrolKarti("Bellek hatası")
        kart.satir("Tür", self.bit_turu)
        kart.satir("Bölge", self.bolge)
        kart.satir("Oran", self.oran)
        kart.satir("Seed", self.bit_seed)
        kart.satir(None, _dugme("Başlat", self._bit_hatasi_baslat), _dugme("Durdur", self._bit_hatasi_durdur))
        return kart

    def _gorev_karti(self) -> Kart:
        self.gorev_hatasi = SecimKutusu()
        for ad, komut, _ in GOREV_HATALARI:
            self.gorev_hatasi.addItem(ad, komut)
        self.kopya = SecimKutusu()
        self.kopya.addItems(["1", "2", "3"])
        self.gorev_hatasi.currentIndexChanged.connect(lambda sira: self.kopya.setEnabled(GOREV_HATALARI[sira][2]))
        kart = KontrolKarti("Görev hatası")
        kart.satir("Hata", self.gorev_hatasi)
        kart.satir("Kopya", self.kopya)
        kart.satir(None, _dugme("Enjekte et", self._gorev_hatasi_ver))
        return kart

    def _senaryo_karti(self) -> Kart:
        self.yorunge = _sayi_kutusu(1, 40, 1)
        self.yorunge.setSuffix(" tur")
        self.senaryo_seed = _sayi_kutusu(0, EN_COK_SEED, VARSAYILAN_SEED)
        self.senaryo_baslat = _dugme("Başlat", self._senaryoyu_baslat)
        self.senaryo_durdur = _dugme("Durdur", self.senaryo_durdurma_istendi.emit)
        self.senaryo_durdur.setEnabled(False)
        self.senaryo_durumu = QLabel("Bir yörünge 90 saniye sürer")
        kart = KontrolKarti("Yörünge senaryosu")
        kart.satir("Yörünge", self.yorunge)
        kart.satir("Seed", self.senaryo_seed)
        kart.satir(None, self.senaryo_baslat, self.senaryo_durdur)
        kart.satir(None, self.senaryo_durumu)
        return kart

    def _komut_dugmesi(self, yazi: str, ad: str, komut: p.Komut) -> QPushButton:
        return _dugme(yazi, lambda: self.komut_istendi.emit(ad, komut))

    def _enjekte_et(self, metin: str) -> None:
        self.komut_istendi.emit(metin, p.hata_enjekte_et(metin))

    def _bit_hatasi_baslat(self) -> None:
        hedef = f"{self.bit_turu.currentData()} {self.bolge.currentData()}"
        self._enjekte_et(f"{hedef} {self.oran.value()} {self.bit_seed.value()}")

    def _bit_hatasi_durdur(self) -> None:
        # Seçili olmayan bir tür de başlatılmış olabilir; hepsi durdurulur.
        for tur in ("seu", "mbu"):
            for bolge in ("ecc", "tmr"):
                self._enjekte_et(f"{tur} {bolge} 0")

    def _gorev_hatasi_ver(self) -> None:
        _, komut, kopyali = GOREV_HATALARI[self.gorev_hatasi.currentIndex()]
        self._enjekte_et(f"{komut} {self.kopya.currentText()}" if kopyali else komut)

    def _senaryoyu_baslat(self) -> None:
        self._yorunge_sayisi = self.yorunge.value()
        self._senaryo_suruyor(True)
        self.senaryo_durumu.setText("Başlıyor")
        self._kaydet(f"Senaryo: başladı, seed {self.senaryo_seed.value()}")
        self.senaryo_istendi.emit(self._yorunge_sayisi, self.senaryo_seed.value())

    def _senaryo_suruyor(self, suruyor: bool) -> None:
        self.senaryo_baslat.setEnabled(not suruyor)
        self.senaryo_durdur.setEnabled(suruyor)

    def _kaydet(self, metin: str) -> None:
        self.kayitlar.insertItem(0, f"{time.strftime('%H:%M:%S')}  {metin}")
        self.kayitlar.takeItem(EN_COK_KAYIT)


def _dugme(yazi: str, basilinca) -> QPushButton:
    dugme = QPushButton(yazi)
    dugme.clicked.connect(lambda: basilinca())  # clicked'in taşıdığı bool atılır.
    return dugme


def _sayi_kutusu(en_az: int, en_cok: int, deger: int) -> QSpinBox:
    kutu = QSpinBox()
    kutu.setButtonSymbols(QSpinBox.ButtonSymbols.NoButtons)  # Değer yazılır; küçük oklar köşeli görünümde bozuluyor.
    kutu.setRange(en_az, en_cok)
    kutu.setValue(deger)
    return kutu


def _evre(saniye: float) -> str:
    evreler = ["Gölge" if GOLGE.icinde(saniye) else "Güneş"]
    evreler += [ad for evre, ad in ((SAA, "SAA geçişi"), (PENCERE, "görüş penceresi")) if evre.icinde(saniye)]
    return ", ".join(evreler)
