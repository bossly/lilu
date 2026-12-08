#pragma once

#include <Preferences.h>

#include "Life.h"

// Keeps Lilu in flash while the console is off.
class Storage {
public:
    bool load(LifeState& state) {
        Preferences prefs;
        prefs.begin("lilu", true);
        size_t size = prefs.getBytesLength("life");
        bool loaded = false;
        if (size == sizeof(LifeState)) {
            loaded = prefs.getBytes("life", &state, sizeof(state)) == sizeof(state);
        } else if (size == sizeof(LifeStateV1)) {
            LifeStateV1 old;
            loaded = prefs.getBytes("life", &old, sizeof(old)) == sizeof(old) && old.version == 1;
            if (loaded) state = Life::upgrade(old);
        }
        prefs.end();
        return loaded && Life::isValid(state);
    }

    void save(const LifeState& state) {
        Preferences prefs;
        prefs.begin("lilu", false);
        if (prefs.putBytes("life", &state, sizeof(state)) != sizeof(state)) {
            Serial.println("Lilu: could not save to flash");
        }
        prefs.end();
    }
};
