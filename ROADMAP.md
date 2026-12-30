# Roadmap / Yol haritası

Planned work / Planlanan çalışmalar

1. **Mechanical baseline / Mekanik referans** — Check wheel-key play and IMU mounting. Match BALANCE and DRIVE release conditions and measure both wheels independently. / Kama boşluğunu ve IMU montajını kontrol et. BALANCE ve DRIVE bırakma koşullarını eşleştir, iki tekerleği bağımsız ölç.
2. **Jetson Nano** — Keep the fast loop on the ESP32-S3. Start with timestamped logging and measure latency, packet loss and clock drift. / Hızlı döngüyü ESP32-S3 üzerinde tut. Zaman damgalı kayıtla başla, gecikmeyi, paket kaybını ve saat kaymasını ölç.
3. **System identification / Sistem tanımlama** — Estimate actuator lag, friction and backlash from synchronized STEP, wheel and IMU traces. Validate against separate runs. / Eşzamanlı STEP, tekerlek ve IMU kayıtlarından tahrik gecikmesini, sürtünmeyi ve boşluğu tahmin et. Ayrı koşularla doğrula.
4. **Adaptive control / Adaptif kontrol** — Compare bounded gain changes with fixed gains using pitch RMS, saturation, recovery and drift. Establish fallback criteria. / Sınırlı kazanç değişimlerini sabit kazançlarla açı RMS, doyum, toparlanma ve sürüklenme üzerinden karşılaştır. Geri dönüş ölçütlerini belirle.
5. **Online learning / Çevrimiçi öğrenme** — Evaluate predictions in observation mode before considering actuator access. Require independent safety limits and rollback on stale data. / Aktüatör erişimini değerlendirmeden önce tahminleri gözlem modunda sınayarak bağımsız emniyet sınırlarını ve eski veride geri dönüşü doğrula.
