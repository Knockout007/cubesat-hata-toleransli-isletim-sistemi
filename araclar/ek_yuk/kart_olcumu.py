"""Ölçüm derlemesinin seri porta yazdığı D6 sonuçlarını okur: işlem süreleri, görev başına işlemci ve akım.

Kart her 30 saniyede bütün sonuçları baştan yazar (olcum_task.hpp). Yarısı görülen rapor kullanılmaz.
"""

import re
from collections.abc import Callable
from dataclasses import dataclass, field

from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import LogSatiri, YerIstasyonu

RAPOR_BEKLEME_S = 90.0  # Açılış, işlem ölçümü ve iki pencere.
BOSTA = "IDLE"
MCU_KANALI = 2  # Akım ölçülürken JP6, faydalı yük LED'inin yerine bağlanır (K-043).
ISLEMLER = ("bos", "tmr_yaz", "tmr_oku", "ecc_kodla", "ecc_coz", "ecc_tara", "aes_sifrele", "aes_coz")
EN_COK_SURE_FARKI = 0.02

BASLIK = re.compile(r"\[olcum\] tmr (\d), ecc (\d), watchdog (\d), saat (\d+) Hz, bolge (\d+) kelime")
CEVRIM = re.compile(r"\[cevrim\] (\w+) adet (\d+), ortalama ([\d.]+), std ([\d.]+), en az (\d+), en cok (\d+)")
PENCERE = re.compile(r"\[yuk\] pencere (\d+) us, task (\d+)")
YUK = re.compile(r"\[yuk\] (\w+) (\d+) us")


class OlcumHatasi(Exception):
    """Karttan ölçüm alınamadı."""


@dataclass(frozen=True)
class Derleme:
    tmr: int
    ecc: int
    watchdog: int
    saat_hz: int
    bolge_kelime: int

    @property
    def ad(self) -> str:
        match (self.tmr, self.ecc, self.watchdog):
            case (1, 1, 1):
                return "korumali"
            case (0, 0, 0):
                return "korumasiz"
        raise OlcumHatasi("kartta korumaların yalnızca bir kısmı açık")


@dataclass(frozen=True)
class Cevrim:
    islem: str
    adet: int
    ortalama: float
    std: float
    en_az: int
    en_cok: int


@dataclass(frozen=True)
class TaskYuku:
    pencere: int
    task: str
    sure_us: int
    pencere_us: int


@dataclass(frozen=True)
class AkimOrnegi:
    zaman_ms: int
    akim_ua: int


@dataclass
class Rapor:
    """Kartın bir pencere sonunda yazdıkları."""

    derleme: Derleme
    cevrimler: list[Cevrim] = field(default_factory=list)
    pencere_us: int = 0
    task_sayisi: int = 0
    sureler: dict[str, int] = field(default_factory=dict)

    def ekle(self, metin: str) -> None:
        if m := CEVRIM.search(metin):
            self.cevrimler.append(Cevrim(m[1], int(m[2]), float(m[3]), float(m[4]), int(m[5]), int(m[6])))
        elif m := PENCERE.search(metin):
            self.pencere_us, self.task_sayisi = int(m[1]), int(m[2])
        elif m := YUK.search(metin):
            self.sureler[m[1]] = int(m[2])

    @property
    def tamam(self) -> bool:
        return self.task_sayisi > 0 and len(self.sureler) == self.task_sayisi

    def denetle(self) -> None:
        if tuple(cevrim.islem for cevrim in self.cevrimler) != ISLEMLER:
            raise OlcumHatasi("raporda eksik işlem var")
        # Bütün görevlerin süreleri pencereyi doldurmalı; doldurmuyorsa bir görev sayılmamıştır.
        if abs(sum(self.sureler.values()) - self.pencere_us) > EN_COK_SURE_FARKI * self.pencere_us:
            raise OlcumHatasi("görev sürelerinin toplamı pencereye eşit değil")


@dataclass(frozen=True)
class KartOlcumu:
    derleme: Derleme
    cevrimler: list[Cevrim]
    yukler: list[TaskYuku]


def olc(istasyon: YerIstasyonu, pencere_sayisi: int, bildir: Callable[[str], None] = lambda _: None) -> KartOlcumu:
    raporlar: list[Rapor] = []
    while len(raporlar) < pencere_sayisi:
        rapor = _rapor_bekle(istasyon)
        if raporlar and rapor.derleme != raporlar[0].derleme:
            raise OlcumHatasi("ölçüm sırasında karttaki program değişti")
        raporlar.append(rapor)
        bildir(f"pencere {len(raporlar)}/{pencere_sayisi}, işlemci yükü %{100 * yuk(rapor):.2f}")
    yukler = [
        TaskYuku(no, task, sure, rapor.pencere_us)
        for no, rapor in enumerate(raporlar, start=1)
        for task, sure in rapor.sureler.items()
    ]
    return KartOlcumu(raporlar[0].derleme, raporlar[0].cevrimler, yukler)


def yuk(rapor: Rapor) -> float:
    return 1 - rapor.sureler[BOSTA] / rapor.pencere_us


def akim_olc(istasyon: YerIstasyonu, sure_s: float) -> tuple[Derleme, list[AkimOrnegi]]:
    """Derlemeyi rapordan öğrenir, sonra kartın durum paketlerindeki akımı toplar."""
    derleme = _rapor_bekle(istasyon).derleme
    ornekler = []
    bitis = istasyon.an() + sure_s
    while (olay := istasyon.sonraki(bitis)) is not None and olay.an < bitis:
        if isinstance(durum := olay.icerik, p.Durum) and durum.olcum_sonucu == p.Sonuc.BASARILI:
            ornekler.append(AkimOrnegi(durum.zaman_ms, durum.kanallar[MCU_KANALI].akim_ua))
    if len(ornekler) < 2:
        raise OlcumHatasi("akım okunamadı; uydu.key karttakiyle aynı mı, INA3221 bağlı mı?")
    return derleme, ornekler


def _rapor_bekle(istasyon: YerIstasyonu) -> Rapor:
    bitis = istasyon.an() + RAPOR_BEKLEME_S
    rapor: Rapor | None = None
    while (olay := istasyon.sonraki(bitis)) is not None and olay.an < bitis:
        if not isinstance(olay.icerik, LogSatiri):
            continue
        if m := BASLIK.search(olay.icerik.metin):
            rapor = Rapor(Derleme(*map(int, m.groups())))  # Önceki yarım kaldıysa bırakılır.
        elif rapor:
            rapor.ekle(olay.icerik.metin)
            if rapor.tamam:
                rapor.denetle()
                return rapor
    raise OlcumHatasi("karttan ölçüm raporu gelmedi; stm32-olcum-... ön ayarıyla derlenen program yüklü mü?")
