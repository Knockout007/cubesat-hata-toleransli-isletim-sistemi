# Takvim

> Teslim: **8 Ocak 2027**. Başlangıç: 20 Aralık 2026. Toplam 20 gün.
> Kural: bir faz kaydığında "zaman kalırsa" maddeleri feda edilir, "olmazsa olmaz" maddeler korunur.

| Tarih | Faz | Ana çıktı | Kart gerekli mi |
|-------|-----|-----------|:---------------:|
| 20–21 Ara | Faz 0 · Kurulum ve iskelet | Repo, araçlar, ilk yeşil test, **sipariş** | Hayır |
| 22–25 Ara | Faz 1 · Hata tolerans çekirdeği | TMR, ECC, scrubbing + G1, G2, G3 | Hayır |
| 26–29 Ara | Faz 2 · FreeRTOS + Watchdog | Kartta görevler, iki seviyeli watchdog + G5 | **Evet** |
| 30 Ara–2 Oca | Faz 3 · Alt sistemler + görev TMR | Güç, faydalı yük, haberleşme + G4, G8 | Evet |
| 2–3 Oca | Faz 4 · Şifreli telemetri | AES-GCM, replay koruması + T2 | Evet |
| 4–6 Oca | Faz 5 · Kampanya ve ölçümler | G6, G9, T1, T3 | Evet |
| 6–8 Oca | Faz 6 · Rapor ve sunum | Rapor, sunum, demo | Evet |
| (6 Oca) | Faz 7 · Streamlit arayüzü (zaman kalırsa) | Canlı demo paneli | Evet |
| Boşlukta | Faz 8 · Otomatik test ve kod kalitesi (zaman kalırsa) | CI, clang-tidy | Hayır |
| Boşlukta | Faz 9 · Ek koruma mekanizmaları (zaman kalırsa) | Yığın, MPU, latch-up | Evet |
| Boşlukta | Faz 10 · LoRa (zaman kalırsa) | Kablosuz telemetri | Evet + ek malzeme |
| Boşlukta | Faz 11 · Kanal hatası analizi (zaman kalırsa) | G7 | Evet |
| Boşlukta | Faz 12 · QEMU (zaman kalırsa) | Kartsız test | Hayır |

## Kritik yol

1. **Sipariş 25 Aralık'ta verildi (direnc.net).** Mağaza 1–3 iş gününde kargoya veriyor. Kesin teslim tarihi: _henüz
   bilinmiyor, öğrenilince buraya yazılacak_. Faz 2 kartı beklediği için 26 Aralık'taki başlangıcı kayacak.
   Faz 1 tamamen PC'de olduğu için kart gelene kadar zaman kaybı yok.
2. Faz 3 en kalabalık faz. Gecikirse "zaman kalırsa" fazlarına hiç girilmez, sonra G8'in ayrıntılarını feda ederiz.
3. Rapor yazımı Faz 6'ya bırakılmaz: her faz sonunda o fazın "yöntem" paragrafı ve grafikleri `rapor/` altına not edilir.

## Faz sonu kontrol (her faz için)

- [ ] Faz testi geçti (TEST.md'deki komut)
- [ ] PLAN.md kutuları güncellendi
- [ ] Yeni kararlar KARARLAR.md'ye yazıldı
- [ ] Rapor notu düşüldü
- [ ] Merge + etiket + push
