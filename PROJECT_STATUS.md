# Project status / Proje durumu

30 December 2026 · 30 Aralık 2026

## Board / Kart

V2.6 is the last recorded ESP32-S3 installation. The 1,038,496-byte application write passed hash verification and UART confirmed startup. The board has not been read back for this snapshot. A separate V2.6 BALANCE success record was unavailable.

V2.6, ESP32-S3 üzerinde son kayıtlı sürüm. 1.038.496 baytlık uygulamanın yazma özeti ve UART açılışı doğrulandı. Bu rapor için kart yeniden okunmadı. V2.6 BALANCE için ayrı başarı kaydı bulunamadı.

## Open issue / Açık sorun

With zero drive and turn requests, V2.6 produced sustained pitch oscillations. The nominal model missed the oscillation and saturation. Suspected play between the wheel and key remains unconfirmed. Compare the two modes at matched release angles after checking the mechanical joint. Track both wheels and the chassis independently.

V2.6’da sürüş ve dönüş isteği sıfırken eğim salınımı sürdü. Nominal model salınımı ve doyumu yeniden üretemedi. Tekerlek ile kama arasındaki boşluk şüphesi doğrulama bekliyor. Mekanik bağlantı kontrolünden sonra aynı bırakma açısında iki modu karşılaştırmak, iki tekerleği ve şaseyi bağımsız izlemek gerekiyor.

## Candidate / Aday

V2.7 combines the V2.3 gains with joystick control and revised DRIVE limits. The candidate awaits physical validation. V2.7, V2.3 kazançlarını joystick ve güncellenmiş DRIVE sınırlarıyla birleştiriyor. Fiziksel doğrulama bekleniyor.

[Field / Saha](field/README.md) · [Offline / Çevrimdışı](offline/README.md) · [Hardware / Donanım](hardware/README.md)
