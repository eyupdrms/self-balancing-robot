/* DengeRobotu V2.7 BALANCE | ESP32-S3, Arduino-ESP32 3.x
 * Starts in DIAGNOSTIC with STEP inhibited. V2.2 speed PID + experimental DRIVE, no physical validation.
 * Keep the complete sketch directory together. See ../V2_7.md.
 */
#include <Arduino.h>
void robotSetup();
void robotLoop();
void setup(){robotSetup();}
void loop(){robotLoop();}
