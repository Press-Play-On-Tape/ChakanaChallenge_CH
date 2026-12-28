#pragma once

#include "utils/Arduboy.h"
#include "utils/Constants.h"
#include "utils/Enums.h"
#include "utils/Stack.h"
#include "entities/Item.h"
#include "entities/InventoryItem.h"
#include "entities/Enemy.h"
#include "entities/Player.h"
#include "entities/World.h"
#include "entities/Menu.h"
#include "platform/Screen.h"

enum class Sound : uint8_t { All, Effects, Off };

struct Cookie {
    bool hasSavedGame = false;
    bool hasPlayedBefore = false;
    Sound sound = Sound::All;
    World world;
    Menu menu;
};

extern Cookie cookie;
extern World &world;
extern Menu &menu;
extern uint8_t titleCounter;
extern uint8_t endOfLevel_Counter;
extern uint8_t ignoreKeyPress;


// Buttons (Utils.cpp). The logic asks for new presses only on some ticks:
// a tap between them is kept for the next time.

void readButtons();                             // each frame
uint8_t getPressedButtons();
uint8_t getJustPressedButtons();

bool collide(Rect rect1, Rect rect2);
bool collide(Point point, Rect rect);

Tables::Move stanceMove(uint16_t stance);       // how far it moves the player and the view
uint8_t getStanceImg(uint16_t stance);          // its picture
uint16_t substituteStance(uint16_t stance);     // 65535: none
const char *portName(uint8_t port);


// The saved game (Save.cpp)

void readSave();                                // at the start: is there one? the sound setting
void saveGame(bool inLevel);
void saveSettings();
void loadGame();                                // back to the level's start, or the map


// Sound (Sounds.cpp)

void audioInit();
void applySound();                              // after cookie.sound changes
void playSong(MusicSong song);
void playSFX(MusicSFX sfx);


// The screens: a tick (1/52 s), and drawing. (Kept apart: inlined into loop()
// they make it so long that the program grows.)

#define APART __attribute__((noinline))

void splash_Tick();
void splash_Render();
void title_Init();
APART void title_Tick();
APART void title_Render();
void map_Init();
APART void map_Tick();
APART void map_Render();
void arrive_Init();                             // the boat reaches the beach
void arrive_Tick();
APART void arrive_Render();
void playGame_Init();
APART void playGame_Tick();
APART void playGame_Render();


// A level (Play.cpp, Movements.cpp, Enemies.cpp)

void loadLevel();
bool isInLevel();
void resetView();
void rememberView();
void playGame_Update();
uint16_t playGame_PopEntry(Player &player);
uint16_t sideOf(uint16_t stance);               // 0, or for a left-facing stance the difference from its mirror
void killPlayer(Player &player);
void launchPuff(Item &item);
void launchPuff(Player &player);
void launchPuffLand(Player &player);
void removeInventoryItem(GameState gameState);
void removeWorldandInventoryItem(ItemType itemType, GameState gameState);
APART void playGame_HandleGamePlay(Player &player, uint8_t pressed);
void playGame_HandleJump(Player &player, uint8_t pressed);
APART void playGame_HandleEnemies();
void playGame_HandleSwordFight_Player(Player &player, uint8_t pressed);
void playGame_HandleGamble(Player &player, uint8_t justPressed);
void playGame_HandleMenu(Player &player, uint8_t justPressed);
void playGame_HandleMenu(GameState gameState);
void playGame_HandleMenu_LR(Player &player, Direction direction, uint16_t stanceOffset);
void playGame_HandleMenu_OpenClose();
bool playGame_EnemyStabsPlayer(Player &player);
bool playGame_PlayerStabsEnemy(Player &player);
int16_t getDistanceBetween(Enemy &enemy);
int16_t getDistanceBetween(Player &player, EnemyType enemyType);
void playGame_HandlePlayerMovements(uint8_t pressed, Direction direction);
void playGame_HandleGamePlay_Basics(Player &player, uint16_t stanceOffset);
void processLadder_MoveLeft(Player &player, uint8_t tile);


// Panels (Panels.cpp)

void drawHearts(int16_t x, int16_t y, uint8_t lives);
void drawHealth(int16_t x, int16_t y, uint8_t health);
void drawCoins(int16_t x, int16_t y, uint8_t count, uint8_t colour, uint8_t edge = Colour::Clear);
void drawMenuPanel();
