"""Karttan gelen bayt akışını paketlere ve log satırlarına ayırır.

İkisi aynı seri porttan gelir. Log'da sıfır bayt bulunmaz; sıfır her zaman çerçeve sınırıdır (K-031).
"""

from araclar.yer_istasyonu.cekirdek.paket import EN_UZUN_KODLU, SifreliPaket, cerceve_coz


class AkisAyirici:
    def __init__(self) -> None:
        self.bozuk_cerceve = 0
        self._cerceve: bytearray | None = None  # None: çerçevenin dışındayız.
        self._satir = bytearray()

    @property
    def cerceve_icinde(self) -> bool:
        return self._cerceve is not None

    def ekle(self, baytlar: bytes) -> list[SifreliPaket | str]:
        """Tamamlanan paketleri ve log satırlarını geliş sırasıyla döndürür."""
        olaylar: list[SifreliPaket | str] = []
        for bayt in baytlar:
            if bayt == 0:
                self._sinir(olaylar)
            elif self._cerceve is None:
                self._metin(bytes([bayt]), olaylar)
            else:
                self._cerceve.append(bayt)
                if len(self._cerceve) > EN_UZUN_KODLU:
                    self._birak(olaylar)
        return olaylar

    def hat_sustu(self) -> list[SifreliPaket | str]:
        """Bir çerçeve sürerken hat sustuğunda çağrılır: kart gönderimin ortasında resetlenmiş olabilir.

        Bırakılmasaydı açılış satırları, sonraki paket gelene kadar çerçevenin devamı sanılırdı.
        """
        olaylar: list[SifreliPaket | str] = []
        if self._cerceve:
            self._birak(olaylar)
        self._cerceve = None
        return olaylar

    def _sinir(self, olaylar: list[SifreliPaket | str]) -> None:
        if self._cerceve is None and not _log_mu(self._satir):
            self._satir.clear()  # Yayının ortasında bağlandık: bunlar yarım bir çerçevenin baytları.
        kodlu, self._cerceve = self._cerceve, bytearray()
        if not kodlu:
            return  # İlk sınır veya arka arkaya iki sınır: birinin sonu, ötekinin başı.
        if (paket := cerceve_coz(bytes(kodlu))) is not None:
            olaylar.append(paket)
            self._cerceve = None
        elif _log_mu(kodlu):
            # Yayının ortasında bağlandık ve bir çerçevenin sonunu baş sandık; aradaki log'du.
            self._metin(kodlu, olaylar)
        else:
            self.bozuk_cerceve += 1

    def _birak(self, olaylar: list[SifreliPaket | str]) -> None:
        """Çerçeve olamayacak kadar uzun veya yarım kalmış parça. İçinde satır varsa log olarak kurtarılır."""
        parca, self._cerceve = self._cerceve, None
        if not _log_mu(parca):
            self.bozuk_cerceve += 1
        if len(parca) > EN_UZUN_KODLU or b"\n" in parca:
            self._metin(parca, olaylar)

    def _metin(self, baytlar: bytes, olaylar: list[SifreliPaket | str]) -> None:
        self._satir += baytlar
        while (son := self._satir.find(b"\n")) >= 0:
            # Reset anında yarım kalan baytlar bozuk olabilir; okuyan taraf onlar yüzünden durmasın.
            satir = self._satir[:son].decode("ascii", errors="replace").strip()
            del self._satir[: son + 1]
            if satir:
                olaylar.append(satir)


def _log_mu(baytlar: bytes) -> bool:
    return all(0x20 <= bayt <= 0x7E or bayt in b"\r\n" for bayt in baytlar)
