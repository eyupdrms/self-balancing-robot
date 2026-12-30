# Hardware / Donanım

[Wiring / Bağlantı şeması](wiring-v2.6.svg) · V2.6

| Parameter / Parametre | Value / Değer | Basis / Kaynak |
| --- | ---: | --- |
| Total mass / Toplam kütle | ≈21.250 kg | Scale reading / Tartım, 16.12.2026 |
| Total mass / Toplam kütle | 21.618390 kg | Corrected CAD / Düzeltilmiş CAD |
| Body without wheels / Tekerleksiz gövde | 18.848390 kg | CAD |
| Body CoM above axle / Gövde kütle merkezi, mil üstü | 135.101 mm | CAD |
| Pitch inertia at CoM / Merkezde eğim ataleti | 0.869185 kg·m² | CAD |
| Pitch inertia at axle / Milde eğim ataleti | 1.213210 kg·m² | CAD |
| Wheel radius / Yarıçap | 100 mm | CAD + field / saha |
| Track / İz | 384.2 mm | CAD |
| Pulses per revolution / Darbe/devir | 1600 | Reported DIP / Bildirilen DIP |

The scale uncertainty is unknown. Nominal travel is 2πr/1600 ≈ 0.393 mm per pulse without slip. The shared 5 V buck supply is a field report. Verify wiring, logic levels, phase pairs and DIP settings on each drive. Battery capacity and DC input currents remain open.

Tartı belirsizliği bilinmiyor. Kaymasız nominal yol 2πr/1600 ≈ 0,393 mm/darbe. Ortak 5 V buck beslemesi saha beyanıdır. Her sürücünün uçlarını, mantık seviyelerini, faz çiftlerini ve DIP ayarını doğrulayın. Batarya kapasitesi ve DC giriş akımları ölçüm bekliyor.

## IMU and calibration / IMU ve kalibrasyon

MPU6050 · 0x68 · I²C 100 kHz · SDA/SCL GPIO8/9 · INT GPIO14 · ±4 g · ±500°/s · DLPF_CFG 3 · 200 Hz · +X forward / ileri · +Z up / yukarı.

Hold the supported chassis at mechanical balance. The firmware requires 400 consecutive still samples, about 2 s. It checks 0.92 < |a| < 1.08 g, each gyro axis within ±8°/s, variance ≤0.49 (°/s)² and circular resultant ≥0.999925. It stores mean gyro bias and circular mean pitch as zero. Failed checks restart the window.

Destekli şaseyi mekanik denge açısında sabit tutun. Firmware yaklaşık 2 s boyunca 400 ardışık durağan örnek ister. 0,92 < |a| < 1,08 g, her gyro ekseninde ±8°/s, varyans ≤0,49 (°/s)² ve dairesel bileşke ≥0,999925 koşullarını denetler. Ortalama gyro ofsetini ve sıfır açı olarak dairesel eğim ortalamasını kaydeder. Koşul bozulursa pencere yeniden başlar.

## Estimation and control / Tahmin ve kontrol

The complementary filter integrates bias-corrected gyro and applies accelerometer correction only within 0.85 < |a| < 1.15 g. The wrapped difference is clipped to ±1.5° and weighted by dt/(τ+dt), default τ = 1 s.

Tamamlayıcı filtre ofseti çıkarılmış gyroyu bütünler. İvmeölçer düzeltmesi yalnızca 0,85 < |a| < 1,15 g aralığında uygulanır. Çevrimsel açı farkı ±1,5° ile sınırlanır ve dt/(τ+dt) ile ağırlıklandırılır. Varsayılan τ = 1 s.

BALANCE targets STEP frequency / STEP frekansını hedefler. Kp 200, Ki 80, Kd 20, integral ±60 Hz, net STEP limit / sınırı 320.

DRIVE integrates acceleration / ivmeyi bütünler. Two cascaded gyro filters / Ardışık iki gyro filtresi, τ = 14.5 ms each / her biri.

`a = 980 e + 223 ω + clip(6.08 (f − v) + 2.67 E, −L, L)` (Hz/s)

e = pitch error / açı hatası (°), ω = filtered rate / filtreli hız (°/s), f = common command / ortak komut (Hz), v = ramped target / rampalı hedef (Hz), E = mean signed count minus target path / ortalama işaretli sayaç eksi hedef yol (STEP). L varies with |f| / |f| ile değişir.

| DRIVE | V2.6 | V2.7 |
| --- | ---: | ---: |
| Forward / turn / İleri / dönüş (Hz) | 180 / 80 | 150 / 80 |
| Priority / Öncelik (° / °/s / STEP) | 2 / 10 / 600 | 2.5 / 14 / 720 |
| Cutoff / Kesme (° / STEP) | 6 / 1100 | 7 / 1300 |

Both limit each wheel to ±1200 Hz and ±3000 Hz/s. Priority suppresses drive requests while balance continues. The thresholds are experimental.

Her iki sürümde teker başına ±1200 Hz ve ±3000 Hz/s sınırı uygulanır. Denge önceliği sürüş isteğini bastırır, denge döngüsü sürer. Eşikler deneysel.
