#include "Game.h"

void drawHearts(int16_t x, int16_t y, uint8_t lives) {

    for (uint8_t i = 0; i < 3; i++) {
        Card::draw(x + i * 8, y, Picture::Hearts, i < lives ? 0 : 1);
    }

}

// A bar: two pixels for each of the 14 points.

void drawHealth(int16_t x, int16_t y, uint8_t health) {

    const uint8_t c = health > 7 ? Colour::Green : health > 3 ? Colour::Gold : Colour::Red;

    Screen::fill(x, y, Constants::HealthMax * 2 + 2, 5, Colour::Ink);
    Screen::fill(x + 1, y + 1, Constants::HealthMax * 2, 3, Colour::DarkBrown);

    if (health >= 3 || world.getFrameCount() % 32 < 16) {
        Screen::fill(x + 1, y + 1, health * 2, 3, c);
        if (health > 7) {
            Screen::fill(x + 1, y + 1, health * 2, 1, Colour::LightGreen);
        }
    }

}

void drawCoins(int16_t x, int16_t y, uint8_t count, uint8_t colour, uint8_t edge) {

    Card::draw(x, y, Picture::Coin);
    Screen::number(x + 9, y + 1, count, colour, edge);

}


// -----------------------------------------------------------------------------
//  The panel that slides in on the right: the inventory, and the wheel.

constexpr uint8_t LineY[] = { 5, 14 };

static void cursor(int16_t y) {

    if (world.getFrameCount() % 32 < 24) {
        Card::draw(menu.getX() + 8, y - 2, Picture::Cursor_Words);
    }

}

static void line(int16_t y, const char *s, uint8_t c = Colour::Ink) {

    Screen::centred(menu.getX() + 20, y, s, c);

}

static Picture itemPicture(ItemType type, uint8_t &frame) {

    frame = 0;

    switch (type) {

        case ItemType::Key1:                return Picture::Item_00;
        case ItemType::Hammer:              return Picture::Item_05;
        case ItemType::Amulet:              return Picture::Item_06;
        case ItemType::PinchBar:            return Picture::Item_08;
        case ItemType::Sword:               return Picture::Item_17;
        case ItemType::LifeSaver:
        case ItemType::LifeSaver_Dissolve:  return Picture::Item_21;
        case ItemType::Potion:              frame = 8; return Picture::Item_10;
        default:                            return Picture::None;

    }

}

static void drawInventory(Player &player) {

    line(LineY[0], "MORE");
    line(LineY[1], "BACK");

    if (player.getItemCount() == 0) {
        line(56, "EMPTY", Colour::Brown);
    }

    for (uint8_t i = 0; i < Constants::ItemCount_Player; i++) {
        uint8_t frame;
        const Picture p = itemPicture(player.getItem(i).getItemType(), frame);
        Card::draw(menu.getX() + 12, 24 + i * 17, p, frame);
    }

    if (menu.getY() < 2) {
        cursor(LineY[menu.getY()]);
    }
    else if (world.getFrameCount() % 32 < 24) {
        Card::draw(menu.getX() + 11, 23 + (menu.getY() - 2) * 17, Picture::Cursor);
    }

}

static void drawWheel(Player &player) {

    const GameState state = world.getGameState();
    const int16_t x = menu.getX();

    if (state == GameState::Play_Gamble_Select_Exit || state == GameState::Play_Gamble_Select_Play) {

        line(LineY[0], "EXIT");

        if (player.getChakanas() >= 5) {
            line(LineY[1], "PLAY");
            drawCoins(x + 11, 34, 5, Colour::Red);
            line(45, "PER", Colour::Brown);
            line(53, "SPIN", Colour::Brown);
        }
        else {
            line(34, "YOU");
            line(42, "NEED");
            line(50, "MORE");
            Card::draw(x + 17, 60, Picture::Coin);
        }

        cursor(LineY[state == GameState::Play_Gamble_Select_Play ? 1 : 0]);
        Card::draw(x + 12, 72, Picture::Item_23, 0);

    }
    else {

        const bool blink = world.getFrameCount() % 48 < 24;
        const bool win = state == GameState::Play_Gamble_Select_Win;
        const bool lose = state == GameState::Play_Gamble_Select_Lose;

        Card::draw(x + 12, 72, Picture::Item_23, win ? 0 : lose ? 4 : Tables::GambleFrames[titleCounter]);
        line(63, "WIN", win && blink ? Colour::Red : lose ? Colour::Sand : Colour::Ink);
        line(92, "LOSE", lose && blink ? Colour::Red : win ? Colour::Sand : Colour::Ink);

        if (win) {
            line(34, "WIN!", Colour::Red);
            drawCoins(x + 11, 44, titleCounter, Colour::Red);
        }

    }

    line(107, "BAL:", Colour::Brown);
    drawCoins(x + 11, 115, player.getChakanas(), Colour::Ink);

}

void drawMenuPanel() {

    Player &player = world.getPlayer();
    const int16_t x = menu.getX();

    if (x >= GFX_W) {
        return;
    }

    Card::draw(x, 0, Picture::Panel);

    switch (world.getGameState()) {

        case GameState::Inventory_Open:
            drawInventory(player);
            break;

        case GameState::Inventory_Open_More_Reset:
        case GameState::Inventory_Open_More_Exit:

            line(LineY[0], "RESET");
            line(LineY[1], "EXIT");
            cursor(LineY[world.getGameState() == GameState::Inventory_Open_More_Reset ? 0 : 1]);
            drawCoins(x + 11, 40, player.getChakanas(), Colour::Ink);
            drawHearts(x + 8, 56, player.getLives());

            // The health bar is too wide for the panel: a point for a pixel.
            Screen::fill(x + 12, 68, Constants::HealthMax + 2, 4, Colour::Ink);
            Screen::fill(x + 13, 69, player.getHealth(), 2, player.getHealth() > 3 ? Colour::Green : Colour::Red);
            break;

        case GameState::Inventory_Open_Reset_0:
        case GameState::Inventory_Open_Reset_1:

            line(5, "RESET");
            line(13, "LEVEL?");
            line(26, "BACK");
            line(35, "RESET");
            cursor(world.getGameState() == GameState::Inventory_Open_Reset_0 ? 26 : 35);
            break;

        case GameState::Inventory_Open_Exit_0:
        case GameState::Inventory_Open_Exit_1:

            line(5, "EXIT");
            line(13, "GAME?");
            line(26, "BACK");
            line(35, "EXIT");
            cursor(world.getGameState() == GameState::Inventory_Open_Exit_0 ? 26 : 35);
            break;

        case GameState::Play_Gamble_Start ... GameState::Play_Gamble_End:
            drawWheel(player);
            break;

        default:
            break;

    }

}
