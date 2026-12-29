# Mimari

> Yazılımın katmanlarını, görevlerini, koruma düzenini ve paket biçimini tanımlar. Kararların gerekçeleri KARARLAR.md dosyasındadır.
> Diyagramlar Mermaid ile yazılmıştır; GitHub'da doğrudan, VS Code'da "Markdown Preview Mermaid Support" eklentisiyle görünür.

## 1. Katmanlar

```mermaid
flowchart TB
    subgraph Uygulama["Alt sistemler (kaynak/alt_sistemler)"]
        GUC[GucYonetimi]
        HAB[Haberlesme]
        FY[FaydaliYuk]
    end
    subgraph Servis["Servisler"]
        HT["hata_tolerans: TmrDegisken, Oylayici, HammingSecded, BellekTarayici"]
        GV["guvenlik: GuvenliKanal (AES-128-GCM)"]
        TL[telemetri: paket formatı]
        TD["TaskDenetleyici (yazılım watchdog)"]
    end
    subgraph Soyutlama["Soyutlama"]
        RT["rtos: Task, Kuyruk, Mutex"]
        DR["driver: IUart, II2c, IGpio, IGucOlcer, ISensor"]
    end
    subgraph Platform["platform/stm32f4  |  platform/masaustu"]
        HAL[STM32 HAL + FreeRTOS]
        MOCK[Sahte donanım]
    end
    Uygulama --> Servis --> Soyutlama --> Platform
```

**Kural:** Bağımlılık yalnızca aşağı yönlüdür: üst katman alt katmanı kullanır, alt katman üst katmanı bilmez.
*Neden:* `hata_tolerans` ve `alt_sistemler` içindeki kod STM32'ye bağımlı olmadığı için PC'de değiştirilmeden derlenip test edilir.

## 2. Görevler

Görev (task), FreeRTOS'un önceliğine göre çalıştırdığı bağımsız iş parçacığıdır. TMR (Triple Modular Redundancy), aynı işin üç kez
yapılıp çoğunluğun doğru kabul edilmesidir. Kalp atışı, görevin çalıştığını denetleyiciye bildirdiği işarettir.

| Task | Öncelik | Periyot | Görevi | Kalp atışı |
|------|:-------:|:-------:|--------|:----------:|
| `DenetleyiciTask` | En yüksek | 100 ms | Kalp atışlarını denetler, IWDG'yi (donanım watchdog'u) besler | Hayır |
| `GucTask` ×3 (TMR) | Yüksek | 500 ms | Aynı ölçümden mod kararı verir (üç kopya) | Evet |
| `GucOylayiciTask` | Yüksek | 500 ms | Gücü ölçer, üç kararı oylar, modu uygular | Evet |
| `HaberlesmeTask` | Orta | Olay tabanlı, telemetri 1 s | Komutları alır, durum ve ölçüm paketlerini gönderir | Evet |
| `FaydaliYukTask` | Orta | 1 s | Yük açıksa sensörü okur, ölçümü telemetri kuyruğuna koyar | Evet |
| `BellekTaramaTask` | Düşük | 100 ms, tam tur 10 s | ECC'li (hata düzeltme kodlu) bölgeyi tarar ve düzeltir, kurtarılamayan kelimeyi yeniden yazar (K-039) | Evet |
| `HataEnjektoruTask` | Düşük | Komutla | Deney sırasında hata enjekte eder (uçuş derlemesinde yoktur) | Hayır |

`DenetleyiciTask`, karar mantığını tutan `TaskDenetleyici`'yi çalıştırır. Öncelik ve zaman aşımı kuralları K-022'dedir.

## 3. Watchdog hiyerarşisi

```mermaid
flowchart LR
    T1[GucTask] -- kalp atışı --> TD[TaskDenetleyici]
    T2[HaberlesmeTask] -- kalp atışı --> TD
    T3[FaydaliYukTask] -- kalp atışı --> TD
    TD -- "hepsi sağlıklıysa besle" --> IWDG[(IWDG donanım watchdog)]
    TD -- "bir görev sustu, yığınını taşırdı veya korunan belleğe yazdı" --> R1[Yalnızca o görevi yeniden başlat]
    IWDG -- "TaskDenetleyici de çökerse" --> R2[Tüm sistemi resetle]
```

Tek bir görev kilitlendiğinde bütün sistemi resetlemek, sağlıklı görevlerin işini de keser. Bu nedenle koruma iki seviyelidir ve
önce yalnızca ilgili görev kurtarılır. Yığın taşması görevin koruma bölgesini aştıysa kart doğrudan resetlenir (K-051).
Korunan belleğe yazma kritik bölgede veya kesmede olduysa da kart resetlenir (K-052).
Denetleyicinin kendisi çökerse donanım watchdog'u devreye girer. İki seviye D5 deneyinde karşılaştırılır.

Reset sonrasında kullanılmak üzere reset nedeni ve boot sayacı reset'e dayanıklı bir alanda (RTC yedek register'ları) tutulur.
Paket sayacının dönemi ayrıca Flash'ta işaretlenir, çünkü güç kesintisinde de kaybolmamalıdır (K-036).
Kısa sürede N kez reset olursa sistem **güvenli modda** açılır (yalnızca güç ve haberleşme). Sınırlar K-019'dadır.

## 4. Kritik değişkenler

TMR ile korunan değişkenler: güç modu, güç modu sınırı, faydalı yük isteği, batarya enerjisi, boot sayacı, görev sağlık bayrakları, telemetri
nonce sayacı (her pakette bir kez kullanılan sayı). Batarya eşikleri değişmediği için Flash'ta durur (K-028).

Tek görevin kullandığı değişken `TmrDegisken`, birden çok görevin paylaştığı değişken `PaylasilanTmr` ile tutulur (K-018).

Güç biriminin değişkenleri ayrıca bellek koruma birimiyle (MPU) yazmaya kapalıdır; yalnızca kendi kilidi tutulurken açılır (K-052).

Aşırı akım çeken yükü güç birimi keser, bekler ve yeniden açar; bu karar oylamaya girmez (K-053).

## 5. Telemetri paketi

Sürüm 2, şifreli (K-037). Sınır baytı sıfırdır; COBS (paketin içindeki sıfırları kaldıran kodlama) sayesinde paketin içinde hiç geçmez:

```
| 00 | COBS( sürüm 1B | tür 1B | cihaz 4B | sayaç 8B | şifreli yük 0-64B | etiket 16B | CRC16 2B ) | 00 |
              başlık: şifresiz, etiketle korunur        nonce = cihaz + sayaç = 12 bayt
```

- **Başlık** şifrelenmez ama AES-GCM'in (veriyi şifreleyen ve doğrulayan yöntem) "ek doğrulanmış veri" (AAD) alanına verilir: okunabilir, değiştirilemez.
- **Cihaz** gönderenin kimliğidir: uydu 1, yer istasyonu 2. Her uç yalnızca karşı ucun paketini açar.
- **CRC** hattaki gürültüyü, **etiket** kasıtlı değişikliği yakalar. Telemetride ikisi ayrı sayılır (bozuk ve reddedilen).
- **Komutların yükü** uydunun şimdiki dönemiyle (4B) başlar; aşağıdaki tabloda gösterilmez.

| Tür | Yön | Yük |
|-----|-----|-----|
| `0x01` DURUM | Yere | Zaman, güç modu, güneş ve faydalı yük bayrakları, doluluk, ölçüm sonucu, atılan kayıt, bozuk çerçeve, reddedilen paket, üç kanal |
| `0x02` FAYDALI_YUK | Yere | Zaman, sonuç, sıcaklık, basınç |
| `0x03` CEVAP | Yere | Komutun sayacı ve türü, sonuç |
| `0x04` YIGIN | Yere | Zaman, bir görevin kalan ve toplam yığını (bayt), görevin adı |
| `0x05` YUK_KORUMASI | Yere | Zaman, her yük için: kesik mi, olay sayısı, son olayın akımı. Yalnızca değişince gönderilir |
| `0x81` DURUM_ISTE | Uyduya | Yok |
| `0x82` MOD_SINIRLA | Uyduya | Güç modu |
| `0x83` FAYDALI_YUKU_AC | Uyduya | 0 veya 1 |
| `0x84` GUNESE_AL | Uyduya | 0 veya 1 |
| `0x85` HATA_ENJEKTE_ET | Uyduya | Enjektör komutu, düz metin |

Bayt yerleşimi `telemetri_paketleri.hpp` içindedir.
