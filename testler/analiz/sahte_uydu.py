"""D4 ve D8 deneylerinin sahte kartı: seri porta kartla aynı biçimde log ve paket yazar. Saati sanaldır.

Batarya ve mod kuralı kartınkinin sadeleştirilmiş halidir. Bozuk davranış parametrelerle seçilir.
"""

import struct

from araclar.yer_istasyonu.cekirdek.muhur import UYDU_KIMLIGI, YER_KIMLIGI, Muhur
from araclar.yer_istasyonu.cekirdek.paket import Paket, PaketTuru, cerceve_coz, cerceve_yap

ANAHTAR = bytes(range(16))
TUR_MS = 500
MODLAR = ("NORMAL", "DUSUK_GUC", "GUVENLI")
KAPASITE_UJ = 1_800_000
PANEL_UW = 100_000


class SahteUydu:
    BEKLEME_S = 0.05

    def __init__(self, akim_ua=6000, histerezis=100, maskeler=True, kurtarir=True, kayip_tur=(), suclu=None):
        self._akim_ua = akim_ua
        self._histerezis = histerezis  # 0: eşikler aynı, mod titrer.
        self._maskeler = maskeler
        self._kurtarir = kurtarir
        self._kayip_tur = kayip_tur  # Log'a yazılmayan turlar.
        self._suclu = suclu  # Kurtarma satırında yanlış görev adı.
        self._ms = 0
        self._cikan = bytearray()
        self._muhur = Muhur(ANAHTAR, UYDU_KIMLIGI, YER_KIMLIGI)
        self._sayac = 1 << 32
        self._tur = 0
        self._mod = 0
        self._sinir = 0
        self._guneste = True
        self._yuk_acik = True
        self._enerji = KAPASITE_UJ
        self._akimlar = (akim_ua,) * 3
        self._bozuk: dict[int, tuple[str, int]] = {}  # kopya -> (hata, başlangıç)
        self.enjeksiyonlar: list[tuple[float, str]] = []

    def saat(self) -> float:
        return self._ms / 1000

    @property
    def in_waiting(self) -> int:
        return len(self._cikan)

    def read(self, size: int) -> bytes:
        if not self._cikan:
            self._ilerlet(int(self.BEKLEME_S * 1000))
        veri = bytes(self._cikan[:size]) if self._cikan else b""
        del self._cikan[:size]
        return veri

    def write(self, veri: bytes) -> int:
        komut = self._muhur.ac(cerceve_coz(veri[1:-1]))
        self._uygula(Paket(komut.tur, komut.sayac, komut.yuk[4:]))  # Baştaki dönem denetlenmez.
        self._paket(PaketTuru.CEVAP, struct.pack("<QBB", komut.sayac, komut.tur, 0))
        return len(veri)

    def close(self) -> None:
        pass

    def _uygula(self, komut: Paket) -> None:
        match komut.tur:
            case PaketTuru.GUNESE_AL:
                self._guneste = bool(komut.yuk[0])
            case PaketTuru.MOD_SINIRLA:
                self._sinir = komut.yuk[0]
            case PaketTuru.FAYDALI_YUKU_AC:
                self._yuk_acik = bool(komut.yuk[0])
            case PaketTuru.HATA_ENJEKTE_ET:
                metin = komut.yuk.decode()
                self.enjeksiyonlar.append((self.saat(), metin))
                _, hata, kopya = metin.split()
                self._bozuk[int(kopya) - 1] = (hata, -1)

    def _ilerlet(self, sure_ms: int) -> None:
        for _ in range(sure_ms // 50):
            self._ms += 50
            self._kopyalari_kurtar()
            if self._ms % TUR_MS == 0:
                self._oyla()
            if self._ms % 1000 == 250:
                self._durum_gonder()

    def _kopyalari_kurtar(self) -> None:
        sureler = {"durum": 2100, "kopya": 1600}
        for kopya, (hata, bas) in list(self._bozuk.items()):
            if self._kurtarir and bas >= 0 and hata in sureler and self._ms - bas >= sureler[hata]:
                del self._bozuk[kopya]
                ad = self._suclu or f"Guc{kopya + 1}"
                self._yaz(f"[denetim] {ad} gorevi yeniden baslatildi, sessizlik 1600 ms, deneme 1, zaman {self._ms} ms")

    def _oyla(self) -> None:
        self._tur += 1
        self._akimlar = (
            self._akim_ua,
            self._akim_ua if self._mod == 0 else 0,
            self._akim_ua if self._mod < 2 and self._yuk_acik else 0,
        )
        net_uw = (PANEL_UW if self._guneste else 0) - sum(self._akimlar) * 3300 // 1000
        self._enerji = min(max(self._enerji + net_uw * TUR_MS // 1000, 0), KAPASITE_UJ)
        dogru = max(self._mod_sec(self._doluluk()), self._sinir)
        oylar = [str(dogru)] * 3
        for kopya, (hata, bas) in list(self._bozuk.items()):
            if bas < 0:
                self._bozuk[kopya] = (hata, self._ms)
                ne = {"girdi": f"Guc{kopya + 1} girdisi bozuldu", "durum": f"Guc{kopya + 1} durumu bozuldu"}
                self._yaz(f"[enjektor] {ne.get(hata, 'dongu basladi')}, zaman {self._ms} ms")
                if hata == "kopya":
                    continue  # Kopya bu turun oyunu verdikten sonra kilitlenir.
            oylar[kopya] = "-" if hata == "kopya" else "2"
            if hata == "girdi":
                del self._bozuk[kopya]
        uyusmazlik = len(set(oylar)) > 1
        self._mod = 2 if uyusmazlik and not self._maskeler else dogru
        if self._tur not in self._kayip_tur:
            ek = ", UYUSMAZLIK maskelendi" if uyusmazlik else ""
            self._yaz(
                f"[oylama] tur {self._tur}, oylar {' '.join(oylar)}, karar {MODLAR[self._mod]}{ek},"
                f" zaman {self._ms} ms"
            )

    def _mod_sec(self, doluluk: int) -> int:
        if doluluk < 200:
            return 2
        if self._mod == 0:
            return 1 if doluluk < 400 else 0
        if self._mod == 1:
            return 0 if doluluk >= 400 + self._histerezis else 1
        return 1 if doluluk >= 200 + self._histerezis else 2

    def _doluluk(self) -> int:
        return self._enerji * 1000 // KAPASITE_UJ

    def _durum_gonder(self) -> None:
        bayraklar = int(self._guneste) | (2 if self._yuk_acik and self._mod < 2 else 0)
        kanallar = [deger for akim in self._akimlar for deger in (3300, akim)]
        self._paket(
            PaketTuru.DURUM,
            struct.pack("<IBBHBIII6i", self._ms, self._mod, bayraklar, self._doluluk(), 0, 0, 0, 0, *kanallar),
        )

    def _paket(self, tur: int, yuk: bytes) -> None:
        self._sayac += 1
        self._cikan += cerceve_yap(self._muhur.muhurle(Paket(tur, self._sayac, yuk)))

    def _yaz(self, metin: str) -> None:
        self._cikan += metin.encode() + b"\r\n"
