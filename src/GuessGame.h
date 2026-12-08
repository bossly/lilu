#pragma once

// Guess which way Lilu will jump: three rounds, two right guesses win.
class GuessGame {
public:
    enum : int { ROUNDS = 3, RIGHT_TO_WIN = 2 };

    void guess(bool guessedRight, bool jumpsRight) {
        lastRight = guessedRight == jumpsRight;
        rightGuesses += lastRight;
        played++;
    }

    bool over() const {
        return played == ROUNDS;
    }
    bool won() const {
        return rightGuesses >= RIGHT_TO_WIN;
    }
    bool lastGuessRight() const {
        return lastRight;
    }
    int rounds() const {
        return played;
    }

private:
    int played = 0;
    int rightGuesses = 0;
    bool lastRight = false;
};
