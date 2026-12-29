# Mimari

> Modüllerin nasıl bir araya geldiğini anlatır. Ayrıntılar fazlar ilerledikçe dolacak; şimdilik iskelet ve ilkeler.
> Diyagramlar Mermaid ile yazıldı, VS Code'da "Markdown Preview Mermaid Support" eklentisiyle görünür.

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

**Kural:** Ok yalnızca aşağı doğru. Üst katman alt katmanı bilir, alt katman üst katmanı bilmez.
*Neden:* `hata_tolerans` ve `alt_sistemler` içindeki kod STM32'yi hiç bilmediği için PC'de olduğu gibi derlenip test edilir.

## 2. Görevler (taslak)

| Task | Öncelik | Periyot | Görevi | Kalp atışı |
|------|:-------:|:-------:|--------|:----------:|
| `DenetleyiciTask` | En yüksek | 100 ms | Kalp atışlarını kontrol et, IWDG'yi besle | Hayır |
| `GucTask` ×3 (TMR) | Yüksek | 500 ms | Aynı ölçümden mod kararı ver (üç kopya) | Evet |
| `GucOylayiciTask` | Yüksek | 500 ms | Gücü ölç, üç kararı oyla, modu uygula | Evet |
| `HaberlesmeTask` | Orta | Olay tabanlı, telemetri 1 s | Komut al, durum ve ölçüm paketlerini gönder | Evet |
| `FaydaliYukTask` | Orta | 1 s | Yük açıksa sensörü oku, ölçümü telemetri kuyruğuna koy | Evet |
| `BellekTaramaTask` | Düşük | 100 ms, tam tur 10 s | ECC'li bölgeyi tara, düzelt, kurtarılamayanı yeniden yaz (K-039) | Evet |
| `HataEnjektoruTask` | Düşük | Komutla | Deney sırasında hata enjekte et (uçuş derlemesinde yok) | Hayır |

`DenetleyiciTask`, karar mantığını tutan `TaskDenetleyici`'yi çalıştırır. Öncelik ve zaman aşımı kuralları K-022'de.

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

İki seviye neden? Tek bir görev kilitlendiğinde tüm sistemi resetlemek pahalıdır (diğer görevlerin işi de kesilir).
Önce görevi kurtarmayı deneriz. Yığın taşması görevin koruma bölgesini aştıysa kart doğrudan resetlenir (K-051). Korunan belleğe yazma kritik bölgede veya kesmede olduysa da öyledir (K-052). Denetleyicinin kendisi çökerse donanım devreye girer. D5 bu ikisini karşılaştırır.

Reset sonrası: reset nedeni ve boot sayacı reset'e dayanıklı bir alanda (RTC yedek register'ları) tutulur.
Paket sayacının dönemi ayrıca Flash'ta işaretlenir, çünkü güç kesintisinde de kaybolmamalıdır (K-036).
Kısa sürede N kez reset olursa sistem **güvenli moda** açılır (yalnızca güç ve haberleşme). Sınırlar K-019'da.

## 4. Kritik değişkenler (TMR ile korunacak)

Fazlarda güncellenecek. Şimdiki liste: güç modu, güç modu sınırı, faydalı yük isteği, batarya enerjisi, boot sayacı, görev sağlık bayrakları, telemetri
nonce sayacı. Batarya eşikleri değişmediği için Flash'ta durur (K-028).

Tek görevin kullandığı değişken `TmrDegisken`, birden çok görevin paylaştığı değişken `PaylasilanTmr` ile tutulur (K-018).

Güç biriminin değişkenleri ayrıca bellek koruma birimiyle (MPU) yazmaya kapalıdır; yalnızca kendi kilidi tutulurken açılır (K-052).

Aşırı akım çeken yükü güç birimi keser, bekler ve yeniden açar; bu karar oylamaya girmez (K-053).

## 5. Telemetri paketi

Sürüm 2, şifreli (K-037). Sınır baytı sıfırdır ve COBS sayesinde paketin içinde hiç geçmez:

```
| 00 | COBS( sürüm 1B | tür 1B | cihaz 4B | sayaç 8B | şifreli yük 0-64B | etiket 16B | CRC16 2B ) | 00 |
              başlık: şifresiz, etiketle korunur        nonce = cihaz + sayaç = 12 bayt
```

- **Başlık** şifrelenmez ama GCM'in "ek doğrulanmış veri" (AAD) alanına verilir: okunabilir, değiştirilemez.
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
