# Kurulum (Windows)

> Geliştirme ortamının kurulumu, kartın bağlanması ve yer istasyonunun çalıştırılması adım adım anlatılmıştır.
> Bilgisayardaki testler için yalnızca ilk bölüm yeterlidir; kart araçları ayrı bölümdedir.

## Malzeme listesi

| Ürün | Adet | Kullanım amacı |
|------|:----:|----------------|
| ST NUCLEO-F446RE | 1 | Uydu bilgisayarı; hata ayıklayıcı ve USB seri port kartın üzerindedir |
| INA3221 üç kanallı akım/güç modülü | 1 | Üç yükün akımını ve gerilimini ayrı ayrı ölçer |
| BMP180 sensörü | 1 | Faydalı yük: sıcaklık ve basınç ölçer |
| 5 mm LED (kırmızı, sarı, yeşil) | 3 | Radyo, ısıtıcı ve faydalı yükü temsil eder |
| 220 Ω direnç | 3 | LED akımını sınırlar |
| Breadboard ve jumper kablolar | – | Lehimsiz bağlantı |
| Mini-B USB kablo | 1 | Kartı bilgisayara bağlar (micro veya Type-C değildir) |
| Lojik analizör | 1 | İsteğe bağlı; hattaki sinyali bilgisayarda gösterir |

Sensör modülleri pinsiz gelirse pin header lehimlenmelidir.

## Bilgisayarda test için kurulum

### 1. Git
- <https://git-scm.com/download/win> adresinden indirilir ve varsayılan ayarlarla kurulur.
- Kurulumda **"Checkout as-is, commit as-is"** seçeneği işaretlenir. *Neden:* Satır sonlarını repodaki `.gitattributes` yönetir.
- Kurulumdan sonra bir kez çalıştırılır:
  ```bash
  git config --global user.name "Ad Soyad"
  git config --global user.email "eposta@ornek.com"
  ```

### 2. VS Code
- <https://code.visualstudio.com> adresinden kurulur.
- Repo açıldığında önerilen eklentiler yüklenir (`.vscode/extensions.json` dosyasında listelenmiştir).

### 3. MSYS2: gcc, CMake, Ninja
MSYS2, `gcc` derleyicisini ve derleme araçlarını Windows'ta sunan bir pakettir; PC testleri bununla derlenir.

1. <https://www.msys2.org> adresinden kurulur (varsayılan klasör `C:\msys64`).
2. Başlat menüsünden **"MSYS2 UCRT64"** terminali açılır ve çalıştırılır:
   ```bash
   pacman -Syu
   # Terminal kapanırsa yeniden açılır ve şu komut çalıştırılır:
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-gdb
   ```
3. Windows'ta **Ortam Değişkenleri → Path** listesine `C:\msys64\ucrt64\bin` eklenir.
4. **Yeni** bir PowerShell penceresinde kurulum denetlenir:
   ```powershell
   gcc --version
   cmake --version
   ninja --version
   ```
   Üç komut da sürüm numarası yazmalıdır.

### 4. Python
- <https://www.python.org/downloads/> adresinden güncel 3.x sürümü kurulur. Kurulumda **"Add python.exe to PATH"** kutusu işaretlenir.
- Denetim: `python --version`
- Proje araçları: `python -m pip install -r araclar/requirements.txt`

### 5. İlk test
Repo klasöründe, FreeRTOS ve mbedTLS bir kez indirildikten sonra çalıştırılır:
```powershell
git submodule update --init
cmake --preset masaustu-test
cmake --build --preset masaustu-test
ctest --preset masaustu-test
```
İlk derlemede GoogleTest internetten indirilir, bir dakika sürebilir. Sonunda `100% tests passed` yazmalıdır.

---

## Kart için kurulum

1. **Derleyici, yükleyici, hata ayıklayıcı, USB driver.** VS Code'da STM32 eklentisi kurulu olmalıdır (önerilen eklentiler arasındadır).
   Eklentinin içindeki `cube` aracı gerekenleri indirir, ST hesabı gerekmez:
   ```powershell
   cube bundle install gnu-tools-for-stm32@14.3.1+st.2 gnu-gdb-for-stm32@14.3.1+st.2 programmer stlink-gdbserver stlink-usb-driver
   ```
   `cube` komutu bulunamazsa tam yolu: `%USERPROFILE%\.vscode\extensions\stmicroelectronics.stm32cube-ide-core-*\resources\binaries\win32\x86_64\cube.exe`
2. **ST-LINK USB driver'ı.** İnen dosyaları Windows'a kurmak için, kart takılı değilken:
   ```powershell
   & "$env:LOCALAPPDATA\stm32cube\bundles\stlink-usb-driver\2.1.2+st.5\bin\dpinst_amd64.exe"
   ```
3. **STM32CubeMX 6.19** (st.com) ve içinden **STM32F4 paketi 1.28.3** (Help > Manage embedded software packages). Yalnızca
   pin veya saat ayarı değiştirmek için gerekir, derlemek için gerekmez.

### Kart programını derleme

Alt modüller indirilmemişse önce `git submodule update --init` çalıştırılır.

Kart ile yer istasyonunun ortak şifreleme anahtarı bir kez üretilir. Proje kökünde `uydu.key` oluşur; git'e girmez, kimseyle paylaşılmaz (K-037):

```powershell
python -m araclar.yer_istasyonu.anahtar_uret
```

Ardından program derlenir:

```powershell
cmake --preset stm32
cmake --build --preset stm32
```
Çıktı: `build/stm32/kupuydu_ucus.elf`. Bu dosya anahtarı içerir, paylaşılmaz.

### Karta yükleme ve hata ayıklama

- **Yalnızca yükleme:** `cmake --build --preset stm32 --target yukle`
- **Ölçüm derlemeleri (D6, D9):** aynı komutlar `stm32` yerine `stm32-korumali` veya `stm32-korumasiz` ile çalıştırılır (K-041).
- **Ek yük ölçümü (D6):** `stm32-olcum-korumali` ve `stm32-olcum-korumasiz`. Enjektör kapalıdır, ölçüm görevi eklenir (K-043).
- **Yükleme ve hata ayıklama:** VS Code'da F5 ("Kart: yükle ve hata ayıkla"). Program `main` satırında durur.
- **Log'u okuma:** VS Code'un Serial Monitor sekmesinde "STLink Virtual COM Port", 115200 baud.

Açılışta `[acilis] paket sayaci donemi N` satırı görünür. N, reset'te ve USB çıkarılıp takılınca da artmalıdır (K-036). Programlama aracıyla
çipin tamamı silinirse (full chip erase) N 1'e döner; o zaman şifreleme anahtarı da değiştirilmelidir. Normal yükleme N'yi etkilemez.

### Donanım ayarını değiştirme

`kaynak/platform/stm32f4/stm32f4.ioc` dosyası CubeMX ile açılır, değiştirilir ve **Generate Code** ile kod yeniden üretilir. Elle yazılan kod
yalnızca `USER CODE` blokları arasındaysa korunur.

### Sensörleri ve LED'leri bağlama

Kablolar, kart USB'den **çıkarılmışken** takılır. Kartın yan başlıklarında Arduino adları (D14, D15) yazar.

| Nereden | Nereye |
|---------|--------|
| Kart 3V3 | INA3221 VS (bazı modüllerde VCC), BMP180 VIN (bazı modüllerde VCC) |
| Kart GND | INA3221 GND, BMP180 GND |
| Kart D15 (PB8) | INA3221 SCL, BMP180 SCL |
| Kart D14 (PB9) | INA3221 SDA, BMP180 SDA |

LED yükleri (her kanal için sırayla): kart 3V3, INA3221 IN+, IN-, 220 ohm direnç, LED'in uzun bacağı, kısa bacağı, pin.

| INA3221 kanalı | Yük | LED | Pin |
|:--------------:|-----|-----|-----|
| 1 | Radyo | Kırmızı | D12 (PA6) |
| 2 | Isıtıcı | Sarı | D11 (PA7) |
| 3 | Faydalı yük | Yeşil | D10 (PB6) |

Takmadan önce:

- Sensörlere 5 V verilmez: SDA ve SCL hattı da 5 V'a çekilirdi.
- INA3221'in şönt dirençlerinde **R100** yazmalıdır (0,1 ohm). Başka bir değer yazıyorsa kodda `Ina3221Driver`'ın üçüncü parametresi değişir.

Ölçümler telemetri paketleriyle gelir ve yer istasyonu konsolunda görünür (aşağıda). Düz bir seri terminalde paketler anlamsız karakterler
olarak çıkar, log satırları okunur kalır.

### Yer istasyonu arayüzü

Kart takılıyken proje kökünden çalıştırılır. Konsol gibi portu tek başına kullanır, ikisi aynı anda açılamaz.

```bash
python -m araclar.yer_istasyonu.gorunum
```

### Yer istasyonu konsolu

Kart takılıyken proje kökünden çalıştırılır. Portu aynı anda tek program açabilir, önce seri terminal kapatılır.

```bash
python -m araclar.yer_istasyonu.konsol
```

Paketler `uydu.key` ile çözülür; karta yüklenen program aynı anahtarla derlenmiş olmalıdır. Farklıysa her saniye "etiket tutmuyor" diyen
`RED` satırları çıkar; bu durumda program yeniden derlenip yüklenir.

Saniyede bir `DURUM` ve `ÖLÇÜM` satırı görünür. Komutlar aynı pencereye yazılır; listesi için `yardim`, çıkmak için `cik`. Sürekli
tekrarlayan log satırları gizlidir, `--log` hepsini gösterir. Sensör okunamazsa satırda nedeni yazar: `DONANIM_HATASI` sensörün cevap
vermediğini (kablo veya adres), `ZAMAN_ASIMI` hattın takılı olduğunu gösterir.
