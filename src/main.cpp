#include <Arduino.h>
#include <lilka.h>

#include "Achievements.h"
#include "Clock.h"
#include "GuessGame.h"
#include "Life.h"
#include "Pet.h"
#include "RunnerGame.h"
#include "Screens.h"
#include "Storage.h"
#include "Version.h"

enum class Screen { ChooseMode, ChooseEgg, FindingTime, SetClock, Home, Stats, Achievements, ChooseGame, Game, Runner };

static const uint32_t SAVE_EVERY_MS = 60000;
static const uint32_t NEW_EGG_HOLD_MS = 3000;
static const uint32_t RESULT_MS = 1200;
static const uint32_t MESSAGE_MS = 1500;
static const uint32_t REPEAT_AFTER_MS = 400;
static const uint32_t REPEAT_EVERY_MS = 80;

// What Lilu does between actions, for each mood.
static Action restPose(Mood mood) {
    switch (mood) {
        case Mood::Dead:
            return Action::Dead;
        case Mood::Sick:
            return Action::Sick;
        case Mood::Asleep:
            return Action::Sleep;
        case Mood::Hungry:
            return Action::Hungry;
        case Mood::Angry:
            return Action::Angry;
        case Mood::Sad:
            return Action::Sad;
        case Mood::Sleepy:
            return Action::Sleepy;
        case Mood::Playful:
            return Action::Playful;
        default:
            return Action::Idle;
    }
}

class App {
public:
    App() : life(0), pet(millis(), esp_random()) {
        Clock::begin();
        LifeState saved;
        if (storage.load(saved)) {
            life = Life(saved);
            hasLife = true;
            screen = Screen::Home;
            if (life.mode() == Mode::Pet) findTime();
        }
        stage = life.stage();
        wasDead = life.dead();
        best = storage.loadBest();
        AchievementState earned;
        if (storage.loadAchievements(earned)) achievements = Achievements(earned);
    }

    void loop() {
        uint32_t now = millis();
        uint32_t elapsed = now - lastLoopAt;
        lastLoopAt = now;

        lilka::State buttons = lilka::controller.getState();
        if (buttons.d.justPressed) toggleSound(now);
        if (!buttons.start.pressed) startReleasedAt = now;
        pet.update(now);
        switch (screen) {
            case Screen::ChooseMode:
                chooseMode(buttons);
                break;
            case Screen::ChooseEgg:
                chooseEgg(buttons);
                break;
            case Screen::FindingTime:
                findingTime();
                break;
            case Screen::SetClock:
                setClock(buttons, now);
                break;
            case Screen::Home:
                live(elapsed, now);
                home(buttons, now);
                break;
            case Screen::Stats:
                live(elapsed, now);
                stats(buttons);
                break;
            case Screen::Achievements:
                live(elapsed, now);
                showAchievements(buttons);
                break;
            case Screen::ChooseGame:
                chooseGame(buttons, now);
                break;
            case Screen::Game:
                play(buttons, now);
                break;
            case Screen::Runner:
                run(buttons, elapsed, now);
                break;
        }
        celebrate(now);
        lilka::display.drawCanvas(&canvas);
    }

private:
    void chooseMode(const lilka::State& buttons) {
        if (buttons.left.justPressed || buttons.right.justPressed) {
            mode = mode == Mode::Arcade ? Mode::Pet : Mode::Arcade;
        }
        if (buttons.a.justPressed) {
            hasLife = false;
            if (mode == Mode::Pet) {
                findTime();
            } else {
                screen = Screen::ChooseEgg;
            }
        }
        screens::chooseMode(canvas, mode);
    }

    void chooseEgg(const lilka::State& buttons) {
        if (buttons.left.justPressed) egg = (egg + CAT_COUNT - 1) % CAT_COUNT;
        if (buttons.right.justPressed) egg = (egg + 1) % CAT_COUNT;
        if (buttons.a.justPressed) {
            life = Life(egg, mode);
            if (mode == Mode::Pet) life.setClock(Clock::now());
            hasLife = true;
            stage = life.stage();
            wasDead = false;
            care = Care::Food;
            pet = Pet(millis(), esp_random());
            screen = Screen::Home;
            save();
        }
        screens::chooseEgg(canvas, egg);
    }

    // Pet mode needs the time of day: ask the internet first, then the player.
    void findTime() {
        if (Clock::known()) {
            clockReady();
        } else {
            screen = Screen::FindingTime;
            findingShown = false;
        }
    }

    void findingTime() {
        screens::message(canvas, "Дізнаюся час...", "WiFi з налаштувань Keira");
        if (!findingShown) {
            findingShown = true; // show the message first, as the search blocks
            return;
        }
        if (Clock::syncOverWifi()) {
            clockReady();
            return;
        }
        uint32_t guess = hasLife && life.state().clockSec ? life.state().clockSec : 0;
        editTime = guess ? Clock::local(guess) : buildTime();
        clockField = 0;
        screen = Screen::SetClock;
    }

    void setClock(const lilka::State& buttons, uint32_t now) {
        if (buttons.left.justPressed) clockField = (clockField + 4) % 5;
        if (buttons.right.justPressed) clockField = (clockField + 1) % 5;
        int step = repeat(buttons.up, now) ? 1 : repeat(buttons.down, now) ? -1 : 0;
        if (step != 0) changeTime(step);
        if (buttons.a.justPressed) {
            Clock::set(editTime);
            clockReady();
            return;
        }
        screens::setClock(canvas, editTime, clockField);
    }

    // True once when a button is pressed, then again and again while it is held.
    bool repeat(const lilka::ButtonState& button, uint32_t now) {
        if (button.justPressed) {
            heldSince = now;
            repeatedAt = now;
            return true;
        }
        if (button.pressed && now - heldSince >= REPEAT_AFTER_MS && now - repeatedAt >= REPEAT_EVERY_MS) {
            repeatedAt = now;
            return true;
        }
        return false;
    }

    void changeTime(int step) {
        struct tm& t = editTime;
        switch (clockField) {
            case 0:
                t.tm_mday = (t.tm_mday - 1 + step + 31) % 31 + 1;
                break;
            case 1:
                t.tm_mon = (t.tm_mon + step + 12) % 12;
                break;
            case 2:
                t.tm_year += step;
                break;
            case 3:
                t.tm_hour = (t.tm_hour + step + 24) % 24;
                break;
            default:
                t.tm_min = (t.tm_min + step + 60) % 60;
                break;
        }
    }

    // A starting point for setting the clock by hand: when this firmware was built.
    static struct tm buildTime() {
        static const char* const MONTHS = "JanFebMarAprMayJunJulAugSepOctNovDec";
        char month[4] = {};
        struct tm t = {};
        sscanf(__DATE__, "%3s %d %d", month, &t.tm_mday, &t.tm_year);
        t.tm_mon = (strstr(MONTHS, month) - MONTHS) / 3;
        t.tm_year -= 1900;
        t.tm_hour = 12;
        return t;
    }

    void clockReady() {
        if (!hasLife) {
            screen = Screen::ChooseEgg;
            return;
        }
        life.catchUp(Clock::now(), Clock::hourAt);
        stage = life.stage();
        wasDead = life.dead();
        screen = Screen::Home;
        save();
    }

    void home(const lilka::State& buttons, uint32_t now) {
        if (buttons.left.justPressed) moveMenu(-1);
        if (buttons.right.justPressed) moveMenu(1);
        if (life.dead()) {
            if (buttons.a.justPressed) screen = Screen::ChooseMode;
        } else {
            if (buttons.up.justPressed && canMove()) pet.act(Action::Jump, now);
            if (buttons.c.justPressed) {
                bool petted = life.pet();
                if (petted) achievements.petted();
                answer(petted, Action::Happy, now);
            }
            if (buttons.a.justPressed) takeCare(now);
            pet.wander(now);
        }

        if (now - startReleasedAt >= NEW_EGG_HOLD_MS) screen = Screen::ChooseMode;
        char clock[6] = "";
        if (life.mode() == Mode::Pet) {
            struct tm t = Clock::local(Clock::now());
            snprintf(clock, sizeof(clock), "%02d:%02d", t.tm_hour, t.tm_min);
        }
        screens::home(canvas, life, pet, care, footer(now), clock, now);
    }

    void stats(const lilka::State& buttons) {
        if (buttons.b.justPressed) screen = Screen::Home;
        if (buttons.a.justPressed) screen = Screen::Achievements;
        screens::stats(canvas, life);
    }

    void showAchievements(const lilka::State& buttons) {
        const int columns = 5;
        if (buttons.b.justPressed) screen = Screen::Stats;
        if (buttons.left.justPressed) achievementAt = (achievementAt + ACHIEVEMENT_COUNT - 1) % ACHIEVEMENT_COUNT;
        if (buttons.right.justPressed) achievementAt = (achievementAt + 1) % ACHIEVEMENT_COUNT;
        if (buttons.up.justPressed) {
            achievementAt = (achievementAt + ACHIEVEMENT_COUNT - columns) % ACHIEVEMENT_COUNT;
        }
        if (buttons.down.justPressed) achievementAt = (achievementAt + columns) % ACHIEVEMENT_COUNT;
        screens::achievements(canvas, achievements, achievementAt);
    }

    // Shows each new achievement in turn, over whatever screen is up.
    void celebrate(uint32_t now) {
        if (!celebrating) {
            if (!achievements.takeNew(celebrated)) return;
            celebrating = true;
            celebratedAt = now;
            storage.saveAchievements(achievements.state());
            if (soundOn) {
                static const lilka::Tone JINGLE[] = {
                    {lilka::NOTE_C5, 8}, {lilka::NOTE_E5, 8}, {lilka::NOTE_G5, 8}, {lilka::NOTE_C6, 4}
                };
                lilka::buzzer.playMelody(JINGLE, sizeof(JINGLE) / sizeof(JINGLE[0]), 200);
            }
        }
        uint32_t since = now - celebratedAt;
        if (since >= screens::ACHIEVEMENT_BANNER_MS) {
            celebrating = false;
            return;
        }
        screens::achievementBanner(canvas, celebrated, since);
    }

    // Lilu's life stands still during a game. In Pet mode it catches up afterwards.
    void play(const lilka::State& buttons, uint32_t now) {
        if (buttons.b.justPressed) {
            showingResult = false;
            screen = Screen::Home;
            return;
        }
        if (!showingResult && (buttons.left.justPressed || buttons.right.justPressed)) {
            bool jumpsRight = esp_random() & 1;
            game.guess(buttons.right.justPressed, jumpsRight);
            pet.hop(jumpsRight, now);
            beep(game.lastGuessRight() ? 1400 : 300);
            showingResult = true;
            resultAt = now;
        } else if (showingResult && now - resultAt >= RESULT_MS) {
            showingResult = false;
            pet.moveToMiddle();
            if (game.over()) finishGame(now);
        }
        screens::game(canvas, life, pet, game, showingResult || game.over(), now);
    }

    void finishGame(uint32_t now) {
        if (game.won()) achievements.guessWon();
        endGame(game.won(), now);
    }

    void endGame(bool won, uint32_t now) {
        life.finishGame(won);
        pet.act(won ? Action::Happy : Action::Meow, now);
        say(won ? "Перемога!" : "Було весело", now);
        screen = Screen::Home;
        save();
    }

    void chooseGame(const lilka::State& buttons, uint32_t now) {
        if (buttons.up.justPressed || buttons.down.justPressed) runnerChosen = !runnerChosen;
        if (buttons.b.justPressed) {
            screen = Screen::Home;
            return;
        }
        if (buttons.a.justPressed) {
            if (runnerChosen) {
                wonARun = false;
                startRun();
            } else {
                game = GuessGame();
                pet.rest(Action::Idle, now);
                pet.act(Action::Happy, now);
                pet.moveToMiddle();
                screen = Screen::Game;
            }
            return;
        }
        screens::chooseGame(canvas, runnerChosen ? 1 : 0);
    }

    void startRun() {
        int catHeight = life.stage() == Stage::Kitten ? 45 : 63;
        runner = RunnerGame(esp_random(), catHeight);
        newRecord = false;
        screen = Screen::Runner;
    }

    void run(const lilka::State& buttons, uint32_t elapsed, uint32_t now) {
        if (!runner.over()) {
            if (buttons.b.justPressed) {
                endRun(now);
                return;
            }
            if ((buttons.a.justPressed || buttons.up.justPressed) && runner.jump()) beep(900);
            if (buttons.down.pressed) runner.fall();
            runner.update(elapsed);
            if (runner.takeCaughtFish() > 0) beep(1800);
            if (runner.over()) {
                wonARun |= runner.won();
                achievements.runEnded(runner.score(), runner.fish());
                if (soundOn) lilka::buzzer.play(200, 250);
                if (static_cast<uint32_t>(runner.score()) > best) {
                    best = runner.score();
                    newRecord = true;
                    storage.saveBest(best);
                }
            }
        } else if (buttons.a.justPressed) {
            startRun();
            return;
        } else if (buttons.b.justPressed) {
            endRun(now);
            return;
        }
        screens::runner(canvas, life, runner, best, newRecord, now);
    }

    // All runs together count as one play; a hundred points in any of them is a win.
    void endRun(uint32_t now) {
        if (!runner.over()) achievements.runEnded(runner.score(), runner.fish());
        endGame(wonARun || runner.won(), now);
    }

    void takeCare(uint32_t now) {
        switch (care) {
            case Care::Food:
                answer(life.feed(), Action::Eat, now);
                break;
            case Care::Play:
                if (life.canPlay()) {
                    screen = Screen::ChooseGame;
                    return;
                }
                answer(false, Action::Idle, now);
                break;
            case Care::Clean:
                answer(life.clean(), Action::Happy, now);
                break;
            case Care::Sleep: {
                bool wasAsleep = life.asleep();
                if (!life.toggleSleep()) {
                    answer(false, Action::Idle, now);
                } else if (wasAsleep && !life.asleep()) {
                    achievements.wokeUp(life);
                }
                break;
            }
            case Care::Heal: {
                bool healed = life.heal();
                if (healed) achievements.healed();
                answer(healed, Action::Happy, now);
                break;
            }
            case Care::Stats:
                screen = Screen::Stats;
                return;
        }
        save();
    }

    // Do what was asked, or shake the head if Lilu doesn't want or need it.
    void answer(bool accepted, Action action, uint32_t now) {
        beep(accepted ? 1000 : 300);
        if (!accepted && life.stage() != Stage::Egg) say(life.asleep() ? "Lilu спить" : "Lilu не хоче", now);
        if (canMove()) pet.act(accepted ? action : Action::Refuse, now);
    }

    void live(uint32_t elapsed, uint32_t now) {
        if (life.mode() == Mode::Pet) {
            life.catchUp(Clock::now(), Clock::hourAt);
        } else {
            // The egg always hatches at normal speed, or a high speed would skip it.
            lifeTime += elapsed * (life.stage() == Stage::Egg ? 100 : LIFE_SPEED_PERCENT);
            life.update(lifeTime / 100);
            lifeTime %= 100; // keep the remainder, so slow speeds stay exact
        }
        pet.rest(restPose(life.mood()), now);
        achievements.check(life);
        if (life.dead() && !wasDead) {
            wasDead = true;
            if (soundOn) lilka::buzzer.play(150, 600);
            save();
        }
        if (life.stage() != stage) {
            stage = life.stage();
            if (!life.dead()) {
                say(stage == Stage::Kitten ? "Привіт!" : "Lilu вже дорослий!", now);
                pet.act(Action::Happy, now);
                beep(1600);
            }
            save();
        }
        callForAttention(now);
        if (now - savedAt >= SAVE_EVERY_MS) save();
    }

    // Beep once for every new problem. The icons blink until it is solved.
    void callForAttention(uint32_t now) {
        bool newProblem = false;
        for (int i = 0; i < CARE_COUNT; i++) {
            bool needed = life.needs(static_cast<Care>(i));
            newProblem |= needed && !wasNeeded[i];
            wasNeeded[i] = needed;
        }
        if (newProblem) {
            beep(2000);
            if (pet.action() == restPose(life.mood()) && canMove()) pet.act(Action::Meow, now);
        }
    }

    bool canMove() const {
        return life.stage() != Stage::Egg && !life.asleep() && !life.dead();
    }

    void moveMenu(int step) {
        care = static_cast<Care>((static_cast<int>(care) + CARE_COUNT + step) % CARE_COUNT);
    }

    const char* footer(uint32_t now) const {
        if (now - startReleasedAt > 300) return "Тримай: нове яйце";
        if (message && now - messageAt < MESSAGE_MS) return message;
        if (life.dead()) return "Lilu більше немає. A: нове яйце";
        if (life.stage() == Stage::Egg) return "Скоро вилупиться...";
        return screens::careName(care);
    }

    void say(const char* text, uint32_t now) {
        message = text;
        messageAt = now;
    }

    void toggleSound(uint32_t now) {
        soundOn = !soundOn;
        say(soundOn ? "Звук увімкнено" : "Звук вимкнено", now);
    }

    void beep(uint16_t frequency) {
        if (soundOn) lilka::buzzer.play(frequency, 80);
    }

    void save() {
        storage.save(life.state());
        storage.saveAchievements(achievements.state());
        savedAt = millis();
    }

    lilka::Canvas canvas;
    Storage storage;
    Life life;
    Pet pet;
    GuessGame game;
    Achievements achievements;
    Achievement celebrated = Achievement::Hatched;
    bool celebrating = false;
    uint32_t celebratedAt = 0;
    int achievementAt = 0;
    RunnerGame runner = RunnerGame(0, 63);
    uint32_t best = 0;
    bool runnerChosen = false;
    bool newRecord = false;
    bool wonARun = false;
    Screen screen = Screen::ChooseMode;
    Stage stage = Stage::Egg;
    Mode mode = Mode::Arcade;
    Care care = Care::Food;
    struct tm editTime = {};
    int clockField = 0;
    int egg = 0;
    bool hasLife = false;
    bool wasDead = false;
    bool findingShown = false;
    bool wasNeeded[CARE_COUNT] = {};
    bool showingResult = false;
    bool soundOn = true;
    const char* message = nullptr;
    uint32_t lifeTime = 0; // hundredths of a millisecond
    uint32_t messageAt = 0;
    uint32_t resultAt = 0;
    uint32_t heldSince = 0;
    uint32_t repeatedAt = 0;
    uint32_t startReleasedAt = millis();
    uint32_t lastLoopAt = millis();
    uint32_t savedAt = millis();
};

void setup() {
    lilka::begin();
    Serial.println("Lilu " LILU_VERSION);
}

void loop() {
    static App app;
    app.loop();
}
