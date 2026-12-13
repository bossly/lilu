#include "Screens.h"

#include "Version.h"
#include "sprites.h"

static_assert(SPRITE_FRAMES == FRAME_COUNT, "src/Pet.h and tools/make_sprites.py disagree on the animations");
static_assert(sizeof(icon_frames) / sizeof(icon_frames[0]) == CARE_COUNT, "Every menu item needs an icon");

namespace {

typedef const uint16_t (*Frames)[SPRITE_SIZE * SPRITE_SIZE];

struct Cat {
    const char* name;
    Frames adult;
    Frames kitten;
};

const Cat CATS[CAT_COUNT] = {
    {"Рудий", ginger_frames, ginger_kitten_frames},
    {"Бузковий", lilac_frames, lilac_kitten_frames},
    {"Триколірний", calico_frames, calico_kitten_frames},
    {"Смокінг", tuxedo_frames, tuxedo_kitten_frames},
};

const char* const CARE_NAMES[CARE_COUNT] = {"Їжа", "Грати", "Прибрати", "Спати", "Ліки", "Як справи"};

const int SCREEN_W = 280;
const int FLOOR_Y = 206;
const int FOOTER_Y = 226;
const int CAT_SCALE = 6;
const int CAT_PX = SPRITE_SIZE * CAT_SCALE;
const int EFFECT_SCALE = 5;
const int EFFECT_PX = EFFECT_SIZE * EFFECT_SCALE;
const int EFFECT_GAP = 4;

const uint16_t TEXT_COLOR = lilka::colors::White;
const uint16_t HINT_COLOR = 0x8C54;
const uint16_t LOCKED_COLOR = 0x2945;
const uint16_t GOLD_COLOR = 0xFEA0;
const uint16_t FLOOR_COLOR = 0x422B;
const uint16_t RUNNER_DASH_COLOR = 0x2967;
const int RUNNER_FLOOR_Y = 200;

// tint, when given, paints every pixel in one colour: a silhouette.
void drawSprite(
    lilka::Canvas& canvas, const uint16_t* pixels, int size, int left, int top, int scale, bool mirrored = false,
    uint16_t tint = SPRITE_TRANSPARENT
) {
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            uint16_t color = pixels[y * size + (mirrored ? size - 1 - x : x)];
            if (color != SPRITE_TRANSPARENT) {
                if (tint != SPRITE_TRANSPARENT) color = tint;
                canvas.fillRect(left + x * scale, top + y * scale, scale, scale, color);
            }
        }
    }
}

void drawCentered(lilka::Canvas& canvas, const char* text, int baseline, uint16_t color) {
    int16_t x, y;
    uint16_t w, h;
    canvas.getTextBounds(text, 0, 0, &x, &y, &w, &h);
    canvas.setTextColor(color);
    canvas.setCursor((SCREEN_W - w) / 2, baseline);
    canvas.print(text);
}

void clear(lilka::Canvas& canvas) {
    canvas.fillScreen(lilka::colors::Black);
    canvas.setFont(FONT_8x13);
}

void drawEffect(lilka::Canvas& canvas, const Life& life, const Pet& pet, int catLeft, uint32_t now) {
    bool kitten = life.stage() == Stage::Kitten;
    bool bob = now / 300 % 2;
    int effect;
    int top = (kitten ? 100 : 64) + bob * EFFECT_SCALE; // floats next to the head
    const int onFloor = FLOOR_Y - EFFECT_PX;
    switch (pet.action()) {
        case Action::Happy:
            effect = EFFECT_HEART;
            break;
        case Action::Eat:
            effect = EFFECT_FISH_0 + pet.progress(now) * 3 / 100;
            top = onFloor;
            break;
        case Action::Meow:
            effect = EFFECT_NOTE;
            break;
        case Action::Sleep:
        case Action::Sleepy:
            effect = EFFECT_SLEEP;
            break;
        case Action::Sick:
            effect = EFFECT_SKULL;
            break;
        case Action::Hungry:
            effect = EFFECT_BOWL;
            top = onFloor;
            break;
        case Action::Angry:
            effect = EFFECT_ANGER;
            break;
        case Action::Sad:
            effect = EFFECT_CLOUD;
            break;
        case Action::Playful:
            effect = EFFECT_BALL;
            top = onFloor - (now / 150 % 4 == 1 || now / 150 % 4 == 2 ? 3 * EFFECT_SCALE : 0); // bounces
            break;
        default:
            return;
    }
    int inset = kitten ? 4 * CAT_SCALE : 0; // kittens are narrower than their sprite
    bool right = pet.facesRight(now);
    int left = right ? catLeft + CAT_PX - inset + EFFECT_GAP : catLeft + inset - EFFECT_PX - EFFECT_GAP;
    // Only the fish has a front and a back: its tail is eaten first.
    bool mirrored = pet.action() == Action::Eat && right;
    drawSprite(canvas, effect_frames[effect], EFFECT_SIZE, left, top, EFFECT_SCALE, mirrored);
}

void drawPet(lilka::Canvas& canvas, const Life& life, const Pet& pet, uint32_t now) {
    canvas.fillRect(16, FLOOR_Y, SCREEN_W - 32, 2, FLOOR_COLOR);
    int left = (SCREEN_W - CAT_PX) / 2;
    int top = FLOOR_Y - CAT_PX;
    if (life.stage() == Stage::Egg) {
        int wobble = now / 250 % 4 == 1 ? -3 : now / 250 % 4 == 3 ? 3 : 0;
        drawSprite(canvas, egg_frames[life.cat()], SPRITE_SIZE, left + wobble, top, CAT_SCALE);
        return;
    }
    const Cat& cat = CATS[life.cat()];
    Frames frames = life.stage() == Stage::Kitten ? cat.kitten : cat.adult;
    left += pet.x(now) + pet.shake(now);
    top -= pet.height(now);
    drawSprite(canvas, frames[pet.frame(now)], SPRITE_SIZE, left, top, CAT_SCALE, pet.facesRight(now));
    if (pet.action() == Action::Dead) {
        const int scale = 6; // the ghost rises out of its grave
        int graveLeft = left + (CAT_PX - EFFECT_SIZE * scale) / 2;
        drawSprite(canvas, effect_frames[EFFECT_GRAVE], EFFECT_SIZE, graveLeft, FLOOR_Y - EFFECT_SIZE * scale, scale);
        return;
    }
    drawEffect(canvas, life, pet, left, now);
}

void drawMenu(lilka::Canvas& canvas, const Life& life, Care selected, uint32_t now) {
    const int scale = 2;
    const int size = ICON_SIZE * scale;
    const int step = 40;
    for (int i = 0; i < CARE_COUNT; i++) {
        Care care = static_cast<Care>(i);
        int left = (SCREEN_W - (CARE_COUNT - 1) * step - size) / 2 + i * step;
        bool blinkedOff = life.needs(care) && now / 400 % 2;
        if (!blinkedOff) {
            drawSprite(canvas, icon_frames[i], ICON_SIZE, left, 14, scale);
        }
        if (care == selected) {
            canvas.drawRect(left - 5, 9, size + 10, size + 10, TEXT_COLOR);
            canvas.drawRect(left - 4, 10, size + 8, size + 8, TEXT_COLOR);
        }
    }
}

void drawMess(lilka::Canvas& canvas, int count) {
    static const int LEFT[Life::HEARTS] = {236, 20, 208, 48};
    const int scale = 3;
    for (int i = 0; i < count; i++) {
        drawSprite(canvas, effect_frames[EFFECT_MESS], EFFECT_SIZE, LEFT[i], FLOOR_Y - EFFECT_SIZE * scale, scale);
    }
}

// Two framed choices under a title, like the mode and game menus.
void drawChoices(
    lilka::Canvas& canvas, const char* title, const char* const names[2], const char* const hints[2], int selected,
    const char* footer
) {
    clear(canvas);
    drawCentered(canvas, title, 36, TEXT_COLOR);
    for (int i = 0; i < 2; i++) {
        int top = 70 + i * 60;
        bool chosen = selected == i;
        if (chosen) {
            canvas.drawRect(40, top, SCREEN_W - 80, 48, TEXT_COLOR);
            canvas.drawRect(41, top + 1, SCREEN_W - 82, 46, TEXT_COLOR);
        }
        drawCentered(canvas, names[i], top + 22, chosen ? TEXT_COLOR : HINT_COLOR);
        canvas.setFont(FONT_6x12);
        drawCentered(canvas, hints[i], top + 38, HINT_COLOR);
        canvas.setFont(FONT_8x13);
    }
    canvas.setFont(FONT_6x12);
    drawCentered(canvas, footer, FOOTER_Y, HINT_COLOR);
}

} // namespace

namespace screens {

const char* careName(Care care) {
    return CARE_NAMES[static_cast<int>(care)];
}

void chooseMode(lilka::Canvas& canvas, Mode selected) {
    static const char* const NAMES[] = {"Аркада", "Улюбленець"};
    static const char* const HINTS[] = {"швидко: хвилини", "справжня доба"};
    drawChoices(canvas, "Обери режим", NAMES, HINTS, static_cast<int>(selected), "< > вибрати   A далі");
}

void chooseGame(lilka::Canvas& canvas, int selected) {
    static const char* const NAMES[] = {"Куди стрибне Lilu?", "Біг"};
    static const char* const HINTS[] = {"вгадай напрямок", "стрибай через перешкоди"};
    drawChoices(canvas, "Обери гру", NAMES, HINTS, selected, "^ v вибрати   A грати   B назад");
}

void runner(
    lilka::Canvas& canvas, const Life& life, const RunnerGame& game, uint32_t best, bool newRecord, uint32_t now
) {
    clear(canvas);
    const int floorY = RUNNER_FLOOR_Y;
    const int scale = 3;
    // Clouds drift slowly, the floor dashes move with the course.
    for (int i = 0; i < 2; i++) {
        int x = ((i * 150 + 260 - game.distance() / 4) % 330 + 330) % 330 - 30;
        drawSprite(canvas, object_frames[OBJECT_CLOUD], ICON_SIZE, x, 20 + i * 26, scale);
    }
    canvas.fillRect(0, floorY, SCREEN_W, 2, FLOOR_COLOR);
    for (int i = 0; i < 14; i++) {
        int x = ((i * 23 - game.distance()) % SCREEN_W + SCREEN_W) % SCREEN_W;
        canvas.fillRect(x, floorY + 6 + (i % 3) * 5, 6, 2, RUNNER_DASH_COLOR);
    }

    for (int i = 0; i < RunnerGame::MAX_THINGS; i++) {
        const RunnerGame::Thing& thing = game.thing(i);
        if (thing.kind == RunnerGame::NOTHING) continue;
        RunnerGame::Size size = RunnerGame::sizeOf(thing.kind);
        int left = static_cast<int>(thing.x);
        int bottom = floorY - size.bottom;
        if (thing.kind == RunnerGame::FISH) {
            drawSprite(canvas, effect_frames[EFFECT_FISH_0], EFFECT_SIZE, left, bottom - 7 * scale, scale);
            continue;
        }
        int object = thing.kind == RunnerGame::CUCUMBER ? OBJECT_CUCUMBER
                     : thing.kind == RunnerGame::CROW   ? (now / 200 % 2 ? OBJECT_CROW_UP : OBJECT_CROW_DOWN)
                                                        : OBJECT_BOX;
        drawSprite(canvas, object_frames[object], ICON_SIZE, left, bottom - ICON_SIZE * scale, scale);
        if (thing.kind == RunnerGame::BOXES) {
            drawSprite(canvas, object_frames[OBJECT_BOX], ICON_SIZE, left, bottom - 27 - ICON_SIZE * scale, scale);
        }
    }

    // Lilu faces right, so the mirrored body starts further into the sprite.
    bool kitten = life.stage() == Stage::Kitten;
    const Cat& cat = CATS[life.cat()];
    Frames frames = kitten ? cat.kitten : cat.adult;
    int frame = game.over()         ? ANIMATIONS[static_cast<int>(Action::Sick)].firstFrame
                : game.height() > 0 ? ANIMATIONS[static_cast<int>(Action::Happy)].firstFrame
                                    : static_cast<int>(now / 120 % 2);
    int catLeft = RunnerGame::CAT_X - (kitten ? 12 : 21);
    int catTop = floorY - SPRITE_SIZE * scale - game.height();
    drawSprite(canvas, frames[frame], SPRITE_SIZE, catLeft, catTop, scale, true);

    char text[24];
    canvas.setFont(FONT_6x12);
    canvas.setTextColor(HINT_COLOR);
    canvas.setCursor(8, 18);
    snprintf(text, sizeof(text), "РЕКОРД %05u", static_cast<unsigned>(best));
    canvas.print(text);
    for (int heart = 0; heart < life.hearts(Need::Mood); heart++) {
        drawSprite(canvas, effect_frames[EFFECT_HEART], EFFECT_SIZE, 6 + heart * 17, 22, 2);
    }
    canvas.setFont(FONT_8x13);
    canvas.setTextColor(TEXT_COLOR);
    snprintf(text, sizeof(text), "%05d", game.score());
    canvas.setCursor(SCREEN_W - 8 - 5 * 8, 18);
    canvas.print(text);

    if (!game.over()) {
        canvas.setFont(FONT_6x12);
        drawCentered(canvas, "A ^ стрибок   v вниз   B вийти", FOOTER_Y, HINT_COLOR);
        return;
    }
    canvas.fillRect(0, 72, SCREEN_W, 92, lilka::colors::Black);
    canvas.drawRect(-1, 72, SCREEN_W + 2, 92, HINT_COLOR);
    const char* title = game.hitBy() == RunnerGame::CUCUMBER ? "Ой! Огірок!"
                        : game.hitBy() == RunnerGame::CROW   ? "Ой! Ворона!"
                                                             : "Ой! Коробка!";
    drawCentered(canvas, title, 104, TEXT_COLOR);
    snprintf(text, sizeof(text), "%d очок", game.score());
    String line = text;
    if (newRecord) {
        line += " - новий рекорд!";
    } else if (game.won()) {
        line += " - перемога!";
    }
    canvas.setFont(FONT_6x12);
    drawCentered(canvas, line.c_str(), 126, TEXT_COLOR);
    drawCentered(canvas, "A ще раз   B додому", 150, HINT_COLOR);
}

void message(lilka::Canvas& canvas, const char* title, const char* hint) {
    clear(canvas);
    drawCentered(canvas, title, 112, TEXT_COLOR);
    canvas.setFont(FONT_6x12);
    drawCentered(canvas, hint, 136, HINT_COLOR);
}

void setClock(lilka::Canvas& canvas, const struct tm& time, int field) {
    clear(canvas);
    drawCentered(canvas, "Встанови час", 36, TEXT_COLOR);
    char parts[5][5];
    snprintf(parts[0], 5, "%02d", time.tm_mday);
    snprintf(parts[1], 5, "%02d", time.tm_mon + 1);
    snprintf(parts[2], 5, "%04d", time.tm_year + 1900);
    snprintf(parts[3], 5, "%02d", time.tm_hour);
    snprintf(parts[4], 5, "%02d", time.tm_min);
    // dd.mm.yyyy on one line, hh:mm under it
    static const int LEFT[] = {72, 104, 136, 108, 140};
    static const int BASELINE[] = {100, 100, 100, 140, 140};
    canvas.setFont(FONT_9x15);
    canvas.setTextColor(HINT_COLOR);
    canvas.setCursor(92, 100);
    canvas.print(".");
    canvas.setCursor(124, 100);
    canvas.print(".");
    canvas.setCursor(128, 140);
    canvas.print(":");
    for (int i = 0; i < 5; i++) {
        canvas.setTextColor(i == field ? TEXT_COLOR : HINT_COLOR);
        canvas.setCursor(LEFT[i], BASELINE[i]);
        canvas.print(parts[i]);
        if (i == field) {
            canvas.fillRect(LEFT[i], BASELINE[i] + 4, strlen(parts[i]) * 9, 2, TEXT_COLOR);
        }
    }
    canvas.setFont(FONT_6x12);
    drawCentered(canvas, "< > поле   ^ v змінити   A готово", FOOTER_Y, HINT_COLOR);
}

void chooseEgg(lilka::Canvas& canvas, int selected) {
    clear(canvas);
    drawCentered(canvas, "Обери яйце", 36, TEXT_COLOR);
    const int scale = 3;
    const int step = 64;
    for (int i = 0; i < CAT_COUNT; i++) {
        int left = (SCREEN_W - CAT_COUNT * step) / 2 + i * step - (SPRITE_SIZE * scale - step) / 2;
        int top = i == selected ? 72 : 82;
        drawSprite(canvas, egg_frames[i], SPRITE_SIZE, left, top, scale);
        if (i == selected) {
            canvas.fillRect(left + 12, 162, 48, 2, TEXT_COLOR);
        }
    }
    drawCentered(canvas, CATS[selected].name, 192, TEXT_COLOR);
    canvas.setFont(FONT_6x12);
    drawCentered(canvas, "< > вибрати   A взяти", FOOTER_Y, HINT_COLOR);
}

void home(
    lilka::Canvas& canvas, const Life& life, const Pet& pet, Care selected, const char* footer, const char* clock,
    uint32_t now
) {
    clear(canvas);
    drawMenu(canvas, life, selected, now);
    drawPet(canvas, life, pet, now);
    drawMess(canvas, life.mess());
    drawCentered(canvas, footer, FOOTER_Y, TEXT_COLOR);
    if (clock[0]) {
        canvas.setFont(FONT_6x12);
        canvas.setTextColor(HINT_COLOR);
        canvas.setCursor(SCREEN_W - 40, 58);
        canvas.print(clock);
    }
}

void stats(lilka::Canvas& canvas, const Life& life) {
    static const char* const STAGES[] = {"яйце", "кошеня", "дорослий кіт"};
    static const char* const NEEDS[] = {"Їжа", "Настрій", "Енергія", "Чистота"};
    clear(canvas);
    String title = String(CATS[life.cat()].name) + ", " + STAGES[static_cast<int>(life.stage())];
    drawCentered(canvas, title.c_str(), 34, TEXT_COLOR);
    for (int i = 0; i < 4; i++) {
        int top = 50 + i * 32;
        canvas.setTextColor(TEXT_COLOR);
        canvas.setCursor(36, top + 16);
        canvas.print(NEEDS[i]);
        for (int heart = 0; heart < Life::HEARTS; heart++) {
            Effect sprite = heart < life.hearts(static_cast<Need>(i)) ? EFFECT_HEART : EFFECT_NO_HEART;
            drawSprite(canvas, effect_frames[sprite], EFFECT_SIZE, 124 + heart * 30, top, 3);
        }
    }
    uint32_t minutes = life.ageMinutes();
    String age = "Вік: ";
    if (life.mode() == Mode::Pet) {
        age += String(minutes / 1440) + " дн " + String(minutes / 60 % 24) + " год";
    } else {
        age += String(minutes) + " хв";
    }
    if (life.dead()) {
        age += "   Помер";
    } else if (life.sick()) {
        age += "   Хворіє";
    }
    drawCentered(canvas, age.c_str(), 192, TEXT_COLOR);
    canvas.setFont(FONT_6x12);
    drawCentered(canvas, life.mode() == Mode::Pet ? "Режим: улюбленець" : "Режим: аркада", 208, HINT_COLOR);
    drawCentered(canvas, "A нагороди   B назад", FOOTER_Y, HINT_COLOR);
    canvas.setTextColor(HINT_COLOR);
    canvas.setCursor(SCREEN_W - 6 * (strlen(LILU_VERSION) + 1) - 8, FOOTER_Y);
    canvas.print("v" LILU_VERSION);
}

void game(
    lilka::Canvas& canvas, const Life& life, const Pet& pet, const GuessGame& game, bool showResult, uint32_t now
) {
    clear(canvas);
    const char* title = "Куди стрибне Lilu?";
    if (showResult) title = game.lastGuessRight() ? "Вгадано!" : "Не вгадано";
    drawCentered(canvas, title, 26, TEXT_COLOR);
    drawPet(canvas, life, pet, now);
    int round = showResult ? game.rounds() : game.rounds() + 1;
    String footer = "<  раунд " + String(round) + " з " + String(static_cast<int>(GuessGame::ROUNDS)) + "  >";
    drawCentered(canvas, footer.c_str(), FOOTER_Y, TEXT_COLOR);
}

void achievements(lilka::Canvas& canvas, const Achievements& earned, int selected) {
    const int columns = 5, cell = 48, scale = 3;
    const int left = (SCREEN_W - columns * cell) / 2;
    const int top = 40;
    clear(canvas);
    String title = String("Нагороди  ") + earned.count() + " / " + ACHIEVEMENT_COUNT;
    drawCentered(canvas, title.c_str(), 28, TEXT_COLOR);
    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
        int x = left + i % columns * cell;
        int y = top + i / columns * cell;
        bool has = earned.has(static_cast<Achievement>(i));
        int pad = (cell - ICON_SIZE * scale) / 2;
        drawSprite(
            canvas,
            achievement_frames[i],
            ICON_SIZE,
            x + pad,
            y + pad,
            scale,
            false,
            has ? SPRITE_TRANSPARENT : LOCKED_COLOR
        );
        if (i == selected) {
            canvas.drawRect(x, y, cell, cell, TEXT_COLOR);
            canvas.drawRect(x + 1, y + 1, cell - 2, cell - 2, TEXT_COLOR);
        }
    }
    const AchievementInfo& info = ACHIEVEMENT_INFO[selected];
    bool has = earned.has(static_cast<Achievement>(selected));
    drawCentered(canvas, info.name, 194, has ? GOLD_COLOR : HINT_COLOR);
    canvas.setFont(FONT_6x12);
    drawCentered(canvas, info.hint, 210, has ? TEXT_COLOR : HINT_COLOR);
    drawCentered(canvas, "стрілки вибрати   B назад", FOOTER_Y + 4, HINT_COLOR);
}

void achievementBanner(lilka::Canvas& canvas, Achievement achievement, uint32_t sinceMs) {
    const int height = 56;
    const uint32_t slideMs = 300;
    int y = 0;
    if (sinceMs < slideMs) {
        y = -height + height * static_cast<int>(sinceMs) / static_cast<int>(slideMs);
    } else if (sinceMs > ACHIEVEMENT_BANNER_MS - slideMs) {
        uint32_t left = sinceMs < ACHIEVEMENT_BANNER_MS ? ACHIEVEMENT_BANNER_MS - sinceMs : 0;
        y = -height + height * static_cast<int>(left) / static_cast<int>(slideMs);
    }
    canvas.fillRect(0, y, SCREEN_W, height, lilka::colors::Black);
    canvas.fillRect(0, y + height - 2, SCREEN_W, 2, GOLD_COLOR);

    // The icon pops in big, then settles; sparkles blink around it.
    int scale = sinceMs < slideMs ? 2 : sinceMs < slideMs + 150 ? 4 : 3;
    int size = ICON_SIZE * scale;
    int centerX = 34, centerY = y + height / 2 - 1;
    drawSprite(
        canvas,
        achievement_frames[static_cast<int>(achievement)],
        ICON_SIZE,
        centerX - size / 2,
        centerY - size / 2,
        scale
    );
    static const int8_t SPARKLES[][2] = {{-24, -18}, {22, -20}, {-26, 14}, {24, 16}, {0, -26}};
    for (int i = 0; i < 5; i++) {
        if ((sinceMs / 120 + i) % 3 == 0) continue;
        int sx = centerX + SPARKLES[i][0], sy = centerY + SPARKLES[i][1];
        uint16_t color = i % 2 ? GOLD_COLOR : TEXT_COLOR;
        canvas.fillRect(sx - 1, sy, 3, 1, color);
        canvas.fillRect(sx, sy - 1, 1, 3, color);
    }

    canvas.setFont(FONT_6x12);
    canvas.setTextColor(GOLD_COLOR);
    canvas.setCursor(70, y + 22);
    canvas.print("Нагорода!");
    canvas.setFont(FONT_8x13);
    canvas.setTextColor(TEXT_COLOR);
    canvas.setCursor(70, y + 40);
    canvas.print(ACHIEVEMENT_INFO[static_cast<int>(achievement)].name);
}

} // namespace screens
