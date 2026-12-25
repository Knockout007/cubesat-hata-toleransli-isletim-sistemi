# Kurulum (Windows)

> Faz 0 için gereken her şey. Takıldığın adımda dur ve bana yaz, ekran çıktısıyla birlikte çözeriz.
> Faz 2 araçları (STM32CubeCLT, CubeMX) kart gelince kurulacak, aşağıda ayrı bölümde.

## Faz 0: PC'de test için

### 1. Git
- <https://git-scm.com/download/win> adresinden indir, varsayılan ayarlarla kur.
- Kurulumda **"Checkout as-is, commit as-is"** seçeneğini işaretle. *Neden:* Satır sonlarını repodaki `.gitattributes` yönetecek.
- Kurulumdan sonra bir kez çalıştır:
  ```bash
  git config --global user.name "Adın Soyadın"
  git config --global user.email "github-epostan@ornek.com"
  ```

### 2. VS Code
- <https://code.visualstudio.com> adresinden kur.
- Repoyu açınca sağ altta "önerilen eklentileri yükle" çıkacak, **Yükle** de (`.vscode/extensions.json` listeliyor).

### 3. MSYS2 → gcc, CMake, Ninja
*Neden MSYS2:* Windows'a Linux'taki gibi `gcc` kurmanın en temiz yolu. PC testlerini bununla derleyeceğiz.

1. <https://www.msys2.org> adresinden kur (varsayılan klasör `C:\msys64`).
2. Başlat menüsünden **"MSYS2 UCRT64"** terminalini aç ve çalıştır:
   ```bash
   pacman -Syu
   # Terminal kapanırsa tekrar aç ve şunu çalıştır:
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-gdb
   ```
3. Windows'ta **Ortam Değişkenleri → Path** listesine `C:\msys64\ucrt64\bin` ekle.
4. **Yeni** bir PowerShell aç ve kontrol et:
   ```powershell
   gcc --version
   cmake --version
   ninja --version
   ```
   Üçü de sürüm yazıyorsa tamam.

### 4. Python
- <https://www.python.org/downloads/> adresinden güncel 3.x sürümünü kur. Kurulumda **"Add python.exe to PATH"** kutusunu işaretle.
- Kontrol: `python --version`
- Proje araçları (Faz 1'den itibaren): `python -m pip install -r araclar/requirements.txt`

### 5. İlk test
Repo klasöründe:
```powershell
cmake --preset masaustu-test
cmake --build --preset masaustu-test
ctest --preset masaustu-test
```
İlk derlemede GoogleTest internetten indirilir, bir dakika sürebilir. Sonunda `100% tests passed` görmelisin.

---

## Faz 2: kart için (kart gelince)

- **STM32CubeCLT**: ST'nin komut satırı araç paketi. İçinde `arm-none-eabi-gcc`, ST-LINK GDB sunucusu ve programlayıcı var.
- **STM32CubeMX**: pin ve saat ayarlarını görsel yapıp CMake projesi üretir.
- **ST-LINK USB driver**: kart takılınca Windows tanısın diye.
- VS Code eklentisi: **STM32 VS Code Extension** ve **Cortex-Debug** (öneriler listesinde zaten var).

Hepsi st.com'dan ücretsiz indirilir (ST hesabı ister). Ayrıntılı adımları Faz 2'nin başında birlikte yapacağız.
