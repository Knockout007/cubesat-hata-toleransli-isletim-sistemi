"""Faz 7 testi ve demo provası: sunum akışını gerçek pencerede, düğmelere basarak baştan sona oynatır.

Proje kökünden: python -m testler.entegrasyon.faz7_arayuz [--sahte]
Kartta hata enjeksiyonlu program yüklü ve sensörler bağlı olmalıdır; --sahte kart yerine sahte uyduyu kullanır.
Yaklaşık iki dakika sürer ve ölçüm dosyası yazmaz.
"""

import argparse
import sys
import time
from collections.abc import Callable
from dataclasses import dataclass

from PySide6.QtCore import QObject, QTimer
from PySide6.QtWidgets import QPushButton, QWidget

from araclar.yer_istasyonu.cekirdek import anahtar, seri_hat
from araclar.yer_istasyonu.gorunum.hata_paneli import SayacKarti
from araclar.yer_istasyonu.gorunum.pencere import AnaPencere
from araclar.yer_istasyonu.gorunum.uygulama import calistir
from testler.analiz.sahte_uydu import ANAHTAR
from testler.yer_istasyonu.sahte_arayuz import GercekZamanliUydu

BAKMA_ARALIGI_MS = 200
IZLEME_S = 1.5  # Adımlar arasında izleyicinin sonucu görmesi için.


@dataclass(frozen=True)
class Adim:
    """basla düğmelere basar, oldu_mu ekranda görünen sonuca bakar."""

    ad: str
    sayfa: str
    basla: Callable[[], None]
    oldu_mu: Callable[[], bool]
    sure_s: float


class Prova(QObject):
    """Adımları sırayla oynatır; biri süresinde olmazsa durur ve pencereyi kapatır."""

    def __init__(self, pencere: AnaPencere):
        super().__init__(pencere)
        self.gecti = False
        self._pencere = pencere
        self._onceki: dict[SayacKarti, int] = {}  # Adım başlarken ekrandaki sayaçlar.
        self._adimlar = iter(self._akis())
        self._zamanlayici = QTimer(self)
        self._zamanlayici.timeout.connect(self._bak)
        self._siradaki()
        self._zamanlayici.start(BAKMA_ARALIGI_MS)

    def _akis(self) -> list[Adim]:
        pencere, komutlar = self._pencere, self._pencere.komutlar
        hatalar, guvenlik = pencere.hatalar, pencere.guvenlik
        mod = pencere.serit.mod.deger

        def gorev_hatasi(ad: str, kopya: str = "1") -> Callable[[], None]:
            def ver() -> None:
                self._sayaclari_tut(hatalar.watchdog, hatalar.reset)
                komutlar.gorev_hatasi.setCurrentText(ad)
                komutlar.kopya.setCurrentText(kopya)
                self._bas(komutlar, "Enjekte et")

            return ver

        def bellek_artti() -> bool:
            return self._artti(hatalar.ecc) and self._artti(hatalar.tmr)

        def denendi(yazi: str) -> bool:
            liste = guvenlik.kayitlar.liste
            return liste.count() > 0 and liste.item(0).text().endswith(yazi)

        return [
            Adim("Bağlantı ve telemetri", "Telemetri", lambda: None, self._telemetri_akiyor, 10),
            Adim("Güvenli mod komutu", "Komutlar", lambda: self._bas(komutlar, "Güvenli"),
                 lambda: mod.text() == "GÜVENLİ MOD", 5),
            Adim("Mod sınırının kaldırılması", "Komutlar", lambda: self._bas(komutlar, "Normal"),
                 lambda: mod.text() not in ("GÜVENLİ MOD", "VERİ YOK"), 5),
            Adim("Yörünge senaryosunun başlaması", "Komutlar", komutlar.senaryo_baslat.click,
                 lambda: komutlar.senaryo_durumu.text().startswith("Yörünge 1/"), 10),
            Adim("Bellek hatalarının düzeltilmesi", "Hata Toleransı",
                 lambda: self._sayaclari_tut(hatalar.ecc, hatalar.tmr), bellek_artti, 30),
            Adim("Kilitlenen kopyanın kurtarılması", "Hata Toleransı",
                 gorev_hatasi("Güç kopyası: kilitlenir", "2"), lambda: self._artti(hatalar.watchdog), 10),
            Adim("HardFault'tan sonra açılış", "Hata Toleransı", gorev_hatasi("İşlemci: HardFault"),
                 lambda: self._artti(hatalar.reset) and mod.text() != "VERİ YOK", 20),
            Adim("Korumanın resetten sonra sürmesi", "Hata Toleransı",
                 lambda: self._sayaclari_tut(hatalar.ecc, hatalar.tmr), bellek_artti, 30),
            Adim("Değiştirilmiş komutun reddi", "Güvenlik", lambda: self._bas(guvenlik, "Karta gönder"),
                 lambda: denendi("Karta giden komut: reddedildi"), 10),
            Adim("Değiştirilmiş telemetrinin reddi", "Güvenlik", lambda: self._bas(guvenlik, "Yer istasyonuna gönder"),
                 lambda: denendi("Karttan gelen telemetri: reddedildi"), 10),
            Adim("Senaryonun tamamlanması", "Komutlar", lambda: None,
                 lambda: komutlar.senaryo_durumu.text() == "Tamamlandı", 100),
        ]

    def _siradaki(self) -> None:
        self._adim = next(self._adimlar, None)
        if self._adim is None:
            self.gecti = True
            self._bitir()
            return
        self._bas(self._pencere.menu, self._adim.sayfa)
        self._adim.basla()
        self._basladi = time.monotonic()
        self._oldu: float | None = None

    def _bak(self) -> None:
        simdi = time.monotonic()
        if self._oldu is not None:
            if simdi - self._oldu >= IZLEME_S:
                self._siradaki()
        elif self._adim.oldu_mu():
            self._oldu = simdi
            print(f"{simdi - self._basladi:>6.1f} s  tamam  {self._adim.ad}", flush=True)
        elif simdi - self._basladi > self._adim.sure_s:
            print(f"{simdi - self._basladi:>6.1f} s  OLMADI {self._adim.ad}", flush=True)
            self._bitir()

    def _bitir(self) -> None:
        self._zamanlayici.stop()
        self._pencere.close()

    def _telemetri_akiyor(self) -> bool:
        cizgiler = [cizgi for kart in self._pencere.grafikler.kartlar for cizgi in kart.eksen.get_lines()[:1]]
        return self._pencere.serit.mod.deger.text() != "VERİ YOK" and all(len(c.get_xdata()) >= 3 for c in cizgiler)

    def _sayaclari_tut(self, *kartlar: SayacKarti) -> None:
        self._onceki = {kart: _sayi(kart) for kart in kartlar}

    def _artti(self, kart: SayacKarti) -> bool:
        return _sayi(kart) > self._onceki[kart]

    def _bas(self, yer: QWidget, yazi: str) -> None:
        next(dugme for dugme in yer.findChildren(QPushButton) if dugme.text() == yazi).click()


def _sayi(kart: SayacKarti) -> int:
    metin = kart.deger.text()
    return int(metin) if metin.isdigit() else 0


def main() -> int:
    secenekler = argparse.ArgumentParser(description="Faz 7 testi ve demo provası")
    secenekler.add_argument("--sahte", action="store_true", help="kart yerine sahte uydu")
    secenekler.add_argument("--port", help="ör. COM5; verilmezse ST-LINK portu aranır")
    girdi = secenekler.parse_args()
    if girdi.sahte:
        hat, ortak_anahtar, baglanti = GercekZamanliUydu(), ANAHTAR, "sahte uydu"
    else:
        ortak_anahtar = anahtar.oku()
        hat, baglanti = seri_hat.ac(girdi.port), girdi.port or "ST-LINK"

    provalar: list[Prova] = []
    calistir(hat, ortak_anahtar, baglanti, acilinca=lambda pencere: provalar.append(Prova(pencere)))
    gecti = provalar[0].gecti
    print("GEÇTİ" if gecti else "KALDI")
    return 0 if gecti else 1


if __name__ == "__main__":
    sys.exit(main())
