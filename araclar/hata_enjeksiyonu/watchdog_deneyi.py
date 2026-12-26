"""D5: karta hata verir, kurtarmayı log'dan izler ve süreleri ölçer.

Turlar yazılım ve donanım kurtarmasını sırayla dener. Aradaki kart reseti görevin yeniden başlatma hakkını
tazeler (K-019); yoksa her görev denemesinden sonra 15 saniye beklemek gerekirdi.
"""

import random
import re
from collections.abc import Iterator
from dataclasses import dataclass

from araclar.hata_enjeksiyonu.kart import Kart, Satir

YAZILIM = "yazilim"
DONANIM = "donanim"

# Kart programındaki değerler (uygulama.cpp, denetleyici_task.hpp, hata_enjektoru_task.cpp).
ZAMAN_ASIMI_MS = 1500
KALP_ATISI_MS = 500
DENETIM_PERIYODU_MS = 100
LOG_PAYI_MS = 50  # Enjektör, donanım hatasını satırı yazdıktan bu kadar sonra başlatır.

EN_UZUN_ALGILAMA_MS = ZAMAN_ASIMI_MS + KALP_ATISI_MS  # D5 başarı ölçütü.

HAZIRLIK_SURESI_S = 10.0
KURTARMA_SURESI_S = 10.0  # IWDG'nin en yavaş hali 3,8 s (K-020).

BASLADI = re.compile(r"\[enjektor\] (?:\w+ basladi|denetleyici durdu), zaman (\d+) ms")
KURTARILDI = re.compile(r"\[denetim\] Led gorevi yeniden baslatildi, .*zaman (\d+) ms")
LED_BASLADI = re.compile(r"\[led\] basladi, zaman (\d+) ms")
LED_TURU = re.compile(r"\[led\] tur (\d+)")
MERHABA = re.compile(r"merhaba, kup uydu")
ACILIS = re.compile(r"\[acilis\] neden (.+), boot (\d+), hizli reset (\d+)/\d+, (.+)")
SAYAC_SIFIRLANDI = re.compile(r"\[enjektor\] hizli reset sayaci sifirlandi")


@dataclass(frozen=True)
class HataTuru:
    ad: str
    komut: str
    katman: str  # Hatayı hangi watchdog'un yakalaması bekleniyor?


HATALAR = (
    HataTuru("dongu", "hata dongu", YAZILIM),
    HataTuru("hardfault", "hata hardfault", DONANIM),
    HataTuru("bloke", "hata bloke", YAZILIM),
    HataTuru("denetleyici", "hata denetleyici", DONANIM),
)


@dataclass(frozen=True)
class Deneme:
    tur: int
    hata: str
    katman: str
    basarili: bool
    algilama_ms: float | None = None
    hizmet_ms: float | None = None  # Hatanın başlangıcından LED görevinin yeniden çalışmasına kadar.
    reset_nedeni: str = ""
    boot: int | None = None
    aciklama: str = ""


class DenemeHatasi(Exception):
    """Beklenen satır gelmedi veya beklenmeyen bir şey oldu; deneme başarısız sayılır."""


class WatchdogDeneyi:
    def __init__(self, kart: Kart, seed: int):
        self._kart = kart
        self._rastgele = random.Random(seed)

    def yurut(self, tur_sayisi: int) -> Iterator[Deneme]:
        for tur in range(1, tur_sayisi + 1):
            for hata in HATALAR:
                yield self._dene(tur, hata)

    def _dene(self, tur: int, hata: HataTuru) -> Deneme:
        olc = self._yazilimi_olc if hata.katman == YAZILIM else self._donanimi_olc
        try:
            self._hazirla()
            self._kart.gonder(hata.komut)
            basladi, eslesme = self._bekle(BASLADI, KURTARMA_SURESI_S)
            return olc(tur, hata, basladi, int(eslesme[1]))
        except DenemeHatasi as neden:
            return Deneme(tur, hata.ad, hata.katman, basarili=False, aciklama=str(neden))

    def _hazirla(self) -> None:
        """Kartın sağlıklı çalıştığını görür, sonra denetim periyoduna göre rastgele bir ana denk gelir."""
        # Sayaç sıfırlanmazsa üst üste donanım resetleri kartı üçüncüsünde güvenli moda sokar.
        self._kart.gonder("sayac sifirla")
        self._bekle(SAYAC_SIFIRLANDI, HAZIRLIK_SURESI_S)
        for _ in range(2):
            self._bekle(LED_TURU, HAZIRLIK_SURESI_S)
        self._oyala(self._rastgele.uniform(0.0, KALP_ATISI_MS / 1000))

    def _yazilimi_olc(self, tur: int, hata: HataTuru, _: Satir, baslangic_ms: int) -> Deneme:
        """İki süre de kartın saatiyle ölçülür, seri portun gecikmesi karışmaz."""
        kurtarildi = self._bekle(KURTARILDI, KURTARMA_SURESI_S, yasak=MERHABA)[1]
        led = self._bekle(LED_BASLADI, KURTARMA_SURESI_S, yasak=MERHABA)[1]
        algilama = int(kurtarildi[1]) - baslangic_ms
        yeterince_hizli = algilama <= EN_UZUN_ALGILAMA_MS
        return Deneme(
            tur,
            hata.ad,
            hata.katman,
            basarili=yeterince_hizli,
            algilama_ms=algilama,
            hizmet_ms=int(led[1]) - baslangic_ms,
            aciklama="" if yeterince_hizli else "algılama sınırı aşıldı",
        )

    def _donanimi_olc(self, tur: int, hata: HataTuru, basladi: Satir, _: int) -> Deneme:
        """Kartın saati reset'te sıfırlandığı için süreler bilgisayarda ölçülür (birkaç ms belirsizlik)."""
        baslangic = basladi.an + LOG_PAYI_MS / 1000
        merhaba = self._bekle(MERHABA, KURTARMA_SURESI_S)[0]
        acilis = self._bekle(ACILIS, KURTARMA_SURESI_S)[1]
        neden, boot, mod = acilis[1], int(acilis[2]), acilis[4]
        if mod != "normal mod":
            raise DenemeHatasi(f"kart güvenli modda açıldı, reset nedeni: {neden}")
        led = self._bekle(LED_BASLADI, KURTARMA_SURESI_S)[0]
        dogru_neden = neden == "donanim watchdog'u"
        return Deneme(
            tur,
            hata.ad,
            hata.katman,
            basarili=dogru_neden,
            algilama_ms=round((merhaba.an - baslangic) * 1000, 1),
            hizmet_ms=round((led.an - baslangic) * 1000, 1),
            reset_nedeni=neden,
            boot=boot,
            aciklama="" if dogru_neden else "beklenmeyen reset nedeni",
        )

    def _bekle(
        self, desen: re.Pattern[str], sure_s: float, yasak: re.Pattern[str] | None = None
    ) -> tuple[Satir, re.Match[str]]:
        bitis = self._kart.an() + sure_s
        while (satir := self._kart.satir_oku(bitis)) is not None:
            if yasak is not None and yasak.search(satir.metin):
                raise DenemeHatasi("görev kurtarılamadan kart resetlendi")
            if eslesme := desen.search(satir.metin):
                return satir, eslesme
        raise DenemeHatasi(f"{sure_s:.0f} s içinde beklenen satır gelmedi: {desen.pattern}")

    def _oyala(self, sure_s: float) -> None:
        bitis = self._kart.an() + sure_s
        while self._kart.satir_oku(bitis) is not None:
            pass
