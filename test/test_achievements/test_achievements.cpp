#include <unity.h>

#include "Achievements.h"

void setUp() {
}
void tearDown() {
}

static const uint32_t MINUTE = 60000;

static Life hatched(int cat = 0, Mode mode = Mode::Arcade) {
    Life life(cat, mode);
    life.update(Life::HATCH_MS);
    return life;
}

// Keeps Lilu fed, happy and clean while time passes, a step at a time.
static void care(Life& life, uint32_t ms, uint32_t step = 1000) {
    for (uint32_t t = 0; t < ms; t += step) {
        life.update(step);
        if (life.hearts(Need::Food) <= 1) life.feed();
        if (life.hearts(Need::Mood) <= 1) life.finishGame(true);
        life.clean();
    }
}

static int newCount(Achievements& a) {
    int n = 0;
    Achievement next;
    while (a.takeNew(next))
        n++;
    return n;
}

void test_an_egg_earns_nothing() {
    Achievements a;
    a.check(Life(0));
    TEST_ASSERT_EQUAL_INT(0, a.count());
}

void test_hatching_is_earned_once() {
    Achievements a;
    Life life = hatched();
    a.check(life);
    a.check(life);
    TEST_ASSERT_TRUE(a.has(Achievement::Hatched));
    TEST_ASSERT_EQUAL_INT(1, newCount(a));
    a.check(life);
    TEST_ASSERT_EQUAL_INT(0, newCount(a));
}

void test_new_achievements_come_out_oldest_first() {
    Achievements a;
    a.healed();
    a.guessWon();
    Achievement next;
    TEST_ASSERT_TRUE(a.takeNew(next));
    TEST_ASSERT_TRUE(next == Achievement::Doctor);
    TEST_ASSERT_TRUE(a.takeNew(next));
    TEST_ASSERT_TRUE(next == Achievement::Winner);
    TEST_ASSERT_FALSE(a.takeNew(next));
}

void test_collector_needs_every_cat_over_several_lives() {
    Achievements a;
    for (int cat = 0; cat < CAT_COUNT - 1; cat++)
        a.check(hatched(cat));
    TEST_ASSERT_FALSE(a.has(Achievement::Collector));
    a.check(hatched(CAT_COUNT - 1));
    TEST_ASSERT_TRUE(a.has(Achievement::Collector));
}

void test_growing_up_and_an_arcade_day() {
    Achievements a;
    Life life = hatched();
    care(life, 16 * MINUTE);
    a.check(life);
    TEST_ASSERT_TRUE(a.has(Achievement::Grown));
    TEST_ASSERT_FALSE(a.has(Achievement::Day));
    care(life, 45 * MINUTE);
    a.check(life);
    TEST_ASSERT_TRUE(a.has(Achievement::Day));
    TEST_ASSERT_TRUE(a.has(Achievement::Clean));
    TEST_ASSERT_FALSE(a.has(Achievement::Week));
}

void test_a_pet_day_is_a_real_day() {
    Achievements a;
    Life life = hatched(0, Mode::Pet);
    care(life, 23 * 60 * MINUTE, MINUTE);
    a.check(life);
    TEST_ASSERT_FALSE(a.has(Achievement::Day));
    care(life, 2 * 60 * MINUTE, MINUTE);
    a.check(life);
    TEST_ASSERT_TRUE(a.has(Achievement::Day));
}

void test_a_week_together() {
    Achievements a;
    Life life = hatched();
    care(life, 7 * 60 * MINUTE + MINUTE, 10000);
    a.check(life);
    TEST_ASSERT_TRUE(a.has(Achievement::Week));
}

void test_a_dead_lilu_earns_the_ghost_not_the_day() {
    Achievements a;
    Life life = hatched();
    for (int i = 0; i < 200 && !life.dead(); i++)
        life.update(MINUTE);
    TEST_ASSERT_TRUE(life.dead());
    a.check(life);
    TEST_ASSERT_TRUE(a.has(Achievement::Ghost));
    TEST_ASSERT_FALSE(a.has(Achievement::Day));
}

void test_five_snacks_make_a_fatty() {
    Achievements a;
    Life life = hatched();
    for (int i = 0; i < 5; i++) {
        life.update(10 * MINUTE + 1000); // food 3 hearts
        life.finishGame(true);
        life.clean();
        TEST_ASSERT_TRUE(life.feed());
    }
    a.check(life);
    TEST_ASSERT_TRUE(a.has(Achievement::Fatty));
}

void test_runner_scores_and_fish() {
    Achievements a;
    a.runEnded(99, 4);
    TEST_ASSERT_EQUAL_INT(0, a.count());
    a.runEnded(100, 5);
    TEST_ASSERT_TRUE(a.has(Achievement::Runner));
    TEST_ASSERT_TRUE(a.has(Achievement::Fisher));
    TEST_ASSERT_FALSE(a.has(Achievement::Champion));
    a.runEnded(300, 0);
    TEST_ASSERT_TRUE(a.has(Achievement::Champion));
}

void test_twenty_pets_are_cuddles() {
    Achievements a;
    for (int i = 0; i < 19; i++)
        a.petted();
    TEST_ASSERT_FALSE(a.has(Achievement::Cuddles));
    a.petted();
    TEST_ASSERT_TRUE(a.has(Achievement::Cuddles));
}

void test_a_night_owl_wakes_lilu_at_night_in_pet_mode() {
    Achievements a;
    Life day = hatched(0, Mode::Pet);
    a.wokeUp(day);
    TEST_ASSERT_FALSE(a.has(Achievement::NightOwl));
    Life night = hatched(0, Mode::Pet);
    night.setNight(true);
    a.wokeUp(night);
    TEST_ASSERT_TRUE(a.has(Achievement::NightOwl));
}

void test_any_wake_up_counts_in_arcade() {
    Achievements a;
    a.wokeUp(hatched());
    TEST_ASSERT_TRUE(a.has(Achievement::NightOwl));
}

void test_earned_achievements_survive_a_save() {
    Achievements a;
    a.healed();
    a.petted();
    Achievements loaded(a.state());
    TEST_ASSERT_TRUE(Achievements::isValid(loaded.state()));
    TEST_ASSERT_TRUE(loaded.has(Achievement::Doctor));
    TEST_ASSERT_EQUAL_INT(1, loaded.state().pets);
    TEST_ASSERT_EQUAL_INT(0, newCount(loaded)); // nothing new after loading
}

void test_a_broken_save_is_not_valid() {
    AchievementState state = {};
    TEST_ASSERT_FALSE(Achievements::isValid(state));
    state.version = AchievementState::VERSION;
    state.earned = 1u << ACHIEVEMENT_COUNT;
    TEST_ASSERT_FALSE(Achievements::isValid(state));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_an_egg_earns_nothing);
    RUN_TEST(test_hatching_is_earned_once);
    RUN_TEST(test_new_achievements_come_out_oldest_first);
    RUN_TEST(test_collector_needs_every_cat_over_several_lives);
    RUN_TEST(test_growing_up_and_an_arcade_day);
    RUN_TEST(test_a_pet_day_is_a_real_day);
    RUN_TEST(test_a_week_together);
    RUN_TEST(test_a_dead_lilu_earns_the_ghost_not_the_day);
    RUN_TEST(test_five_snacks_make_a_fatty);
    RUN_TEST(test_runner_scores_and_fish);
    RUN_TEST(test_twenty_pets_are_cuddles);
    RUN_TEST(test_a_night_owl_wakes_lilu_at_night_in_pet_mode);
    RUN_TEST(test_any_wake_up_counts_in_arcade);
    RUN_TEST(test_earned_achievements_survive_a_save);
    RUN_TEST(test_a_broken_save_is_not_valid);
    return UNITY_END();
}
