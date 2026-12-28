#include "Game.h"

// The saved game, in a page of the chip's own flash (CHGame's save::). Not
// the whole World, as the Arduboy kept: a level always starts from its
// beginning, so its place on the voyage and the player's things are enough.

struct Saved {
    uint8_t hasSavedGame, hasPlayedBefore, sound, inLevel;
    uint8_t health, lives, chakanas, itemCount;
    uint8_t items[Constants::ItemCount_Player];
    uint16_t portsVisited;
    uint8_t currentPort, nextPort;
    int16_t xMap, yMap;
    uint16_t xBoat, yBoat;
    uint8_t boatDirection, spare;
};

static Saved saved;

static constexpr uint32_t Magic = save::magic("CHKA");
static constexpr uint8_t Version = 1;

void readSave() {

    if (!save::load(Magic, Version, saved)) {
        saved = Saved();
    }

    cookie.hasSavedGame = saved.hasSavedGame;
    cookie.hasPlayedBefore = saved.hasPlayedBefore;
    cookie.sound = static_cast<Sound>(saved.sound);
    applySound();

}

void saveSettings() {

    saved.sound = static_cast<uint8_t>(cookie.sound);
    gfx_wait();                                         // (it uses the flush's buffer)
    save::store(Magic, Version, saved);

}

void saveGame(bool inLevel) {

    Player &player = world.getPlayer();

    saved.hasSavedGame = cookie.hasSavedGame;
    saved.hasPlayedBefore = cookie.hasPlayedBefore;
    saved.inLevel = inLevel;
    saved.health = player.getHealth();
    saved.lives = player.getLives();
    saved.chakanas = player.getChakanas();
    saved.itemCount = player.getItemCount();

    for (uint8_t i = 0; i < Constants::ItemCount_Player; i++) {
        saved.items[i] = static_cast<uint8_t>(player.getItem(i).getItemType());
    }

    saved.portsVisited = world.getPortsVisited();
    saved.currentPort = world.getCurrentPort();
    saved.nextPort = world.getNextPort();
    saved.xMap = world.getXMap();
    saved.yMap = world.getYMap();
    saved.xBoat = world.getXBoat();
    saved.yBoat = world.getYBoat();
    saved.boatDirection = static_cast<uint8_t>(world.getBoatDirection());
    saveSettings();

}

void loadGame() {

    Player &player = world.getPlayer();

    world.init();
    player.init();
    player.clear();
    player.setHealth(saved.health);
    player.setLives(saved.lives);
    player.setChakanas(saved.chakanas);
    player.setItemCount(saved.itemCount);

    for (uint8_t i = 0; i < Constants::ItemCount_Player; i++) {
        player.getItem(i).setItemType(static_cast<ItemType>(saved.items[i]));
    }

    world.setPortsVisited(saved.portsVisited);
    world.setCurrentPort(saved.currentPort);
    world.setNextPort(saved.nextPort);
    world.setXMap(saved.xMap);
    world.setYMap(saved.yMap);
    world.setXBoat(saved.xBoat);
    world.setYBoat(saved.yBoat);
    world.setBoatDirection(static_cast<BoatDirection>(saved.boatDirection));

    if (saved.inLevel) {
        loadLevel();
    }
    else {
        world.setGameState(GameState::Map_Init);
    }

}
