#include "Game.h"

static void processLadder(Player &player, uint8_t tile, uint16_t side) {

    uint8_t start = 0;
    uint8_t end = 3;

    if (world.getMiddleground() % 8 != 0) {

        if (world.isEmptyTile(tile)) {

            player.pushSided(Stance::Man_Walk_FallDown_RH_01, Stance::Man_Walk_FallDown_RH_06, side);
            player.setFalls(2);
            end = 1;

        }
        else {
            start = 2;
            end = 7;
        }

    }

    player.pushRun(Stance::Man_Walk_RH_01 + side + start, end - start);

}

void processLadder_MoveLeft(Player &player, uint8_t tile) {

    processLadder(player, tile, Constants::Player_Stance_Offset);

}

void playGame_HandlePlayerMovements(uint8_t pressed, Direction direction) {

    Player &player = world.getPlayer();
    Stance stance = player.getStance();

    int8_t xLeftOrRight =direction == Direction::Left ? -1 : 1;
    uint16_t stanceOffset = direction == Direction::Left ? Constants::Player_Stance_Offset : 0;

    // The tiles of slides and stairs, as they come from this side.

    const bool left = direction == Direction::Left;
    const uint8_t downHalf = left ? Tiles::Single_Stair_RH_Lower : Tiles::Single_Stair_LH_Lower;
    const uint8_t downStair = left ? Tiles::Single_Stair_RH_Upper_TL : Tiles::Single_Stair_LH_Upper_TR;
    const uint8_t downTop = left ? Tiles::Single_Stair_RH_Upper_TR : Tiles::Single_Stair_LH_Upper_TL;
    const uint8_t slide = left ? Tiles::Slide_RH_Full : Tiles::Slide_LH_Full;
    const uint8_t slideTop = left ? Tiles::Slide_RH_Upper : Tiles::Slide_LH_Upper;
    const uint8_t upHalf = left ? Tiles::Single_Stair_LH_Lower : Tiles::Single_Stair_RH_Lower;
    const uint8_t upStair = left ? Tiles::Single_Stair_LH_Upper_TR : Tiles::Single_Stair_RH_Upper_TL;
    const uint8_t upTop = left ? Tiles::Single_Stair_LH_Upper_TL : Tiles::Single_Stair_RH_Upper_TR;

    uint8_t tile_F = world.getTile_RelativeToPlayer(xLeftOrRight, 0);
    uint8_t tile_F2 = world.getTile_RelativeToPlayer(2 * xLeftOrRight, 0);
    uint8_t tile_FD = world.getTile_RelativeToPlayer(xLeftOrRight, -1);
    // uint8_t tile_FU = world.getTile_RelativeToPlayer(xLeftOrRight, 1);

    if (world.isEmptyTile_XY(tile_FD, xLeftOrRight, -1) && world.isEmptyTile(tile_F)) {

        if (pressed & A_BUTTON) { 

            uint8_t tile_F2 = world.getTile_RelativeToPlayer(2 * xLeftOrRight, 0);
            uint8_t tile_F3 = world.getTile_RelativeToPlayer(3 * xLeftOrRight, 0);
            uint8_t tile_F2D = world.getTile_RelativeToPlayer(2 * xLeftOrRight, -1);
            uint8_t tile_F2D2 = world.getTile_RelativeToPlayer(2 * xLeftOrRight, -2);
            // uint8_t tile_F2D3 = world.getTile_RelativeToPlayer(2 * xLeftOrRight, -3);
            uint8_t tile_F3D = world.getTile_RelativeToPlayer(3 * xLeftOrRight, -1);
            uint8_t tile_F3D2 = world.getTile_RelativeToPlayer(3 * xLeftOrRight, -2);
            uint8_t tile_F3D3 = world.getTile_RelativeToPlayer(3 * xLeftOrRight, -3);
            // uint8_t tile_F4D2 = world.getTile_RelativeToPlayer(4 * xLeftOrRight, -2);
            // uint8_t tile_F4D3 = world.getTile_RelativeToPlayer(4 * xLeftOrRight, -3);


            if ((direction == Direction::Left  && world.isVineTile_RH(tile_F) && (stance < Stance::Man_Vine_LH_01 || stance > Stance::Man_Vine_LH_20)) ||
                (direction == Direction::Right && world.isVineTile_LH(tile_F) && (stance < Stance::Man_Vine_RH_01 || stance > Stance::Man_Vine_RH_20))) {

                Item &item = world.getItem(world.getItem(ItemType::Swinging_Vine));
                uint16_t counter = item.getCounter();

                if (direction == Direction::Left) {

                      if ((counter >= 144 && counter < 228)) {

                        item.setCounter(182);
                        player.pushSequence(Stance::Man_Vine_LH_01, Stance::Man_Vine_LH_20, true);

                    }     
                    else {

                        player.setFalls(0);
                        player.pushSequence(Stance::Man_WalkingJump_Fall_LH_25_01, Stance::Man_WalkingJump_Fall_LH_25_11);
                        
                    }

                }
                else {

                    if (counter < 52 || (counter >= 300 && counter < 352)) {

                        item.setCounter(6);
                        player.pushSequence(Stance::Man_Vine_RH_01, Stance::Man_Vine_RH_20, true);

                    }     
                    else {

                        player.setFalls(0);
                        player.pushSequence(Stance::Man_WalkingJump_Fall_RH_25_01, Stance::Man_WalkingJump_Fall_RH_25_11);

                    }

                }

            }
            else if (world.isEmptyTile(tile_F2) && world.isEmptyTile(tile_F3) && 
                        world.isEmptyTile_XY(tile_F2D, 2 * xLeftOrRight, -1) && world.canWalkOnTile(tile_F3D)) {     

                player.pushSided(Stance::Man_WalkingJump_RH_25_01, Stance::Man_WalkingJump_RH_25_11, stanceOffset);

            }    
            else if (world.isEmptyTile(tile_F2) && world.isEmptyTile(tile_F3) &&
                     world.isEmptyTile(tile_F2D) && world.isEmptyTile(tile_F3D) && !world.isEmptyTile(tile_F3D2)) {     

                player.setFalls(0);
                player.pushSided(Stance::Man_WalkingJump_RH_1D_25_01, Stance::Man_WalkingJump_RH_1D_25_11, stanceOffset);

            }                     
            else if (world.isEmptyTile(tile_F2) &&
                     world.isEmptyTile(tile_F2D) && world.isEmptyTile(tile_F3D)) {     

                if (world.isWaterTile(tile_F2D2)) {

                    uint8_t itemIdx = world.getItem(ItemType::LifeSaver_InWater_RH, ItemType::LifeSaver_Dissolve_InWater_RH);

                    if (itemIdx == Constants::NoItem) {

                        player.pushSided(Stance::Man_Die_Water_RH_02_01, Stance::Man_Die_Water_RH_02_07, stanceOffset);
                        player.pushSided(Stance::Man_WalkingJump_RH_2D_25_01, Stance::Man_WalkingJump_RH_2D_25_09, stanceOffset);

                    }
                    else {

                        uint8_t tile_D2 = world.getTile_RelativeToPlayer(0, -2);

                        if (tile_D2 == Tiles::Water_Plain) {

                            player.pushSided(Stance::Man_Walk_RH_03, Stance::Man_Walk_RH_04, stanceOffset);
                            player.pushSided(Stance::Man_WalkingJump_RH_25_01, Stance::Man_WalkingJump_RH_25_11, stanceOffset);
                            player.pushSided(Stance::Man_Walk_RH_01, Stance::Man_Walk_RH_02, stanceOffset);

                        }
                        else {

                            player.pushSided(Stance::Man_WalkingJump_RH_25_01, Stance::Man_WalkingJump_RH_25_11, stanceOffset);

                        }

                    }

                }
                else {
            
                    player.setFalls(0);

                    if (player.getLevel() != 2 && world.canWalkOnTile(tile_F3D3)) {

                        player.pushSided(Stance::Man_WalkingJump_RH_2D_25_01, Stance::Man_WalkingJump_RH_2D_25_11, stanceOffset);

                    }
                    else {
                        
                        player.pushSided(Stance::Man_Walk_FallDown_RH_01, Stance::Man_Walk_FallDown_RH_06, stanceOffset);

                    }

                }

            }    

        }
        else {

            uint8_t tile_F2 = world.getTile_RelativeToPlayer(2 * xLeftOrRight, 0);
            // uint8_t tile_F3 = world.getTile_RelativeToPlayer(3 * xLeftOrRight, 0);
            uint8_t tile_F2D = world.getTile_RelativeToPlayer(2 * xLeftOrRight, -1);
            // uint8_t tile_F3D = world.getTile_RelativeToPlayer(3 * xLeftOrRight, -1);   
            uint8_t tile_D = world.getTile_RelativeToPlayer(0, -1);
            uint8_t tile_BU = world.getTile_RelativeToPlayer(-xLeftOrRight, 1);
            uint8_t tile_U = world.getTile_RelativeToPlayer(0, 1);
            // uint8_t tile_FU = world.getTile_RelativeToPlayer(xLeftOrRight, 1);
            uint8_t tile_F2U = world.getTile_RelativeToPlayer(2 * xLeftOrRight, 1);


            if (tile_D == downHalf) {

                player.pushSided(Stance::Man_DescendStairs_RH_Half_01, Stance::Man_DescendStairs_RH_Half_04, stanceOffset);

            }
            else if (world.canWalkOnTile(tile_F2D) && world.isEmptyTile(tile_F2) && world.isEmptyTile(tile_F2U) && world.isEmptyTile(tile_U)) {

                player.pushSided(Stance::Man_WalkingJump_RH_2_01, Stance::Man_WalkingJump_RH_2_08, stanceOffset);

            }
            else if (world.isRopeSupport(tile_BU) && world.isRopeTile(tile_U)) {

                player.pushSided(Stance::Man_Rope_Start_RH_01, Stance::Man_Rope_Start_RH_07, stanceOffset);

            } 
            else {

                player.setFalls(2);
                player.pushSided(Stance::Man_Walk_FallDown_RH_01, Stance::Man_Walk_FallDown_RH_06, stanceOffset);

            }

        }

    }
    else {

        uint8_t tile = world.getTile_RelativeToPlayer(0, 0);
        uint8_t tile_U = world.getTile_RelativeToPlayer(0, 1);
        uint8_t tile_F3D2 = world.getTile_RelativeToPlayer(3 * xLeftOrRight, -2);
        uint8_t tile_F2D = world.getTile_RelativeToPlayer(2 * xLeftOrRight, -1);

        player.setFalls(0);

        if (world.isVerticalVine_Upper(tile_F) || world.isVerticalVine_Middle(tile_F)) {
            
            player.setFalls(1);
            player.pushSided(Stance::Man_Vine_Entry_RH_01, Stance::Man_Vine_Entry_RH_08, stanceOffset);

        }
        else if (tile_FD == slide && world.canWalkOnTile(tile_F3D2)) {

            player.pushSided(Stance::Man_Slide_RH_Full_Land_01, Stance::Man_Slide_RH_Full_Land_13, stanceOffset);

        }
        else if (tile_FD == slide) {

            player.pushSided(Stance::Man_Slide_RH_Full_01, Stance::Man_Slide_RH_Full_13, stanceOffset);

        }
        else if (tile_FD == slideTop) {

            player.pushSided(Stance::Man_Slide_RH_01, Stance::Man_Slide_RH_11, stanceOffset);

        }
        else if (tile_F == upStair) {

            player.pushSided(Stance::Man_ClimbStairs_RH_01, Stance::Man_ClimbStairs_RH_04, stanceOffset);

        }
        else if (tile_F == upHalf) {

            player.pushSided(Stance::Man_ClimbStairs_RH_Half_01, Stance::Man_ClimbStairs_RH_Half_04, stanceOffset);

        }
        else if (tile == upStair || tile == upHalf) {

            player.pushSided(Stance::Man_ClimbStairs_RH_05, Stance::Man_ClimbStairs_RH_08, stanceOffset);

        }
        else if ((tile_FD == downStair || tile == downHalf) && player.getY() < 37) {

            player.pushSided(Stance::Man_DescendStairs_RH_05, Stance::Man_DescendStairs_RH_08, stanceOffset);

        }
        else if (tile_FD == downTop) {

            player.pushSided(Stance::Man_DescendStairs_RH_01, Stance::Man_DescendStairs_RH_08, stanceOffset);

        }
        else if (tile == downHalf && player.getY() < 37) {

            player.pushSided(Stance::Man_DescendStairs_RH_Half_01, Stance::Man_DescendStairs_RH_Half_04, stanceOffset);

        }
        else if (tile == downStair) {

            player.pushSided(Stance::Man_DescendStairs_RH_01, Stance::Man_DescendStairs_RH_04, stanceOffset);

        }   
        else if (tile == Tiles::Poker || tile_F == Tiles::Poker) {

            if (pressed & A_BUTTON) {

                world.setGameState(GameState::Play_Gamble_Select_Open);
                playGame_HandleMenu(GameState::Play_Gamble_Select_Exit);

            }
            else if (world.canWalkPastTile(tile_F, direction)) {  

                player.pushSided(Stance::Man_Walk_RH_01, Stance::Man_Walk_RH_04, stanceOffset);

            }

        }
        else if (world.isLadderTile(tile_F)) {

            if (world.getMiddleground() % 8 == 0 && world.canWalkPastTile(tile_F, Direction::Right)) {

                processLadder(player, direction == Direction::Left ? tile_FD : tile_F, stanceOffset);

            }
            else if (world.canWalkPastTile(tile_F2, direction)) {

                processLadder(player, direction == Direction::Left ? tile_F : tile_F2D, stanceOffset);

            }

        }
        else if (world.canWalkPastTile(tile_F, direction)) {

            processLadder(player, tile_FD, stanceOffset);

        }
        else {

            if (pressed & A_BUTTON) {

                if (!world.canWalkPastTile(tile_F) && world.canWalkOnTile(tile_F) && world.isEmptyTile(tile_U)) {     

                    player.pushSided(Stance::Man_StandingJump_RH_UPandOver_01, Stance::Man_StandingJump_RH_UPandOver_06, stanceOffset);

                }                       
                
            }
            else if (tile_F == upStair || tile_F == upHalf) {

                player.pushSided(Stance::Man_ClimbStairs_RH_01, Stance::Man_ClimbStairs_RH_04, stanceOffset);

            }
            else if (tile_F == upTop) {

                player.pushSided(Stance::Man_ClimbStairs_RH_05, Stance::Man_ClimbStairs_RH_08, stanceOffset);

            }

        }       

    }   

}