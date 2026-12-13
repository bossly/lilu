#pragma once

#include <stdint.h>

#include "Life.h"

// The order must match ACHIEVEMENTS in tools/make_sprites.py.
enum class Achievement : uint8_t {
    Hatched,
    Grown,
    Collector,
    Day,
    Week,
    Winner,
    Runner,
    Champion,
    Fisher,
    Clean,
    Fatty,
    Doctor,
    NightOwl,
    Cuddles,
    Ghost,
};
static const int ACHIEVEMENT_COUNT = 15;

struct AchievementInfo {
    const char* name;
    const char* hint;
};

static const AchievementInfo ACHIEVEMENT_INFO[ACHIEVEMENT_COUNT] = {
    {"Вилупився", "вилупи яйце"},
    {"Дорослий", "виростити кошеня"},
    {"Колекціонер", "вилупи всіх 4 котиків"},
    {"Перший день", "Lilu живе цілий день"},
    {"Тиждень разом", "Lilu живе 7 днів"},
    {"Переможець", "виграй «Куди стрибне Lilu?»"},
    {"Бігун", "100 очок у «Бігу»"},
    {"Чемпіон", "300 очок у «Бігу»"},
    {"Рибалка", "5 рибок за один біг"},
    {"Чистюля", "день без двох купок"},
    {"Товстун", "5 перекусів за день"},
    {"Лікар", "вилікуй Lilu"},
    {"Нічна сова", "розбуди Lilu вночі"},
    {"Ніжність", "погладь Lilu 20 разів"},
    {"Привид", "Lilu помер"},
};

// Saved to flash apart from Lilu: a new egg keeps what was earned.
struct AchievementState {
    enum : uint32_t { VERSION = 1 };
    uint32_t version;
    uint32_t earned; // one bit for each Achievement
    uint16_t pets;
    uint8_t catsHatched; // one bit for each cat
    uint8_t padding;
};

// Knows what has been earned and what is new. Plain C++: the app tells it what happens.
class Achievements {
public:
    enum : int {
        WEEK_DAYS = 7,
        RUNNER_SCORE = 100,
        CHAMPION_SCORE = 300,
        FISHER_FISH = 5,
        FATTY_SNACKS = 5,
        CUDDLES_PETS = 20,
    };

    Achievements() : s() {
        s.version = AchievementState::VERSION;
    }

    explicit Achievements(const AchievementState& saved) : s(saved) {
    }

    static bool isValid(const AchievementState& state) {
        return state.version == AchievementState::VERSION && state.earned < (1u << ACHIEVEMENT_COUNT);
    }

    // Looks at how Lilu is doing; call it whenever Lilu's life moves on.
    void check(const Life& life) {
        if (life.stage() == Stage::Egg) {
            return;
        }
        earn(Achievement::Hatched);
        s.catsHatched |= 1 << life.cat();
        if (s.catsHatched == (1 << CAT_COUNT) - 1) earn(Achievement::Collector);
        if (life.stage() == Stage::Adult) earn(Achievement::Grown);
        if (life.dead()) {
            earn(Achievement::Ghost);
            return;
        }
        if (life.daysAlive() >= 1) earn(Achievement::Day);
        if (life.daysAlive() >= WEEK_DAYS) earn(Achievement::Week);
        if (life.cleanDayDone()) earn(Achievement::Clean);
        if (life.snacksToday() >= FATTY_SNACKS) earn(Achievement::Fatty);
    }

    void guessWon() {
        earn(Achievement::Winner);
    }

    void runEnded(int score, int fish) {
        if (score >= RUNNER_SCORE) earn(Achievement::Runner);
        if (score >= CHAMPION_SCORE) earn(Achievement::Champion);
        if (fish >= FISHER_FISH) earn(Achievement::Fisher);
    }

    void healed() {
        earn(Achievement::Doctor);
    }

    // Lilu was just woken up. In Pet mode only a wake-up at night counts.
    void wokeUp(const Life& life) {
        if (life.mode() == Mode::Arcade || life.night()) earn(Achievement::NightOwl);
    }

    void petted() {
        if (s.pets < CUDDLES_PETS) s.pets++;
        if (s.pets >= CUDDLES_PETS) earn(Achievement::Cuddles);
    }

    bool has(Achievement a) const {
        return s.earned & maskOf(a);
    }

    int count() const {
        int n = 0;
        for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
            n += has(static_cast<Achievement>(i));
        }
        return n;
    }

    // The next newly earned achievement, oldest first. Returns false when there is none.
    bool takeNew(Achievement& next) {
        if (queued == 0) {
            return false;
        }
        next = queue[0];
        queued--;
        for (int i = 0; i < queued; i++) {
            queue[i] = queue[i + 1];
        }
        return true;
    }

    const AchievementState& state() const {
        return s;
    }

private:
    static uint32_t maskOf(Achievement a) {
        return 1u << static_cast<int>(a);
    }

    void earn(Achievement a) {
        if (has(a)) {
            return;
        }
        s.earned |= maskOf(a);
        queue[queued++] = a; // each is earned once, so the queue never overflows
    }

    AchievementState s;
    Achievement queue[ACHIEVEMENT_COUNT];
    int queued = 0;
};
