#include <unity.h>

#include "Pet.h"

void setUp() {
}
void tearDown() {
}

static void assertAction(Action expected, const Pet& pet) {
    TEST_ASSERT_EQUAL_INT(static_cast<int>(expected), static_cast<int>(pet.action()));
}

void test_idle_animation_loops() {
    Pet pet(0);
    uint32_t loopMs = 6 * 400;
    TEST_ASSERT_EQUAL_INT(1, pet.frame(400));
    TEST_ASSERT_EQUAL_INT(1, pet.frame(loopMs + 400));
}

void test_action_returns_to_idle() {
    Pet pet(0);
    pet.act(Action::Happy, 100);
    assertAction(Action::Happy, pet);
    pet.update(100 + 5000);
    assertAction(Action::Idle, pet);
}

void test_frames_stay_inside_the_sheet() {
    const int actions = sizeof(ANIMATIONS) / sizeof(ANIMATIONS[0]);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Action::Dead) + 1, actions);
    for (int i = 0; i < actions; i++) {
        const Animation& a = ANIMATIONS[i];
        TEST_ASSERT_LESS_OR_EQUAL_INT(FRAME_COUNT, a.firstFrame + a.frameCount);
    }
    TEST_ASSERT_EQUAL_INT(FRAME_COUNT, ANIMATIONS[static_cast<int>(Action::Dead)].firstFrame + 2);
}

void test_a_mood_is_a_rest_pose() {
    Pet pet(0);
    pet.rest(Action::Hungry, 0);
    assertAction(Action::Hungry, pet);
    pet.act(Action::Eat, 100);
    pet.update(100 + 5000);
    assertAction(Action::Hungry, pet);
}

void test_the_ghost_floats_and_bobs() {
    Pet pet(0);
    pet.rest(Action::Dead, 0);
    TEST_ASSERT_EQUAL_INT(Pet::GHOST_HEIGHT, pet.height(0));
    TEST_ASSERT_EQUAL_INT(Pet::GHOST_HEIGHT + Pet::GHOST_BOB, pet.height(600));
}

void test_a_playful_lilu_hops_about() {
    Pet pet(0);
    pet.rest(Action::Playful, 0);
    pet.wander(Pet::WANDER_MAX_MS);
    assertAction(Action::Jump, pet);
}

void test_rest_pose_changes_at_once() {
    Pet pet(0);
    pet.rest(Action::Sleep, 10);
    assertAction(Action::Sleep, pet);
    pet.rest(Action::Idle, 20);
    assertAction(Action::Idle, pet);
}

void test_rest_pose_waits_for_the_action_to_end() {
    Pet pet(0);
    pet.act(Action::Eat, 0);
    pet.rest(Action::Sick, 10);
    assertAction(Action::Eat, pet);
    pet.update(3000);
    assertAction(Action::Sick, pet);
}

void test_keeping_the_same_rest_pose_does_not_restart_it() {
    Pet pet(0);
    pet.rest(Action::Idle, 400);
    TEST_ASSERT_EQUAL_INT(1, pet.frame(400));
}

void test_jump_leaves_and_returns_to_the_floor() {
    Pet pet(0);
    pet.act(Action::Jump, 0);
    TEST_ASSERT_EQUAL_INT(0, pet.height(0));
    TEST_ASSERT_GREATER_THAN_INT(0, pet.height(250));
    TEST_ASSERT_EQUAL_INT(0, pet.height(499));
}

void test_hop_moves_and_turns_the_pet() {
    Pet pet(0);
    pet.hop(true, 0);
    pet.update(500);
    TEST_ASSERT_EQUAL_INT(Pet::HOP, pet.x(500));
    TEST_ASSERT_TRUE(pet.facesRight(500));
}

void test_hops_stay_on_screen() {
    Pet pet(0);
    uint32_t now = 0;
    for (int i = 0; i < 10; i++) {
        pet.hop(false, now);
        now += 500;
        pet.update(now);
    }
    TEST_ASSERT_EQUAL_INT(-Pet::MAX_X, pet.x(now));
}

void test_hop_can_be_interrupted_without_teleporting() {
    Pet pet(0);
    pet.hop(true, 0);
    int midway = pet.x(250);
    pet.act(Action::Meow, 250);
    TEST_ASSERT_EQUAL_INT(midway, pet.x(250));
}

void test_turns_to_the_roomier_side_for_effects() {
    Pet pet(0);
    pet.hop(true, 0);
    pet.update(500);
    pet.act(Action::Eat, 500);
    TEST_ASSERT_FALSE(pet.facesRight(500));
}

void test_shakes_its_head_to_refuse() {
    Pet pet(0);
    pet.act(Action::Refuse, 0);
    TEST_ASSERT_TRUE(pet.facesRight(0) != pet.facesRight(200));
    TEST_ASSERT_TRUE(pet.shake(0) != pet.shake(200)); // kittens look the same from both sides
}

void test_wanders_only_while_idle() {
    Pet pet(0);
    pet.wander(Pet::WANDER_MAX_MS);
    assertAction(Action::Jump, pet);
    Pet sleeper(0);
    sleeper.rest(Action::Sleep, 0);
    sleeper.wander(Pet::WANDER_MAX_MS);
    assertAction(Action::Sleep, sleeper);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_idle_animation_loops);
    RUN_TEST(test_action_returns_to_idle);
    RUN_TEST(test_frames_stay_inside_the_sheet);
    RUN_TEST(test_a_mood_is_a_rest_pose);
    RUN_TEST(test_the_ghost_floats_and_bobs);
    RUN_TEST(test_a_playful_lilu_hops_about);
    RUN_TEST(test_rest_pose_changes_at_once);
    RUN_TEST(test_rest_pose_waits_for_the_action_to_end);
    RUN_TEST(test_keeping_the_same_rest_pose_does_not_restart_it);
    RUN_TEST(test_jump_leaves_and_returns_to_the_floor);
    RUN_TEST(test_hop_moves_and_turns_the_pet);
    RUN_TEST(test_hops_stay_on_screen);
    RUN_TEST(test_hop_can_be_interrupted_without_teleporting);
    RUN_TEST(test_turns_to_the_roomier_side_for_effects);
    RUN_TEST(test_shakes_its_head_to_refuse);
    RUN_TEST(test_wanders_only_while_idle);
    return UNITY_END();
}
