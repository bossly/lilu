#include "Clock.h"

#include <Arduino.h>

#include <Preferences.h>
#include <WiFi.h>
#include <sys/time.h>

namespace {

const char* const KYIV_TZ = "EET-2EEST,M3.5.0/3,M10.5.0/4"; // same as Keira's clock service
const uint32_t EARLIEST_SEC = 1735689600; // 2025-01-01: anything earlier means the time was never set
const uint32_t CONNECT_MS = 10000;
const uint32_t NTP_MS = 8000;

// Keira keeps each password under this hash of the network's name (keira/src/services/network/network.cpp).
String keiraHash(const String& input) {
    uint64_t hash = 0;
    for (int i = 0; i < input.length(); i++) {
        hash = (hash << 5) - hash + input[i];
    }
    char buffer[9];
    snprintf(buffer, sizeof(buffer), "%08x", (unsigned int)hash);
    return String(buffer);
}

bool readKeiraNetwork(String& ssid, String& password) {
    Preferences prefs;
    if (!prefs.begin("network", true)) {
        return false;
    }
    if (prefs.isKey("last_ssid")) {
        ssid = prefs.getString("last_ssid");
        String key = keiraHash(ssid) + "_pw";
        password = prefs.isKey(key.c_str()) ? prefs.getString(key.c_str()) : "";
    }
    prefs.end();
    return ssid.length() > 0;
}

bool waitFor(bool (*done)(), uint32_t ms) {
    uint32_t start = millis();
    while (!done()) {
        if (millis() - start >= ms) {
            return false;
        }
        delay(100);
    }
    return true;
}

} // namespace

void Clock::begin() {
    setenv("TZ", KYIV_TZ, 1);
    tzset();
}

bool Clock::known() {
    return now() >= EARLIEST_SEC;
}

bool Clock::syncOverWifi() {
    String ssid, password;
    if (!readKeiraNetwork(ssid, password)) {
        Serial.println("Lilu: no WiFi network saved in Keira");
        return false;
    }
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), password.c_str());
    bool online = waitFor([] { return WiFi.status() == WL_CONNECTED; }, CONNECT_MS);
    if (online) {
        configTzTime(KYIV_TZ, "ua.pool.ntp.org", "pool.ntp.org");
        waitFor(known, NTP_MS);
    } else {
        Serial.println("Lilu: could not connect to " + ssid);
    }
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    return known();
}

void Clock::set(const struct tm& local) {
    struct tm copy = local;
    copy.tm_isdst = -1;
    struct timeval tv = {mktime(&copy), 0};
    settimeofday(&tv, nullptr);
}

uint32_t Clock::now() {
    return static_cast<uint32_t>(time(nullptr));
}

struct tm Clock::local(uint32_t sec) {
    time_t t = sec;
    struct tm result;
    localtime_r(&t, &result);
    return result;
}
