// Plays Chakana Challenge on this computer (run.sh): the splash, the title and
// its pages, the map and its scrolls, a voyage, and then every level with the
// buttons pressed at random. It stops on undefined behaviour (UBSan), a bad
// index or sound, drawing during a flush, or a card error, and checks that a
// saved game comes back the same.
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include "CHGame.h"
#include "Fat.h"
#include "../../ChakanaChallenge_CH.ino"

extern long sdReads;
extern uint32_t hostMicros;

static void shot(const std::string &name) {
    FILE *f = fopen(("shots/" + name + ".ppm").c_str(), "wb"); fprintf(f, "P6 128 128 255\n");
    for (int i = 0; i < 128 * 128; i++) {
        uint16_t c = gfx_panel[i];
        uint8_t rgb[3] = { (uint8_t)((c >> 11) * 255 / 31), (uint8_t)((c >> 5 & 63) * 255 / 63), (uint8_t)((c & 31) * 255 / 31) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void frame(uint8_t buttons = 0) {
    hostMicros += 1000000 / 52;
    chgame.now = buttons;
    loop();
    if (Card::status() != Card::Status::OK) { fprintf(stderr, "card error\n"); exit(1); }
}
static void frames(int n, uint8_t buttons = 0) { while (n--) frame(buttons); }
static void tap(uint8_t b) { frames(5, b); frames(5); }
static void expect(bool ok, const char *what) { printf("  %s: %s\n", ok ? "ok" : "FAILED", what); if (!ok) exit(1); }
uint8_t portInRing();
extern bool mapWhole;
void map_Render();
static void sameWhole() {
    static uint8_t moved[GFX_FB_BYTES]; memcpy(moved, gfx_fb, sizeof moved);
    gfx_wait(); mapWhole = true; map_Render();
    if (memcmp(moved, gfx_fb, sizeof moved)) { fprintf(stderr, "the map differs from one drawn whole, at %d, %d, state %d\n", world.getXMap(), world.getYMap(), (int)world.getGameState()); abort(); }
}
static void enter(uint8_t port) { world.setCurrentPort(port); world.setGameState(GameState::Play_Game_Init); frame(); }

int main(int argc, char **argv) {

    const int ticks = argc > 1 ? atoi(argv[1]) : 4000;
    setvbuf(stdout, nullptr, _IOLBF, 0);
    srand(1);

    hostCardRoot = "build/card_empty";
    expect(Card::begin() == Card::Status::NoFile, "a card without the file is reported");
    cardProblem(); shot("00_no_file");
    hostCardRoot = "build/card_folder";
    expect(Card::begin() == Card::Status::OK, "the file is found in SDCARD/");
    hostCardRoot = "../../sdcard";

    setup();
    frames(30); shot("01_splash");
    tap(A_BUTTON); frames(20);
    expect(world.getGameState() == GameState::Title_Start, "the title"); shot("02_title");
    tap(DOWN_BUTTON); tap(DOWN_BUTTON); tap(A_BUTTON); shot("03_credits"); tap(A_BUTTON);
    tap(UP_BUTTON); tap(UP_BUTTON); tap(A_BUTTON);
    for (int i = 0; i < 4; i++) { shot("04_story_" + std::to_string(i)); tap(A_BUTTON); }
    frames(10);
    expect(world.getGameState() == GameState::Map, "the map"); shot("05_map");

    // Every port can be the one in the ring.
    for (int p = 0; p < 14; p++) {
        bool found = false;
        for (int y = 0; y <= 256 && !found; y += 4) for (int x = 0; x <= 256 && !found; x += 4) {
            world.setXMap(x); world.setYMap(y);
            frame(); if (portInRing() == p) found = true;
        }
        if (!found) { printf("port %d cannot be reached\n", p); exit(1); }
        if (p % 3 == 1) shot("06_map_port_" + std::to_string(p));
    }
    printf("  ok: every port can be chosen\n");
    world.setXMap(0); world.setYMap(0);
    tap(B_BUTTON); shot("07_map_menu"); tap(B_BUTTON);
    tap(A_BUTTON); frames(200); expect(world.getGameState() == GameState::Map_ShowDialogue, "a port's scroll"); shot("08_scroll");
    const int before = world.getPlayer().getChakanas();
    tap(A_BUTTON); expect(world.getGameState() == GameState::Map_MoveBoat && world.getPlayer().getChakanas() < before, "sailing costs chakanas");
    int n = 0; while (world.getGameState() == GameState::Map_MoveBoat && n++ < 4000) { frame(); if (n == 60) shot("09_sailing"); }
    expect(world.getGameState() == GameState::Play_BoatEnters || world.getGameState() == GameState::Play_Init, "the boat arrives");
    frames(100); shot("10_arrive_a"); frames(90); shot("10_arrive_b"); frames(60); shot("10_arrive_c"); frames(150);
    expect(world.getGameState() == GameState::Play_Game, "the first level"); shot("11_level");

    // The menu.
    world.getPlayer().addInventoryItem(ItemType::Hammer); world.getPlayer().addInventoryItem(ItemType::Potion); world.getPlayer().addInventoryItem(ItemType::Key1);
    world.getPlayer().addInventoryItem(ItemType::Sword); world.getPlayer().addInventoryItem(ItemType::Amulet); world.getPlayer().addInventoryItem(ItemType::PinchBar);
    tap(B_BUTTON); frames(30); shot("12_inventory"); tap(DOWN_BUTTON); tap(DOWN_BUTTON); tap(DOWN_BUTTON); shot("12_inventory_b");
    tap(B_BUTTON); frames(40); tap(B_BUTTON); frames(30); for (int i = 0; i < 8; i++) tap(UP_BUTTON); tap(A_BUTTON); shot("13_more"); tap(A_BUTTON); shot("14_reset"); tap(DOWN_BUTTON); tap(A_BUTTON); frames(20);
    expect(world.getGameState() == GameState::Play_Game && world.getPlayer().getItemCount() == 0, "Reset goes back to the level's start");

    // Losing a life, then a saved game's return.
    killPlayer(world.getPlayer()); frames(60); shot("15_dead"); tap(A_BUTTON); frames(10);
    expect(world.getPlayer().getLives() == 2 && world.getGameState() == GameState::Play_Game, "a life lost, the level again");
    world.getPlayer().setChakanas(77); world.getPlayer().addInventoryItem(ItemType::Key1); saveGame(false);
    cookie = Cookie(); readSave(); loadGame(); frames(3);
    expect(world.getPlayer().getChakanas() == 77 && world.getPlayer().getLives() == 2 && world.getPlayer().getItemCount() == 1 && world.getGameState() == GameState::Map, "a saved game comes back");
    cookie.hasPlayedBefore = true; cookie.hasSavedGame = true; world.setGameState(GameState::Title_Init); frames(20); shot("16_title_resume");
    tap(DOWN_BUTTON); tap(A_BUTTON); for (int i = 0; i < 4; i++) tap(A_BUTTON); shot("17_start_from"); tap(DOWN_BUTTON); tap(A_BUTTON); frames(20); shot("18_map_from");

    // Every level, at random. Lives do not run out.
    uint32_t states[256] = {}; long most = 0, total = 0, count = 0, over8 = 0;
    for (int p = 0; p < 14; p++) {
        enter(p); frames(30);
        shot("20_level_" + std::to_string(p));
        uint8_t held = 0; int farthest = 0;
        for (int t = 0; t < ticks; t++) {
            if (t % 24 == 0) { static const uint8_t B[] = { RIGHT_BUTTON, RIGHT_BUTTON, RIGHT_BUTTON, RIGHT_BUTTON | A_BUTTON, RIGHT_BUTTON | UP_BUTTON, UP_BUTTON, UP_BUTTON | A_BUTTON, LEFT_BUTTON, LEFT_BUTTON | A_BUTTON, DOWN_BUTTON, A_BUTTON, B_BUTTON, 0 }; held = B[rand() % 13]; }
            const long r = sdReads; frame(held); const long d = sdReads - r;
            total += d; count++; if (d > most) most = d; if (d > 8) over8++;
            states[(int)world.getGameState()]++;
            world.getPlayer().setLives(3);
            if (-world.getMiddleground() > farthest) farthest = -world.getMiddleground();
            if (!isInLevel()) { enter(p); }
            if (t % (ticks / 3) == ticks / 3 - 1) shot("20_level_" + std::to_string(p) + "_" + std::to_string(t / (ticks / 3)));
        }
        printf("  level %2d %-8s farthest %3d\n", p, portName(p), farthest);
    }
    printf("  card blocks a frame: %.2f on average, %ld at most, over 8 in %.2f%% of frames\n", (double)total / count, most, 100.0 * over8 / count);

    // A tour of each level's length, for the pictures.
    for (int p = 0; p < 14; p++) for (int x = 0; x < 4; x++) {
        enter(p); world.setMiddleground(-(x * 120 + 20)); resetView(); world.getPlayer().setY(37 - 48); frames(2);
        shot("30_tour_" + std::to_string(p) + "_" + std::to_string(x));
    }

    // The endings.
    enter(3); world.getPlayer().setChakanas(250); titleCounter = 12; world.setPortVisited(3); endOfLevel_Counter = 0; world.setGameState(GameState::Chakana_Open); frames(40); shot("40_finished");
    tap(A_BUTTON); frames(10); expect(world.getPlayer().getChakanas() == 255 && world.getGameState() == GameState::Map, "chakanas stop at 255; back to the map");
    enter(3); for (int p = 0; p < 14; p++) world.setPortVisited(p);
    endOfLevel_Counter = 0; world.setGameState(GameState::Chakana_Open); frames(40); shot("41_all_ports");
    enter(3); world.getPlayer().setLives(1); killPlayer(world.getPlayer()); frames(60); shot("42_game_over");
    enter(3); world.getPlayer().setLives(3); world.setGameState(GameState::Play_Gamble_Select_Open); playGame_HandleMenu(GameState::Play_Gamble_Select_Exit); frames(40); shot("43_wheel");
    tap(DOWN_BUTTON); tap(A_BUTTON); frames(20); shot("44_spin"); n = 0; while (world.getGameState() == GameState::Play_Gamble_Select_Spin && n++ < 2000) frame(); frames(4); shot("45_result");
    expect(world.getGameState() == GameState::Play_Gamble_Select_Win || world.getGameState() == GameState::Play_Gamble_Select_Lose, "the wheel stops");
    // Moving the last picture along gives the same as drawing it all again.
    world.setGameState(GameState::Map_Init); frames(5);
    world.setXMap(100); world.setYMap(100);
    for (int t = 0; t < 3000; t++) {
        static const uint8_t WAYS[] = { RIGHT_BUTTON, LEFT_BUTTON, UP_BUTTON, DOWN_BUTTON, RIGHT_BUTTON | DOWN_BUTTON, LEFT_BUTTON | UP_BUTTON, RIGHT_BUTTON | UP_BUTTON, 0 };
        static uint8_t way; if (t % 40 == 0) way = WAYS[rand() % 8];
        if (t % 40 == 20) hostMicros += 50000;      // a slow frame: several ticks
        if (t % 700 == 699) { tap(A_BUTTON); frames(rand() % 40); if (world.getGameState() == GameState::Map_ShowDialogue) sameWhole(); tap(B_BUTTON); }
        frame(way); if (world.getGameState() == GameState::Map) sameWhole();
    }
    printf("  ok: the map moves along as if drawn again\n");

    printf("  %d effects played, %d saves\n", audio::effects, save::stores);
    return 0;

}
