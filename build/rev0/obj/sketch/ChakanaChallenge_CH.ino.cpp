#include <Arduino.h>
#line 1 "/Users/simonholmes/projects/ChakanaChallenge_CH/ChakanaChallenge_CH.ino"
// Chakana Challenge for CHGame. A Press Play On Tape game for the Arduboy FX,
// in colour. README.md has the controls and how it is put together.

#include "src/Game.h"

void setup() {

    Screen::boot();
    audioInit();
    readSave();

}


// The SD card is missing, or its file is: say so, and look again each second.

void cardProblem() {

    switch (Card::status()) {

        case Card::Status::NoCard:
            Screen::message("NO SD CARD", "The game needs its file on", "a FAT32 card.", "CHAKANA.DAT");
            break;

        case Card::Status::NoFile:
            Screen::message("FILE NOT FOUND", "Copy this to the SD card's", "top folder:", "CHAKANA.DAT");
            break;

        case Card::Status::WrongFile:
            Screen::message("WRONG FILE", "This file is from another", "build. Copy the new one:", "CHAKANA.DAT");
            break;

        default:
            Screen::message("CARD ERROR", "The SD card stopped", "answering. Push it in, or", "try another.");
            break;

    }

    delay(1000);
    Card::begin();

}

void loop() {

    static bool started = false;
    uint8_t ticks = Screen::nextFrame();

    if (!started || Card::status() != Card::Status::OK) {

        if (Card::begin() != Card::Status::OK) {
            cardProblem();
            return;
        }

        started = true;

    }

    readButtons();
    const GameState before = world.getGameState();

    while (ticks--) {

        switch (world.getGameState()) {

            case GameState::SplashScreen_Start ... GameState::SplashScreen_End:
                splash_Tick();
                break;

            case GameState::Title_Init:
                title_Init();
                break;

            case GameState::Title_Start ... GameState::Title_End:
                title_Tick();
                break;

            case GameState::Map_Init:
                map_Init();
                break;

            case GameState::Map ... GameState::Map_MoveBoat:
                map_Tick();
                break;

            case GameState::Play_Init:
                arrive_Init();
                break;

            case GameState::Play_BoatEnters:
                arrive_Tick();
                break;

            case GameState::Play_Game_Init:
                playGame_Init();
                ticks = 0;
                break;

            default:
                playGame_Tick();
                break;

        }

    }

    Screen::useSplashPalette(world.getGameState() <= GameState::SplashScreen_End);
    Screen::noClip();

    switch (world.getGameState()) {

        case GameState::SplashScreen_Start ... GameState::SplashScreen_End:
            splash_Render();
            break;

        case GameState::Title_Start ... GameState::Title_End:
            title_Render();
            break;

        case GameState::Map ... GameState::Map_MoveBoat:
            map_Render();
            break;

        case GameState::Play_BoatEnters:
            arrive_Render();
            break;

        case GameState::Title_Init:
        case GameState::Map_Init:
        case GameState::Play_Init:
        case GameState::Play_Game_Init:

            // Between two screens: the last one stays (in its own colours).
            Screen::useSplashPalette(before <= GameState::SplashScreen_End);
            break;

        default:
            playGame_Render();
            break;

    }

    Screen::display();

}

