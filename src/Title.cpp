#include "Game.h"

// The title, its menu, the story, the credits and the choice of first port.

static uint8_t row = 0;
static uint8_t drift = 0;

enum class Line : uint8_t { Resume, NewGame, Sound, Credits };

static uint8_t lineCount() {

    return cookie.hasSavedGame ? 4 : 3;

}

static Line lineAt(uint8_t i) {

    return static_cast<Line>(cookie.hasSavedGame ? i : i + 1);

}

void title_Init() {

    row = 0;
    world.setGameState(GameState::Title_Start);
    getJustPressedButtons();
    playSong(MusicSong::MainTheme);

}

static void startNewGame(uint8_t from) {

    // The port last sailed to, and where the map opens.
    const uint16_t *start = Tables::StartingPorts + from * 3;

    world.init();
    world.getPlayer().clear();
    world.getPlayer().init();
    world.setCurrentPort(start[0]);
    world.setXMap(start[1]);
    world.setYMap(start[2] > 256 ? 256 : start[2]);
    world.getPlayer().setChakanas(from == 0 ? 20 : 25);
    cookie.hasSavedGame = false;
    saveGame(false);
    world.setGameState(GameState::Map_Init);

}

static void choose() {

    switch (lineAt(row)) {

        case Line::Resume:
            loadGame();
            break;

        case Line::NewGame:
            world.setGameState(GameState::Title_Intro_00);
            break;

        case Line::Sound:
            cookie.sound = cookie.sound == Sound::All ? Sound::Effects : cookie.sound == Sound::Effects ? Sound::Off : Sound::All;
            applySound();
            saveSettings();
            break;

        case Line::Credits:
            world.setGameState(GameState::Title_ShowCredits);
            break;

    }

}

void title_Tick() {

    world.incFrameCount();

    if (world.getFrameCount() % 8 == 0) {
        drift--;
    }

    const uint8_t pressed = getJustPressedButtons();

    switch (world.getGameState()) {

        case GameState::Title_Start:

            if (pressed & (A_BUTTON | START_BUTTON)) {
                choose();
            }
            else if ((pressed & DOWN_BUTTON) && row + 1 < lineCount()) {
                row++;
            }
            else if ((pressed & UP_BUTTON) && row > 0) {
                row--;
            }
            break;

        case GameState::Title_Intro_00 ... GameState::Title_Intro_03:

            if (pressed & B_BUTTON) {
                world.setGameState(GameState::Title_Start);
            }
            else if (pressed & A_BUTTON) {

                if (world.getGameState() != GameState::Title_Intro_03) {
                    world.incGameState();
                }
                else if (cookie.hasPlayedBefore) {
                    world.setGameState(GameState::Title_Port_01);
                }
                else {
                    startNewGame(0);
                }

            }
            break;

        case GameState::Title_Port_01 ... GameState::Title_Port_04:

            if (pressed & B_BUTTON) {
                world.setGameState(GameState::Title_Start);
            }
            else if (pressed & A_BUTTON) {
                startNewGame(static_cast<uint8_t>(world.getGameState()) - static_cast<uint8_t>(GameState::Title_Port_01));
            }
            else if ((pressed & DOWN_BUTTON) && world.getGameState() != GameState::Title_Port_04) {
                world.incGameState();
            }
            else if ((pressed & UP_BUTTON) && world.getGameState() != GameState::Title_Port_01) {
                world.decGameState();
            }
            break;

        default:                                                // the credits

            if (pressed & (A_BUTTON | B_BUTTON)) {
                world.setGameState(GameState::Title_Start);
            }
            break;

    }

}


// -----------------------------------------------------------------------------

static void menuLine(int16_t y, const char *s, bool chosen) {

    Screen::centred(GFX_W / 2, y, s, chosen ? Colour::Gold : Colour::White, Colour::Ink);

    if (chosen) {
        const int16_t reach = Screen::width(s) / 2 + 8 + (world.getFrameCount() / 12) % 2;
        Screen::text(GFX_W / 2 - reach, y, ">", Colour::Gold, Colour::Ink);
        Screen::text(GFX_W / 2 + reach - 4, y, "<", Colour::Gold, Colour::Ink);
    }

}

static void page(const char *const *lines, uint8_t count) {

    const int16_t h = 44 + count * 9;
    const int16_t y = (GFX_H - h) / 2;

    Card::drawScroll(4, y, 120, h);

    for (uint8_t i = 0; i < count; i++) {
        Screen::centred(GFX_W / 2, y + 18 + i * 9, lines[i], Colour::Ink);
    }

    if (world.getFrameCount() % 48 < 32) {
        Screen::text(96, y + h - 21, "A>", Colour::Red);
    }

}

void title_Render() {

    static const char *const Story[4][4] = {
        { "The Chakana is an Incan", "symbol of three linked", "worlds: the lower, the", "earthly and the upper." },
        { "Chakana amulets are", "often made of silver", "or gold, and can be", "traded like money." },
        { "Sail between the Incan", "ports, and look for", "Chakana amulets to pay", "for further travels." },
        { "Your mission is over", "when you have found the", "spinning Chakanas in", "all the world's ports." },
    };

    static const char *const Credits[] = { "PRESS PLAY ON TAPE", "(C) 2024 - 2025", "", "Thanks to OneBit", "and Raspberrybrain" };

    Screen::background(drift, -5);
    Card::draw(8, 78, Picture::Palm1);
    Card::draw(84, 78, Picture::Palm2);

    const GameState state = world.getGameState();

    if (state >= GameState::Title_Intro_00 && state <= GameState::Title_Intro_03) {
        const uint8_t n = static_cast<uint8_t>(state) - static_cast<uint8_t>(GameState::Title_Intro_00);
        page(Story[n], 4);
        return;
    }

    if (state == GameState::Title_ShowCredits) {
        page(Credits, 5);
        return;
    }

    Card::draw(1, 5, Picture::Logo);
    Card::draw(48, 51, Picture::Chakana, (world.getFrameCount() / 5) % 20);

    if (state >= GameState::Title_Port_01 && state <= GameState::Title_Port_04) {

        static const uint8_t Ports[] = { 0, 3, 8, 10 };
        const uint8_t n = static_cast<uint8_t>(state) - static_cast<uint8_t>(GameState::Title_Port_01);

        Screen::centred(GFX_W / 2, 84, "START FROM", Colour::Cream, Colour::Ink);

        for (uint8_t i = 0; i < 4; i++) {
            menuLine(93 + i * 8, portName(Ports[i]), i == n);
        }

        return;

    }

    for (uint8_t i = 0; i < lineCount(); i++) {

        const char *s = "RESUME";

        switch (lineAt(i)) {
            case Line::NewGame: s = "NEW GAME"; break;
            case Line::Sound:   s = cookie.sound == Sound::All ? "SOUND: ALL" : cookie.sound == Sound::Effects ? "SOUND: NO MUSIC" : "SOUND: OFF"; break;
            case Line::Credits: s = "CREDITS"; break;
            default:            break;
        }

        menuLine((cookie.hasSavedGame ? 88 : 92) + i * 9, s, i == row);

    }

}
