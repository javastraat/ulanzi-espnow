/*
 * Ulanzi UniversalMesh
 * © 2026 PD2EMC · Built on UniversalMesh by Joerg Stephan, PD8JO
 *
 * Free for everyone, no commercial use without the written consent of PD2EMC.
 * See LICENSE: https://github.com/javastraat/ulanzi-espnow
 */
#pragma once
// improv_wifi.h — WiFi setup over USB ("Improv Serial", https://www.improv-wifi.com/serial/).
// The web flasher uses it after installing: it shows the networks the clock can see, asks for the
// password and opens the clock's web page.

// Call in loop(). Never waits, so the display keeps running.
void improvLoop();
