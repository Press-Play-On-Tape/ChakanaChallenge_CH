
#pragma once

#include "../utils/Arduboy.h"
#include "../utils/Constants.h"
#include "../utils/Enums.h"

class Item {

    private:

        ItemType itemType;
        int16_t x;
        int8_t y;
        uint8_t frame;
        int16_t data;
        uint16_t counter;

    public:

        // From a level's bytes (scripts/make_data.py).

        void load(const uint8_t *raw) {

            this->itemType = static_cast<ItemType>(raw[0]);
            this->x = raw[1] | raw[2] << 8;
            this->y = raw[3];
            this->frame = raw[4];
            this->data = raw[5] | raw[6] << 8;
            this->counter = raw[7] | raw[8] << 8;

        }

        int16_t getX()                                  { return this->x; }
        int8_t getY()                                   { return this->y; }
        uint8_t getFrame()                              { return this->frame; }
        int16_t getData()                               { return this->data; }
        uint16_t getCounter()                           { return this->counter; }
        ItemType getItemType()                          { return this->itemType; }

        void setItemType(ItemType val)                  { this->itemType = val; }
        void setX(int16_t val)                          { this->x = val; }
        void setY(int8_t val)                           { this->y = val; }
        void setFrame(uint8_t val)                      { this->frame = val; }
        void setData(int16_t val)                       { this->data = val; }
        void setCounter(uint16_t val)                   { this->counter = val; }

        bool processItem() {

            this->frame++;

            if (this->counter > 0 && this->frame % 8 == 0) {

                this->counter--;

                if (this->counter == 0) {
                    return true;
                }

            }

            return false;

        }

        bool updateCounter(uint16_t maxVal) {

            this->counter++;

            if (this->counter == maxVal) {
                this->counter = 0;
                return true;
            }

            return false;

        }

        bool updateFrame(uint16_t maxVal) {

            this->frame++;

            if (this->frame == maxVal) {
                this->frame = 0;
                return true;
            }

            return false;

        }


        // Round and round: a frame for each `ticks`, `max` in all.

        __attribute__((noinline)) void cycle(uint8_t max, uint8_t ticks) {

            this->updateCounter(max);
            this->frame = this->counter / ticks;

        }

        // Once started (counter 1), a frame for each `ticks` until `last`: true then.

        __attribute__((noinline)) bool advance(uint8_t last, uint8_t ticks) {

            if (this->counter == 0 || this->counter >= last) {
                return false;
            }

            this->counter++;
            this->frame = this->counter / ticks;
            return this->counter == last;

        }

        ItemAction update() {

            switch (this->getItemType()) {

                    
                    case ItemType::TrapDoor:

                        updateCounter(256);

                        switch (this->counter) {

                            case 0 ... 55:
                                this->frame = this->counter >> 3;
                                break;

                            default:
                                this->frame = 7;
                                break;

                        }

                        break;


                case ItemType::Poker:

                    cycle(8 * 12, 12);
                    break;

                case ItemType::Key1:
                case ItemType::PinchBar:
                case ItemType::Potion:

                    updateFrame(128);

                    if (this->counter > 0 && this->frame % 16 == 0) {

                        this->counter--;

                        if (this->counter == 0) {
                            return ItemAction::Remove_AddToInventory;
                        }

                    }

                    break;

                case ItemType::Flame:

                    cycle(6 * 8, 8);
                    break;

                case ItemType::Chakana:

                    cycle(16 * 12, 16);
                    break;

                case ItemType::Punji:

                    advance((3 * 8) - 1, 8);
                    break;
               

                case ItemType::Lever_Portal_Closed:
                case ItemType::Lever_Portal_Auto_Closed:

                    switch (this->frame) {

                        case 1 ... 8:

                            if (updateCounter(8)) {

                                this->frame++;

                                if (this->frame == 9) {
                                    this->itemType++;
                                }

                            }
                            break;

                        default: break;

                    }
                    
                    break;       

                case ItemType::Lever_Portal_Open:
                case ItemType::Lever_Portal_Auto_Open:

                    switch (this->frame) {
                        
                        case 1 ... 8:

                            if (updateCounter(8)) {

                                this->frame--;

                                if (this->frame == 0) {
                                    this->itemType--;
                                }

                            }
                            break;
                        
                        case 9:

                            this->counter++;

                            if (static_cast<int16_t>(this->counter) == this->data && this->itemType == ItemType::Lever_Portal_Auto_Open) {
                                this->counter = 0;
                                this->frame = 8;
                            }
                            break;

                        default: break;

                    }
                    
                    break;  

                case ItemType::Hammer:
                case ItemType::Amulet:
                case ItemType::Sword:
                case ItemType::Lever_LH:
                case ItemType::Lever_RH:

                    if (this->processItem()) return ItemAction::Remove_AddToInventory;
                    break;

                case ItemType::LifeSaver:
                case ItemType::LifeSaver_Dissolve:

                    if (this->processItem()) return ItemAction::ChangeToHidden;
                    break;

                case ItemType::Chakana_Small:

                    if (this->processItem()) return ItemAction::Remove;
                    break;

                case ItemType::LifeSaver_InWater_RH:
                case ItemType::LifeSaver_InWater_LH:
                case ItemType::LifeSaver_Dissolve_InWater_RH:
                case ItemType::LifeSaver_Dissolve_InWater_LH:

                    if (this->frame < 12) {

                        this->counter++;
                        this->frame = this->counter / 12;

                        if (this->frame == 12 && (this->itemType == ItemType::LifeSaver_InWater_LH || this->itemType == ItemType::LifeSaver_Dissolve_InWater_LH)) {
                            this->itemType = this->itemType == ItemType::LifeSaver_InWater_LH ? ItemType::LifeSaver_InWater_RH : ItemType::LifeSaver_Dissolve_InWater_RH;
                            this->x = this->x - 16;
                        }

                    }
                    else if (this->itemType == ItemType::LifeSaver_Dissolve_InWater_RH || this->itemType == ItemType::LifeSaver_Dissolve_InWater_LH) {

                        this->counter++;

                        if (this->counter > 800) {

                            if (this->frame < 19) {

                                this->frame = (this->counter - 800 + 144) / 12;

                            }
                            else {

                                this->setItemType(ItemType::LifeSaver_Dissolve_Hidden);

                            }

                        }

                    }

                    break;

                case ItemType::WoodenBarrier:

                    if (advance((7 * 32) - 1, 32)) return ItemAction::HideWoodenBarrier;
                    break;

                case ItemType::MysteryCrate:

                    if (advance(8 * 24, 24)) return ItemAction::HideCrate_ShowItem;
                    break;

                case ItemType::LockedDoor:

                    advance((5 * 32) - 1, 32);
                    break;

                case ItemType::Puff:
                    if (this->frame < Constants::Puff_Max) this->frame++;
                    break;

                case ItemType::Glint:
                    if (this->frame < Constants::Glint_Max - 1) {
                        this->frame++;
                    }
                    else {
                        this->itemType = ItemType::Glint_Hidden;
                    }
                    break;

                case ItemType::Swinging_Vine:

                    if (this->counter < (22 * 16) - 1) {

                        this->counter++;

                        if (this->counter == (11 * 16)) {

                            this->frame = 10;

                        }
                        else if (this->counter >= (11 * 16)) {

                            this->frame = ((22 * 16) - this->counter) >> 4;

                        }
                        else {

                            this->frame = this->counter >> 4;

                        }

                    }
                    else {

                        this->counter = 0;

                    }                    
                    break;

                case ItemType::Arrow_LH:
                case ItemType::Arrow_RH: 
                    {
                        
                        int8_t direction = (this->itemType == ItemType::Arrow_LH) ? -1 : 1; 

                        this->setCounter(this->getCounter() - 4);
                        this->setX(this->getX() + (direction * 4));

                        if (this->getCounter() == 0) {
                            this->itemType = (this->itemType == ItemType::Arrow_LH) ? ItemType::Arrow_LH_Hidden : ItemType::Arrow_RH_Hidden;
                            this->setCounter(64);
                        }

                    }

                    break;
                

                case ItemType::Trebochet_Ball_Left_1 ... ItemType::Trebochet_Ball_Left_3:
                    {

                        if (this->counter > 0) {

                            int8_t yOffset = Tables::BallY[this->getCounter()];
                            this->setCounter(this->getCounter() - 1);
                            this->setY(this->getY() + yOffset);

                            int8_t incX = 0;

                            switch (this->itemType) {

                                case ItemType::Trebochet_Ball_Left_1:
                                    incX = -5;
                                    break;

                                case ItemType::Trebochet_Ball_Left_2:
                                    incX = -(4 + (this->counter % 2));
                                    break;

                                case ItemType::Trebochet_Ball_Left_3:
                                    incX = -4;
                                    break;

                                default: break;

                            }

                            this->setX(this->getX() + incX);

                            if (this->counter == 0) {

                                this->setX(this->getX() - 12);

                            }

                        }

                        if (this->counter == 0) {

                            this->frame++;
                            uint8_t frameLimit = 9;

                            if (this->frame == frameLimit) {
                                this->itemType = ItemType::Trebochet_Ball_Left_Hidden;
                                this->frame = 0;
                            }

                        }

                    }

                    break;

                
                case ItemType::SwingyThing:
                case ItemType::SwingyThing_2:

                    if (updateCounter(16)) {
                        updateFrame(16);
                    }
                    
                    break;


                default: break;

            }

            return ItemAction::None;

        }

};
