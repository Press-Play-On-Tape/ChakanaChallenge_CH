#include "Game.h"

// Function to determine player's death animation based on distance and direction ..

void playGame_applyDeathAnimation(Player& player, int16_t dist) {

    bool fallsForward = (dist <= 0);

    switch (player.getDirection()) {

        case Direction::Left:

            player.pushSequence(
                fallsForward ? Stance::Man_Die_FWD_LH_01 : Stance::Man_Die_BWD_LH_01,
                fallsForward ? Stance::Man_Die_FWD_LH_04 : Stance::Man_Die_BWD_LH_04
            );

            break;

        case Direction::Right:

            player.pushSequence(
                fallsForward ? Stance::Man_Die_BWD_RH_01 : Stance::Man_Die_FWD_RH_01,
                fallsForward ? Stance::Man_Die_BWD_RH_04 : Stance::Man_Die_FWD_RH_04
            );

            break;

        default:
            break;

    }

}

void playGame_SetGlint(Enemy &enemy) {

    if (enemy.getItem().getItemType() == ItemType::Glint_Hidden) {

        Item &glint = enemy.getItem();

        glint.setItemType(ItemType::Glint);
        glint.setX(enemy.getX() - 9);
        glint.setY(enemy.getY() + 1);
        glint.setFrame(0);

        playSFX(MusicSFX::SFX_Glint);

    }

}

void playGame_HandleEnemies_LaunchArrow(Enemy &enemy, Direction direction) {

    if (world.getGameState() == GameState::Play_Dead) return;

    Item &item = enemy.getItem();
    item.setItemType(direction == Direction::Left ? ItemType::Arrow_LH : ItemType::Arrow_RH);
    item.setCounter(item.getData() * 4);
    item.setX(enemy.getX());
    item.setY(enemy.getY() - 7);

}

void playGame_HandleEnemies_Trebochet_SetFrame(uint8_t idx, ItemType itemType) {

    uint8_t frame = Tables::TrebochetImgs[idx];

    idx = world.getItem(itemType);
    Item &item = world.getItem(idx);
    item.setFrame(frame);

}

void launchTrebochetBall(Enemy &enemy, ItemType itemType) {

    Item &item = enemy.getItem();
    uint8_t r = randomLFSR(static_cast<uint8_t>(0), static_cast<uint8_t>(3));

    item.setItemType(static_cast<ItemType>(static_cast<uint8_t>(itemType) + r));
    item.setCounter(20);
    item.setData(120);
    item.setY(enemy.getY() + 14);

    if (itemType == ItemType::Trebochet_Ball_Left_1) {

        item.setX(enemy.getX() - 16);

    }
    else {

        item.setX(enemy.getX() + 28);

    }

}

// In, lunge, and back again.

constexpr uint16_t Side_LH = Stance::Enemy_Sword_Walk_LH_01 - Stance::Enemy_Sword_Walk_RH_01;
static_assert(Stance::Enemy_Sword_Lunge_LH_01 - Stance::Enemy_Sword_Lunge_RH_01 == Side_LH &&
              Stance::Enemy_Sword_Walk_BK_LH_01 - Stance::Enemy_Sword_Walk_BK_RH_01 == Side_LH, "the enemies' left and right stances differ");

static void attack(Enemy &enemy, uint16_t side) {

    enemy.pushRun(Stance::Enemy_Sword_Walk_BK_RH_01 + side, 1);
    enemy.pushRun(Stance::Enemy_Sword_Lunge_RH_01 + side, 5);
    enemy.pushRun(Stance::Enemy_Sword_Walk_RH_01 + side, 1);

}

void playGame_HandleEnemies() {

    Player &player = world.getPlayer();

    for (uint8_t i = 0; i < Constants::EnemyCount; i++) {

        Enemy &enemy = world.getEnemy(i);

        if (enemy.getX() == 0) continue;

        if (!enemy.isEmpty()) {

            Point offset;
            uint16_t stance = enemy.pop();

            enemy.setStance(static_cast<Stance>(stance));


            const Tables::Move stanceDetails = stanceMove(stance);

            enemy.setY(enemy.getY() - stanceDetails.y);
            enemy.setX(enemy.getX() + stanceDetails.middleground);

            switch (enemy.getEnemyType()) {

                case EnemyType::Archer:
                    {    
                        
                        switch (stance) {

                            case Stance::Enemy_Fire_LH_07:
                            case Stance::Enemy_Fire_RH_07:

                                playGame_HandleEnemies_LaunchArrow(enemy, stance == Stance::Enemy_Fire_LH_07 ? Direction::Left : Direction::Right);
                                break;

                        }

                    }

                    break;

                case EnemyType::TrebochetOperator:

                    switch (stance) {
                                
                        case Stance::Enemy_Trebochet_Release_LH_01 ... Stance::Enemy_Trebochet_Release_LH_14:
                            {
                                uint8_t idx = static_cast<uint8_t>(stance) - static_cast<uint8_t>(Stance::Enemy_Trebochet_Release_LH_01);
                                playGame_HandleEnemies_Trebochet_SetFrame(idx, ItemType::Trebochet_Left); 
                                
                                if (stance == Stance::Enemy_Trebochet_Release_LH_05) {
                                    launchTrebochetBall(enemy, ItemType::Trebochet_Ball_Left_1);
                                }

                            }
                            break;

                    }
                    
                    break;
                
                case EnemyType::SwordFighter:

                    switch (stance) {
                                
                        case Stance::Enemy_Sword_Lunge_LH_03:
                        case Stance::Enemy_Sword_Lunge_RH_03:
                            {
                                if (player.getWound() == 0 && playGame_EnemyStabsPlayer(player)) {

                                    player.setWound(12);

                                    playSFX(MusicSFX::SFX_PlayerBlip);

                                    uint8_t health = 0;

                                    switch (player.getStance()) {

                                        case Stance::Man_Sword_Start_RH ... Stance::Man_Sword_End_RH:
                                        case Stance::Man_Sword_Start_LH ... Stance::Man_Sword_End_LH:

                                            health = randomLFSR(1, 4);
                                            break;

                                        default:

                                            health = randomLFSR(3, 7);
                                            break;

                                    }

                                    if (player.decHealth(health)) {

                                        int16_t dist = getDistanceBetween(enemy);
                                        player.clear();


                                        // Enemy puts away sword ..

                                        enemy.insert(enemy.getDirection() == Direction::Left 
                                                    ? Stance::Enemy_Walk_LH_00 
                                                    : Stance::Enemy_Walk_RH_00);


                                        // Determine player's death animation

                                        playGame_applyDeathAnimation(player, dist);
                                          

                                    }

                                }

                            }

                            break;

                    }

                    break;

                default: break;

            }

            uint16_t subsituteStance = substituteStance(stance);

            if (subsituteStance != 65535) {
                enemy.setStance(static_cast<Stance>(subsituteStance));
            }


        }
        else {


            // Exit if player is dead ..

            if (player.getHealth() == 0)    break;
            if (enemy.getHealth() == 0)     continue;


            uint8_t tile_L = world.getTile_FromCoords(enemy.getX()  - 8, enemy.getY());
            uint8_t tile_R = world.getTile_FromCoords(enemy.getX()  + 16, enemy.getY());


            switch (enemy.getEnemyType()) {

                case EnemyType::Archer:
                    {
                        int16_t playerX = 64 - world.getMiddleground();

                        if (playerX > enemy.getX() && enemy.getStance() == Stance::Enemy_Fire_LH_12) {

                            enemy.setStance(Stance::Enemy_Fire_RH_12);
                        }
                        else if (static_cast<int16_t>(playerX) < enemy.getX() && enemy.getStance() == Stance::Enemy_Fire_RH_12) {

                            enemy.setStance(Stance::Enemy_Fire_LH_12);
                        }
                    
                    }

                    break;

                case EnemyType::SwordFighter:
                    {
                      
                        int16_t dist = getDistanceBetween(enemy);
                        const bool isLeft = (enemy.getDirection() == Direction::Left);
                        const uint16_t side = isLeft ? Side_LH : 0;
                        const int16_t reach = enemy.getItem().getData();
                        const bool blank_L = tile_L == Tiles::Blank;
                        const bool blank_R = tile_R == Tiles::Blank;

                        // How far off the player is (dist < 0: to the left), for each side.

                        const bool nears = isLeft ? dist >= -reach && dist <= -38 : dist >= 34 && dist <= reach;
                        const bool near = isLeft ? dist >= -37 && dist <= -28 : dist >= 20 && dist <= 33;
                        const bool strikes = isLeft ? dist >= -27 && dist <= -24 : dist >= -5 && dist <= 19;
                        const bool tooNear = isLeft ? dist >= -23 && dist <= -4 : dist >= -12 && dist <= -6;
                        const bool passed = isLeft ? dist >= -3 : dist <= -13;

                        if ((isLeft ? blank_L : blank_R) && (nears || (near && randomLFSR(0, 5) == 0))) {

                            enemy.pushRun(Stance::Enemy_Sword_Walk_RH_01 + side, 1);

                        }
                        else if (strikes) {

                            // Is the player, facing the enemy, in the middle of a lunge?

                            const uint16_t lunge = player.getStance() - Stance::Man_Sword_Lunge_RH_01 - (isLeft ? 0 : Constants::Player_Stance_Offset);

                            if (lunge < 3 && randomLFSR(0, 5) == 0) {

                                // Parried!

                                enemy.pushRun(Stance::Enemy_Sword_Lunge_RH_05 + side, 1);
                                player.pushSided(Stance::Man_Sword_Lunge_RH_05, Stance::Man_Sword_Lunge_RH_06, isLeft ? 0 : Constants::Player_Stance_Offset, true);
                                playGame_SetGlint(enemy);

                            }
                            else if (lunge < 6) {

                                if (blank_L && (blank_R || !isLeft) && randomLFSR(0, 16) == 0) {
                                    attack(enemy, side);
                                }

                            }
                            else if (blank_L && blank_R && randomLFSR(0, 24) == 0) {

                                if (randomLFSR(0, 4) == 0) {
                                    enemy.pushRun(Stance::Enemy_Sword_Walk_BK_RH_01 + side, 1);
                                }

                                attack(enemy, side);

                            }

                        }
                        else if (tooNear) {

                            if (blank_R && randomLFSR(0, 5) == 0) {

                                enemy.pushRun(Stance::Enemy_Sword_Walk_BK_RH_01 + side, 1);

                            }
                            else if (blank_L && randomLFSR(0, 12) == 0) {

                                attack(enemy, side);

                            }

                        }
                        else if (passed) {

                            enemy.push(isLeft ? Stance::Enemy_Sword_Stationary_RH : Stance::Enemy_Sword_Stationary_LH);

                        }

                    }

                    break;

                case EnemyType::Guard_RH:
                case EnemyType::Guard_LH:

                    if (world.getFrameCount() % 48 == 0) {

                        EnemyType enemyType = enemy.getEnemyType();
                        enemy.setStance(enemy.getStance() == (enemyType == EnemyType::Guard_RH ? Stance::Enemy_Guard_RH_01 : Stance::Enemy_Guard_LH_01) 
                                        ? (enemyType == EnemyType::Guard_RH ? Stance::Enemy_Guard_RH_02 : Stance::Enemy_Guard_LH_02) 
                                        : (enemyType == EnemyType::Guard_RH ? Stance::Enemy_Guard_RH_01 : Stance::Enemy_Guard_LH_01)
                        );

                    }

                    break;

                default: break;

            }

        }

    }

}


bool playGame_EnemyStabsPlayer(Player &player) {

    if (player.getEnemyIdx() == Constants::NoEnemy) {

        uint8_t enemyIdx = world.getClosestEnemy(EnemyType::SwordFighter);
        player.setEnemyIdx(enemyIdx);

        if (enemyIdx == Constants::NoEnemy) return false;

    }

    Enemy &enemy = world.getEnemy(player.getEnemyIdx());
    Stance stance = enemy.getStance();
    Rect playerRect = { 61, - Constants::GroundY + player.getY(), 6, 16 };

    Point enemyPoint;
    enemyPoint = { enemy.getX() + world.getMiddleground() + (stance == Stance::Enemy_Sword_Lunge_LH_03 ? -10 : 17), - enemy.getY() + 12 };


    if (player.getBuzzCount() > 0) {

        player.setBuzzCount(0);
        return false;

    }
    
    return collide(enemyPoint, playerRect);

}


bool playGame_PlayerStabsEnemy(Player &player) {

    Enemy &enemy = world.getEnemy(player.getEnemyIdx());
    Rect enemyRect = { enemy.getX() + world.getMiddleground(), - enemy.getY(), 6, 16 };

    if (enemy.getDirection() == Direction::Right) {

        enemyRect.x = enemyRect.x + 2;

    }

    Point playerPoint = { 61 + (player.getStance() == Stance::Man_Sword_Lunge_RH_03 ? 15 : -10), - Constants::GroundY + player.getY() + 12 };
    return collide(playerPoint, enemyRect);

 }


int16_t getDistanceBetween(Enemy &enemy) {

    return -world.getMiddleground() + 56 - enemy.getX();

}


int16_t getDistanceBetween(Player &player, EnemyType enemyType) {

    if (player.getEnemyIdx() == Constants::NoEnemy) {

        uint8_t enemyIdx = world.getClosestEnemy(enemyType);
        player.setEnemyIdx(enemyIdx);

    }

    if (player.getEnemyIdx() != Constants::NoEnemy) {
    
        Enemy &enemy = world.getEnemy(player.getEnemyIdx());
        return -world.getMiddleground() + 56 - enemy.getX();

    }
    else {

        return 9999;

    }

}