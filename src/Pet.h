#pragma once

#include <stdint.h>

enum class Action { Idle, Happy, Eat, Meow, Sleep, Jump, Sick, Refuse, Hungry, Angry, Sad, Playful, Sleepy, Dead };

struct Animation {
    int firstFrame;
    int frameCount;
    uint32_t frameMs;
    uint32_t durationMs; // 0 - repeat until something else happens
};

// One entry per Action. tools/make_sprites.py writes the frames in this order.
static const Animation ANIMATIONS[] = {
    {0, 6, 400, 0}, // Idle
    {6, 2, 250, 2000}, // Happy
    {8, 2, 250, 3000}, // Eat
    {10, 2, 300, 1200}, // Meow
    {12, 2, 1000, 0}, // Sleep
    {14, 5, 100, 500}, // Jump
    {19, 2, 1000, 0}, // Sick
    {0, 1, 800, 800}, // Refuse: the idle frame, turning from side to side
    {21, 2, 500, 0}, // Hungry
    {23, 2, 400, 0}, // Angry
    {25, 2, 900, 0}, // Sad
    {27, 2, 300, 0}, // Playful
    {29, 2, 1200, 0}, // Sleepy
    {31, 2, 600, 0}, // Dead: a ghost
};
static const int FRAME_COUNT = 33;

// How Lilu moves. Time comes in as milliseconds, so this has no Arduino dependency.
class Pet {
public:
    enum : int { HOP = 20, MAX_X = 40, JUMP_HEIGHT = 18, SHAKE = 6, GHOST_HEIGHT = 24, GHOST_BOB = 6 };
    enum : uint32_t { WANDER_MIN_MS = 4000, WANDER_MAX_MS = 12000 };

    explicit Pet(uint32_t now, uint32_t seed = 1) : startedAt(now), random(seed) {
        planWander(now);
    }

    // Do something once, then go back to the rest pose.
    void act(Action action, uint32_t now) {
        fromX = toX = x(now);
        if (action != Action::Jump && action != Action::Refuse) {
            faceRoom();
        }
        start(action, now);
    }

    // What to do between actions: Idle, or a mood such as Sleep, Sick or Hungry.
    void rest(Action pose, uint32_t now) {
        if (pose == restPose) {
            return;
        }
        bool resting = current == restPose;
        restPose = pose;
        if (resting) {
            startRest(now);
        }
    }

    void hop(bool toTheRight, uint32_t now) {
        fromX = x(now);
        toX = fromX + (toTheRight ? HOP : -HOP);
        toX = toX > MAX_X ? MAX_X : toX < -MAX_X ? -MAX_X : toX;
        right = toTheRight;
        start(Action::Jump, now);
    }

    // Now and then, hop about. A playful Lilu hops too.
    void wander(uint32_t now) {
        bool lively = current == Action::Idle || current == Action::Playful;
        if (!lively || static_cast<int32_t>(now - wanderAt) < 0) {
            return;
        }
        hop(nextRandom() % 2, now);
        planWander(now);
    }

    void moveToMiddle() {
        fromX = toX = 0;
    }

    void update(uint32_t now) {
        uint32_t duration = animation().durationMs;
        if (duration > 0 && now - startedAt >= duration) {
            fromX = toX;
            startRest(now);
        }
    }

    Action action() const {
        return current;
    }

    bool facesRight(uint32_t now) const {
        return right != (shake(now) > 0);
    }

    // Sideways shake in pixels while refusing.
    int shake(uint32_t now) const {
        if (current != Action::Refuse) {
            return 0;
        }
        return (now - startedAt) / 200 % 2 ? SHAKE : -SHAKE;
    }

    int frame(uint32_t now) const {
        const Animation& a = animation();
        return a.firstFrame + (now - startedAt) / a.frameMs % a.frameCount;
    }

    // How far through the current animation, 0..99. Always 0 for repeating animations.
    int progress(uint32_t now) const {
        uint32_t duration = animation().durationMs;
        if (duration == 0) {
            return 0;
        }
        uint32_t elapsed = now - startedAt;
        return elapsed >= duration ? 99 : elapsed * 100 / duration;
    }

    // Offset from the middle of the screen.
    int x(uint32_t now) const {
        return fromX + (toX - fromX) * airborne(now) / 100;
    }

    // Height above the floor. The ghost floats, bobbing up and down.
    int height(uint32_t now) const {
        if (current == Action::Dead) {
            return GHOST_HEIGHT + (now - startedAt) / 600 % 2 * GHOST_BOB;
        }
        if (current != Action::Jump) {
            return 0;
        }
        int t = airborne(now);
        return JUMP_HEIGHT * 4 * t * (100 - t) / 10000;
    }

private:
    const Animation& animation() const {
        return ANIMATIONS[static_cast<int>(current)];
    }

    // 0..100 through the airborne part of a jump: the first and last frames are on the floor.
    int airborne(uint32_t now) const {
        int t = (progress(now) - 20) * 100 / 60;
        return t < 0 ? 0 : t > 100 ? 100 : t;
    }

    void start(Action action, uint32_t now) {
        current = action;
        startedAt = now;
    }

    void startRest(uint32_t now) {
        if (restPose != Action::Idle) {
            faceRoom();
        }
        start(restPose, now);
    }

    // Hearts, fish and so on appear in front of the pet, so turn to where they fit.
    void faceRoom() {
        if (toX != 0) {
            right = toX < 0;
        }
    }

    void planWander(uint32_t now) {
        wanderAt = now + WANDER_MIN_MS + nextRandom() % (WANDER_MAX_MS - WANDER_MIN_MS);
    }

    uint32_t nextRandom() {
        random = random * 1103515245 + 12345;
        return random >> 16;
    }

    Action current = Action::Idle;
    Action restPose = Action::Idle;
    uint32_t startedAt;
    uint32_t wanderAt = 0;
    uint32_t random;
    int fromX = 0;
    int toX = 0;
    bool right = false;
};
