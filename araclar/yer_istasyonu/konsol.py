"""Yer istasyonu konsolu: canlı telemetriyi terminale basar, yazılan komutları karta gönderir.

Proje kökünden: python -m araclar.yer_istasyonu.konsol [--port COM5] [--log]
Portu aynı anda tek program açabilir; başka bir seri terminal açık olmamalıdır.
"""

import argparse
import queue
import sys
import threading
from collections.abc import Callable

from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek import anahtar, seri_hat
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import (
    Anlasilmayan,
    LogSatiri,
    Olay,
    Reddedilen,
    YerIstasyonu,
)

YUK_ADLARI = ("radyo", "ısıtıcı", "faydalı yük")
YIGIN_UYARI_ORANI = 0.1  # Yığınının bu kadarı bile boş kalmayan görev taşmaya yakındır.

YARDIM = """Komutlar:
  durum                      durum paketini hemen iste
  mod normal|dusuk|guvenli   güç modunu sınırla (normal: sınırı kaldır)
  yuk ac|kapa                faydalı yükü aç veya kapat
  gunes | golge              yörünge senaryosu: uydu güneşte veya gölgede
  hata ... | sayac sifirla   hata enjektörü, ör. "hata girdi 1"
  seu|mbu ecc|tmr ORAN [SEED]  belleğe dakikada ORAN bit hatası (0 durdurur)
  yardim | cik"""

KOMUTLAR: dict[str, p.Komut] = {
    "durum": p.durum_iste(),
    "mod normal": p.mod_sinirla(p.GucModu.NORMAL),
    "mod dusuk": p.mod_sinirla(p.GucModu.DUSUK_GUC),
    "mod guvenli": p.mod_sinirla(p.GucModu.GUVENLI),
    "yuk ac": p.faydali_yuku_ac(True),
    "yuk kapa": p.faydali_yuku_ac(False),
    "gunes": p.gunese_al(True),
    "golge": p.gunese_al(False),
    "sayac sifirla": p.hata_enjekte_et("sayac sifirla"),
}


def komutu_coz(satir: str) -> p.Komut:
    """Tanınmayan komutta ValueError."""
    satir = " ".join(satir.split())
    if satir in KOMUTLAR:
        return KOMUTLAR[satir]
    if satir.startswith(("hata ", "seu ", "mbu ")):
        return p.hata_enjekte_et(satir)
    raise ValueError(f"bilinmeyen komut: {satir} (yardim yaz)")


def olayi_yaz(olay: Olay, hepsi: bool = False) -> str | None:
    """Olayın ekrandaki satırı. hepsi False ise sürekli tekrarlayan log satırlarında ve bol yığını kalan görevlerde None."""
    match olay.icerik:
        case p.Durum() as durum:
            return _durumu_yaz(durum)
        case p.FaydaliYukOlcumu() as olcum:
            if olcum.sonuc != p.Sonuc.BASARILI:
                return f"{_saniye(olcum.zaman_ms)} ÖLÇÜM   sensör okunamadı: {olcum.sonuc.name}"
            hpa = _ondalik(olcum.basinc_pa / 100, 2)
            return f"{_saniye(olcum.zaman_ms)} ÖLÇÜM   {_ondalik(olcum.sicaklik_c)} °C, {hpa} hPa"
        case p.Cevap() as cevap:
            return f"{'':>10} CEVAP   {_tur_adi(cevap.komut_turu)}: {cevap.sonuc.name}"
        case p.YiginDurumu() as yigin:
            if not hepsi and yigin.kalan_bayt >= yigin.toplam_bayt * YIGIN_UYARI_ORANI:
                return None
            return f"{_saniye(yigin.zaman_ms)} YIĞIN   {yigin.gorev}: {yigin.kalan_bayt} / {yigin.toplam_bayt} bayt boş"
        case p.YukKorumasi() as koruma:
            return f"{_saniye(koruma.zaman_ms)} AKIM    {_yukleri_yaz(koruma)}"
        case Anlasilmayan(neden):
            return f"{'':>10} PAKET   anlaşılamadı: {neden}"
        case Reddedilen(neden):
            return f"{'':>10} RED     {neden}"
        case LogSatiri(metin):
            return f"{'':>10} log     {metin}" if hepsi or _onemli_mi(metin) else None


def _durumu_yaz(durum: p.Durum) -> str:
    if durum.olcum_sonucu == p.Sonuc.BASARILI:
        akimlar = " / ".join(_ondalik(kanal.akim_ua / 1000) for kanal in durum.kanallar)
        olcum = f"{akimlar} mA"
    else:
        olcum = f"akım ölçülemedi: {durum.olcum_sonucu.name}"
    satir = (
        f"{_saniye(durum.zaman_ms)} DURUM   {durum.mod.name:<9}  batarya %{_ondalik(durum.doluluk_binde / 10)}"
        f"  {'güneş' if durum.guneste else 'gölge'}  yük {'açık' if durum.faydali_yuk_acik else 'kapalı'}  {olcum}"
    )
    if durum.atilan_kayit or durum.bozuk_cerceve or durum.reddedilen_paket:
        satir += (
            f"  (atılan ölçüm {durum.atilan_kayit}, karta bozuk ulaşan {durum.bozuk_cerceve},"
            f" kartın reddettiği {durum.reddedilen_paket})"
        )
    return satir


def _yukleri_yaz(koruma: p.YukKorumasi) -> str:
    """Yalnızca olay yaşamış yükler."""
    return ", ".join(
        f"{ad} {'kesildi' if yuk.kesik else 'yeniden açıldı'} (olay {yuk.olay_sayisi}, {_ondalik(yuk.son_akim_ua / 1000)} mA)"
        for ad, yuk in zip(YUK_ADLARI, koruma.yukler)
        if yuk.olay_sayisi
    )


def _onemli_mi(log: str) -> bool:
    if log.startswith("[oylama]"):
        return "UYUSMAZLIK" in log
    return not log.startswith(("[led] tur", "[durum]"))


def _ondalik(deger: float, basamak: int = 1) -> str:
    return f"{deger:.{basamak}f}".replace(".", ",")


def _saniye(ms: int) -> str:
    return f"{_ondalik(ms / 1000):>8} s"


def _tur_adi(tur: int) -> str:
    return p.PaketTuru(tur).name if tur in set(p.PaketTuru) else f"{tur:#04x}"


def calistir(istasyon: YerIstasyonu, girdi: "queue.Queue[str]", yaz: Callable[[str], None], hepsi: bool) -> None:
    """'cik' yazılana kadar sürer. Girdi, port okunurken beklenmesin diye kuyruktan gelir."""
    while True:
        for olay in istasyon.oku():
            if (satir := olayi_yaz(olay, hepsi)) is not None:
                yaz(satir)
        try:
            satir = girdi.get_nowait().strip()
        except queue.Empty:
            continue
        if satir == "cik":
            break
        if satir == "yardim":
            yaz(YARDIM)
        elif satir:
            _komut_ver(istasyon, satir, yaz)
    yaz(
        f"Kaybolan paket: {istasyon.kayip_paket}, bozuk çerçeve: {istasyon.bozuk_cerceve},"
        f" reddedilen: {istasyon.reddedilen_paket}"
    )


def _komut_ver(istasyon: YerIstasyonu, satir: str, yaz: Callable[[str], None]) -> None:
    try:
        komut = komutu_coz(satir)
    except ValueError as neden:
        yaz(f"HATA: {neden}")
        return
    if istasyon.komut_ver(komut) is None:  # Gelen cevabı olayi_yaz() basar.
        yaz(f"HATA: karttan cevap gelmedi: {satir}")


def _klavyeyi_oku(girdi: "queue.Queue[str]") -> None:
    for satir in sys.stdin:
        girdi.put(satir)


def main() -> int:
    secenekler = argparse.ArgumentParser(description="Yer istasyonu konsolu")
    secenekler.add_argument("--port", help="ör. COM5; verilmezse ST-LINK portu aranır")
    secenekler.add_argument("--log", action="store_true", help="sürekli tekrarlayan log satırlarını ve kalan yığınları da göster")
    secim = secenekler.parse_args()

    # Eski Windows terminalleri Türkçe karakterleri gösteremeyebilir; program bu yüzden durmasın.
    sys.stdout.reconfigure(errors="replace")
    try:
        ortak_anahtar = anahtar.oku()
        hat = seri_hat.ac(secim.port)
    except (OSError, RuntimeError) as neden:  # Anahtar yok, kart takılı değil veya portu başka program kullanıyor.
        print(f"HATA: {neden}")
        return 1
    girdi: queue.Queue[str] = queue.Queue()
    threading.Thread(target=_klavyeyi_oku, args=(girdi,), daemon=True).start()
    print(YARDIM, flush=True)
    try:
        calistir(YerIstasyonu(hat, ortak_anahtar), girdi, lambda satir: print(satir, flush=True), secim.log)
    except KeyboardInterrupt:
        pass
    except OSError as neden:
        print(f"HATA: kartla bağlantı koptu: {neden}")
        return 1
    finally:
        hat.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
