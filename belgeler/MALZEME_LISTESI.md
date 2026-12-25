# Malzeme Listesi

> **Sipariş verildi:** 25 Aralık 2026, [direnc.net](https://www.direnc.net) (tek mağaza, bkz. KARARLAR K-013).
> Fiyatlar sepetteki satır toplamlarıdır, KDV dahil. Teslim tarihi TAKVIM.md'de.

## Sipariş edilenler

| # | Ürün | Adet | Tutar (TL) | Ne işe yarar | Not |
|---|------|:----:|-----------:|--------------|-----|
| 1 | ST NUCLEO-F446RE | 1 | 1.650,21 | Uydu bilgisayarı (OBC) | ST-LINK hata ayıklayıcı ve USB seri port üzerinde |
| 2 | INA3221 3 kanallı akım/güç modülü | 2 | 153,88 | Güç yönetimi: üç yükün akımını ve gerilimini ayrı ayrı ölçer (I2C) | Biri yedek. INA226 yerine, bkz. K-015 |
| 3 | BMP180 barometrik sensör | 2 | 73,90 | "Faydalı yük": sıcaklık ve basınç ölçer (I2C) | Biri yedek. BME280 yerine, nem ölçmez, bkz. K-015 |
| 4 | Breadboard (830 delik) | 1 | 60,86 | Sensörleri lehimsiz bağlamak için | |
| 5 | Jumper kablo, erkek-erkek (40'lı) | 1 | 52,16 | Bağlantılar | |
| 6 | Jumper kablo, dişi-erkek (40'lı) | 1 | 52,16 | Bağlantılar | |
| 7 | 5 mm LED, kırmızı / sarı / yeşil | 5'er | 11,64 | Alt sistem yüklerini temsil eder (radyo, ısıtıcı, faydalı yük) | Güç birimi bunları açıp kapatarak "yük atma" yapar |
| 8 | 220 Ω direnç | 50 | 11,49 | LED akım sınırlama | |
| 9 | Erkek pin header (1x40) | 1 | 4,35 | Sensörler pinsiz gelirse lehimlenir | |
| 10 | Lojik analizör (24 MHz, 8 kanal) | 1 | 419,17 | Hattaki sinyali PC'de gösterir: sorun kabloda mı kodda mı? | Kutusundan USB kablo çıkması bekleniyor |

**Toplam:** 2.489,82 TL (kargo ücretsiz)

## Sipariş dışında kalanlar

- **Mini-B USB kablo:** Nucleo-64 kartları Mini-B soket kullanır (micro veya Type-C değil). Lojik analizörün kablosu
  kartı çalıştırmaya yeter. Kart ile analizörü aynı anda kullanmak için ikinci bir kablo gerekir (en erken Faz 3).
- **Havya ve lehim teli:** Alınmadı. Sensörler pinsiz gelirse lehim okul teknoparkında yaptırılacak.

## Zaman kalırsa (şimdi almaya gerek yok)

| Ürün | Adet | Ne işe yarar |
|------|:----:|--------------|
| LoRa modülü (SX1278 / Ra-02, 433 MHz) + anten | 2 | Kablosuz telemetri: biri uyduda, biri yer istasyonunda |
| CP2102 USB-TTL dönüştürücü | 1 | Yer istasyonu tarafındaki LoRa'yı PC'ye bağlamak için |

## Neden ikinci bir kart almıyoruz?

Yer istasyonu PC'nin kendisi. Kart, USB üzerinden PC'ye bağlı. Python betikleri hem yer istasyonu hem test hakemi olur.
Bu, hem maliyeti hem kablolama yükünü azaltıyor.

## Bağlantı özeti (kart gelince ayrıntılı şema verilecek)

- INA3221 ve BMP180 aynı **I2C** hattına bağlanır (adresleri farklı).
- INA3221'in her kanalı bir LED yüküne **seri** bağlanır: güç birimi her yükün gerçek akımını ayrı ölçer.
- LED'ler üç GPIO pininden sürülür.
