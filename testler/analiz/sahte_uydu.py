"""Deneylerin ve arayüz denemesinin sahte kartı: seri porta kartla aynı biçimde log ve paket yazar. Saati sanaldır.

Batarya ve mod kuralı kartınkinin sadeleştirilmiş halidir. Bozuk davranış parametrelerle seçilir.
"""

import struct

from araclar.yer_istasyonu.cekirdek.muhur import UYDU_KIMLIGI, YER_KIMLIGI, Muhur, RedHatasi
from araclar.yer_istasyonu.cekirdek.paket import Paket, PaketTuru, SifreliPaket, cerceve_coz, cerceve_yap
from araclar.yer_istasyonu.cekirdek.tekrar_penceresi import DONEM_BIT, donem

ANAHTAR = bytes(range(16))
TUR_MS = 500
RESET_MS = 2000
MODLAR = ("NORMAL", "DUSUK_GUC", "GUVENLI")
YUKLER = ("radyo", "isitici", "faydali yuk")
KAPASITE_UJ = 1_800_000
PANEL_UW = 100_000
# Led görevinin kurtarılan hataları ve kartın kurtarmadan önce yazdığı neden.
GOREV_HATALARI = {
    b"hata dongu": None,
    b"hata bloke": None,
    b"hata tasma": "yiginini tasirdi",
    b"hata yaz kod": "korunan bellege eristi, adres 0x08000000, komut 0x08001234",
    b"hata yaz kritik": "korunan bellege eristi, adres 0x20004100, komut 0x08001234",
}
# Görev, kalan ve toplam yığın (bayt). Kalanlar uydurmadır.
YIGINLAR = (
    ("Denetleyici", 1240, 2048),
    ("GucOylayici", 980, 2048),
    ("Guc1", 620, 1024),
    ("Guc2", 620, 1024),
    ("Guc3", 620, 1024),
    ("Haberlesme", 1460, 4096),
    ("FaydaliYuk", 540, 1024),
    ("BellekTarama", 700, 1024),
    ("Led", 600, 1024),
    ("Log", 480, 1024),
)


class SahteUydu:
    BEKLEME_S = 0.05

    def __init__(
        self,
        akim_ua=6000,
        histerezis=100,
        maskeler=True,
        kurtarir=True,
        kayip_tur=(),
        suclu=None,
        zaaf=None,
        reset_ms=None,
        sicaklik_c=None,
        derleme=None,
    ):
        self._akim_ua = akim_ua if isinstance(akim_ua, tuple) else (akim_ua,) * 3  # Açık yüklerin akımı.
        self._histerezis = histerezis  # 0: eşikler aynı, mod titrer.
        self._maskeler = maskeler
        self._kurtarir = kurtarir
        self._kayip_tur = kayip_tur  # Log'a yazılmayan turlar.
        self._suclu = suclu  # Kurtarma satırında yanlış görev adı.
        self._zaaf = zaaf  # Kabul ettiği saldırı: "etiket", "tekrar" veya "donem".
        self._sonraki_reset = float("inf") if reset_ms is None else reset_ms  # Kart bu anda resetlenir.
        self._sicaklik_c = sicaklik_c  # Saniyeyi sıcaklığa çeviren fonksiyon. None: ölçüm paketi göndermez.
        self._derleme = derleme  # Hakem satırındaki dört rakam. None: hakem ve tarama satırı yazılmaz.
        self._ms = 0
        self._acilis_ms = 0
        self._sdc = self._duzeltilen = self._maske = 0
        self.toplam_hata = 0
        self._cikan = bytearray()
        self._muhur = Muhur(ANAHTAR, UYDU_KIMLIGI, YER_KIMLIGI)
        self._sayac = 1 << DONEM_BIT
        self._son_komut = 0
        self._reddedilen = 0
        self._reset_bitisi: int | None = None  # Bu ana kadar kart kapalı.
        self._tur = 0
        self._mod = 0
        self._sinir = 0
        self._guneste = True
        self._yuk_acik = True
        self._enerji = KAPASITE_UJ
        self._akimlar = self._akim_ua
        self._bozuk: dict[int, tuple[str, int]] = {}  # kopya -> (hata, başlangıç)
        self._radyasyon: dict[tuple[str, str], list] = {}  # (tür, bölge) -> [oran, birikim, sıra]
        self._latch_up: set[int] = set()
        self._kesik: dict[int, int] = {}  # yük -> yeniden açılacağı an
        self._yuk_olaylari = [[0, 0, 0] for _ in YUKLER]  # kesik, olay sayısı, son akım
        self._yuk_degisti = False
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
        if self._reset_bitisi is not None:
            return len(veri)  # Kart kapalıyken gelen komut kaybolur.
        if (komut := self._komutu_ac(cerceve_coz(veri[1:-1]))) is None:
            self._reddedilen += 1
        else:
            self._uygula(komut)
            self._paket(PaketTuru.CEVAP, struct.pack("<QBB", komut.sayac, komut.tur, 0))
        return len(veri)

    def close(self) -> None:
        pass

    def _komutu_ac(self, sifreli: SifreliPaket) -> Paket | None:
        try:
            komut = self._muhur.ac(sifreli)
        except RedHatasi:
            return Paket(PaketTuru.GUNESE_AL, sifreli.sayac, b"\0") if self._zaaf == "etiket" else None
        if komut.sayac <= self._son_komut and self._zaaf != "tekrar":
            return None
        if int.from_bytes(komut.yuk[:4], "little") != donem(self._sayac) and self._zaaf != "donem":
            return None
        self._son_komut = komut.sayac
        return Paket(komut.tur, komut.sayac, komut.yuk[4:])

    def _uygula(self, komut: Paket) -> None:
        match komut.tur:
            case PaketTuru.DURUM_ISTE:
                self._durum_gonder()
            case PaketTuru.HATA_ENJEKTE_ET if komut.yuk in (b"hata hardfault", b"hata denetleyici"):
                self._reset_bitisi = self._ms + RESET_MS
            case PaketTuru.HATA_ENJEKTE_ET if komut.yuk in GOREV_HATALARI:
                if (neden := GOREV_HATALARI[komut.yuk]) is not None:
                    self._yaz(f"[denetim] Led {neden}")
                self._yaz(f"[denetim] Led gorevi yeniden baslatildi, sessizlik 1600 ms, deneme 1, zaman {self._ms} ms")
            case PaketTuru.HATA_ENJEKTE_ET if komut.yuk.startswith(b"hata akim "):
                self._latch_up.add(int(komut.yuk[-1:]) - 1)
            case PaketTuru.HATA_ENJEKTE_ET if komut.yuk[:3] in (b"seu", b"mbu"):
                self._radyasyonu_ayarla(komut.yuk.decode())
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

    def _radyasyonu_ayarla(self, metin: str) -> None:
        self.enjeksiyonlar.append((self.saat(), metin))
        tur, bolge, oran, *seed = metin.split()
        if seed:
            self._radyasyon[tur, bolge] = [int(oran), 0.0, 0]
        else:
            self._radyasyon.setdefault((tur, bolge), [0, 0.0, 0])[0] = int(oran)

    def _radyasyon_ver(self) -> None:
        """Karttaki rastgele aralıkların yerine eşit aralıklı hatalar yazar."""
        for (tur, bolge), akis in self._radyasyon.items():
            akis[1] += akis[0] * 50 / 60_000
            while akis[1] >= 1:
                akis[1] -= 1
                akis[2] += 1
                self._yaz(f"[{tur}] {bolge} no {akis[2]}, kelime 1, bit 2, zaman {self._ms} ms")
                if self._derleme is not None:
                    self._hatayi_say(bolge)

    def _hatayi_say(self, bolge: str) -> None:
        """Her ECC hatasını korumalıda düzeltilmiş, korumasızda sessiz sayar. Her TMR hatası maskelenir."""
        self.toplam_hata += 1
        if bolge == "tmr":
            self._maske += 1
        elif self._derleme.startswith("0"):
            self._sdc += 1
        else:
            self._duzeltilen += 1
            self._yaz(f"[tarama] duzeltilen {self._duzeltilen}, kayip 0, zaman {self._kart_ms()} ms")

    def _hakem_yaz(self) -> None:
        self._yaz(
            f"[hakem] derleme {self._derleme}, ecc sdc {self._sdc}, tmr sdc 0 maske {self._maske} kayip 0,"
            f" zaman {self._kart_ms()} ms"
        )

    def _kart_ms(self) -> int:
        return self._ms - self._acilis_ms

    def _ilerlet(self, sure_ms: int) -> None:
        for _ in range(sure_ms // 50):
            self._ms += 50
            if self._reset_bitisi is not None and not self._reseti_bitir():
                continue
            if self._ms >= self._sonraki_reset:
                self._sonraki_reset = float("inf")
                self._reset_bitisi = self._ms + RESET_MS
                continue
            self._kopyalari_kurtar()
            self._radyasyon_ver()
            if self._ms % TUR_MS == 0:
                self._oyla()
            if self._ms % 1000 == 250:
                self._durum_gonder()
                self._olcum_gonder()
                self._yigin_gonder()
                self._yuk_korumasi_gonder()
            if self._derleme is not None and self._kart_ms() % 1000 == 500:
                self._hakem_yaz()

    def _reseti_bitir(self) -> bool:
        if self._ms < self._reset_bitisi:
            return False
        self._reset_bitisi = None
        self._sayac = (donem(self._sayac) + 1) << DONEM_BIT
        self._son_komut = self._reddedilen = 0
        self._guneste = True
        self._radyasyon.clear()
        self._kesik.clear()
        self._yuk_olaylari = [[0, 0, 0] for _ in YUKLER]
        self._acilis_ms = self._ms
        self._sdc = self._duzeltilen = self._maske = 0
        self._yaz("merhaba, kup uydu yazilimi basliyor")
        self._yaz("[acilis] neden yazilim, boot 2, hizli reset 1/3, normal mod")
        return True

    def _kopyalari_kurtar(self) -> None:
        sureler = {"durum": 2100, "kopya": 1600}
        for kopya, (hata, bas) in list(self._bozuk.items()):
            if self._kurtarir and bas >= 0 and hata in sureler and self._ms - bas >= sureler[hata]:
                del self._bozuk[kopya]
                ad = self._suclu or f"Guc{kopya + 1}"
                self._yaz(f"[denetim] {ad} gorevi yeniden baslatildi, sessizlik 1600 ms, deneme 1, zaman {self._ms} ms")

    def _yukleri_koru(self) -> None:
        """Karttaki AsiriAkimKorumasi'nın kısası: aşırı akım çeken yük kesilir, iki saniye sonra açılır."""
        for yuk in [yuk for yuk, bitis in self._kesik.items() if self._ms >= bitis]:
            del self._kesik[yuk]
            self._yuk_olaylari[yuk][0] = 0
            self._yuk_degisti = True
            self._yaz(f"[guc] {YUKLER[yuk]} yeniden acildi, zaman {self._ms} ms")
        for yuk in [yuk for yuk in sorted(self._latch_up) if self._akimlar[yuk]]:
            akim = self._akimlar[yuk] + 40_000
            sira = self._yuk_olaylari[yuk][1] + 1
            self._kesik[yuk] = self._ms + 2000
            self._yuk_olaylari[yuk] = [1, sira, akim]
            self._yuk_degisti = True
            self._yaz(f"[guc] {YUKLER[yuk]} asiri akim {akim} uA, yuk kesildi, olay {sira}, zaman {self._ms} ms")
        self._latch_up.clear()

    def _oyla(self) -> None:
        self._tur += 1
        self._yukleri_koru()
        self._akimlar = (
            self._akim_ua[0],
            self._akim_ua[1] if self._mod == 0 else 0,
            self._akim_ua[2] if self._mod < 2 and self._yuk_acik else 0,
        )
        self._akimlar = tuple(0 if yuk in self._kesik else akim for yuk, akim in enumerate(self._akimlar))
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
        guc = (self._ms, self._mod, bayraklar, self._doluluk(), 0)
        self._paket(PaketTuru.DURUM, struct.pack("<IBBHBIII6i", *guc, 0, 0, self._reddedilen, *kanallar))

    def _olcum_gonder(self) -> None:
        if self._sicaklik_c is not None:
            olcum = (self._ms, 0, round(self._sicaklik_c(self.saat()) * 10), 101_325)
            self._paket(PaketTuru.FAYDALI_YUK, struct.pack("<IBii", *olcum))

    def _yigin_gonder(self) -> None:
        ad, kalan, toplam = YIGINLAR[self._ms // 1000 % len(YIGINLAR)]
        self._paket(PaketTuru.YIGIN, struct.pack("<IHH", self._ms, kalan, toplam) + ad.encode())

    def _yuk_korumasi_gonder(self) -> None:
        if self._yuk_degisti:
            alanlar = [alan for yuk in self._yuk_olaylari for alan in yuk]
            self._paket(PaketTuru.YUK_KORUMASI, struct.pack("<I" + 3 * "BIi", self._ms, *alanlar))
            self._yuk_degisti = False

    def _paket(self, tur: int, yuk: bytes) -> None:
        self._sayac += 1
        self._cikan += cerceve_yap(self._muhur.muhurle(Paket(tur, self._sayac, yuk)))

    def _yaz(self, metin: str) -> None:
        self._cikan += metin.encode() + b"\r\n"
