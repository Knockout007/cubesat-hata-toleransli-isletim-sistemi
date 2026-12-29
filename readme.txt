Küp Uydu için Hata Toleranslı Gömülü Yazılım

Bu projede, alçak Dünya yörüngesinde (LEO) görev yapacak bir Küp Uydu için
radyasyon kaynaklı hatalara dayanıklı bir uçuş yazılımı geliştirilmektedir.
FreeRTOS (gerçek zamanlı işletim sistemi) tabanlı yazılım, uydunun güç
yönetimi, haberleşme ve faydalı yük birimlerini koordine eder.

Hatalara karşı koruma, özel donanım yerine yazılım teknikleriyle sağlanır.
Her tekniğin etkisi ve maliyeti, korumasız bir sistemle karşılaştırmalı
deneylerle ölçülür. Çalışma bir bitirme projesi olarak yürütülmektedir.


Çözülmek istenen sorun:

Yörüngedeki elektronik devreler sürekli olarak yüklü parçacıklara maruz
kalır. Tek bir parçacık, bellekteki bir bitin değerini değiştirebilir veya
bir görevin kilitlenmesine yol açabilir. Bozulan veri fark edilmezse sistem
yanlış bilgiye göre karar vermeyi sürdürür; düzeltilmeyen hatalar biriktikçe
veri kurtarılamaz hale gelir.

Yörüngedeki bir uyduya fiziksel olarak müdahale edilemediği için sistemin bu
hataları kendi başına algılaması ve gidermesi gerekir. Projede kullanılan
ticari STM32F4 mikrodenetleyicisinin RAM'inde donanımsal hata düzeltme
bulunmaz. Bu nedenle, yalnızca yazılımla ne düzeyde koruma sağlanabileceği
ve bunun bellek, işlemci ve enerji maliyeti araştırılmaktadır.


Projenin amacı:

Projenin amacı; kritik verileri ve görevleri tek bir hatadan etkilenmeyecek
biçimde yedekli tutan, bellek hatalarını birikmeden düzelten ve kilitlenen
görevleri otomatik olarak kurtaran bir yazılım mimarisi ortaya koymaktır.
Telemetri verisinin yer istasyonuna şifreli ve değiştirilmeye karşı korumalı
biçimde iletilmesi de hedefler arasındadır.


Yöntem:

Kritik değişkenler üç kopya halinde tutulur ve çoğunluğun değeri doğru kabul
edilir (Triple Modular Redundancy, TMR). Aynı ilke, güç modu kararının üç
ayrı görevde hesaplanıp oylanmasıyla görev düzeyinde de uygulanır.

Bellekteki 32 bitlik her veri, 7 kontrol bitiyle saklanır (Hamming SECDED).
Bu kod tek bitlik hataları düzeltir, iki bitlik hataları algılar. Korunan
bellek 10 saniyede bir taranarak hataların birikmesi önlenir.

Kilitlenen görevler iki seviyeli bir watchdog (gözetim zamanlayıcısı)
yapısıyla ele alınır. Yazılım watchdog'u önce yalnızca yanıt vermeyen görevi
yeniden başlatır. Bu yeterli olmazsa donanım watchdog'u kartı resetler. Hata
resetleri art arda gelirse sistem güvenli modda açılır.

Telemetri paketleri, veriyi hem şifreleyen hem doğrulayan AES-128-GCM ile
korunur; değiştirilmiş, tekrar gönderilmiş veya yanlış anahtarla üretilmiş
paketler reddedilir.

Yığınını taşıran veya korunan belleğe yazan görev algılanıp yeniden
başlatılır. Aşırı akım çeken yükün gücü kesilir ve bir süre sonra yeniden
verilir.

Radyasyonun yazılıma görünen etkileri hata enjeksiyonuyla taklit edilir.
Korumalı ve korumasız yapılar aynı koşullar altında karşılaştırılır.


Mevcut durum:

Hata tolerans çekirdeği, iki seviyeli watchdog, alt sistemler, görev
düzeyinde TMR, şifreli telemetri, hata enjeksiyonu, yörünge senaryosu ve ek
koruma mekanizmaları yazılmıştır. Yer istasyonunun komut satırı programı ve
masaüstü arayüzü de hazırdır.

Bu bölümler bilgisayarda birim testleriyle, FreeRTOS'un bilgisayar
uyarlamasıyla ve sahte bir uyduyla denenmiştir. Yazılım kart için
derlenmektedir, ancak henüz gerçek kart üzerinde çalıştırılmamıştır. Donanım
watchdog'u, sensörler, zamanlama ve enerji ölçümleri kartı beklemektedir.


İlk sonuçlar:

Aşağıdaki sonuçlar masaüstü simülasyonlarından alınmıştır. Hata oranları,
gerçek yörüngeye göre bilinçli olarak hızlandırılmıştır.

Hata düzeltme kodu, 390.000 tek bitlik hatanın tamamını düzeltmiş, 7.410.000
iki bitlik hatanın tamamını algılamıştır. Üç bitlik hataların yaklaşık
%69'unda ise yanlış düzeltme yapılmıştır; bu, yöntemin bilinen sınırıdır.

Üç kopyalı saklama, bit başına saniyede 0,00001 hata oranında 25 milyon
okuma ile denenmiştir. Sessiz hata, yanlış değerin fark edilmeden okunmasını;
algılanan kayıp, değerin kurtarılamadığının sistemce bilinmesini ifade eder.

Yapılandırma             Sessiz hata   Algılanan kayıp
Korumasız                %8,4          algılanamaz
TMR                      %0,14         %2,5
TMR ve düzenli onarım    0             %0,04

Çok yüksek hata oranlarında TMR'nin üstünlüğü azalmaktadır. Ölçülen tüm
oranlar olcumler/grafikler/G3.png grafiğinde yer alır.


Donanım ve yazılım:

Hedef kart NUCLEO-F446RE'dir (STM32F446RE, ARM Cortex-M4F). Uçuş yazılımı
C++17, analiz araçları Python ile yazılmaktadır. Güç ölçümü için INA3221,
faydalı yük olarak BMP180 sıcaklık ve basınç sensörü kullanılır. Yer
istasyonu görevini, karta USB ile bağlanan bir bilgisayar üstlenir.


Kurulum ve çalıştırma:

Git, GCC, CMake, Ninja ve Python 3 gereklidir. Windows için adım adım
kurulum belgeler/KURULUM.md dosyasında anlatılmıştır. Aşağıdaki komutlar
proje klasöründe çalıştırılır ve kart gerektirmez.

Dış kütüphaneler (bir kez):

    git submodule update --init

Birim testleri:

    cmake --preset masaustu-test
    cmake --build --preset masaustu-test
    ctest --preset masaustu-test

Simülasyon deneyleri (olcumler/ham altındaki verileri yeniden üretir):

    cmake --preset simulasyon
    cmake --build --preset simulasyon
    ./build/simulasyon/kupuydu_simulator

Grafikler:

    python -m pip install -r araclar/requirements.txt
    python -m araclar.analiz

Yer istasyonu arayüzü (sahte uyduyla; değerleri uydurmadır):

    python -m testler.yer_istasyonu.sahte_arayuz


Klasörler:

    kaynak                uçuş yazılımı ve masaüstü simülatörü.
    testler               birim, FreeRTOS, yer istasyonu ve kart testleri.
    araclar               yer istasyonu, senaryo ve analiz araçları.
    olcumler/ham          deneylerin ham verileri.
    olcumler/grafikler    ham veriden üretilen grafikler.
    belgeler              mimari, kararlar, test ve kurulum belgeleri.
    rapor                 bitirme raporu ve şekiller.
    ucuncu_parti          dış kütüphaneler.

rapor klasörü rapor aşaması için ayrılmıştır ve şu anda boştur. Ayrıntılı yol
haritası PLAN.md dosyasındadır.


Sınırlamalar:

Hatalar yazılımla üretilmektedir, gerçek radyasyon testi yapılmayacaktır.
İşlemci yazmaçlarındaki anlık hatalar ve radyasyonun yol açtığı kalıcı hasar
kapsam dışıdır. Tek işlemci kullanıldığı için görev düzeyindeki yedeklilik
fiziksel değil, zamansal ve mantıksaldır. Batarya ve güneş paneli simüle
edilir.

Bu çalışma bir prototiptir, uçuşa hazır bir ürün değildir.
