# Küp Uydu için Hata Toleranslı Gömülü Yazılım

Alçak Dünya yörüngesindeki (LEO) bir Küp Uydu için radyasyon kaynaklı hatalara dayanıklı, FreeRTOS tabanlı
uçuş yazılımı. Bitirme projesi.

**Yazar:** Olcaytuğ Kapucu

**Öne çıkanlar:** yazılımsal TMR (veri ve görev seviyesi), Hamming SECDED ECC + scrubbing, iki seviyeli watchdog,
AES-128-GCM ile şifreli telemetri, hata enjeksiyonu ve yörünge senaryosu ile ölçülmüş sonuçlar.

| Belge | İçerik |
|-------|--------|
| [PLAN.md](PLAN.md) | Klasör yapısı, fazlar ve adımlar |
| [belgeler/DEGERLENDIRME.md](belgeler/DEGERLENDIRME.md) | Başarı ölçütleri, deneyler, grafikler |
| [belgeler/KOD_STANDART.md](belgeler/KOD_STANDART.md) | Kod yazım kuralları |
| [belgeler/KARARLAR.md](belgeler/KARARLAR.md) | Teknik kararlar ve gerekçeleri |
| [belgeler/MIMARI.md](belgeler/MIMARI.md) | Katmanlar, görevler, watchdog yapısı |
| [belgeler/TEST.md](belgeler/TEST.md) | Testlerin çalıştırılması |
| [belgeler/TAKVIM.md](belgeler/TAKVIM.md) | Tarihler |
| [belgeler/KURULUM.md](belgeler/KURULUM.md) | Windows araç kurulumu |
| [belgeler/MALZEME_LISTESI.md](belgeler/MALZEME_LISTESI.md) | Donanım listesi |
| [belgeler/SOZLUK.md](belgeler/SOZLUK.md) | Terimler |

## Hızlı başlangıç (PC testleri)

```bash
cmake --preset masaustu-test
cmake --build --preset masaustu-test
ctest --preset masaustu-test
```
