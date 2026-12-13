#pragma once

#include <stdint.h>

// Lilu runs along the floor and jumps over things. Positions are screen pixels: x grows to the right,
// heights are measured up from the floor. Time comes in as milliseconds, so this has no Arduino dependency.
class RunnerGame {
public:
    enum Kind : uint8_t { NOTHING, CUCUMBER, BOX, BOXES, CROW, FISH };

    struct Thing {
        Kind kind;
        float x; // left edge
    };

    struct Size {
        int width;
        int height;
        int bottom; // height of the lower edge above the floor
    };

    enum : int {
        CAT_X = 30, // left edge of Lilu's body
        CAT_WIDTH = 42,
        SCREEN_WIDTH = 280,
        MAX_THINGS = 4,
        INSET = 3, // collision boxes shrink by this on each side, to be fair
        WIN_SCORE = 100,
        FISH_POINTS = 10,
        BOXES_FROM = 50, // score from which two boxes can come
        CROWS_FROM = 80,
    };

    static constexpr float GRAVITY = 1400; // px/s²
    static constexpr float JUMP_SPEED = 560; // px/s: about 112 px high, 0.8 s in the air
    static constexpr float FALL_SPEED = 500; // px/s down when ↓ is pressed
    static constexpr float START_SPEED = 120; // px/s
    static constexpr float MAX_SPEED = 240;
    static const uint32_t STEP_MS = 10;
    static const uint32_t POINT_MS = 100;

    // catHeight: how tall Lilu is on screen (kittens are smaller). With spawning off, nothing comes by
    // itself: tests place things with add().
    RunnerGame(uint32_t seed, int catHeight, bool spawning = true) :
        random(seed), catHeight(catHeight), spawning(spawning) {
        for (int i = 0; i < MAX_THINGS; i++) {
            things[i] = {NOTHING, 0};
        }
        gapLeft = SCREEN_WIDTH / 2;
    }

    static Size sizeOf(Kind kind) {
        switch (kind) {
            case CUCUMBER:
                return {36, 21, 0};
            case BOX:
                return {30, 27, 0};
            case BOXES:
                return {30, 54, 0};
            case CROW:
                return {30, 18, 70};
            case FISH:
                return {24, 18, 75};
            default:
                return {0, 0, 0};
        }
    }

    // Only from the floor. Returns whether Lilu jumped.
    bool jump() {
        if (over_ || height_ > 0) {
            return false;
        }
        speedUp = JUMP_SPEED;
        return true;
    }

    // Come down faster.
    void fall() {
        if (height_ > 0 && speedUp > -FALL_SPEED) {
            speedUp = -FALL_SPEED;
        }
    }

    void update(uint32_t ms) {
        timeLeft += ms;
        while (timeLeft >= STEP_MS && !over_) {
            timeLeft -= STEP_MS;
            step();
        }
    }

    // Puts a thing on the course; returns false when there is no room for it.
    bool add(Kind kind, float x) {
        for (int i = 0; i < MAX_THINGS; i++) {
            if (things[i].kind == NOTHING) {
                things[i] = {kind, x};
                return true;
            }
        }
        return false;
    }

    const Thing& thing(int i) const {
        return things[i];
    }
    bool over() const {
        return over_;
    }
    bool won() const {
        return score_ >= WIN_SCORE;
    }
    Kind hitBy() const {
        return hitBy_;
    }
    int score() const {
        return score_;
    }
    int height() const {
        return static_cast<int>(height_);
    }
    // How far the course has moved, for drawing the floor.
    int distance() const {
        return static_cast<int>(distance_);
    }
    float speed() const {
        float s = START_SPEED + score_ / 2.0f;
        return s < MAX_SPEED ? s : MAX_SPEED;
    }
    // All the fish caught in this run.
    int fish() const {
        return fish_;
    }
    // Counts the fish caught since the last call, so the app can beep.
    int takeCaughtFish() {
        int n = caughtFish;
        caughtFish = 0;
        return n;
    }

private:
    void step() {
        const float dt = STEP_MS / 1000.0f;
        if (height_ > 0 || speedUp > 0) {
            speedUp -= GRAVITY * dt;
            height_ += speedUp * dt;
            if (height_ <= 0) {
                height_ = 0;
                speedUp = 0;
            }
        }
        float moved = speed() * dt;
        distance_ += moved;
        for (int i = 0; i < MAX_THINGS; i++) {
            Thing& t = things[i];
            if (t.kind == NOTHING) continue;
            t.x -= moved;
            if (t.x + sizeOf(t.kind).width < 0) {
                t.kind = NOTHING;
            } else if (touches(t)) {
                if (t.kind == FISH) {
                    t.kind = NOTHING;
                    score_ += FISH_POINTS;
                    caughtFish++;
                    fish_++;
                } else {
                    over_ = true;
                    hitBy_ = t.kind;
                    return;
                }
            }
        }
        pointTime += STEP_MS;
        if (pointTime >= POINT_MS) {
            pointTime -= POINT_MS;
            score_++;
        }
        if (spawning) spawn(moved);
    }

    bool touches(const Thing& t) const {
        Size s = sizeOf(t.kind);
        bool acrossX = t.x + INSET < CAT_X + CAT_WIDTH - INSET && t.x + s.width - INSET > CAT_X + INSET;
        bool acrossY = s.bottom + INSET < height_ + catHeight - INSET && s.bottom + s.height - INSET > height_ + INSET;
        return acrossX && acrossY;
    }

    // A new thing comes in from the right once the last one is far enough away to land between them.
    void spawn(float moved) {
        gapLeft -= moved;
        if (gapLeft > 0) {
            return;
        }
        Kind kind = pick();
        if (!add(kind, SCREEN_WIDTH)) {
            return;
        }
        float airborne = 2 * JUMP_SPEED / GRAVITY; // seconds in the air
        gapLeft = sizeOf(kind).width + CAT_WIDTH + speed() * airborne + nextRandom() % 160;
    }

    Kind pick() {
        int roll = nextRandom() % 100;
        if (roll < 12) return FISH;
        if (roll < 25 && score_ >= CROWS_FROM) return CROW;
        if (roll < 38 && score_ >= BOXES_FROM) return BOXES;
        if (roll < 65) return BOX;
        return CUCUMBER;
    }

    uint32_t nextRandom() {
        random = random * 1103515245 + 12345;
        return random >> 16;
    }

    Thing things[MAX_THINGS];
    uint32_t random;
    int catHeight;
    bool spawning;
    float height_ = 0;
    float speedUp = 0;
    float gapLeft;
    float distance_ = 0;
    uint32_t timeLeft = 0;
    uint32_t pointTime = 0;
    int score_ = 0;
    int caughtFish = 0;
    int fish_ = 0;
    bool over_ = false;
    Kind hitBy_ = NOTHING;
};
