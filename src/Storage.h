#pragma once

#include <Preferences.h>

#include "Achievements.h"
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
        } else if (size == sizeof(LifeStateV2)) {
            LifeStateV2 old;
            loaded = prefs.getBytes("life", &old, sizeof(old)) == sizeof(old) && old.version == 2;
            if (loaded) state = Life::upgrade(old);
        } else if (size == sizeof(LifeStateV1)) {
            LifeStateV1 old;
            loaded = prefs.getBytes("life", &old, sizeof(old)) == sizeof(old) && old.version == 1;
            if (loaded) state = Life::upgrade(old);
        }
        prefs.end();
        return loaded && Life::isValid(state);
    }

    bool loadAchievements(AchievementState& state) {
        Preferences prefs;
        prefs.begin("lilu", true);
        bool loaded = prefs.getBytesLength("ach") == sizeof(state) &&
                      prefs.getBytes("ach", &state, sizeof(state)) == sizeof(state);
        prefs.end();
        return loaded && Achievements::isValid(state);
    }

    void saveAchievements(const AchievementState& state) {
        Preferences prefs;
        prefs.begin("lilu", false);
        prefs.putBytes("ach", &state, sizeof(state));
        prefs.end();
    }

    // The runner game's record.
    uint32_t loadBest() {
        Preferences prefs;
        prefs.begin("lilu", true);
        uint32_t best = prefs.isKey("best") ? prefs.getUInt("best") : 0;
        prefs.end();
        return best;
    }

    void saveBest(uint32_t best) {
        Preferences prefs;
        prefs.begin("lilu", false);
        prefs.putUInt("best", best);
        prefs.end();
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
