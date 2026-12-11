#pragma once

#include <lilka.h>
#include <time.h>

#include "GuessGame.h"
#include "Life.h"
#include "Pet.h"
#include "RunnerGame.h"

// Each function draws a whole screen to the canvas.
namespace screens {

void chooseMode(lilka::Canvas& canvas, Mode selected);
void chooseEgg(lilka::Canvas& canvas, int selected);
void message(lilka::Canvas& canvas, const char* title, const char* hint);
// field: 0 day, 1 month, 2 year, 3 hour, 4 minute
void setClock(lilka::Canvas& canvas, const struct tm& time, int field);
// The footer is the hint under the floor. The clock is shown in the corner unless it is empty.
void home(
    lilka::Canvas& canvas, const Life& life, const Pet& pet, Care selected, const char* footer, const char* clock,
    uint32_t now
);
void stats(lilka::Canvas& canvas, const Life& life);
void game(
    lilka::Canvas& canvas, const Life& life, const Pet& pet, const GuessGame& game, bool showResult, uint32_t now
);

// selected: 0 the guessing game, 1 the runner
void chooseGame(lilka::Canvas& canvas, int selected);
void runner(
    lilka::Canvas& canvas, const Life& life, const RunnerGame& game, uint32_t best, bool newRecord, uint32_t now
);

const char* careName(Care care);

} // namespace screens
