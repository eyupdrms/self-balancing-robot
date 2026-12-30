# Field telemetry / Saha telemetrisi

UTF-8 CSV · `ms` board time / kart zamanı · `seq` sample index / örnek sırası · `angle` estimated pitch / tahmini eğim (°) · `rate`, `filteredRate` gyro (°/s) · `vel` command / komut (Hz) · `accel` (Hz/s) · `cl`, `cr` signed pulse counts / işaretli darbe sayıları · `satF`, `satA` frequency and acceleration saturation / frekans ve ivme doyumu.

| Test | Data / Veri | Plot / Grafik | Scope / Kapsam |
| --- | --- | --- | --- |
| V2.2 BALANCE | [CSV](v2.2-balance.csv) | [PNG](v2.2-balance.png) | 641 panel rows / panel satırı |
| V2.4 DRIVE #2 | [CSV](v2.4-drive.csv) | [PNG](v2.4-drive.png) | 10,675 active samples + stop / etkin örnek + durdurma |
| V2.6 DRIVE #2 | [CSV](v2.6-neutral.csv) | [PNG](v2.6-neutral.png) | 2,342 active samples + stop / etkin örnek + durdurma |

V2.2 run 30 used 267 panel samples over 60.051 s for the 0.189° RMS result. The full run peaked at 2.066°. Five status text columns were omitted. V2.4 sampled at about 100 Hz and recorded four additional I²C errors without frequency or acceleration saturation.

V2.2 koşu 30 için 0,189° RMS, 60,051 s içindeki 267 panel örneğinden hesaplandı. Tam koşuda tepe 2,066° oldu. Beş durum metni sütunu çıkarıldı. V2.4 yaklaşık 100 Hz hızında dört ek I²C hatası kaydetti. Frekans ve ivme doyumu görülmedi.

## V2.6 neutral / Nötr

The source workbook stored one CSV row per cell in `in!A1:A2344`. Time starts at the first sample. The operator stopped the run. The first error counter increase occurred at 10.436 s. A 2.78 Hz component appeared in pitch, gyro and acceleration command.

Kaynak Excel dosyasında `in!A1:A2344` hücrelerinin her biri bir CSV satırı içeriyordu. Zaman ilk örnekte başlar. Koşuyu operatör durdurdu. İlk hata sayacı artışı 10,436 s’de görüldü. Eğim, gyro ve ivme komutunda 2,78 Hz bileşeni belirgindi.

| Metric / Ölçüt | 0–9.996 s | 0–23.379 s |
| --- | ---: | ---: |
| Samples / Örnek | 1002 | 2342 |
| Pitch range / Eğim aralığı (°) | −2.731…+3.023 | −2.731…+3.187 |
| Pitch SD / Eğim standart sapması (°) | 1.199 | 1.122 |
| Acceleration saturation / İvme doyumu | 348 | 866 |
| Balance priority / Denge önceliği | 787 | 2018 |

Original workbook SHA-256 / Kaynak Excel özeti

`9BFE352996201C5EC489090E6216BF9296D41E268CEDBDA4812738C8E57B37A9`
