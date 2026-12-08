#pragma once

#include <stdint.h>
#include <time.h>

// The real time of day, for Pet mode. Lilka has no clock that runs while it is off, so the time comes
// from the internet over the WiFi network saved in Keira, or from the player.
class Clock {
public:
    // Sets the Kyiv time zone. Call once at start.
    static void begin();

    // Whether the time is known: set in this session, or kept by the chip since a restart.
    static bool known();

    // Connects to Keira's last WiFi network and gets the time online. Blocks for up to about 20 s.
    static bool syncOverWifi();

    static void set(const struct tm& local);

    static uint32_t now();
    static struct tm local(uint32_t sec);
    static int hourAt(uint32_t sec) {
        return local(sec).tm_hour;
    }
};
