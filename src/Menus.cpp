#include "Game.h"

void playGame_HandleMenu(Player &player, uint8_t justPressed) {


    if (justPressed & A_BUTTON) {
                
        switch (world.getGameState()) {

            case GameState::Inventory_Open:     

                switch (menu.getY()) {

                    case 0:
                        world.setGameState(GameState::Inventory_Open_More_Reset);
                        break;

                    case 1:
                        playGame_HandleMenu(GameState::Inventory_Open);
                        break;
                        
                    default:

                        switch (player.getDirection()) {

                            case Direction::Right:

                                playGame_HandleMenu_LR(player, Direction::Right, 0);
                                break;

                            case Direction::Left:

                                playGame_HandleMenu_LR(player, Direction::Left, Constants::Player_Stance_Offset);
                                break;

                            default: break;

                        }

                        break;

                }

                break;


            case GameState::Inventory_Open_More_Reset:     
                world.setGameState(GameState::Inventory_Open_Reset_0);
                break;

            case GameState::Inventory_Open_More_Exit:     
                world.setGameState(GameState::Inventory_Open_Exit_0);
                break;

            case GameState::Inventory_Open_Exit_0:
                world.setGameState(GameState::Inventory_Open);
                break;

            case GameState::Inventory_Open_Exit_1:
                world.setGameState(GameState::Title_Init);
                break;

            case GameState::Inventory_Open_Reset_0:
                world.setGameState(GameState::Inventory_Open);
                break;

            case GameState::Inventory_Open_Reset_1:
                loadGame();
                break;

            case GameState::Inventory_Open_Reset_Exit_0:
                world.setGameState(GameState::Inventory_Open);
                break;

            case GameState::Inventory_Open_Reset_Exit_1:
                world.setGameState(GameState::Title_Init);
                break;


            default: break;

        }

    }
    else if (justPressed & UP_BUTTON) {
        
        switch (world.getGameState()) {

            case GameState::Inventory_Open:

                menu.decY();
                break;

            case GameState::Inventory_Open_Exit_1:
            case GameState::Inventory_Open_Reset_1:
            case GameState::Inventory_Open_Reset_Exit_1:
            case GameState::Inventory_Open_More_Exit:  

                world.decGameState();
                break;

            default: break;

        }

    }
    else if (justPressed & DOWN_BUTTON) {

        switch (world.getGameState()) {

            case GameState::Inventory_Open:

                // MORE, BACK, then the items: all on the panel at once.

                if (menu.getY() < player.getItemCount() + 1) {
                    menu.incY();
                }
                break;

            case GameState::Inventory_Open_Exit_0:
            case GameState::Inventory_Open_Reset_0:
            case GameState::Inventory_Open_Reset_Exit_0:
            case GameState::Inventory_Open_More_Reset:  
                world.incGameState();
                break;

            default: break;

        }

    }

    
}


void playGame_HandleMenu_LR(Player &player, Direction direction, uint16_t stanceOffset) {


    uint8_t tile = world.getTile_RelativeToPlayer(direction == Direction::Left ? -1 : 1, 0);
    uint8_t tile_1D = world.getTile_RelativeToPlayer(direction == Direction::Left ? -1 : 1, -2);
    uint8_t tile_3D = world.getTile_RelativeToPlayer(direction == Direction::Left ? -3 : 3, -2);

    ItemType selectedItem = ItemType::None;

    if (menu.getY() >= 2) {
        selectedItem = player.getItem(menu.getY() - 2).getItemType();
    }


        if (world.isWaterTile(tile_1D) && world.isWaterTile(tile_3D) && 
            (selectedItem == ItemType::LifeSaver || selectedItem == ItemType::LifeSaver_Dissolve)) {

            ItemType hiddenType = (selectedItem == ItemType::LifeSaver) ? ItemType::LifeSaver_Hidden : ItemType::LifeSaver_Dissolve_Hidden;
            ItemType inWaterType = (direction == Direction::Right) 
                ? (selectedItem == ItemType::LifeSaver ? ItemType::LifeSaver_InWater_RH : ItemType::LifeSaver_Dissolve_InWater_RH)
                : (selectedItem == ItemType::LifeSaver ? ItemType::LifeSaver_InWater_LH : ItemType::LifeSaver_Dissolve_InWater_LH);

            uint8_t itemIdx = world.getItem(hiddenType);
            Item &item = world.getItem(itemIdx);
            item.setItemType(inWaterType);
            item.setFrame(0);
            item.setCounter(0);
            item.setX(-world.getMiddleground() + (direction == Direction::Left ? static_cast<uint16_t>(30) : static_cast<uint16_t>(70)));
            item.setY(40 - player.getY());   
            
            removeInventoryItem(GameState::Play_Game);

        }    
        else if (world.isWoodenBarrier(tile) && selectedItem == ItemType::Hammer) {
            

        player.pushSided(Stance::Man_Hammering_RH_00, Stance::Man_Hammering_RH_10, stanceOffset);
        removeWorldandInventoryItem(ItemType::WoodenBarrier, GameState::Play_Game);

    }

    else if (world.isMysteryCrate(tile) && selectedItem == ItemType::PinchBar) {

        player.pushSided(Stance::Man_Levering_RH_00, Stance::Man_Levering_RH_10, stanceOffset);
        removeWorldandInventoryItem(ItemType::MysteryCrate, GameState::Play_Game);

    }

    else if (selectedItem == ItemType::Amulet) {

        player.setBuzzCount(Constants::Buzz_Time);
        removeInventoryItem(GameState::Play_Game);

    }


        else if (world.isLockedDoor(tile) && selectedItem == ItemType::Key1) {

            removeWorldandInventoryItem(ItemType::LockedDoor, GameState::Play_Game);

        }

    else if (selectedItem == ItemType::Sword) {

        uint8_t enemySwordIdx = world.getClosestEnemy(EnemyType::SwordFighter);
        player.setEnemyIdx(enemySwordIdx);

        if (enemySwordIdx != 255) {

            player.push(static_cast<Stance>(static_cast<uint16_t>(Stance::Man_Sword_Stationary_RH) + stanceOffset));
            menu.setDirection(direction);
            menu.setGameState(GameState::Play_Battle);
            removeInventoryItem(GameState::Play_Battle);

        }

    }

    
    else if (selectedItem == ItemType::Potion) {
    
        player.incHealth(5);
        removeInventoryItem(GameState::Play_Game);
        launchPuff(player);

    }


}

void playGame_HandleMenu_OpenClose() {


    switch (menu.getDirection()) {

        case Direction::Left:

            if (menu.getX() > 128 - 32) {
                menu.decX();
            }
            else {
                menu.setDirection(Direction::None);
            }

            break;


        case Direction::Right:

            if (menu.getX() < 128) {
                menu.incX();
            }
            else {
                menu.setDirection(Direction::None);
                world.setGameState(menu.getGameState());
            }

            break;

        default:
            break;

    }


}


void playGame_HandleMenu(GameState gameState) {


    if (menu.getX() == 128) {

        menu.setGameState(world.getGameState());
        menu.setDirection(Direction::Left);
        world.setGameState(gameState);
        menu.setX(126);//SJH

    }
    else if (menu.getX() == 128 - 32) {

        world.setGameState(gameState);
        menu.setDirection(Direction::Right);
        menu.setGameState(GameState::Play_Game);

    }

    
}