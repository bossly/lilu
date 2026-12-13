#include <unity.h>

#include "Life.h"

void setUp() {
}
void tearDown() {
}

static const uint32_t MINUTE = 60000;

static Life hatched() {
    Life life(0);
    life.update(Life::HATCH_MS);
    return life;
}

// Like real play: time passes in small steps.
static void pass(Life& life, uint32_t ms) {
    for (uint32_t t = 0; t < ms; t += 1000) {
        life.update(1000);
    }
}

void test_grows_from_egg_to_kitten_to_adult() {
    Life life(2);
    TEST_ASSERT_TRUE(life.stage() == Stage::Egg);
    life.update(10000);
    TEST_ASSERT_TRUE(life.stage() == Stage::Kitten);
    pass(life, 15 * MINUTE);
    TEST_ASSERT_TRUE(life.stage() == Stage::Adult);
    TEST_ASSERT_EQUAL_INT(2, life.cat());
}

void test_egg_needs_nothing() {
    Life life(0);
    life.update(9000);
    TEST_ASSERT_EQUAL_INT(4, life.hearts(Need::Food));
    TEST_ASSERT_FALSE(life.feed());
}

void test_needs_drop_one_heart_at_their_own_pace() {
    Life life = hatched();
    pass(life, 14 * MINUTE);
    TEST_ASSERT_EQUAL_INT(3, life.hearts(Need::Food));
    TEST_ASSERT_EQUAL_INT(3, life.hearts(Need::Mood));
    TEST_ASSERT_EQUAL_INT(4, life.hearts(Need::Energy));
}

void test_feeding_adds_a_heart_and_is_refused_when_full() {
    Life life = hatched();
    TEST_ASSERT_FALSE(life.feed());
    pass(life, 12 * MINUTE);
    TEST_ASSERT_TRUE(life.feed());
    TEST_ASSERT_EQUAL_INT(4, life.hearts(Need::Food));
}

void test_winning_a_game_cheers_more_than_losing() {
    Life winner = hatched();
    pass(winner, 44 * MINUTE);
    Life loser = winner;
    winner.finishGame(true);
    loser.finishGame(false);
    TEST_ASSERT_EQUAL_INT(1, winner.hearts(Need::Mood) - loser.hearts(Need::Mood));
}

void test_mess_lowers_cleanliness_until_cleaned() {
    Life life = hatched();
    TEST_ASSERT_FALSE(life.clean());
    pass(life, 20 * MINUTE);
    TEST_ASSERT_EQUAL_INT(1, life.mess());
    TEST_ASSERT_EQUAL_INT(3, life.hearts(Need::Cleanliness));
    TEST_ASSERT_TRUE(life.clean());
    TEST_ASSERT_EQUAL_INT(4, life.hearts(Need::Cleanliness));
}

void test_sleep_restores_energy_and_ends_when_full() {
    Life life = hatched();
    pass(life, 22 * MINUTE);
    TEST_ASSERT_EQUAL_INT(3, life.hearts(Need::Energy));
    TEST_ASSERT_TRUE(life.toggleSleep());
    TEST_ASSERT_TRUE(life.asleep());
    pass(life, 4 * MINUTE);
    TEST_ASSERT_FALSE(life.asleep());
    TEST_ASSERT_EQUAL_INT(4, life.hearts(Need::Energy));
}

void test_falls_asleep_when_energy_runs_out() {
    Life life = hatched();
    pass(life, 80 * MINUTE);
    TEST_ASSERT_TRUE(life.asleep());
}

void test_neglect_makes_it_sick_and_medicine_cures_it() {
    Life life = hatched();
    pass(life, 48 * MINUTE);
    TEST_ASSERT_FALSE(life.sick());
    pass(life, 4 * MINUTE);
    TEST_ASSERT_TRUE(life.sick());
    TEST_ASSERT_FALSE(life.canPlay());
    TEST_ASSERT_TRUE(life.heal());
    TEST_ASSERT_FALSE(life.sick());
    TEST_ASSERT_FALSE(life.heal());
}

void test_alerts_name_the_care_that_is_needed() {
    Life life = hatched();
    TEST_ASSERT_FALSE(life.needs(Care::Food));
    pass(life, 42 * MINUTE);
    TEST_ASSERT_TRUE(life.needs(Care::Food));
    TEST_ASSERT_FALSE(life.needs(Care::Play));
    TEST_ASSERT_FALSE(life.needs(Care::Heal));
}

void test_hearts_stay_within_limits_after_long_neglect() {
    Life life = hatched();
    pass(life, 600 * MINUTE);
    TEST_ASSERT_EQUAL_INT(0, life.hearts(Need::Food));
    TEST_ASSERT_EQUAL_INT(0, life.hearts(Need::Cleanliness));
}

void test_restores_a_saved_life() {
    Life life = hatched();
    pass(life, 24 * MINUTE);
    Life copy(life.state());
    TEST_ASSERT_EQUAL_INT(life.hearts(Need::Food), copy.hearts(Need::Food));
    TEST_ASSERT_EQUAL_INT(life.mess(), copy.mess());
    TEST_ASSERT_EQUAL_UINT32(life.ageMinutes(), copy.ageMinutes());
}

void test_rejects_damaged_saves() {
    LifeState state = hatched().state();
    TEST_ASSERT_TRUE(Life::isValid(state));
    state.cat = 200;
    TEST_ASSERT_FALSE(Life::isValid(state));
    TEST_ASSERT_FALSE(Life::isValid(LifeState()));
}

static const uint32_t HOUR = 60 * MINUTE;

static Life hatchedPet() {
    Life life(1, Mode::Pet);
    life.update(Life::HATCH_MS);
    return life;
}

void test_a_new_life_remembers_its_mode() {
    TEST_ASSERT_TRUE(Life(0).mode() == Mode::Arcade);
    TEST_ASSERT_TRUE(hatchedPet().mode() == Mode::Pet);
}

void test_a_cared_for_lilu_is_fine() {
    TEST_ASSERT_TRUE(hatched().mood() == Mood::Fine);
    TEST_ASSERT_TRUE(Life(0).mood() == Mood::Fine);
}

void test_hungry_with_one_heart_of_food() {
    Life life = hatched();
    pass(life, 31 * MINUTE);
    TEST_ASSERT_EQUAL_INT(1, life.hearts(Need::Food));
    TEST_ASSERT_TRUE(life.mood() == Mood::Hungry);
}

void test_angry_with_three_messes() {
    Life life = hatched();
    pass(life, 60 * MINUTE);
    for (int i = 0; i < 4; i++)
        life.feed();
    life.heal();
    TEST_ASSERT_EQUAL_INT(3, life.mess());
    TEST_ASSERT_TRUE(life.mood() == Mood::Angry);
}

// Time passes while someone keeps Lilu fed and clean, but doesn't play with it.
static void passCaring(Life& life, uint32_t ms) {
    for (uint32_t t = 0; t < ms; t += 1000) {
        life.update(1000);
        life.feed();
        life.clean();
    }
}

void test_playful_then_sad_as_mood_runs_out() {
    Life life = hatched();
    passCaring(life, 43 * MINUTE);
    TEST_ASSERT_EQUAL_INT(1, life.hearts(Need::Mood));
    TEST_ASSERT_TRUE(life.mood() == Mood::Playful);
    passCaring(life, 14 * MINUTE);
    TEST_ASSERT_TRUE(life.mood() == Mood::Sad);
}

void test_sleepy_when_energy_is_low() {
    Life life = hatched();
    passCaring(life, 61 * MINUTE);
    life.finishGame(true);
    life.finishGame(true);
    TEST_ASSERT_EQUAL_INT(1, life.hearts(Need::Energy));
    TEST_ASSERT_TRUE(life.mood() == Mood::Sleepy);
}

void test_sick_shows_over_hunger() {
    Life life = hatched();
    pass(life, 52 * MINUTE);
    TEST_ASSERT_TRUE(life.mood() == Mood::Sick);
}

static bool everyNeedEmpty(const Life& life) {
    return life.hearts(Need::Food) == 0 && life.hearts(Need::Mood) == 0 && life.hearts(Need::Cleanliness) == 0;
}

void test_arcade_dies_after_half_an_hour_with_every_need_empty() {
    Life life = hatched();
    while (!everyNeedEmpty(life)) {
        life.update(1000);
    }
    pass(life, 29 * MINUTE);
    TEST_ASSERT_FALSE(life.dead());
    pass(life, 2 * MINUTE);
    TEST_ASSERT_TRUE(life.dead());
    TEST_ASSERT_TRUE(life.mood() == Mood::Dead);
}

void test_care_in_time_saves_a_dying_lilu() {
    Life life = hatched();
    while (!everyNeedEmpty(life)) {
        life.update(1000);
    }
    pass(life, 29 * MINUTE);
    life.clean();
    pass(life, 29 * MINUTE);
    TEST_ASSERT_FALSE(life.dead());
}

void test_the_dead_take_no_care() {
    Life life = hatched();
    pass(life, 300 * MINUTE);
    TEST_ASSERT_TRUE(life.dead());
    TEST_ASSERT_FALSE(life.feed());
    TEST_ASSERT_FALSE(life.pet());
    TEST_ASSERT_FALSE(life.clean());
    TEST_ASSERT_FALSE(life.heal());
    TEST_ASSERT_FALSE(life.toggleSleep());
    TEST_ASSERT_FALSE(life.canPlay());
    TEST_ASSERT_FALSE(life.needs(Care::Food));
}

void test_one_meal_fills_a_pet() {
    Life life = hatchedPet();
    pass(life, 3 * HOUR);
    TEST_ASSERT_EQUAL_INT(2, life.hearts(Need::Food));
    TEST_ASSERT_TRUE(life.feed());
    TEST_ASSERT_EQUAL_INT(4, life.hearts(Need::Food));
}

void test_pet_sleeps_at_night_and_needs_rest() {
    Life life = hatchedPet();
    life.setNight(true);
    TEST_ASSERT_TRUE(life.asleep());
    pass(life, 3 * HOUR);
    TEST_ASSERT_EQUAL_INT(4, life.hearts(Need::Food));
    TEST_ASSERT_EQUAL_INT(0, life.mess());
    TEST_ASSERT_TRUE(life.asleep()); // energy is full, but it is still night
    life.setNight(false);
    TEST_ASSERT_FALSE(life.asleep());
}

void test_woken_at_night_is_sleepy_and_dozes_off_again() {
    Life life = hatchedPet();
    life.setNight(true);
    TEST_ASSERT_TRUE(life.toggleSleep());
    TEST_ASSERT_FALSE(life.asleep());
    TEST_ASSERT_TRUE(life.mood() == Mood::Sleepy);
    pass(life, 14 * MINUTE);
    TEST_ASSERT_FALSE(life.asleep());
    pass(life, 2 * MINUTE);
    TEST_ASSERT_TRUE(life.asleep());
}

void test_care_keeps_a_woken_pet_up() {
    Life life = hatchedPet();
    life.setNight(true);
    life.toggleSleep();
    pass(life, 10 * MINUTE);
    TEST_ASSERT_TRUE(life.pet());
    pass(life, 10 * MINUTE);
    TEST_ASSERT_FALSE(life.asleep());
}

void test_arcade_ignores_the_clock() {
    Life life = hatched();
    life.setNight(true);
    TEST_ASSERT_FALSE(life.asleep());
    TEST_ASSERT_TRUE(life.mood() == Mood::Fine);
}

void test_pet_grows_up_after_a_day() {
    Life life = hatchedPet();
    pass(life, 23 * HOUR);
    TEST_ASSERT_TRUE(life.stage() == Stage::Kitten);
    pass(life, 2 * HOUR);
    TEST_ASSERT_TRUE(life.stage() == Stage::Adult);
}

static int hourAt(uint32_t sec) {
    return sec / 3600 % 24;
}

void test_catching_up_follows_day_and_night() {
    Life life = hatchedPet();
    const uint32_t day = 24 * 3600;
    life.setClock(10 * day + 20 * 3600); // 20:00
    life.catchUp(10 * day + 23 * 3600, hourAt); // 23:00
    TEST_ASSERT_TRUE(life.asleep());
    TEST_ASSERT_EQUAL_INT(3, life.hearts(Need::Food)); // only awake until 22:00
    life.catchUp(11 * day + 8 * 3600, hourAt); // 08:00 next day
    TEST_ASSERT_FALSE(life.asleep());
}

void test_pet_left_alone_for_two_and_a_half_days_dies() {
    Life life = hatchedPet();
    const uint32_t day = 24 * 3600;
    life.setClock(10 * day + 7 * 3600);
    life.catchUp(11 * day + 22 * 3600, hourAt);
    TEST_ASSERT_FALSE(life.dead());
    life.catchUp(12 * day + 20 * 3600, hourAt);
    TEST_ASSERT_TRUE(life.dead());
}

void test_catching_up_without_a_saved_clock_only_sets_it() {
    Life life = hatchedPet();
    life.catchUp(1000000, hourAt);
    TEST_ASSERT_EQUAL_INT(4, life.hearts(Need::Food));
    TEST_ASSERT_EQUAL_UINT32(1000000, life.state().clockSec);
}

void test_old_saves_become_arcade_lives() {
    LifeStateV1 old = {1, 20 * MINUTE, 5 * MINUTE, 6 * MINUTE, 7 * MINUTE, 0, 0, 3, 2, 0, 0};
    Life life(Life::upgrade(old));
    TEST_ASSERT_TRUE(Life::isValid(life.state()));
    TEST_ASSERT_TRUE(life.mode() == Mode::Arcade);
    TEST_ASSERT_EQUAL_INT(3, life.cat());
    TEST_ASSERT_EQUAL_INT(2, life.mess());
    TEST_ASSERT_EQUAL_INT(1, life.hearts(Need::Food));
    TEST_ASSERT_EQUAL_UINT32(20, life.ageMinutes());
}

void test_days_alive_count_from_hatching() {
    Life life = hatched();
    TEST_ASSERT_EQUAL_UINT32(0, life.daysAlive());
    passCaring(life, 60 * MINUTE); // an Arcade day is an hour
    TEST_ASSERT_EQUAL_UINT32(1, life.daysAlive());
    TEST_ASSERT_EQUAL_UINT32(0, Life(0).daysAlive());
}

void test_meals_while_nearly_full_are_snacks() {
    Life life = hatched();
    pass(life, 10 * MINUTE + 1000); // food 3 hearts
    TEST_ASSERT_TRUE(life.feed());
    TEST_ASSERT_EQUAL_INT(1, life.snacksToday());
    pass(life, 30 * MINUTE); // food 1 heart: a real meal
    TEST_ASSERT_TRUE(life.feed());
    TEST_ASSERT_EQUAL_INT(1, life.snacksToday());
}

void test_snacks_are_forgotten_after_a_day() {
    Life life = hatched();
    pass(life, 10 * MINUTE + 1000);
    life.feed();
    pass(life, 10 * MINUTE);
    life.feed();
    TEST_ASSERT_EQUAL_INT(2, life.snacksToday());
    pass(life, 60 * MINUTE);
    TEST_ASSERT_EQUAL_INT(0, life.snacksToday());
}

void test_a_day_kept_clean_counts() {
    Life life = hatched();
    passCaring(life, 59 * MINUTE);
    TEST_ASSERT_FALSE(life.cleanDayDone());
    passCaring(life, 2 * MINUTE);
    TEST_ASSERT_TRUE(life.cleanDayDone());
}

void test_two_messes_start_the_clean_day_again() {
    Life life = hatched();
    pass(life, 40 * MINUTE); // two messes
    TEST_ASSERT_EQUAL_INT(2, life.mess());
    life.clean();
    for (uint32_t t = 0; t < 50 * MINUTE; t += 1000) {
        life.update(1000);
        life.feed();
        life.finishGame(true);
        life.clean();
    }
    TEST_ASSERT_FALSE(life.cleanDayDone());
}

void test_saves_from_before_achievements_load() {
    LifeStateV2 old = {};
    old.version = 2;
    old.mode = static_cast<uint8_t>(Mode::Pet);
    old.cat = 2;
    old.mess = 1;
    old.night = 1;
    old.ageMs = 5 * HOUR;
    old.foodMs = 3 * 90 * MINUTE;
    old.clockSec = 12345;
    Life life(Life::upgrade(old));
    TEST_ASSERT_TRUE(Life::isValid(life.state()));
    TEST_ASSERT_TRUE(life.mode() == Mode::Pet);
    TEST_ASSERT_EQUAL_INT(2, life.cat());
    TEST_ASSERT_EQUAL_INT(1, life.mess());
    TEST_ASSERT_EQUAL_INT(3, life.hearts(Need::Food));
    TEST_ASSERT_EQUAL_UINT32(12345, life.state().clockSec);
    TEST_ASSERT_EQUAL_INT(0, life.snacksToday());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_grows_from_egg_to_kitten_to_adult);
    RUN_TEST(test_egg_needs_nothing);
    RUN_TEST(test_needs_drop_one_heart_at_their_own_pace);
    RUN_TEST(test_feeding_adds_a_heart_and_is_refused_when_full);
    RUN_TEST(test_winning_a_game_cheers_more_than_losing);
    RUN_TEST(test_mess_lowers_cleanliness_until_cleaned);
    RUN_TEST(test_sleep_restores_energy_and_ends_when_full);
    RUN_TEST(test_falls_asleep_when_energy_runs_out);
    RUN_TEST(test_neglect_makes_it_sick_and_medicine_cures_it);
    RUN_TEST(test_alerts_name_the_care_that_is_needed);
    RUN_TEST(test_hearts_stay_within_limits_after_long_neglect);
    RUN_TEST(test_restores_a_saved_life);
    RUN_TEST(test_rejects_damaged_saves);
    RUN_TEST(test_a_new_life_remembers_its_mode);
    RUN_TEST(test_a_cared_for_lilu_is_fine);
    RUN_TEST(test_hungry_with_one_heart_of_food);
    RUN_TEST(test_angry_with_three_messes);
    RUN_TEST(test_playful_then_sad_as_mood_runs_out);
    RUN_TEST(test_sleepy_when_energy_is_low);
    RUN_TEST(test_sick_shows_over_hunger);
    RUN_TEST(test_arcade_dies_after_half_an_hour_with_every_need_empty);
    RUN_TEST(test_care_in_time_saves_a_dying_lilu);
    RUN_TEST(test_the_dead_take_no_care);
    RUN_TEST(test_one_meal_fills_a_pet);
    RUN_TEST(test_pet_sleeps_at_night_and_needs_rest);
    RUN_TEST(test_woken_at_night_is_sleepy_and_dozes_off_again);
    RUN_TEST(test_care_keeps_a_woken_pet_up);
    RUN_TEST(test_arcade_ignores_the_clock);
    RUN_TEST(test_pet_grows_up_after_a_day);
    RUN_TEST(test_catching_up_follows_day_and_night);
    RUN_TEST(test_pet_left_alone_for_two_and_a_half_days_dies);
    RUN_TEST(test_catching_up_without_a_saved_clock_only_sets_it);
    RUN_TEST(test_old_saves_become_arcade_lives);
    RUN_TEST(test_days_alive_count_from_hatching);
    RUN_TEST(test_meals_while_nearly_full_are_snacks);
    RUN_TEST(test_snacks_are_forgotten_after_a_day);
    RUN_TEST(test_a_day_kept_clean_counts);
    RUN_TEST(test_two_messes_start_the_clean_day_again);
    RUN_TEST(test_saves_from_before_achievements_load);
    return UNITY_END();
}
