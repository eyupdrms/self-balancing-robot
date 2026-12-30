# İki tekerlekli denge robotu

[English](README.md) · [Proje durumu](PROJECT_STATUS.md) · [Yol haritası](ROADMAP.md)

ESP32-S3, MPU6050 ölçümlerinden şase eğimini tahmin eder ve iki JSS-556 step motor sürücüsüne komut gönderir. Yerel Wi-Fi paneli kalibrasyon, denge, manuel sürüş ve telemetri aktarımı sağlar.

<img src="media/robot-74.jpg" width="310" alt="Kontrol kartı ve batarya"> <img src="media/model-chassis.png" width="310" alt="Şase montajı">

[Ön görünüş](media/robot-75.jpg) · [Batarya tarafı](media/robot-68.jpg) · [Üst tabla tasarımı](media/model-platform.png)

## Deney sonuçları

| Sürüm | Kayıt |
| --- | --- |
| V2.2 BALANCE | 30. koşuda panel örneklerindeki eğim tahmini 60,051 s boyunca ±0,5° içinde kaldı. |
| V2.4 DRIVE | 2. koşu 106,596 s sürdü. Mutlak tepe açı 1,799° oldu. |
| V2.6 DRIVE | Kartta son doğrulanan sürüm nötrde salındı. 2. koşuda 23,379 s boyunca açı −2,731° ile +3,187° arasındaydı. |
| V2.7 | Joystick adayı bilgisayar testlerini geçti. Fiziksel deney bekleniyor. |

Tekerlek enkoderi bulunmuyor. STEP sayısı ve frekansı komutlanan hareketi gösterir. Gerçek yol, kayma ve mekanik boşluk için bağımsız ölçüm gerekir.

[Saha verileri ve grafikler](field/README.md) · [Çevrimdışı sonuçlar](offline/README.md) · [Bağlantı şeması](hardware/wiring-v2.6.svg) · [Parametreler ve kalibrasyon](hardware/README.md)

## Firmware

- [V2.6](firmware/verified-v2.6/DengeRobotu_V2_6_BALANCE) · [Sekiz yönlü panel](media/panel-v2.6.png)
- [V2.7](firmware/candidate-v2.7/DengeRobotu_V2_7_BALANCE) · [Joystick paneli](media/panel-v2.7.png)

Arduino projelerinde web arayüzü `Dashboard.h` içinde gömülüdür. `Firmware.cpp` açı tahminini ve BALANCE döngüsünü, `Drive26.h` veya `Drive27.h` sürüşü, `FlightLog.h` telemetriyi yönetir. Mobil ekranlar STEP çıkışı kapalı tanı modunu gösterir.

Kayıtlı derleme Arduino-ESP32 3.3.12, ESP32-S3, 16 MB flash, OPI PSRAM ve app3M_fat9M_16MB bölüm düzenini kullanır. Derlemeden önce `AP_PASS` yer tutucusunu yerel olarak değiştirin. Panel 192.168.4.1 adresinde HTTP kullanır. Hareket deneyinden önce şaseyi destekleyin ve bağımsız enerji kesimini doğrulayın. DURDUR, STEP çıkışını keser. Sürücüler enerjili kalabilir.

[PSO-PID optimizasyonu](https://github.com/eyupdrms/pso-pid-optimization) ayrı depoda yer alıyor.

## Ekip katkıları ve lisans

Mekanik tasarım ve montaj proje ekibinin ortak çalışmasıdır. İki montaj önizlemesi bu tasarımı gösterir. Hareketli üst tabla şase deneylerinin kapsamı dışındadır.

[MIT lisansı](firmware/LICENSE) yalnızca iki sürümdeki özgün firmware ve gömülü web arayüzü kodlarını kapsar. Mekanik tasarım görselleri, fotoğraflar, ekran görüntüleri, belgeler, grafikler ve telemetri kapsam dışındadır. [Lisans ayrıntıları](LICENSING.md)
