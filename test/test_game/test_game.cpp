#include <unity.h>

#include "GuessGame.h"

void setUp() {
}
void tearDown() {
}

void test_two_right_guesses_win() {
    GuessGame game;
    game.guess(true, true);
    game.guess(true, false);
    TEST_ASSERT_FALSE(game.over());
    game.guess(false, false);
    TEST_ASSERT_TRUE(game.over());
    TEST_ASSERT_TRUE(game.won());
}

void test_one_right_guess_loses() {
    GuessGame game;
    game.guess(true, true);
    game.guess(true, false);
    game.guess(false, true);
    TEST_ASSERT_TRUE(game.over());
    TEST_ASSERT_FALSE(game.won());
}

void test_tells_if_the_last_guess_was_right() {
    GuessGame game;
    game.guess(true, false);
    TEST_ASSERT_FALSE(game.lastGuessRight());
    game.guess(false, false);
    TEST_ASSERT_TRUE(game.lastGuessRight());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_two_right_guesses_win);
    RUN_TEST(test_one_right_guess_loses);
    RUN_TEST(test_tells_if_the_last_guess_was_right);
    return UNITY_END();
}
