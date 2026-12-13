#include <unity.h>

#include "RunnerGame.h"

void setUp() {
}
void tearDown() {
}

static const int ADULT = 63;

// A course with nothing on it unless a test puts it there.
static RunnerGame empty() {
    return RunnerGame(1, ADULT, false);
}

void test_jumps_only_from_the_floor_and_lands_again() {
    RunnerGame game = empty();
    TEST_ASSERT_TRUE(game.jump());
    game.update(100);
    TEST_ASSERT_GREATER_THAN_INT(0, game.height());
    TEST_ASSERT_FALSE(game.jump());
    game.update(1000);
    TEST_ASSERT_EQUAL_INT(0, game.height());
    TEST_ASSERT_TRUE(game.jump());
}

void test_a_jump_clears_two_boxes() {
    RunnerGame game = empty();
    game.jump();
    int highest = 0;
    for (int i = 0; i < 80; i++) {
        game.update(10);
        if (game.height() > highest) highest = game.height();
    }
    TEST_ASSERT_GREATER_THAN_INT(RunnerGame::sizeOf(RunnerGame::BOXES).height, highest);
}

void test_falling_brings_lilu_down_sooner() {
    RunnerGame slow = empty();
    RunnerGame fast = empty();
    slow.jump();
    fast.jump();
    slow.update(300);
    fast.update(300);
    fast.fall();
    slow.update(200);
    fast.update(200);
    TEST_ASSERT_LESS_THAN_INT(slow.height(), fast.height());
}

void test_score_and_speed_grow_with_time() {
    RunnerGame game = empty();
    float start = game.speed();
    game.update(5000);
    TEST_ASSERT_EQUAL_INT(50, game.score());
    TEST_ASSERT_TRUE(game.speed() > start);
    game.update(60000);
    TEST_ASSERT_TRUE(game.speed() <= RunnerGame::MAX_SPEED);
}

void test_running_into_a_cucumber_ends_the_game() {
    RunnerGame game = empty();
    game.add(RunnerGame::CUCUMBER, 120);
    game.update(2000);
    TEST_ASSERT_TRUE(game.over());
    TEST_ASSERT_EQUAL_INT(RunnerGame::CUCUMBER, game.hitBy());
    int score = game.score();
    game.update(1000);
    TEST_ASSERT_EQUAL_INT(score, game.score()); // nothing moves after the end
}

void test_jumping_in_time_clears_a_cucumber() {
    RunnerGame game = empty();
    game.add(RunnerGame::CUCUMBER, 120);
    // The cucumber reaches Lilu after about 0.45 s and is past her after about 1 s; a jump keeps Lilu
    // high enough for 0.75 s.
    game.update(300);
    game.jump();
    game.update(2000);
    TEST_ASSERT_FALSE(game.over());
}

void test_a_crow_misses_lilu_on_the_floor() {
    RunnerGame game = empty();
    game.add(RunnerGame::CROW, 120);
    game.update(2000);
    TEST_ASSERT_FALSE(game.over());
}

void test_a_crow_hits_a_jumping_lilu() {
    RunnerGame game = empty();
    game.add(RunnerGame::CROW, 120);
    game.update(200);
    game.jump();
    game.update(2000);
    TEST_ASSERT_TRUE(game.over());
    TEST_ASSERT_EQUAL_INT(RunnerGame::CROW, game.hitBy());
}

void test_a_fish_caught_in_a_jump_adds_points() {
    RunnerGame game = empty();
    game.add(RunnerGame::FISH, 120);
    game.update(200);
    game.jump();
    game.update(600);
    TEST_ASSERT_FALSE(game.over());
    TEST_ASSERT_EQUAL_INT(1, game.takeCaughtFish());
    TEST_ASSERT_EQUAL_INT(8 + RunnerGame::FISH_POINTS, game.score());
    TEST_ASSERT_EQUAL_INT(0, game.takeCaughtFish());
    TEST_ASSERT_EQUAL_INT(1, game.fish()); // the run still remembers it
}

void test_a_fish_floats_over_a_running_lilu() {
    RunnerGame game = empty();
    game.add(RunnerGame::FISH, 120);
    game.update(2000);
    TEST_ASSERT_EQUAL_INT(0, game.takeCaughtFish());
}

void test_the_same_seed_gives_the_same_course() {
    RunnerGame a(42, ADULT);
    RunnerGame b(42, ADULT);
    for (int i = 0; i < 40; i++) {
        a.update(100);
        b.update(100);
    }
    for (int i = 0; i < RunnerGame::MAX_THINGS; i++) {
        TEST_ASSERT_EQUAL_INT(a.thing(i).kind, b.thing(i).kind);
        TEST_ASSERT_EQUAL_INT(static_cast<int>(a.thing(i).x), static_cast<int>(b.thing(i).x));
    }
}

void test_things_come_by_themselves() {
    RunnerGame game(7, ADULT);
    game.update(1500);
    bool any = false;
    for (int i = 0; i < RunnerGame::MAX_THINGS; i++) {
        any |= game.thing(i).kind != RunnerGame::NOTHING;
    }
    TEST_ASSERT_TRUE(any);
}

// The course must always be passable: a Lilu that jumps at the right time never hits a box or cucumber.
void test_a_perfect_player_can_keep_running() {
    for (uint32_t seed = 1; seed <= 20; seed++) {
        RunnerGame game(seed, ADULT);
        for (int t = 0; t < 60000 && !game.over(); t += 10) {
            for (int i = 0; i < RunnerGame::MAX_THINGS; i++) {
                const RunnerGame::Thing& thing = game.thing(i);
                bool obstacle = thing.kind == RunnerGame::CUCUMBER || thing.kind == RunnerGame::BOX ||
                                thing.kind == RunnerGame::BOXES;
                float ahead = thing.x - (RunnerGame::CAT_X + RunnerGame::CAT_WIDTH);
                if (obstacle && ahead > 0 && ahead < game.speed() * 0.12f) game.jump();
            }
            game.update(10);
        }
        TEST_ASSERT_TRUE_MESSAGE(
            game.hitBy() != RunnerGame::CUCUMBER && game.hitBy() != RunnerGame::BOX &&
                game.hitBy() != RunnerGame::BOXES,
            "a jump in time should clear every box and cucumber"
        );
    }
}

void test_a_hundred_points_is_a_win() {
    RunnerGame game = empty();
    game.update(9900);
    TEST_ASSERT_FALSE(game.won());
    game.update(100);
    TEST_ASSERT_TRUE(game.won());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_jumps_only_from_the_floor_and_lands_again);
    RUN_TEST(test_a_jump_clears_two_boxes);
    RUN_TEST(test_falling_brings_lilu_down_sooner);
    RUN_TEST(test_score_and_speed_grow_with_time);
    RUN_TEST(test_running_into_a_cucumber_ends_the_game);
    RUN_TEST(test_jumping_in_time_clears_a_cucumber);
    RUN_TEST(test_a_crow_misses_lilu_on_the_floor);
    RUN_TEST(test_a_crow_hits_a_jumping_lilu);
    RUN_TEST(test_a_fish_caught_in_a_jump_adds_points);
    RUN_TEST(test_a_fish_floats_over_a_running_lilu);
    RUN_TEST(test_the_same_seed_gives_the_same_course);
    RUN_TEST(test_things_come_by_themselves);
    RUN_TEST(test_a_perfect_player_can_keep_running);
    RUN_TEST(test_a_hundred_points_is_a_win);
    return UNITY_END();
}
