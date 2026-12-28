#include "Game.h"

uint8_t endOfLevel_Counter = 0;
uint8_t ignoreKeyPress = 0;

// Reads the port's level from the card and starts it.

static_assert(Constants::Map_X_Count * Constants::Map_Y_Count == 800, "the levels are 50 x 16 tiles (scripts/make_data.py)");

void loadLevel() {

    const uint32_t level = Tables::Levels + (uint32_t)world.getCurrentPort() * Tables::LevelBytes;

    world.init_Level();
    menu.reset();


    // The tiles: the file's top row first, the map's bottom row first.

    for (uint8_t y = 0; y < Constants::Map_Y_Count; y++) {
        Card::read(level + (y * Constants::Map_X_Count), world.mapData[Constants::Map_Y_Count - y - 1], Constants::Map_X_Count);
    }


    // Items and enemies.

    uint8_t raw[17];
    uint32_t at = level + (Constants::Map_Y_Count * Constants::Map_X_Count);

    for (uint8_t i = 0; i < Constants::ItemCount_Level; i++, at += 9) {
        Card::read(at, raw, 9);
        world.getItem(i).load(raw);
    }

    for (uint8_t i = 0; i < Constants::EnemyCount; i++, at += 17) {
        Card::read(at, raw, 17);
        world.getEnemy(i).load(raw);
    }

    for (uint8_t i = 0; i < 8; i++) {
        world.setPalm(i, Tables::PalmX[i]);
    }

    endOfLevel_Counter = 0;
    ignoreKeyPress = 0;
    resetView();

    playSong(MusicSong::MainTheme);

}

void playGame_Init() {

    loadLevel();
    cookie.hasSavedGame = true;
    saveGame(true);

}

void killPlayer(Player &player) {

    Stance startStance = (player.getDirection() == Direction::Left) ? Stance::Man_Die_Fall_LH_01 : Stance::Man_Die_Fall_RH_01;
    player.pushSequence(startStance, static_cast<Stance>(static_cast<uint16_t>(startStance) + 3), true);


}

// Half way up or down a ladder or vine, or standing: on one side or the other.

static __attribute__((noinline)) bool isMidLadderOrVine(uint16_t stance, uint8_t ladderSide, uint16_t side) {

    const uint16_t onLadder = stance - ladderSide;
    const uint16_t onGround = stance - side;

    return onLadder == Stance::Man_ClimbLadder_BK_RH_UP_07 || onLadder == Stance::Man_ClimbLadder_BK_RH_DOWN_07 ||
           onLadder == Stance::Man_ClimbLadder_More_BK_RH_UP_04 || onLadder == Stance::Man_ClimbLadder_More_BK_RH_DOWN_04 ||
           onGround == Stance::Man_Walk_RH_04 || onGround == Stance::Man_RH_Start;

}

static bool isMidLadderOrVineStance_RH(Stance stance) {

    return isMidLadderOrVine(stance, 0, 0);

}

static bool isMidLadderOrVineStance_LH(Stance stance) {

    return isMidLadderOrVine(stance, Stance::Man_ClimbLadder_BK_LH_UP_01 - Stance::Man_ClimbLadder_BK_RH_UP_01, Constants::Player_Stance_Offset);

}

bool canClimbUp(uint8_t t1, uint8_t t2) {

    return (world.isLadderTile_Lower(t1) && world.isLadderTile_Lower(t2)) ||
           (world.isLadderTile_Middle(t1) && world.isLadderTile_Middle(t2)) ||
           (world.isVerticalVine_Lower(t1) && world.isVerticalVine_Lower(t2)) ||
           (world.isVerticalVine_Middle(t1) && world.isVerticalVine_Middle(t2));

};

bool canClimb_Upper(uint8_t t1, uint8_t t2) {

    return (world.isLadderTile_Upper(t1) && world.isLadderTile_Upper(t2)) ||
           (world.isVerticalVine_Upper(t1) && world.isVerticalVine_Upper(t2));

};

// A player's stance: 0 if it faces right, else what is added to that for the left.

uint16_t sideOf(uint16_t stance) {

    return stance >= Stance::Man_LH_Start && stance <= Stance::Man_LH_End ? Constants::Player_Stance_Offset : 0;

}

static __attribute__((noinline)) bool isLongJump(uint16_t stance) {

    stance -= sideOf(stance);
    return stance >= Stance::Man_WalkingJump_RH_25_01 && stance <= Stance::Man_WalkingJump_RH_25_11;

}

void playGame_HandleGamePlay(Player &player, uint8_t pressed) {


    player.stageSequence(Stance::None, Stance::None);
    Stance stance = player.getStance();

    bool middleGroundMod8Equals0 = world.getMiddleground() % 8 == 0;

    if (pressed & UP_BUTTON) {

        switch (player.getDirection()) {

            case Direction::Backward:
                {
                
                    uint8_t tile = world.getTile_RelativeToPlayer(0, 0);
                    uint8_t tile_L = world.getTile_RelativeToPlayer(-1, 0);
                    uint8_t tile_R = world.getTile_RelativeToPlayer(1, 0);
                    uint8_t tile_R2 = world.getTile_RelativeToPlayer(2, 0);
                    uint8_t tile_U = world.getTile_RelativeToPlayer(0, 1);
                    uint8_t tile_U2 = world.getTile_RelativeToPlayer(0, 2);
                    // uint8_t tile_RU = world.getTile_RelativeToPlayer(1, 1);
                    uint8_t tile_RU2 = world.getTile_RelativeToPlayer(1, 2);

                    if (world.isLadderTile_Upper(tile) && world.canWalkPastTile(tile_U2, Direction::Backward)) {

                        if (pressed & RIGHT_BUTTON || isMidLadderOrVineStance_RH(stance)) {
                            player.pushSequence(Stance::Man_ClimbLadder_BK_RH_UP_08, Stance::Man_ClimbLadder_BK_RH_UP_14);
                        }

                        else if (pressed & LEFT_BUTTON || isMidLadderOrVineStance_LH(stance)) {
                            player.pushSequence(Stance::Man_ClimbLadder_BK_LH_UP_08, Stance::Man_ClimbLadder_BK_LH_UP_14);
                        }

                    }
                    else if (world.isVerticalVine_Upper(tile_U)) {

                        if ((pressed & LEFT_BUTTON) && world.isEmptyTile(tile_L)) {

                            player.setFalls(0);
                            player.pushSequence(Stance::Man_Vine_Exit_LH_01, Stance::Man_Vine_Exit_LH_08);
                        }

                        else if ((pressed & RIGHT_BUTTON) && world.isEmptyTile(tile_R2)) {

                            player.setFalls(0);
                            player.pushSequence(Stance::Man_Vine_Exit_RH_01, Stance::Man_Vine_Exit_RH_08);
                        }

                    }
                    else if (world.isVerticalVine_Upper(tile_U2) && world.isVerticalVine_Upper(tile_RU2)) {

                        player.pushSequence(Stance::Man_ClimbLadder_More_BK_RH_UP_01, Stance::Man_ClimbLadder_More_BK_RH_UP_04);

                    }
                    else if ((world.isLadderTile_Middle(tile) && world.isLadderTile_Middle(tile_R)) ||
                            (world.isVerticalVine_CanClimbUp(tile) && world.isVerticalVine_CanClimbUp(tile_R))) {

                        // Climb further up ..

                        if (isMidLadderOrVineStance_RH(stance)) {

                            player.pushSequence(Stance::Man_ClimbLadder_More_BK_RH_UP_01, Stance::Man_ClimbLadder_More_BK_RH_UP_04);
                            
                        }
                        
                        else if (isMidLadderOrVineStance_LH(stance)) {  

                            player.pushSequence(Stance::Man_ClimbLadder_More_BK_LH_UP_01, Stance::Man_ClimbLadder_More_BK_LH_UP_04);
                            
                        }

                    }

                }
                break;

            case Direction::Right:
            case Direction::Left:
                {   

                    Direction dir = player.getDirection();
                    const uint16_t stanceDiff = (dir == Direction::Left ? static_cast<uint16_t>(Stance::Man_ClimbLadder_BK_LH_UP_01) - static_cast<uint16_t>(Stance::Man_ClimbLadder_BK_RH_UP_01) : 0);      

                    uint8_t tile = world.getTile_RelativeToPlayer(0, 0);
                    uint8_t tile_F = world.getTile_RelativeToPlayer(dir == Direction::Left ? -1 : 1, 0);

                    uint16_t stanceFrom = 0;
                    uint8_t stanceCount = 0;


                    if (canClimbUp(tile, tile_F)) {

                        if (middleGroundMod8Equals0) {

                            stanceFrom = static_cast<uint16_t>(Stance::Man_ClimbLadder_BK_RH_UP_01) + stanceDiff;
                            stanceCount = 6;

                        } 
                        else {

                            stanceFrom = static_cast<uint16_t>(Stance::Man_ClimbLadder_More_BK_RH_UP_01) + stanceDiff;
                            stanceCount = 3;

                        }

                    }

                    else if (canClimb_Upper(tile_F, tile)) {

                        stanceFrom = static_cast<uint16_t>(Stance::Man_ClimbLadder_BK_RH_UP_08) + stanceDiff;
                        stanceCount = 5;

                    }

                    if (stanceCount > 0) {

                        player.pushSequence(static_cast<Stance>(stanceFrom), static_cast<Stance>(stanceFrom + stanceCount));

                    }

                }
                break;

            case Direction::Forward:
                {
                    uint8_t tile_L = world.getTile_RelativeToPlayer(-1, 0);
                    uint8_t tile = world.getTile_RelativeToPlayer(0, 0);
                    uint8_t tile_R = world.getTile_RelativeToPlayer(1, 0);

                    if ((world.isLadderTile_Lower(tile) && world.isLadderTile_Lower(tile_R)) ||
                        (world.isVerticalVine_Lower(tile) && world.isVerticalVine_Lower(tile_R))) {


                        player.pushSequence(Stance::Man_ClimbLadder_BK_RH_UP_01, Stance::Man_ClimbLadder_BK_RH_UP_07);

                    }
                    else if ((world.isLadderTile_Lower(tile) && world.isLadderTile_Lower(tile_L)) ||
                            (world.isVerticalVine_Lower(tile) && world.isVerticalVine_Lower(tile_L))) {

                        player.pushSequence(Stance::Man_ClimbLadder_BK_LH_UP_01, Stance::Man_ClimbLadder_BK_LH_UP_07);

                    }

                }
                break;

            default: break;
            
        }

    }

    else if (pressed & DOWN_BUTTON) {

        switch (player.getDirection()) {

            case Direction::Backward:
                {
                    // uint8_t tile = world.getTile_RelativeToPlayer(0, 0);
                    // uint8_t tile_R = world.getTile_RelativeToPlayer(1, 0);
                    uint8_t tile_D = world.getTile_RelativeToPlayer(0, -1);
                    uint8_t tile_D2 = world.getTile_RelativeToPlayer(0, -2);
                    uint8_t tile_RD = world.getTile_RelativeToPlayer(1, -1);

                    if (world.isLadderTile_Lower(tile_D) && world.isLadderTile_Lower(tile_RD)) {

                        if (pressed & RIGHT_BUTTON || isMidLadderOrVineStance_LH(stance)) {
                            player.pushSequence(Stance::Man_ClimbLadder_BK_RH_DOWN_08, Stance::Man_ClimbLadder_BK_RH_DOWN_14);
                        }

                        else if (pressed & LEFT_BUTTON || isMidLadderOrVineStance_RH(stance)) {
                            player.pushSequence(Stance::Man_ClimbLadder_BK_LH_DOWN_08, Stance::Man_ClimbLadder_BK_LH_DOWN_14);
                        }

                    }
                    else if (world.isVerticalVine_Lower(tile_D) && world.isVerticalVine_Lower(tile_RD)) {

                        if (world.isEmptyTile(tile_D2)) {

                            player.setFalls(0);
                            player.pushSequence(Stance::Man_Walk_FallMore_BK_01, Stance::Man_Walk_FallMore_BK_02);

                        }
                        else {
                                
                            if (pressed & RIGHT_BUTTON || isMidLadderOrVineStance_RH(stance)) {
                                player.pushSequence(Stance::Man_ClimbLadder_BK_RH_DOWN_08, Stance::Man_ClimbLadder_BK_RH_DOWN_14);
                            }

                            else if (pressed & LEFT_BUTTON || isMidLadderOrVineStance_LH(stance)) {
                                player.pushSequence(Stance::Man_ClimbLadder_BK_LH_DOWN_08, Stance::Man_ClimbLadder_BK_LH_DOWN_14);
                            }

                        }

                    }                            
                    else if ((world.isLadderTile_Middle(tile_D) && world.isLadderTile_Middle(tile_RD)) ||
                            (world.isVerticalVine_Middle(tile_D) && world.isVerticalVine_Middle(tile_RD))) {

                        if (isMidLadderOrVineStance_RH(stance)) {   
                            player.pushSequence(Stance::Man_ClimbLadder_More_BK_RH_DOWN_01, Stance::Man_ClimbLadder_More_BK_RH_DOWN_04);
                            
                        }

                        else if (isMidLadderOrVineStance_LH(stance)) {  

                            player.pushSequence(Stance::Man_ClimbLadder_More_BK_LH_DOWN_01, Stance::Man_ClimbLadder_More_BK_LH_DOWN_04);
                            
                        }

                    }
                    else if (stance == Stance::Man_Rope_Start_RH_07 || stance == Stance::Man_Rope_Start_LH_07) {

                        player.setFalls(2);
                        player.push(Stance::Man_Walk_FallMore_BK_02);

                    }

                }
                break;

            case Direction::Right:
            case Direction::Left:
                {
                    const int8_t dir = player.getDirection() == Direction::Right ? 1 : -1;

                    uint8_t tile_D = world.getTile_RelativeToPlayer(0, -1);
                    uint8_t tile_FD = world.getTile_RelativeToPlayer(dir, -1);
                    uint8_t tile_BD = world.getTile_RelativeToPlayer(-dir, -1);

                    bool inFront = canClimb_Upper(tile_D, tile_FD);
                    bool whole = true;

                    if (!inFront && !canClimb_Upper(tile_D, tile_BD)) {

                        inFront = world.isLadderTile(tile_FD);
                        whole = middleGroundMod8Equals0;

                        if (!world.isLadderTile(tile_D) || (!inFront && !world.isLadderTile(tile_BD))) {
                            break;
                        }

                    }

                    const uint16_t side = (inFront == (dir == 1)) ? 0 : Stance::Man_ClimbLadder_BK_LH_DOWN_01 - Stance::Man_ClimbLadder_BK_RH_DOWN_01;

                    if (whole) {
                        player.pushSided(Stance::Man_ClimbLadder_BK_RH_DOWN_01, Stance::Man_ClimbLadder_BK_RH_DOWN_07, side);
                    }
                    else {
                        player.pushSided(Stance::Man_ClimbLadder_More_BK_RH_DOWN_01, Stance::Man_ClimbLadder_More_BK_RH_DOWN_04, side);
                    }

                }
                break;

            case Direction::Forward:
                {
                    uint8_t tile_LD = world.getTile_RelativeToPlayer(-1, -1);
                    uint8_t tile_D = world.getTile_RelativeToPlayer(0, -1);
                    uint8_t tile_RD = world.getTile_RelativeToPlayer(1, -1);

                    if ((world.isLadderTile_Upper(tile_D) && world.isLadderTile_Upper(tile_RD)) ||
                        (world.isVerticalVine_Upper(tile_D) && world.isVerticalVine_Upper(tile_RD))) {

                        player.pushSequence(Stance::Man_ClimbLadder_BK_RH_DOWN_01, Stance::Man_ClimbLadder_BK_RH_DOWN_07);

                    }

                    else if ((world.isLadderTile_Upper(tile_LD) && world.isLadderTile_Upper(tile_D)) ||
                        (world.isVerticalVine_Upper(tile_LD) && world.isVerticalVine_Upper(tile_D))) {

                        player.pushSequence(Stance::Man_ClimbLadder_BK_LH_DOWN_01, Stance::Man_ClimbLadder_BK_LH_DOWN_07);

                    }

                }
                break;

            default: break;

        }

    }

    else if (pressed & LEFT_BUTTON) {

        switch (player.getDirection()) {

            case Direction::Left:

                playGame_HandlePlayerMovements(pressed, Direction::Left);
                break;

            case Direction::Forward:
                player.push(Stance::Man_Walk_LH_00);
                break;

            case Direction::Backward:
                {
                    uint8_t tile = world.getTile_RelativeToPlayer(0, 0);
                    uint8_t tile_U = world.getTile_RelativeToPlayer(0, 1);
                    uint8_t tile_L = world.getTile_RelativeToPlayer(-1, 0);
                    uint8_t tile_LD = world.getTile_RelativeToPlayer(-1, -1);
                    // uint8_t tile_L2 = world.getTile_RelativeToPlayer(-2, 0);
                    // uint8_t tile_L2D = world.getTile_RelativeToPlayer(-2, -1);
                    uint8_t tile_L2U = world.getTile_RelativeToPlayer(-2, 1);
                    uint8_t tile_LU = world.getTile_RelativeToPlayer(-1, 1);
                    uint8_t tile_R = world.getTile_RelativeToPlayer(1, 0);

                    if (!world.canWalkPastTile(tile_LU) && !world.isRopeTile(tile_LU) && world.isRopeTile(tile_U)) {

                        // Do nothing ..

                    }   
                    else if ((world.isVerticalVine_Upper(tile) && world.isVerticalVine_Upper(tile_R)) ||
                            (world.isVerticalVine_Middle(tile) && world.isVerticalVine_Middle(tile_R))) {

                        if (world.isEmptyTile(tile_L)) {

                            player.setFalls(1);
                            player.pushSequence(Stance::Man_Vine_Exit_LH_01, Stance::Man_Vine_Exit_LH_08);

                        }
                        else { /* Do nothing, prevents a turn */}

                    }                            
                    else if (world.isRopeTile(tile_U) && world.isRopeTile(tile_LU) && world.isRopeSupport(tile_L2U)) {

                        player.pushSequence(Stance::Man_Rope_End_LH_01, Stance::Man_Rope_End_LH_06);

                    }   
                    else if (!world.isRopeSupport(tile_LU) && world.isRopeTile(tile_U)) {

                        player.pushSequence(Stance::Man_Rope_Start_LH_04, Stance::Man_Rope_Start_LH_07);

                    }     
                    //New
                    else if (world.canWalkPastTile(tile_L)) {

                        processLadder_MoveLeft(player, tile_LD);

                    }     
                    else {

                       player.push(Stance::Man_Walk_LH_00);

                    } 

                }
                break;

            case Direction::Right:

                player.push(Stance::Man_Walk_FW_01);
                break;

            default: break;

        }

    }

    // else if (justPressed & RIGHT_BUTTON || pressed & RIGHT_BUTTON) {
    else if (pressed & RIGHT_BUTTON) {

        switch (player.getDirection()) {

            case Direction::Right:

                playGame_HandlePlayerMovements(pressed, Direction::Right);
                break;

            case Direction::Forward:

                player.push(Stance::Man_Walk_RH_00);
                break;

            case Direction::Backward:
                {
                    uint8_t tile = world.getTile_RelativeToPlayer(0, 0);
                    uint8_t tile_R = world.getTile_RelativeToPlayer(1, 0);
                    uint8_t tile_U = world.getTile_RelativeToPlayer(0, 1);
                    uint8_t tile_RU = world.getTile_RelativeToPlayer(1, 1);
                    uint8_t tile_R2 = world.getTile_RelativeToPlayer(2, 0);
                    uint8_t tile_R2U = world.getTile_RelativeToPlayer(2, 1);

                    if (!world.canWalkPastTile(tile_RU) && !world.isRopeTile(tile_RU) && world.isRopeTile(tile_U)) {

                        // Do nothing ..

                    }   
                    else if ((world.isVerticalVine_Upper(tile) && world.isVerticalVine_Upper(tile_R)) ||
                            (world.isVerticalVine_Middle(tile) && world.isVerticalVine_Middle(tile_R))) {

                        if (world.isEmptyTile(tile_R2)) {

                            player.setFalls(1);
                            player.pushSequence(Stance::Man_Vine_Exit_RH_01, Stance::Man_Vine_Exit_RH_08);

                        }
                        else { /* Do nothing, prevents a turn */}

                    }
                    else if (world.isRopeTile(tile_U) && world.isRopeTile(tile_RU) && world.isRopeSupport(tile_R2U)) {

                        player.pushSequence(Stance::Man_Rope_End_RH_01, Stance::Man_Rope_End_RH_06);

                    }  
                    else if (world.isRopeTile(tile_U) && world.isRopeTile(tile_RU)) {

                        player.pushSequence(Stance::Man_Rope_Start_RH_04, Stance::Man_Rope_Start_RH_07);

                    }                                                                 
                    else {
        
                        player.push(Stance::Man_Walk_RH_00);

                    } 

                }
                break;

            case Direction::Left:
                player.push(Stance::Man_Walk_FW_01);
                break;

            default: break;

        }

    }

    else if (pressed & A_BUTTON) {

        switch (player.getDirection()) {

            case Direction::Backward:

                switch (stance) {

                    case Stance::Man_ClimbLadder_BK_LH_UP_01 ... Stance::Man_ClimbLadder_BK_LH_UP_14:
                    case Stance::Man_ClimbLadder_BK_RH_UP_01 ... Stance::Man_ClimbLadder_BK_RH_UP_14:
                    case Stance::Man_ClimbLadder_BK_LH_DOWN_01 ... Stance::Man_ClimbLadder_BK_LH_DOWN_14:
                    case Stance::Man_ClimbLadder_BK_RH_DOWN_01 ... Stance::Man_ClimbLadder_BK_RH_DOWN_14:   
                    case Stance::Man_Rope_Start_LH_01 ... Stance::Man_Rope_Start_LH_07:
                    case Stance::Man_Rope_End_LH_01 ... Stance::Man_Rope_End_LH_06:
                    case Stance::Man_Rope_Start_RH_01 ... Stance::Man_Rope_Start_RH_07:
                    case Stance::Man_Rope_End_RH_01 ... Stance::Man_Rope_End_RH_06:
                        break;

                    default:

                        player.stageSequence(Stance::Man_StandingJump_BK_01, Stance::Man_StandingJump_BK_07); 
                        break;
                    
                }

                break;

            case Direction::Left:
            case Direction::Right:
                {
                    uint8_t tile = world.getTile_RelativeToPlayer(0, 0);
                    uint8_t tile_F = world.getTile_RelativeToPlayer(player.getDirection() == Direction::Left ? -1 : 1, 0);

                    if (tile == Tiles::Poker || tile_F == Tiles::Poker) {

                        if (pressed & A_BUTTON) {

                            world.setGameState(GameState::Play_Gamble_Select_Open);
                            playGame_HandleMenu(GameState::Play_Gamble_Select_Exit);

                        }

                    }
                    else {

                        if (player.getDirection() == Direction::Left) {
                            playGame_HandleGamePlay_Basics(player, Constants::Player_Stance_Offset);
                        }
                        else {
                            playGame_HandleGamePlay_Basics(player, 0); // << should be 0?
                        }
                    }
    
                }                
                break;

            case Direction::Forward:
                {
                    uint8_t tile = world.getTile_RelativeToPlayer(0, 0);
                    uint8_t tile_U2 = world.getTile_RelativeToPlayer(0, 2);

                    uint16_t stanceStart = 0;
                    uint8_t stanceCount = 0;

                    if (world.isEmptyTile(tile_U2)) {

                        if (world.isEmptyTile(tile)) {

                            stanceStart = static_cast<uint16_t>(Stance::Man_StandingJump_FW_01);
                            stanceCount = 6;
                            // player.stageSequence(Stance::Man_StandingJump_FW_01, Stance::Man_StandingJump_FW_07); 

                        }
                        else {

                            stanceStart = static_cast<uint16_t>(Stance::Man_StandingJump_FW_UP_01);
                            stanceCount = 5;
                            // player.stageSequence(Stance::Man_StandingJump_FW_UP_01, Stance::Man_StandingJump_FW_UP_06); 

                        }

                    }
                    else {

                        stanceStart = static_cast<uint16_t>(Stance::Man_StandingJump_Small_FW_01);
                        stanceCount = 2;
                        // player.stageSequence(Stance::Man_StandingJump_Small_FW_01, Stance::Man_StandingJump_Small_FW_03); 
                    
                    }

                    player.stageSequence(static_cast<Stance>(stanceStart), static_cast<Stance>(stanceStart + stanceCount)); 

                }
                break;

            default: break;

        }

    }

}

void playGame_HandleGamePlay_Basics(Player &player, uint16_t stanceOffset) {


    uint8_t tile = world.getTile_RelativeToPlayer(0, 0);
    uint8_t tile_U = world.getTile_RelativeToPlayer(0, 2);

    if (world.isEmptyTile(tile_U)) {

        if (world.canJumpUpOntoTile(tile)) {

            if (tile == Tiles::Rollers_Left) {

                player.pushSequence(Stance::Man_Rollers_RH_01, Stance::Man_Rollers_RH_04);

            }
            else if (tile == Tiles::Rollers_Right) {

                player.pushSequence(Stance::Man_Rollers_LH_01, Stance::Man_Rollers_LH_04);

            }

            player.stageSided(Stance::Man_StandingJump_RH_UP_01, Stance::Man_StandingJump_RH_UP_06, stanceOffset);

        }
        else if (world.isSpringTile(tile)) {    


            uint8_t tile_4U = world.getTile_RelativeToPlayer(0, 4);

            if (world.isRopeTile(tile_4U)) {

                player.stageSided(Stance::Man_BounceJump_RH_4_01, Stance::Man_BounceJump_RH_4_34, stanceOffset);

            }
            

        }   
        else {

            player.stageSided(Stance::Man_StandingJump_RH_01, Stance::Man_StandingJump_RH_07, stanceOffset);

        }

    }
    else {

        player.stageSided(Stance::Man_StandingJump_Small_RH_01, Stance::Man_StandingJump_Small_RH_03, stanceOffset);

    }


}


void playGame_HandleJump(Player &player, uint8_t pressed) {


    Stance stance = player.getStance();

    if (pressed & A_BUTTON) {

        switch (stance) {

            case Stance::Man_Walk_RH_01:
            case Stance::Man_Walk_LH_01:
                {
                    int8_t dir = (player.getDirection() == Direction::Left ? -1 : 1);
                    const uint16_t stanceOffset = (dir == -1 ? Constants::Player_Stance_Offset : 0);

                    uint8_t tile_D2 = world.getTile_RelativeToPlayer(0, -2);
                    uint8_t tile_F = world.getTile_RelativeToPlayer(1 * dir, 0);
                    uint8_t tile_M = world.getTile_RelativeToPlayer((player.getDirection() == Direction::Left ? 0 : 1), 0);
                    uint8_t tile_F2D = world.getTile_RelativeToPlayer(2 * dir, -1);
                    uint8_t tile_F2 = world.getTile_RelativeToPlayer(2 * dir, 0);
                    uint8_t tile_U = world.getTile_RelativeToPlayer(0, 1);
                    uint8_t tile_U2 = world.getTile_RelativeToPlayer(0, 2);

                    if (tile_D2 == Tiles::Water_Plain) {

                        // Do nothing ..

                    }
                    else if (world.canJumpUpOntoTile(tile_M)) {

                        player.pushSided(Stance::Man_WalkingJump_RH_UP_01, Stance::Man_WalkingJump_RH_UP_05, stanceOffset, true);

                    }
                    else if (world.isPunjiTile(tile_F) || world.isFlameTile(tile_F)) {

                        player.pushSided(Stance::Man_WalkingJump_RH_25_02, Stance::Man_WalkingJump_RH_25_11, stanceOffset, true);

                    }     
                    // else if (world.canWalkPastTile(tile_F) && world.canWalkOnTile(tile_F2D)) {
                    else if (world.canWalkPastTile(tile_F) && world.canWalkOnTile(tile_F2)) {

                        player.pushSided(Stance::Man_WalkingJump_RH_2_02, Stance::Man_WalkingJump_RH_2_08, stanceOffset, true);

                    }
                    else if (world.isEmptyTile(tile_U2)) {

                        player.pushSided(Stance::Man_WalkingJump_RH_02, Stance::Man_WalkingJump_RH_08, stanceOffset, true);

                    }
                    else {

                        player.pushSided(Stance::Man_WalkingJump_Small_RH_02, Stance::Man_WalkingJump_Small_RH_04, stanceOffset, true);

                    }

                }
                break;

            case Stance::Man_Rollers_RH_01:
            case Stance::Man_Rollers_Stand_RH_01:
            case Stance::Man_Rollers_Fall_RH_01:
                {
                    uint8_t tile_R = world.getTile_RelativeToPlayer(1, 0);
                    uint8_t tile_RD = world.getTile_RelativeToPlayer(1, -1);
                    uint8_t tile_R2D = world.getTile_RelativeToPlayer(2, -1);
                    uint8_t tile_R3D = world.getTile_RelativeToPlayer(3, -1);

                    if (world.isEmptyTile(tile_R) && world.isEmptyTile(tile_RD) && world.isEmptyTile(tile_R2D) && world.canWalkOnTile(tile_R3D)) {
                    // if (world.areEmptyTiles(tile_R, tile_RD, tile_R2D) && world.canWalkOnTile(tile_R3D)) {

                        player.pushSequence(Stance::Man_WalkingJump_RH_25_02, Stance::Man_WalkingJump_RH_25_11, true); 

                    }     
                    else if (world.isEmptyTile(tile_R) && world.canWalkOnTile(tile_RD) && world.canWalkOnTile(tile_R3D)) {

                        player.pushSequence(Stance::Man_WalkingJump_RH_2_02, Stance::Man_WalkingJump_RH_2_08, true); 

                    }     

                }
                break;


            case Stance::Man_Rollers_LH_01:
            case Stance::Man_Rollers_Stand_LH_01:
            case Stance::Man_Rollers_Fall_LH_01:
                {
                    uint8_t tile_L = world.getTile_RelativeToPlayer(-1, 0);
                    uint8_t tile_D = world.getTile_RelativeToPlayer(0, -1);
                    uint8_t tile_LD = world.getTile_RelativeToPlayer(-1, -1);
                    uint8_t tile_L2D = world.getTile_RelativeToPlayer(-2, -1);

                    if (world.isEmptyTile(tile_L) && world.isEmptyTile(tile_D) && world.isEmptyTile(tile_LD) && world.canWalkOnTile(tile_L2D)) {

                        player.pushSequence(Stance::Man_WalkingJump_LH_25_02, Stance::Man_WalkingJump_LH_25_11, true); 

                    }     
                    else if (world.isEmptyTile(tile_L) && world.canWalkOnTile(tile_D) && world.canWalkOnTile(tile_LD)) {

                        player.pushSequence(Stance::Man_WalkingJump_LH_2_02, Stance::Man_WalkingJump_LH_2_08, true); 

                    }     

                }
                break;

            default:
                break;

        }

    }


}

void playGame_HandleSwordFight_Player(Player &player, uint8_t pressed) {


    int16_t dist = getDistanceBetween(player, EnemyType::SwordFighter);

    uint8_t tile_Front = world.getTile_RelativeToPlayer(1, 0);
    uint8_t tile_Back = world.getTile_RelativeToPlayer(-1, 0);

    uint16_t offset = 0;

    if (player.getDirection() == Direction::Left) {

        offset = Constants::Player_Stance_Offset;
        uint8_t temp = tile_Front;
        tile_Front = tile_Back;
        tile_Back = temp;

    }

    if (pressed & A_BUTTON) {

        player.pushSided(Stance::Man_Sword_StandingJump_RH_01, Stance::Man_Sword_StandingJump_RH_07, offset);

    }

    else if (pressed & DOWN_BUTTON) {

        world.setGameState(GameState::Play_Game);
        player.setStance(Stance::Man_Walk_RH_00);
        player.addInventoryItem(ItemType::Sword);

    }

    else if ((pressed & B_BUTTON) && tile_Front == Tiles::Blank) {

        player.pushSided(Stance::Man_Sword_Lunge_RH_01, Stance::Man_Sword_Lunge_RH_06, offset);

    }

    else if (pressed & RIGHT_BUTTON) {

        switch (player.getDirection()) {

            case Direction::Left:

                if (dist > 0) {

                    if (tile_Back == Tiles::Blank) {
                        player.pushSequence(Stance::Man_Sword_Walk_BK_LH_01, Stance::Man_Sword_Walk_BK_LH_02);
                    }

                }
                else {
                    player.push(Stance::Man_Sword_Stationary_RH);            
                }

                break;

            case Direction::Right:

                if (tile_Front == Tiles::Blank) {
                    player.pushSequence(Stance::Man_Sword_Walk_RH_01, Stance::Man_Sword_Walk_RH_02);
                }

                break;

            default: break;
                
        }

    }

    else if (pressed & LEFT_BUTTON) {

        switch (player.getDirection()) {

            case Direction::Left:

                if (tile_Front == Tiles::Blank) {
                    player.pushSequence(Stance::Man_Sword_Walk_LH_01, Stance::Man_Sword_Walk_LH_02);
                }

                break;

            case Direction::Right:

                if (dist < 0) {

                    if (tile_Back == Tiles::Blank) {
                        player.pushSequence(Stance::Man_Sword_Walk_BK_RH_01, Stance::Man_Sword_Walk_BK_RH_02);
                    }

                }
                else {
                    player.push(Stance::Man_Sword_Stationary_LH);            
                }

                break;

            default: break;

        }

    }


}


void playGame_Update() {
    

    Player &player = world.getPlayer();

    world.incFrameCount();
        
    if (world.getFrameCount() % 4 == 0) {
    
        uint8_t pressed = getPressedButtons();
        uint8_t justPressed = getJustPressedButtons();

        if (player.isEmpty()) {

            switch (world.getGameState()) {
                

                case GameState::Inventory_Open:

                    if (justPressed & B_BUTTON) {
                        playGame_HandleMenu(GameState::Inventory_Open);
                    }
                    else {
                        playGame_HandleMenu(player, justPressed);
                    }

                    break;
                
                case GameState::Inventory_Open_More_Reset:
                case GameState::Inventory_Open_More_Exit:
                case GameState::Inventory_Open_Exit_0:
                case GameState::Inventory_Open_Exit_1:
                case GameState::Inventory_Open_Reset_0:
                case GameState::Inventory_Open_Reset_1:
                case GameState::Inventory_Open_Reset_Exit_0:
                case GameState::Inventory_Open_Reset_Exit_1:

                    if (justPressed & B_BUTTON) {
                        world.setGameState(GameState::Inventory_Open);
                    }
                    else {
                        playGame_HandleMenu(player, justPressed);
                    }

                    break;

                case GameState::Play_Game:

                    if (justPressed & B_BUTTON) {
                        playGame_HandleMenu(GameState::Inventory_Open);
                    }
                    else {

                        if (ignoreKeyPress == 0) {
                            playGame_HandleGamePlay(player, pressed);          
                        }

                    }

                    break;

                case GameState::Chakana_Open:

                    if (justPressed & AB_BUTTON) {

                        if (world.allPortsComplete()) {

                            cookie.hasSavedGame = false;
                            saveGame(false);
                            world.setGameState(GameState::Title_Init);

                        }
                        else {

                            player.incChakanas(titleCounter);
                            world.setGameState(GameState::Map_Init);
                            saveGame(false);

                        }

                    }

                    break;

                case GameState::Play_Dead:

                    if (justPressed & AB_BUTTON) {

                        if (player.getLives() > 1) {

                            loadGame();
                            player.setHealth(Constants::HealthMax);
                            player.setLives(player.getLives() - 1);

                        }
                        else {

                            cookie.hasSavedGame = false;
                            world.setGameState(GameState::Title_Init);

                        }

                        saveGame(cookie.hasSavedGame);

                    }

                    break;

                case GameState::Play_Battle:

                    playGame_HandleSwordFight_Player(player, pressed);          
                    break;

                case GameState::Play_Gamble_Select_Exit ... GameState::Play_Gamble_End:

                    playGame_HandleGamble(player, justPressed);
                    pressed = 0;
                    justPressed = 0;
                    break;

                default: break;

            }


            // Check for the trapdoor ..


                Rect playerRect = { 59, player.getY_RelativeToGround(), 10, 16 };

                for (uint8_t i = 0; i < Constants::ItemCount_Level; i++) {
            
                    Item &item = world.getItem(i);


                    // If the item is the 'puff' then we are at the last of the items, stop iterating ..

                    if (item.getItemType() == ItemType::Puff) break;


                    // If not a trap door then skip ..

                    if (item.getItemType() != ItemType::TrapDoor) continue;


                    // Otherwise check if we have collided ..

                    Rect itemRect = { item.getX() + world.getMiddleground() - 4 + 1, item.getY() + 1, 14, 14 };

                    if (item.getFrame() != 7) {

                        itemRect = { item.getX() + world.getMiddleground() - 4 + 3, item.getY() + 1, 10, 2 };

                        if (item.getData() == 0 && collide(playerRect, itemRect)) {

                            item.setData(1);
                            killPlayer(player);

                        }

                    }

                }


        }
        else {

            switch (world.getGameState()) {

                case GameState::Play_Game:
                    playGame_HandleJump(player, pressed);
                    break;

                default: break;

            }

        }

        if (!player.isEmpty() || player.hasStagedSequence()) {

            Point offset;
            uint16_t stance = player.getStance();;

            if (!player.isEmpty()) {

                stance = playGame_PopEntry(player);

            }


            // Has the player collided with an item?

            for (uint8_t i = 0; i < Constants::ItemCount_Level; i++) {
          
                Rect playerRect = { 59, player.getY_RelativeToGround(), 10, 16 };
                Item &item = world.getItem(i);

                
                // Can we skip this one?

                if (item.getItemType() == ItemType::MysteryCrate && item.getFrame() == 8) continue;
                if (item.getItemType() == ItemType::MysteryCrate) { //SJH revet to above/
                    if (item.getFrame() == 8) continue;
                }


                // If the item is the 'puff' then we are at the last of the items, stop iterating ..

                if (item.getItemType() == ItemType::Puff) break;


                // Otherwise check if we have collided ..

                Rect itemRect = { item.getX() + world.getMiddleground() - 4 + 1, item.getY() + 1, 14, 14 };

                switch (item.getItemType()) {

                    case ItemType::Chakana_Small:

                        if (collide(playerRect, itemRect)) {

                            if (item.getCounter() == 0) {

                                launchPuff(item);
                                player.incChakanas(item.getData());

                                playSFX(MusicSFX::SFX_XPGain);

                            }

                        }
                        break;

                    case ItemType::Key1:
                    case ItemType::PinchBar:
                    case ItemType::Hammer:
                    case ItemType::Amulet:
                    case ItemType::Potion:


                    case ItemType::Sword:
                    case ItemType::LifeSaver:
                    case ItemType::LifeSaver_Dissolve:

                        if (player.getItemCount() < Constants::ItemCount_Player && collide(playerRect, itemRect)) {

                            if (item.getCounter() == 0) {

                                launchPuff(item);

                                playSFX(MusicSFX::SFX_PickUpItem);

                            }

                        }
                        break;

                    case ItemType::Chakana:

                        itemRect.y = itemRect.y + 8;
                        itemRect.height = 2;
                        
                        if (collide(playerRect, itemRect) &&  world.getGameState() != GameState::Chakana_Open) {                        

                            ignoreKeyPress = 16;
                            player.stageSequence(Stance::None, Stance::None);

                            world.setGameState(GameState::Chakana_Open);
                            world.setPortVisited(world.getCurrentPort());
                            endOfLevel_Counter = 0;
                            titleCounter = randomLFSR(10, 18);
                            cookie.hasPlayedBefore = true;
                            
                            playSFX(MusicSFX::SFX_Victory);
                        }
                        break;

                    case ItemType::Lever_LH:
                    case ItemType::Lever_RH:

                        if (collide(playerRect, itemRect) && (pressed & A_BUTTON)) {                        

                            ignoreKeyPress = 16;
                            player.stageSequence(Stance::None, Stance::None);
                            item.setItemType(item.getItemType() == ItemType::Lever_LH ? ItemType::Lever_RH : ItemType::Lever_LH);

                            for (uint8_t x = 0; x < 15; x++) {

                                if (item.getData() & (1<<x)) {

                                    Item &item2 = world.getItem(i + x + 1);
                                    item2.setCounter(0);

                                    switch (item2.getItemType()) {

                                        case ItemType::Lever_Portal_Closed:
                                        case ItemType::Lever_Portal_Auto_Closed:
                                            item2.setFrame(1);
                                            break;

                                        default:
                                            item2.setFrame(8);
                                            break;

                                    }

                                }

                            }

                            playSFX(MusicSFX::SFX_PlayerBlip);
                            
                        }
                        break;

                    case ItemType::Punji:
                            
                        if (!isLongJump(player.getStance())) {
                            
                            if (player.getDirection()== Direction::Right) {

                                playerRect.x = playerRect.x + 8;
                                break;

                            }

                            playerRect.width = 1;
                            itemRect = { item.getX() + world.getMiddleground() - 4 + 4, item.getY() + 1, 8, 2 };

                            if (item.getCounter() == 0 && collide(playerRect, itemRect)) {

                                item.setCounter(1);
                                killPlayer(player);

                            }

                        }

                        break;

                    case ItemType::Flame:

                        if (!isLongJump(player.getStance())) {
                           
                            itemRect = { item.getX() + world.getMiddleground() - 4 + 7, item.getY() + 14, 2, 2 };

                            if (collide(playerRect, itemRect) && player.getHealth() > 0) {

                                player.setHealth(0);

                                switch (player.getDirection()) {

                                    case Direction::Left:
                                    case Direction::Right:
                                        {
                                            uint16_t stanceOffset = (player.getDirection() == Direction::Left ? Constants::Player_Stance_Offset : 0);
                                            player.setY(Constants::GroundY - item.getY());
                                            player.pushSided(Stance::Man_Die_Fire_RH_01, Stance::Man_Die_Fire_RH_12, stanceOffset, true);

                                            uint8_t xPos = item.getX() + world.getMiddleground();

                                            if (xPos % 8 == 0) {

                                                player.push(static_cast<Stance>(static_cast<uint16_t>(Stance::Man_Die_Fire_Adj_RH_02) + stanceOffset));

                                            }

                                        }

                                        break;

                                    default: break;

                                }

                            }

                        }

                        break;

                    default: break;

                }

            }


            // If a sequence has been staged then commit it now (and adjust the players position etc ..

            if (player.commitSequence()) {

                stance = playGame_PopEntry(player);

            }


            // Handle falling and other special actions ..

            // (The left-facing stances by their right-facing mirrors: `side` is the difference.)

            const uint16_t side = sideOf(stance);

            switch (static_cast<Stance>(stance - side)) {

                case Stance::Man_Walk_FallLand_RH_03_Puff:
                    launchPuffLand(player);
                    break;

                case Stance::Man_Walk_RH_08:
                case Stance::Man_Walk_RH_04:
                case Stance::Man_WalkingJump_Small_RH_04:
                case Stance::Man_WalkingJump_RH_08:
                case Stance::Man_Rollers_RH_04:
                case Stance::Man_WalkingJump_RH_25_11:
                case Stance::Man_WalkingJump_RH_2_08:
                    {
                  
                        uint8_t tile_D = world.getTile_RelativeToPlayer(0, -1);

                        if (tile_D == Tiles::Rollers_Left || tile_D == Tiles::Rollers_Right) {

                            // (The left-hand rollers carry the player to the right.)

                            const uint16_t way = tile_D == Tiles::Rollers_Left ? 0 : Constants::Player_Stance_Offset;
                            const uint8_t tile_FD = world.getTile_RelativeToPlayer(way ? -1 : 1, -1);

                            if (tile_FD == tile_D) {

                                player.pushSided(Stance::Man_Rollers_RH_01, Stance::Man_Rollers_RH_04, way);

                            }
                            else if (world.canWalkOnTile(tile_FD)) {

                                player.pushSided(Stance::Man_Rollers_Stand_RH_01, Stance::Man_Rollers_Stand_RH_04, way);

                            }
                            else if (world.isEmptyTile(tile_FD)) {

                                player.setFalls(0);
                                player.pushSided(Stance::Man_Rollers_Fall_RH_01, Stance::Man_Rollers_Fall_RH_04, way);

                            }

                        }

                    }
                    break;

                case Stance::Man_Walk_FallMore_BK_02:
                    {
                           
                        uint8_t tile_D = world.getTile_RelativeToPlayer(0, -1);
                        uint8_t tile_D2 = world.getTile_RelativeToPlayer(0, -2);
  
                        if (world.isEmptyTile(tile_D) || world.isSpringTile(tile_D)) {

                            player.incFalls();

                            if (world.isEmptyTile(tile_D2) || world.isSpringTile(tile_D2)) {    
                            
                                player.pushSequence(Stance::Man_Walk_FallMore_BK_01, Stance::Man_Walk_FallMore_BK_02); 

                            }
                            else {

                                if (world.isSpringTile(tile_D)) {

                                    player.pushSequence(Stance::Man_Walk_FallLandSpring_BK_01, Stance::Man_Walk_FallLandSpring_BK_28);

                                }                                
                                else if (world.isSpikeTile(tile_D) || world.isWaterTile(tile_D)) {

///SJH Need graphics for this!
                                    player.pushSequence(Stance::Man_Die_Fall_RH_01, Stance::Man_Die_Fall_RH_04); 
                                    player.pushSequence(Stance::Man_Walk_FallLand_BK_01, Stance::Man_Walk_FallLand_BK_04);

                                }
                                else {

                                    switch (player.getFalls()) {

                                        case 0 ... 2:

                                            if (world.getMiddleground() % 8 != 0) {
                                         
                                                player.pushSequence(Stance::Man_Walk_RH_03, Stance::Man_Walk_RH_04);

                                            }

                                            player.pushSequence(Stance::Man_Walk_FallLand_BK_01, Stance::Man_Walk_FallLand_BK_04); 

                                            break;

                                        case 3 ... 4:

                                            if (world.getMiddleground() % 8 != 0) {
                                            
                                                player.pushSequence(Stance::Man_Walk_RH_03, Stance::Man_Walk_RH_04);

                                            }

                                            player.decHealth(2);
                                            player.pushSequence(Stance::Man_Walk_FallLand_BK_01_Puff, Stance::Man_Walk_FallLand_BK_04_Puff); 

                                            break;

                                        default:

                                            player.pushSequence(Stance::Man_Die_Fall_RH_01, Stance::Man_Die_Fall_RH_04); 
                                            player.pushSequence(Stance::Man_Walk_FallLand_BK_01, Stance::Man_Walk_FallLand_BK_04);
                                            break;

                                    }

                                } 

                            }

                        }
                        else {

                            player.setStance(Stance::Man_Walk_RH_02); 

                        }

                    }
                    break;

                case Stance::Man_Slide_RH_Full_Cont_08:
                case Stance::Man_Slide_RH_Full_CanCont_12:
                case Stance::Man_Slide_RH_Full_CanCont_13:
                case Stance::Man_Slide_RH_Full_13:
                    {
                        const uint8_t slide = side ? Tiles::Slide_RH_Full : Tiles::Slide_LH_Full;

                        if (world.getTile_RelativeToPlayer(0, -1) == slide && world.getTile_RelativeToPlayer(side ? -1 : 1, -2) == slide) {

                            player.pushSided(Stance::Man_Slide_RH_Full_Cont_01, Stance::Man_Slide_RH_Full_Cont_08, side, true);
                            break;

                        }

                    }

                    [[fallthrough]];

                case Stance::Man_Walk_FallDown_RH_06:
                case Stance::Man_Walk_FallMore_RH_02:
                case Stance::Man_WalkingJump_RH_1D_25_11:
                case Stance::Man_Slide_RH_11:
                case Stance::Man_Rollers_Fall_RH_04:
                case Stance::Man_Vine_Exit_RH_08:
                case Stance::Man_WalkingJump_Fall_RH_25_11:
                    {

                        const uint8_t tile_D = world.getTile_RelativeToPlayer(0, -1);
                        const uint8_t tile_D2 = world.getTile_RelativeToPlayer(0, -2);

                        if (!world.isEmptyTile_XY(tile_D, 0, -1)) {

                            player.setStance(static_cast<Stance>(Stance::Man_Walk_RH_02 + side));

                        }
                        else if (world.isEmptyTile_XY(tile_D2, 0, -2)) {

                            player.pushSided(Stance::Man_Walk_FallMore_RH_01, Stance::Man_Walk_FallMore_RH_02, side);
                            player.incFalls();

                        }
                        else if (world.isSpikeTile(tile_D)) {

                            player.pushSided(Stance::Man_Die_Fall_RH_01, Stance::Man_Die_Fall_RH_04, side);
                            player.pushSided(Stance::Man_Walk_FallLand_RH_01, Stance::Man_Walk_FallLand_RH_04, side);

                        }
                        else if (world.isWaterTile(tile_D)) {

                            player.pushSided(Stance::Man_Die_Water_RH_01, Stance::Man_Die_Water_RH_07, side);

                        }
                        else if (player.getFalls() <= 2) {

                            player.pushSided(Stance::Man_Walk_FallLand_RH_01, Stance::Man_Walk_FallLand_RH_04, side);

                        }
                        else if (player.getFalls() <= 4) {

                            player.decHealth(2);
                            player.pushSided(Stance::Man_Walk_FallLand_RH_01_Puff, Stance::Man_Walk_FallLand_RH_04_Puff, side);

                        }
                        else {

                            player.pushSided(Stance::Man_Die_Fall_RH_01, Stance::Man_Die_Fall_RH_04, side);
                            player.pushSided(Stance::Man_Walk_FallMore_RH_01, Stance::Man_Walk_FallMore_RH_02, side);

                        }

                    }
                    break;

                case Stance::Man_Sword_Lunge_RH_03:
                    {
                        Enemy &enemy = world.getEnemy(player.getEnemyIdx());
                        uint8_t tile_L = world.getTile_FromCoords(enemy.getX(), enemy.getY());
                        uint8_t tile_R = world.getTile_FromCoords(enemy.getX() + 16, enemy.getY());

                        if (enemy.getSwordWound() == 0 && playGame_PlayerStabsEnemy(player)) {

                            enemy.setSwordWound(12);

                            playSFX(MusicSFX::SFX_EnemyBlip);

                            if (!enemy.decHealth(2)) {
                                    
                                switch (enemy.getDirection()) {

                                    case Direction::Left:


                                        if (tile_R == Tiles::Blank) {
                                            enemy.insertSequence(Stance::Enemy_Sword_Walk_BK_LH_01, Stance::Enemy_Sword_Walk_BK_LH_04);
                                        }
                                        break;

                                    case Direction::Right:

                                   
                                        if (tile_L == Tiles::Blank) {
                                            enemy.insertSequence(Stance::Enemy_Sword_Walk_BK_RH_01, Stance::Enemy_Sword_Walk_BK_RH_04);
                                        }
                                        break;

                                    default: break;
                                    
                                }      

                            }
                            else {

                                int16_t dist = getDistanceBetween(enemy);
                                world.setGameState(GameState::Play_Game);

                                //player.removeInventoryItem(menu.getY());
                                menu.decY();
                                enemy.clear();
                                player.insert(static_cast<Stance>(static_cast<uint16_t>(Stance::Man_Walk_RH_00) + (player.getDirection() == Direction::Left ? Constants::Player_Stance_Offset : 0)));

                                bool isLeft = (enemy.getDirection() == Direction::Left);
                                Stance start;
                                Stance end;

                                if (dist <= 0) {  
                                    start = isLeft ? Stance::Enemy_Die_BWD_LH_01 : Stance::Enemy_Die_FWD_RH_01;
                                    end   = isLeft ? Stance::Enemy_Die_BWD_LH_13 : Stance::Enemy_Die_FWD_RH_13;
                                } 
                                else {  
                                    start = isLeft ? Stance::Enemy_Die_FWD_LH_01 : Stance::Enemy_Die_BWD_RH_01;
                                    end   = isLeft ? Stance::Enemy_Die_FWD_LH_13 : Stance::Enemy_Die_BWD_RH_13;
                                }

                                enemy.pushSequence(start, end);

                            }                      

                        }

                    }

                    break;

                case Stance::Man_Die_Fire_RH_12:
                case Stance::Man_Die_Arrow_FallForward_RH_04:
                case Stance::Man_Die_Arrow_FallBackward_RH_04:
                case Stance::Man_Die_Fall_RH_04:
                case Stance::Man_Die_Water_RH_07:
                case Stance::Man_Die_Water_RH_02_07:
                case Stance::Man_Die_BWD_RH_04:
                case Stance::Man_Die_FWD_RH_04:

                    player.setHealth(0);
                    world.setGameState(GameState::Play_Dead);
                    endOfLevel_Counter = 0;

                    playSFX(MusicSFX::SFX_Death);

                    break;

                default:
                    {
                        uint16_t subsituteStance = substituteStance(stance);

                        if (subsituteStance != 65535) {
                            player.setStance(static_cast<Stance>(subsituteStance));
                        }

                    }
                    break;

            }

        }

        playGame_HandleEnemies();

    }

    playGame_HandleMenu_OpenClose();
    world.updateEnemies();
    player.update();


    // End of level?

    if (endOfLevel_Counter < 14 && world.getFrameCount() % 2 == 0) {

        endOfLevel_Counter++;

    }


    // Housekeeping ..

    if (ignoreKeyPress > 0) {
        ignoreKeyPress--;
    }

    if (player.getBuzzCount() > 0 && (world.getFrameCount() % 4 == 0)) {
        player.setBuzzCount(player.getBuzzCount() - 1);
    }


}

uint16_t playGame_PopEntry(Player &player) {

    uint16_t stance = player.pop();

    player.setStance(static_cast<Stance>(stance));

    const Tables::Move stanceDetails = stanceMove(stance);

    player.setY(player.getY() - stanceDetails.y);
    
    if (world.incMiddleground(stanceDetails.middleground)) {
        world.incForeground(stanceDetails.foreground);
        world.incBackground(stanceDetails.background);
    }

    return stance;


}

// One tick (1/52 s) of a level.

void playGame_Tick() {

    Player &player = world.getPlayer();

    if (world.getFrameCount() % 4 == 3) {
        rememberView();
    }

    playGame_Update();

    if (world.getGameState() == GameState::Play_Gamble_Select_Spin) {

        if (Tables::GambleFrames[titleCounter] != 255) {
            titleCounter++;
        }
        else if (titleCounter > 104) {

            titleCounter = 0;
            world.setGameState(GameState::Play_Gamble_Select_Lose);

        }
        else {

            world.setGameState(GameState::Play_Gamble_Select_Win);
            titleCounter = 10 + (randomLFSR(1, 8) * 5);
            player.incChakanas(titleCounter);
            playSFX(MusicSFX::SFX_XPGain);

        }

    }

    // (The Arduboy ran this for each of a picture's three planes.)

    for (uint8_t i = 0; i < 3; i++) {
        if (isInLevel()) {
            world.update();
        }
    }

}

void removeInventoryItem(GameState gameState) {

    removeWorldandInventoryItem(ItemType::None, gameState);

}

    
    void removeWorldandInventoryItem(ItemType itemType, GameState gameState) {

        if (itemType != ItemType::None) {

            int16_t xPos = -world.getMiddleground() + 56 + (world.getPlayer().getDirection() == Direction::Left ? -8 : 16);
            if (xPos % 16 != 0) xPos = xPos + (world.getPlayer().getDirection() == Direction::Left ? 8 : -8);

            uint8_t yPos = 37 - world.getPlayer().getY();
            if (yPos % 16 != 0) yPos = yPos - 8;

            uint8_t itemIdx = world.getItem(xPos, yPos);

            if (itemIdx != Constants::NoItem) {

                Item &item = world.getItem(itemIdx);

                if (item.getItemType() == itemType) {
                    item.setCounter(1); 
                    world.setMap(item); 
                }

            }

        }

        menu.setDirection(Direction::Right);
        menu.setGameState(gameState);

        world.getPlayer().removeInventoryItem(menu.getY() - 2);
        menu.setTop(0);
        menu.setY(0);

    }


static void puffAt(int16_t x, int8_t y, uint8_t type) {

    world.initPuff(x, y);
    world.getItem(world.getItem(ItemType::Puff)).setData(type);

}

void launchPuff(Item &item) {

    puffAt(item.getX(), item.getY(), PuffType::Object);
    item.setCounter(3);

}

void launchPuff(Player &player) {

    puffAt(-world.getMiddleground() + 56 + 4, player.getY_RelativeToGround(), PuffType::Health);

}

void launchPuffLand(Player &player) {

    puffAt(-world.getMiddleground() + 56 + 4, player.getY_RelativeToGround(), PuffType::Fall);
    playSFX(MusicSFX::SFX_LandHard);

}
