#include "Game.h"

// -----------------------------------------------------------------------------
//  Drawing a level. The Arduboy showed half its height at a time; here all 16
//  rows of tiles fit, so the view only moves up a little as the player climbs.
//
//  The logic moves the player and enemies every fourth tick. The view slides
//  between those steps, so walking and scrolling are smooth.
// -----------------------------------------------------------------------------

namespace View {

    constexpr int16_t PlayerX = 56;
    constexpr int16_t LowOffset = 101;          // where the ground's row is drawn, with the player on it
    constexpr int16_t HighOffset = 120;         // and with the player at the top

}

struct Places {
    int16_t middleground, background, playerY;
    int16_t palm[8];
    int16_t enemyX[Constants::EnemyCount], enemyY[Constants::EnemyCount];
};

static Places before;

static void readPlaces(Places &p) {

    p.middleground = world.getMiddleground();
    p.background = world.getBackground();
    p.playerY = world.getPlayer().getY();

    for (uint8_t i = 0; i < 8; i++) {
        p.palm[i] = world.getPalm(i);
    }

    for (uint8_t i = 0; i < Constants::EnemyCount; i++) {
        p.enemyX[i] = world.getEnemy(i).getX();
        p.enemyY[i] = world.getEnemy(i).getY();
    }

}

void rememberView() {

    readPlaces(before);

}

void resetView() {

    readPlaces(before);

}

// Part of the way from the last step to this one; a jump (a wrap) at once.

static int16_t between(int16_t from, int16_t to) {

    const int16_t d = to - from;

    if (d > 12 || d < -12) {
        return to;
    }

    return from + d * (world.getFrameCount() % 4 + 1) / 4;

}


// -----------------------------------------------------------------------------
//  Tiles, in blocks of 2 x 2.

// What a block of tiles shows: the first line that fits. ANY fits all.

constexpr uint8_t ANY = 255;

// The tiles a byte each, so that a line is matched in one go: below: left,
// right; above: left, right.

#define BLOCK(a, b, c, d) ((uint32_t)(a) | (uint32_t)(b) << 8 | (uint32_t)(c) << 16 | (uint32_t)(d) << 24)

static const uint32_t Blocks[] = {
    BLOCK(Tiles::Solid_NonWalkable, Tiles::Solid_NonWalkable, Tiles::Solid_Walkable, Tiles::Solid_Walkable),
    BLOCK(Tiles::Ladder_Lower, ANY, Tiles::Ladder_Middle, ANY),
    BLOCK(Tiles::Ladder_Middle, ANY, Tiles::Ladder_Upper, ANY),
    BLOCK(Tiles::Ladder_Middle, ANY, Tiles::Ladder_Middle, ANY),
    BLOCK(Tiles::Solid_Blocking, ANY, ANY, ANY),
    BLOCK(Tiles::Block_WithWeed, ANY, ANY, ANY),
    BLOCK(Tiles::Block_WithWeed_LH, ANY, ANY, ANY),
    BLOCK(Tiles::Block_WithWeed_RH, ANY, ANY, ANY),
    BLOCK(ANY, ANY, Tiles::Rollers_Left, ANY),
    BLOCK(ANY, ANY, Tiles::Rollers_Right, ANY),
    BLOCK(Tiles::Solid_Walkable, Tiles::Solid_Walkable, Tiles::Blank, Tiles::Blank),
    BLOCK(Tiles::Decorative_Triangle_LH, ANY, ANY, ANY),
    BLOCK(Tiles::Decorative_Triangle_RH, ANY, ANY, ANY),
    BLOCK(Tiles::Trebochet_To_RH, ANY, ANY, ANY),
    BLOCK(Tiles::Weed, ANY, ANY, ANY),
    BLOCK(ANY, ANY, Tiles::Spring_LH, ANY),
    BLOCK(ANY, ANY, ANY, Tiles::Spring_RH),
    BLOCK(Tiles::Single_Stair_RH_Lower, ANY, ANY, Tiles::Single_Stair_RH_Upper_TR),
    BLOCK(ANY, Tiles::Single_Stair_LH_Lower, Tiles::Single_Stair_LH_Upper_TL, ANY),
    BLOCK(Tiles::Spikes, ANY, ANY, ANY),
    BLOCK(ANY, ANY, Tiles::Rope_Support_LH, ANY),
    BLOCK(ANY, ANY, ANY, Tiles::Rope_Support_RH),
    BLOCK(ANY, ANY, Tiles::Rope, Tiles::Rope),
    BLOCK(ANY, ANY, ANY, Tiles::Single_Stair_RH_Upper_TR),
    BLOCK(ANY, ANY, ANY, Tiles::Single_Stair_LH_Upper_TR),
    BLOCK(ANY, ANY, Tiles::Solid_Walkable, Tiles::Slide_LH_Upper),
    BLOCK(ANY, Tiles::Slide_LH_Full, Tiles::Slide_LH_Full, ANY),
    BLOCK(ANY, ANY, Tiles::Slide_RH_Upper, ANY),
    BLOCK(Tiles::Slide_RH_Full, ANY, ANY, Tiles::Slide_RH_Full),
    BLOCK(Tiles::Vine_Middle, ANY, Tiles::Vine_Middle, ANY),
    BLOCK(Tiles::Vine_Lower, Tiles::Vine_Lower, ANY, ANY),
    BLOCK(ANY, ANY, ANY, Tiles::Vine_Upper),
    BLOCK(Tiles::Water_Plain, ANY, ANY, ANY),
    BLOCK(Tiles::Water_Bubbling_1, ANY, ANY, ANY),
    BLOCK(Tiles::Water_Bubbling_2, ANY, ANY, ANY),
};

static const Picture BlockPictures[] = {
    Picture::Crate_01, Picture::Crate_14, Picture::Crate_15, Picture::Crate_16, Picture::Crate_22,
    Picture::Crate_49, Picture::Crate_50, Picture::Crate_51, Picture::Crate_34, Picture::Crate_35,
    Picture::Crate_10, Picture::Crate_42, Picture::Crate_43, Picture::Crate_46, Picture::Crate_48,
    Picture::Crate_20, Picture::Crate_21, Picture::Crate_44, Picture::Crate_45, Picture::Spikes_Bottom,
    Picture::Crate_17, Picture::Crate_18, Picture::Crate_19, Picture::Crate_08, Picture::Crate_12,
    Picture::Crate_28, Picture::Crate_29, Picture::Crate_30, Picture::Crate_31, Picture::Crate_36,
    Picture::Crate_37, Picture::Crate_38, Picture::Water, Picture::Water, Picture::Water,
};

static Picture tilePicture(int8_t x, int8_t y, uint8_t &frame) {

    const uint8_t *below = world.getTiles(x, y), *above = below + Constants::Map_X_Count;
    const uint32_t tiles = BLOCK(below[0], below[1], above[0], above[1]);

    frame = 0;

    if (tiles == 0) {                                               // all Tiles::Blank
        return Picture::None;
    }

    for (uint8_t i = 0; i < sizeof(BlockPictures); i++) {

        const uint32_t want = Blocks[i];
        const uint32_t any = (want >> 7 & 0x01010101) * 255;        // (only ANY is over 127)

        if ((tiles ^ want) & ~any) {
            continue;
        }

        const Picture picture = BlockPictures[i];

        if (picture == Picture::Crate_34 || picture == Picture::Crate_35) {
            frame = (world.getFrameCount() % 24) / 6;               // rollers
        }
        else if (picture == Picture::Water) {

            // The three kinds' frames are side by side on the card: one read
            // brings them all.

            frame = (world.getFrameCount() % 48) / 3 * 4 + i - (sizeof(BlockPictures) - 3);

        }

        return picture;

    }

    return Picture::None;

}

// From the top down, each row as soon as the background is there (the rows below
// may still be being sent): the rows above the palms behind them, or the rest.

static void drawTiles(int16_t yOffset, int16_t left, bool upper) {

    for (int8_t y = Constants::Map_Y_Count - 2; y >= 0; y -= 2) {

        const int16_t renderY = yOffset - (y << 3);

        if (renderY <= -16 || renderY >= GFX_H || (y > 4) != upper) {
            continue;
        }

        Screen::moreBackground(renderY + 16);

        for (int8_t i = 18; i < Constants::Map_X_Count + 18; i += 2) {

            const int16_t renderX = (i << 3) + left;

            if (renderX <= -16) {
                continue;
            }

            if (renderX >= GFX_W || renderX > menu.getX()) {
                break;
            }

            uint8_t frame;
            const Picture picture = tilePicture(i, y, frame);

            Card::draw(renderX, renderY, picture, frame);

        }

    }

}


// -----------------------------------------------------------------------------
//  Items.

static Picture itemPicture(Item &item, uint8_t &frame) {

    const ItemType type = item.getItemType();

    // Pick-ups lie still, and sparkle now and then.
    const uint8_t sparkle = (frame >= 3 && frame <= 21) ? frame / 3 : 0;

    switch (type) {

        case ItemType::Key1:                    frame >>= 4; return Picture::Item_00;
        case ItemType::PinchBar:                frame >>= 4; return Picture::Item_08;
        case ItemType::Potion:                  frame >>= 4; return Picture::Item_10;
        case ItemType::WoodenBarrier:           return Picture::Item_01;
        case ItemType::TrapDoor:                return Picture::Item_03;
        case ItemType::Punji:                   return Picture::Item_04;
        case ItemType::Hammer:                  frame = sparkle; return Picture::Item_05;
        case ItemType::Amulet:                  frame = sparkle; return Picture::Item_06;
        case ItemType::Sword:                   frame = sparkle; return Picture::Item_17;
        case ItemType::Chakana_Small:           frame = sparkle; return Picture::Item_22;
        case ItemType::MysteryCrate:            return Picture::Item_07;
        case ItemType::LockedDoor:              return Picture::Item_09;
        case ItemType::Swinging_Vine:           return Picture::Item_12;
        case ItemType::Flame:                   return Picture::Item_13;
        case ItemType::Trebochet_Left:          return Picture::Item_14;
        case ItemType::SwingyThing:
        case ItemType::SwingyThing_2:           return Picture::Item_16;
        case ItemType::Chakana:                 return Picture::Item_18;
        case ItemType::Lever_LH:                frame = sparkle; return Picture::Item_19;
        case ItemType::Lever_RH:                frame = sparkle + 8; return Picture::Item_19;

        case ItemType::Lever_Portal_Closed:
        case ItemType::Lever_Portal_Open:
        case ItemType::Lever_Portal_Auto_Closed:
        case ItemType::Lever_Portal_Auto_Open:  frame = frame > 0 ? frame - 1 : 0; return Picture::Item_20;

        case ItemType::LifeSaver:
        case ItemType::LifeSaver_Dissolve:      frame /= 22; return Picture::Item_21;
        case ItemType::LifeSaver_InWater_LH:
        case ItemType::LifeSaver_Dissolve_InWater_LH: return Picture::Item_21_Action_LH;
        case ItemType::LifeSaver_InWater_RH:
        case ItemType::LifeSaver_Dissolve_InWater_RH: return Picture::Item_21_Action_RH;
        case ItemType::Poker:                   return Picture::Item_23;
        default:                                return Picture::None;

    }

}

static void drawItems(int16_t yOffset, int16_t left) {

    for (uint8_t i = 0; i < Constants::ItemCount_Level; i++) {

        Item &item = world.getItem(i);

        if (item.getItemType() == ItemType::Puff || item.getItemType() == ItemType::None) {
            break;
        }

        const int16_t renderX = item.getX() + left;

        if (renderX <= -48 || renderX >= GFX_W) {
            continue;
        }

        uint8_t frame = item.getFrame();
        const Picture picture = itemPicture(item, frame);
        Card::draw(renderX, yOffset - item.getY(), picture, frame);

    }

}


// -----------------------------------------------------------------------------
//  People.

// A sword's lunge, forwards (the table counts from 2, standing).

static int8_t lunge(const uint8_t *table, uint16_t stance, uint16_t first, uint16_t last, bool right) {

    if (stance < first || stance > last) {
        return 0;
    }

    const int8_t x = table[stance - first] - 2;
    return right ? x : -x;

}

static void drawPlayer(Player &player, int16_t y) {

    const Stance stance = player.getStance();
    const uint16_t side = sideOf(stance);
    int16_t x = View::PlayerX;

    switch (stance - side) {

        case Stance::Man_BounceJump_RH_4_03:
        case Stance::Man_BounceJump_RH_4_11:
        case Stance::Man_BounceJump_RH_4_25:
        case Stance::Man_Walk_FallLandSpring_BK_03:
        case Stance::Man_Walk_FallLandSpring_BK_15:
        case Stance::Man_Walk_FallLandSpring_BK_23:
        case Stance::Man_Walk_FallLandSpring_BK_24:
            Card::draw(x, y, Picture::Player_Bounce, world.isSpringTile_LH(world.getTile_RelativeToPlayer(0, 0)) ? 0 : 1);
            break;

        case Stance::Man_Die_Fire_RH_12:
            break;                                              // nothing is left

        default:
            x += lunge(Tables::SwordLungePlayer, stance - side, Stance::Man_Sword_Stationary_RH, Stance::Man_Sword_StandingJump_RH_07, side == 0);
            Card::draw(x, y, Picture::Player, getStanceImg(stance));
            break;

    }

    // The amulet's sparkle.

    const uint8_t buzz = player.getBuzzCount();

    if (buzz > 0 && player.getHealth() > 0) {
        Card::draw(View::PlayerX, y + 4, Picture::Buzz, (Constants::Buzz_Time - buzz) % 8 + (buzz < 8 ? 8 : 0));
    }

    if (player.getWound() != 0 && player.getEnemyIdx() != Constants::NoEnemy) {

        switch (world.getEnemy(player.getEnemyIdx()).getDirection()) {

            case Direction::Left:
                Card::draw(View::PlayerX, y + 2, Picture::Sword_Wound, player.getWound() / 3 + 4);
                break;

            case Direction::Right:
                Card::draw(View::PlayerX + 11, y + 2, Picture::Sword_Wound, player.getWound() / 3);
                break;

            default: break;

        }

    }

}

static void drawEnemies(Player &player, int16_t yOffset, int16_t left) {

    for (uint8_t i = 0; i < Constants::EnemyCount; i++) {

        Enemy &enemy = world.getEnemy(i);

        if (enemy.getX() <= 0) {
            continue;
        }

        const uint16_t stance = enemy.getStance();
        const int16_t y = yOffset - between(before.enemyY[i], enemy.getY());
        int16_t x = between(before.enemyX[i], enemy.getX()) + left;
        const int8_t left1 = lunge(Tables::SwordLungeEnemy, stance, Stance::Enemy_Sword_Stationary_LH, Stance::Enemy_Sword_StandingJump_LH_07, false);
        const int8_t right1 = lunge(Tables::SwordLungeEnemy, stance, Stance::Enemy_Sword_Stationary_RH, Stance::Enemy_Sword_StandingJump_RH_07, true);
        const bool fighting = (stance >= Stance::Enemy_Sword_Stationary_LH && stance <= Stance::Enemy_Sword_StandingJump_LH_07) ||
                              (stance >= Stance::Enemy_Sword_Stationary_RH && stance <= Stance::Enemy_Sword_StandingJump_RH_07);

        Item &item = enemy.getItem();
        const ItemType type = item.getItemType();
        const int16_t itemX = item.getX() + left;
        const int16_t itemY = yOffset - item.getY();

        if (x > -16 && x < GFX_W) {

            Card::draw(x + left1 + right1, y, Picture::Enemy, getStanceImg(stance));

            if (fighting) {

                // The enemy's health, over their head.
                Screen::fill(x, y - 5, Constants::HealthMax + 2, 4, Colour::Ink);
                Screen::fill(x + 1, y - 4, enemy.getHealth(), 2, enemy.getHealth() > 3 ? Colour::Gold : Colour::Red);

            }

            if (enemy.getSwordWound() != 0) {
                const bool fromRight = player.getDirection() == Direction::Left;
                Card::draw(x + (fromRight ? -1 : 10), y + 2, Picture::Sword_Wound, enemy.getSwordWound() / 3 + (fromRight ? 4 : 0));
            }

        }

        if (type == ItemType::Glint) {
            const bool facesLeft = stance >= Stance::Enemy_Sword_Stationary_LH && stance <= Stance::Enemy_Sword_StandingJump_LH_07;
            Card::draw(itemX + (facesLeft ? 0 : 19), itemY, Picture::Glint, item.getFrame());
        }
        else if (type == ItemType::Arrow_RH || type == ItemType::Arrow_LH) {
            Card::draw(itemX, itemY, Picture::Arrow, type == ItemType::Arrow_LH ? 1 : 0);
        }
        else if (type >= ItemType::Trebochet_Ball_Left_1 && type <= ItemType::Trebochet_Ball_Left_3) {
            Card::draw(itemX, itemY, Picture::Trebochet_Ball, item.getFrame());
        }

    }

}


// -----------------------------------------------------------------------------
//  Scrolls over the level.

static void drawEnding(Player &player) {

    const GameState state = world.getGameState();
    const bool all = state == GameState::Chakana_Open && world.allPortsComplete();

    if (state != GameState::Chakana_Open && state != GameState::Play_Dead) {
        return;
    }

    constexpr int16_t W = 92;
    const int16_t full = all ? 104 : 76;
    const int16_t h = 22 + (full - 22) * endOfLevel_Counter / 14;
    const int16_t y = (GFX_H - full) / 2 + 4;

    Card::drawScroll(GFX_W / 2 - W / 2, y, W, h);
    Screen::setClip(0, y + 11, GFX_W, y + h - 11);

    constexpr int16_t X = GFX_W / 2;

    if (all) {

        Card::draw(X - 16, y + 14, Picture::Chakana, (world.getFrameCount() / 5) % 20);
        Screen::centred(X, y + 51, "WELL DONE!", Colour::Red);
        Screen::centred(X, y + 63, "You found the", Colour::Ink);
        Screen::centred(X, y + 71, "Chakanas of all", Colour::Ink);
        Screen::centred(X, y + 79, "the ports!", Colour::Ink);

    }
    else if (state == GameState::Chakana_Open) {

        Screen::centred(X, y + 18, portName(world.getCurrentPort()), Colour::Red);
        Screen::centred(X, y + 30, "Level finished", Colour::Ink);
        Card::draw(X - 14, y + 42, Picture::Item_18, (world.getFrameCount() / 6) % 12);
        Screen::text(X + 6, y + 48, "+", Colour::Ink);
        Screen::number(X + 12, y + 48, titleCounter, Colour::Ink);

    }
    else if (player.getLives() > 1) {

        Screen::centred(X, y + 20, "OUCH!", Colour::Red);
        Screen::centred(X, y + 32, "You lost a life!", Colour::Ink);
        drawHearts(X - 12, y + 46, player.getLives() - 1);

    }
    else {

        Screen::centred(X, y + 24, "GAME OVER!", Colour::Red);
        drawHearts(X - 12, y + 42, 0);

    }

    Screen::noClip();

}


// -----------------------------------------------------------------------------

void playGame_Render() {

    Player &player = world.getPlayer();
    const int16_t playerY = between(before.playerY, player.getY());

    int16_t climb = (Constants::GroundY - playerY) * (View::HighOffset - View::LowOffset) / 112;
    climb = climb < 0 ? 0 : climb > View::HighOffset - View::LowOffset ? View::HighOffset - View::LowOffset : climb;

    const int16_t yOffset = View::LowOffset + climb;
    const int16_t ground = yOffset - Constants::GroundY;
    const int16_t left = between(before.middleground, world.getMiddleground()) - 4;

    // Whatever the open panel hides need not be drawn.
    Screen::setClip(0, 0, menu.getX() + 6, GFX_H);

    Screen::background(between(before.background, world.getBackground()), climb / 4 - 5, 0);

    drawTiles(yOffset, left, true);
    Screen::moreBackground(20 + ground + 24);

    for (uint8_t i = 4; i < 8; i++) {
        Card::draw(between(before.palm[i], world.getPalm(i)), 20 + ground, i % 2 ? Picture::Palm6 : Picture::Palm5);
    }

    drawTiles(yOffset, left, false);
    Screen::moreBackground();
    drawItems(yOffset, left);
    drawPlayer(player, ground + playerY);
    drawEnemies(player, yOffset, left);

    Item &puff = world.getItem(world.getItem(ItemType::Puff));

    if (puff.getFrame() < Constants::Puff_Max) {
        Card::draw(puff.getX() + left, yOffset - puff.getY(), Picture::Item_02, (puff.getFrame() >> 4) + puff.getData() * 7);
    }

    // An open door's near post is in front of the player.

    for (uint8_t i = 0; i < Constants::ItemCount_Level; i++) {

        Item &item = world.getItem(i);

        if (item.getItemType() == ItemType::None) {
            break;
        }

        if (item.getItemType() == ItemType::LockedDoor && item.getFrame() == 4) {
            Card::draw(item.getX() + left + 11, yOffset - item.getY(), Picture::Item_09a);
        }

    }

    // Palms in front.

    for (uint8_t i = 0; i < 2; i++) {
        Card::draw(between(before.palm[i] / 2, world.getPalm(i) / 2), 10 + ground, i ? Picture::Palm2 : Picture::Palm1);
    }

    // The player's lives, health and chakanas; the port's name to begin with.

    drawHearts(2, 2, player.getLives());
    drawHealth(28, 3, player.getHealth());

    if (menu.getX() >= GFX_W) {
        drawCoins(player.getChakanas() > 99 ? 104 : 108, 2, player.getChakanas(), Colour::White, Colour::Ink);
    }

    if (world.getFrameCount() < 160 && world.getGameState() == GameState::Play_Game) {
        Screen::centred(GFX_W / 2, 26, portName(world.getCurrentPort()), Colour::Gold, Colour::Ink);
    }

    Screen::noClip();
    drawMenuPanel();
    drawEnding(player);

}

bool isInLevel() {

    const GameState s = world.getGameState();
    return s == GameState::Play_Battle || s == GameState::Play_Dead ||
           (s >= GameState::PlayGame_Start && s <= GameState::PlayGame_End) ||
           (s >= GameState::Play_Gamble_Start && s <= GameState::Play_Gamble_End);

}
