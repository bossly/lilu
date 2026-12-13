#pragma once

#include <stdint.h>

// How fast Lilu lives in Arcade mode: 100 is normal, 50 is half as fast, 6000 turns minutes into seconds (for
// testing). Pet mode always follows the real clock.
static const uint32_t LIFE_SPEED_PERCENT = 100;

static const int CAT_COUNT = 4;

enum class Mode { Arcade, Pet };
enum class Stage { Egg, Kitten, Adult };
enum class Need { Food, Mood, Energy, Cleanliness };
// What Lilu shows. When several apply, the one listed last wins.
enum class Mood { Fine, Playful, Sleepy, Sad, Angry, Hungry, Asleep, Sick, Dead };
// The menu icons, in the order tools/make_sprites.py draws them.
enum class Care { Food, Play, Clean, Sleep, Heal, Stats };
static const int CARE_COUNT = 6;

// Pet mode sleeps through the night by the clock.
static const int NIGHT_START_HOUR = 22;
static const int MORNING_HOUR = 7;

inline bool isNightHour(int hour) {
    return hour >= NIGHT_START_HOUR || hour < MORNING_HOUR;
}

// How one mode lives. Times are in milliseconds.
struct Rules {
    uint32_t growMs; // from hatching to grown up
    uint32_t foodHeartMs; // awake time for a need to lose one heart
    uint32_t moodHeartMs;
    uint32_t energyHeartMs;
    uint32_t refillHeartMs; // sleep that gives back one heart of energy
    uint32_t messEveryMs;
    uint32_t sickAfterMs; // with no food or a full mess
    uint32_t deathAfterMs; // with food, mood and cleanliness all empty
    uint32_t pettingMs;
    uint8_t mealHearts;
    uint8_t gameHearts;
    uint8_t winHearts;
    bool followsClock; // sleeps at night, and the needs rest while asleep
    uint32_t dayMs; // a "day" for achievements
};

static const uint32_t MINUTE_MS = 60000;
static const uint32_t HOUR_MS = 60 * MINUTE_MS;

static const Rules ARCADE_RULES = {
    15 * MINUTE_MS, // grow
    10 * MINUTE_MS, // food heart
    14 * MINUTE_MS, // mood heart
    20 * MINUTE_MS, // energy heart
    MINUTE_MS, // refill heart
    20 * MINUTE_MS, // mess every
    10 * MINUTE_MS, // sick after
    30 * MINUTE_MS, // death after
    20000, // petting
    1, // meal hearts
    1, // game hearts
    2, // win hearts
    false, // follows clock
    HOUR_MS, // day: an hour of play
};

static const Rules PET_RULES = {
    24 * HOUR_MS, // grow
    90 * MINUTE_MS, // food heart
    4 * HOUR_MS, // mood heart
    4 * HOUR_MS, // energy heart
    2 * HOUR_MS, // refill heart
    5 * HOUR_MS, // mess every
    2 * HOUR_MS, // sick after
    12 * HOUR_MS, // death after
    10 * MINUTE_MS, // petting
    4, // meal hearts
    4, // game hearts
    4, // win hearts
    true, // follows clock
    24 * HOUR_MS, // day
};

// The save format before modes existed, so an old Lilu can be loaded.
struct LifeStateV1 {
    uint32_t version;
    uint32_t ageMs;
    uint32_t foodMs;
    uint32_t moodMs;
    uint32_t energyMs;
    uint32_t messMs;
    uint32_t neglectMs;
    uint8_t cat;
    uint8_t mess;
    uint8_t sick;
    uint8_t asleep;
};

// The save format before achievements, so a Lilu from then can be loaded.
struct LifeStateV2 {
    uint32_t version;
    uint8_t mode;
    uint8_t cat;
    uint8_t mess;
    uint8_t sick;
    uint8_t asleep;
    uint8_t night;
    uint8_t dead;
    uint8_t unused;
    uint64_t ageMs;
    uint32_t foodMs; // time left until the need is empty
    uint32_t moodMs;
    uint32_t energyMs;
    uint32_t messMs; // time since the last mess
    uint32_t neglectMs;
    uint32_t dyingMs; // time with every need empty
    uint32_t wokeMs; // time awake at night since the last care
    uint32_t clockSec; // Pet mode: the real time this state is for, in Unix seconds
};

// Saved to flash as is: change VERSION when the fields change.
struct LifeState {
    enum : uint32_t { VERSION = 3 };
    uint32_t version;
    uint8_t mode;
    uint8_t cat;
    uint8_t mess;
    uint8_t sick;
    uint8_t asleep;
    uint8_t night;
    uint8_t dead;
    uint8_t unused;
    uint64_t ageMs;
    uint32_t foodMs; // time left until the need is empty
    uint32_t moodMs;
    uint32_t energyMs;
    uint32_t messMs; // time since the last mess
    uint32_t neglectMs;
    uint32_t dyingMs; // time with every need empty
    uint32_t wokeMs; // time awake at night since the last care
    uint32_t clockSec; // Pet mode: the real time this state is for, in Unix seconds
    uint32_t cleanMs; // time since the mess last piled up to two
    uint32_t snackMs; // time since the first snack of the day
    uint8_t snacks; // meals while already fed, within a day
    uint8_t padding[7];
};

static_assert(sizeof(LifeState) != sizeof(LifeStateV2), "Storage tells the save versions apart by size");

// How Lilu is doing. Knows nothing about the screen or buttons; time comes in as milliseconds.
class Life {
public:
    enum : int { HEARTS = 4 };
    enum : uint32_t {
        HATCH_MS = 10000,
        SNACK_FROM_HEARTS = 3, // a meal while this full is a snack
        SLEEPY_BACK_MS = 15 * MINUTE_MS, // woken at night, Lilu goes back to sleep after this
        MAX_CATCH_UP_SEC = 30 * 24 * 3600,
    };

    explicit Life(int cat, Mode mode = Mode::Arcade) : s() {
        s.version = LifeState::VERSION;
        s.mode = static_cast<uint8_t>(mode);
        s.cat = cat;
        s.foodMs = full(rules().foodHeartMs);
        s.moodMs = full(rules().moodHeartMs);
        s.energyMs = full(rules().energyHeartMs);
    }

    explicit Life(const LifeState& saved) : s(saved) {
    }

    static bool isValid(const LifeState& s) {
        if (s.version != LifeState::VERSION || s.mode > static_cast<uint8_t>(Mode::Pet)) {
            return false;
        }
        const Rules& r = rulesFor(static_cast<Mode>(s.mode));
        return s.cat < CAT_COUNT && s.mess <= HEARTS && s.foodMs <= full(r.foodHeartMs) &&
               s.moodMs <= full(r.moodHeartMs) && s.energyMs <= full(r.energyHeartMs);
    }

    // An old save becomes an Arcade life.
    static LifeState upgrade(const LifeStateV1& old) {
        LifeState s = LifeState();
        s.version = LifeState::VERSION;
        s.mode = static_cast<uint8_t>(Mode::Arcade);
        s.cat = old.cat;
        s.mess = old.mess;
        s.sick = old.sick;
        s.asleep = old.asleep;
        s.ageMs = old.ageMs;
        s.foodMs = old.foodMs;
        s.moodMs = old.moodMs;
        s.energyMs = old.energyMs;
        s.messMs = old.messMs;
        s.neglectMs = old.neglectMs;
        return s;
    }

    // A save from before achievements keeps everything; the new counters start at zero.
    static LifeState upgrade(const LifeStateV2& old) {
        LifeState s = LifeState();
        s.version = LifeState::VERSION;
        s.mode = old.mode;
        s.cat = old.cat;
        s.mess = old.mess;
        s.sick = old.sick;
        s.asleep = old.asleep;
        s.night = old.night;
        s.dead = old.dead;
        s.ageMs = old.ageMs;
        s.foodMs = old.foodMs;
        s.moodMs = old.moodMs;
        s.energyMs = old.energyMs;
        s.messMs = old.messMs;
        s.neglectMs = old.neglectMs;
        s.dyingMs = old.dyingMs;
        s.wokeMs = old.wokeMs;
        s.clockSec = old.clockSec;
        return s;
    }

    static const Rules& rulesFor(Mode mode) {
        return mode == Mode::Pet ? PET_RULES : ARCADE_RULES;
    }

    const LifeState& state() const {
        return s;
    }

    const Rules& rules() const {
        return rulesFor(mode());
    }

    void update(uint32_t ms) {
        bool wasEgg = stage() == Stage::Egg;
        s.ageMs += ms;
        if (wasEgg || s.dead) {
            return;
        }
        bool needsRest = s.asleep && rules().followsClock;
        updateCounters(ms);
        updateSleep(ms);
        if (!needsRest) {
            take(s.foodMs, ms);
            take(s.moodMs, ms);
            updateMess(ms);
            updateHealth(ms);
        }
    }

    // Pet mode: falls asleep at nightfall and wakes up in the morning.
    void setNight(bool night) {
        if (!rules().followsClock || night == static_cast<bool>(s.night)) {
            return;
        }
        s.night = night;
        if (stage() != Stage::Egg && !s.dead) {
            s.asleep = night;
            s.wokeMs = 0;
        }
    }

    // Pet mode: lives through the time from the saved clock to `nowSec`, a minute at a time.
    // hourAt(sec) gives the local hour of a Unix time.
    template <class HourAt>
    void catchUp(uint32_t nowSec, HourAt hourAt) {
        if (!rules().followsClock) {
            return;
        }
        if (s.clockSec != 0 && nowSec > s.clockSec) {
            uint32_t from = nowSec - s.clockSec > MAX_CATCH_UP_SEC ? nowSec - MAX_CATCH_UP_SEC : s.clockSec;
            for (uint32_t t = from; t < nowSec; t += 60) {
                setNight(isNightHour(hourAt(t)));
                update(nowSec - t < 60 ? (nowSec - t) * 1000 : MINUTE_MS);
            }
        }
        s.clockSec = nowSec;
    }

    // Pet mode: remember which real time this life is at, without living through it.
    void setClock(uint32_t nowSec) {
        s.clockSec = nowSec;
    }

    // The care actions return false when Lilu refuses or there is nothing to do.

    bool feed() {
        if (!awake() || hearts(Need::Food) == HEARTS) {
            return false;
        }
        if (hearts(Need::Food) >= SNACK_FROM_HEARTS) {
            if (s.snacks == 0) s.snackMs = 0;
            if (s.snacks < 255) s.snacks++;
        }
        give(s.foodMs, rules().mealHearts * rules().foodHeartMs, full(rules().foodHeartMs));
        cared();
        return true;
    }

    bool pet() {
        if (!awake()) {
            return false;
        }
        give(s.moodMs, rules().pettingMs, full(rules().moodHeartMs));
        cared();
        return true;
    }

    bool canPlay() const {
        return awake() && !s.sick;
    }

    void finishGame(bool won) {
        uint32_t hearts = won ? rules().winHearts : rules().gameHearts;
        give(s.moodMs, hearts * rules().moodHeartMs, full(rules().moodHeartMs));
        cared();
    }

    bool clean() {
        if (s.dead || s.mess == 0) {
            return false;
        }
        s.mess = 0;
        s.messMs = 0;
        cared();
        return true;
    }

    bool toggleSleep() {
        if (stage() == Stage::Egg || s.dead) {
            return false;
        }
        bool bedtime = s.night && rules().followsClock;
        if (!s.asleep && !bedtime && hearts(Need::Energy) == HEARTS) {
            return false;
        }
        s.asleep = !s.asleep;
        s.wokeMs = 0;
        return true;
    }

    bool heal() {
        if (s.dead || !s.sick) {
            return false;
        }
        s.sick = false;
        s.neglectMs = 0;
        cared();
        return true;
    }

    Mode mode() const {
        return static_cast<Mode>(s.mode);
    }

    Stage stage() const {
        return s.ageMs < HATCH_MS ? Stage::Egg : s.ageMs < HATCH_MS + rules().growMs ? Stage::Kitten : Stage::Adult;
    }

    int hearts(Need need) const {
        switch (need) {
            case Need::Food:
                return heartsLeft(s.foodMs, rules().foodHeartMs);
            case Need::Mood:
                return heartsLeft(s.moodMs, rules().moodHeartMs);
            case Need::Energy:
                return heartsLeft(s.energyMs, rules().energyHeartMs);
            default:
                return HEARTS - s.mess;
        }
    }

    Mood mood() const {
        if (s.dead) return Mood::Dead;
        if (stage() == Stage::Egg) return Mood::Fine;
        if (s.sick) return Mood::Sick;
        if (s.asleep) return Mood::Asleep;
        if (hearts(Need::Food) <= 1) return Mood::Hungry;
        if (hearts(Need::Cleanliness) <= 1) return Mood::Angry;
        if (hearts(Need::Mood) == 0) return Mood::Sad;
        if ((s.night && rules().followsClock) || hearts(Need::Energy) <= 1) return Mood::Sleepy;
        if (hearts(Need::Mood) == 1) return Mood::Playful;
        return Mood::Fine;
    }

    bool needs(Care care) const {
        if (s.dead) {
            return false;
        }
        switch (care) {
            case Care::Food:
                return hearts(Need::Food) == 0;
            case Care::Play:
                return hearts(Need::Mood) == 0;
            case Care::Clean:
                return hearts(Need::Cleanliness) == 0;
            case Care::Heal:
                return s.sick;
            default:
                return false; // Lilu falls asleep without help
        }
    }

    int cat() const {
        return s.cat;
    }
    int mess() const {
        return s.mess;
    }
    bool sick() const {
        return s.sick;
    }
    bool asleep() const {
        return s.asleep;
    }
    bool dead() const {
        return s.dead;
    }
    uint32_t ageMinutes() const {
        return static_cast<uint32_t>(s.ageMs / MINUTE_MS);
    }
    bool night() const {
        return s.night && rules().followsClock;
    }
    // Whole days since hatching, in the mode's days.
    uint32_t daysAlive() const {
        return stage() == Stage::Egg ? 0 : static_cast<uint32_t>((s.ageMs - HATCH_MS) / rules().dayMs);
    }
    // A whole day passed without two messes piling up.
    bool cleanDayDone() const {
        return s.cleanMs >= rules().dayMs;
    }
    int snacksToday() const {
        return s.snacks;
    }

private:
    static uint32_t full(uint32_t heartMs) {
        return HEARTS * heartMs;
    }

    static void take(uint32_t& left, uint32_t ms) {
        left = left > ms ? left - ms : 0;
    }

    static void give(uint32_t& left, uint64_t ms, uint32_t max) {
        left = left + ms < max ? static_cast<uint32_t>(left + ms) : max;
    }

    // Rounded up, so a need shows as empty only when it really is.
    static int heartsLeft(uint32_t left, uint32_t heartMs) {
        return (left + heartMs - 1) / heartMs;
    }

    bool awake() const {
        return stage() != Stage::Egg && !s.asleep && !s.dead;
    }

    void cared() {
        s.wokeMs = 0;
    }

    void updateCounters(uint32_t ms) {
        const uint32_t day = rules().dayMs;
        s.cleanMs = s.mess >= 2 ? 0 : (s.cleanMs + ms < day ? s.cleanMs + ms : day);
        if (s.snacks > 0) {
            s.snackMs += ms;
            if (s.snackMs >= day) s.snacks = 0;
        }
    }

    void updateSleep(uint32_t ms) {
        const Rules& r = rules();
        const uint32_t max = full(r.energyHeartMs);
        bool bedtime = s.night && r.followsClock;
        if (s.asleep) {
            give(s.energyMs, static_cast<uint64_t>(ms) * r.energyHeartMs / r.refillHeartMs, max);
            s.asleep = bedtime || s.energyMs < max;
        } else {
            take(s.energyMs, ms);
            s.wokeMs = bedtime ? s.wokeMs + ms : 0;
            s.asleep = s.energyMs == 0 || s.wokeMs >= SLEEPY_BACK_MS;
            if (s.asleep) s.wokeMs = 0;
        }
    }

    void updateMess(uint32_t ms) {
        if (s.asleep || s.mess == HEARTS) {
            return;
        }
        s.messMs += ms;
        if (s.messMs >= rules().messEveryMs) {
            s.messMs = 0;
            s.mess++;
            if (s.mess >= 2) s.cleanMs = 0;
        }
    }

    void updateHealth(uint32_t ms) {
        bool neglected = hearts(Need::Food) == 0 || hearts(Need::Cleanliness) == 0;
        s.neglectMs = neglected ? s.neglectMs + ms : 0;
        if (s.neglectMs >= rules().sickAfterMs) {
            s.sick = true;
        }
        bool empty = hearts(Need::Food) == 0 && hearts(Need::Cleanliness) == 0 && hearts(Need::Mood) == 0;
        s.dyingMs = empty ? s.dyingMs + ms : 0;
        if (s.dyingMs >= rules().deathAfterMs) {
            s.dead = true;
            s.asleep = false;
            s.sick = false;
        }
    }

    LifeState s;
};
