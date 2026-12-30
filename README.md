# Self-balancing robot

[Türkçe](README_TR.md) · [Project status](PROJECT_STATUS.md) · [Roadmap](ROADMAP.md)

A two-wheel prototype uses an ESP32-S3 to estimate pitch from an MPU6050 and command two JSS-556 stepper drives. The local Wi-Fi dashboard offers calibration, balance, manual driving and telemetry export.

<img src="media/robot-74.jpg" width="310" alt="Prototype showing the controller and battery"> <img src="media/model-chassis.png" width="310" alt="Chassis assembly preview">

[Front view](media/robot-75.jpg) · [Battery side](media/robot-68.jpg) · [Upper platform design](media/model-platform.png)

## What the tests show

| Release | Evidence |
| --- | --- |
| V2.2 BALANCE | Run 30 held the estimated pitch within ±0.5° for 60.051 s at panel sampling times. |
| V2.4 DRIVE | Run 2 lasted 106.596 s with peak absolute pitch of 1.799°. |
| V2.6 DRIVE | The last verified board release oscillated at neutral input. Run 2 reached −2.731° to +3.187° over 23.379 s. |
| V2.7 | The joystick candidate passed desktop checks. Hardware testing is pending. |

The robot has no wheel encoders. STEP counts and frequency describe commanded motion. Wheel travel, slip and backlash require independent measurements.

[Field data and plots](field/README.md) · [Offline results](offline/README.md) · [Wiring](hardware/wiring-v2.6.svg) · [Parameters and calibration](hardware/README.md)

## Firmware

- [V2.6](firmware/verified-v2.6/DengeRobotu_V2_6_BALANCE) · [Eight-direction panel](media/panel-v2.6.png)
- [V2.7](firmware/candidate-v2.7/DengeRobotu_V2_7_BALANCE) · [Joystick panel](media/panel-v2.7.png)

Each Arduino sketch embeds its interface in `Dashboard.h`. See `Firmware.cpp` for the estimator and BALANCE loop, `Drive26.h` or `Drive27.h` for DRIVE and `FlightLog.h` for telemetry. The mobile screenshots show diagnostic mode with STEP disabled.

The recorded build used Arduino-ESP32 3.3.12, ESP32-S3, 16 MB flash, OPI PSRAM and the app3M_fat9M_16MB partition. Replace the redacted `AP_PASS` locally before building. The dashboard uses HTTP at 192.168.4.1. Support the chassis and verify independent power isolation before motion tests. STOP disables STEP while drivers may remain energized.

[PSO-PID optimization](https://github.com/eyupdrms/pso-pid-optimization) contains the separate optimization work.

## Credits and licensing

The project team contributed the mechanical design and assembly. The two assembly previews illustrate the design. The active upper platform is outside the chassis tests.

The [MIT License](firmware/LICENSE) covers the original firmware and embedded web interface code in both versions only. The mechanical design images, photographs, screenshots, documents, plots and telemetry fall outside its scope. [Licensing details](LICENSING.md)
