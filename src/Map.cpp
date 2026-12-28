#include "Game.h"

// The chart: scroll it about, choose the port in the ring, and sail there.

static bool centring = false;

static void clampedMove(int16_t dx, int16_t dy) {

    int16_t x = world.getXMap() + dx, y = world.getYMap() + dy;
    world.setXMap(x < 0 ? 0 : x > 256 ? 256 : x);
    world.setYMap(y < 0 ? 0 : y > 256 ? 256 : y);

}

// A view of the map is more tiles than the RAM holds, so what the last frame
// drew is moved along, and only the tiles that came in at the sides, or had
// something drawn over them, are drawn again.

bool mapWhole;                                      // draw all of it (set when something else was on the screen)
static GameState drawnState;
static int16_t drawnX, drawnY;
static uint16_t covered[12];                        // a bit for each tile

static void cover(int16_t x, int16_t y, int16_t w, int16_t h) {

    const int16_t x1 = x + w > GFX_W ? GFX_W : x + w, y1 = y + h > GFX_H ? GFX_H : y + h;

    x = x < 0 ? 0 : x;
    y = y < 0 ? 0 : y;

    if (x >= x1) {
        return;
    }

    for (int16_t j = (y + drawnY) / 32; j * 32 < y1 + drawnY; j++) {
        for (int16_t i = (x + drawnX) / 32; i * 32 < x1 + drawnX; i++) {
            covered[j] |= 1 << i;
        }
    }

}

// The port nearest the middle of the screen, if one is in view.

uint8_t portInRing() {

    uint8_t best = Constants::NoPort;
    int32_t nearest = 0x7FFFFFFF;

    for (uint8_t i = 0; i < Constants::NoOfPorts; i++) {

        const int16_t x = Tables::Ports[i].x - world.getXMap(), y = Tables::Ports[i].y - world.getYMap();

        if (x < 2 || y < 2 || x > GFX_W - 8 || y > GFX_H - 14) {
            continue;
        }

        const int32_t dx = x - GFX_W / 2, dy = y - GFX_H / 2;
        const int32_t d = dx * dx + dy * dy;

        if (d < nearest) {
            nearest = d;
            best = i;
        }

    }

    return best;

}

void map_Init() {

    world.setGameState(GameState::Map);
    world.setFrameCount(0);
    clampedMove(0, 0);
    getJustPressedButtons();
    playSong(MusicSong::MainTheme);
    mapWhole = true;

}

static void choosePort(uint8_t port) {

    world.setNextPort(port);

    // If the first choice in a game is the port "sailed from", say it was another.

    if (world.getCurrentPort() == port && !world.getPortVisited(port)) {
        world.setCurrentPort((port + 1) % 14);
    }

    uint8_t fromPort = world.getCurrentPort() == 255 ? 0 : world.getCurrentPort() + 1;
    uint8_t toPort = port + 1;

    if (toPort < fromPort) {
        toPort = toPort + 14;
    }

    if (toPort - fromPort > 6) {
        fromPort = fromPort + 14 + (fromPort == 0 ? 1 : 0);
    }

    uint8_t cost;
    Card::read(Tables::PortCosts + (fromPort * 29) + toPort, &cost, 1);
    world.setNextPortCost(cost);
    world.setGameState(GameState::Map_ShowDialogue);
    world.setFrameCount(0);
    centring = true;

}

static void setSail() {

    Player &player = world.getPlayer();

    player.setChakanas(player.getChakanas() - world.getNextPortCost());

    // (From here on, currentPort is where we are going, nextPort where we were.)

    const uint8_t port = world.getCurrentPort();
    world.setCurrentPort(world.getNextPort());
    world.setNextPort(port);

    uint16_t start[2];
    Card::read(Tables::RouteStarts + ((world.getCurrentPort() << 2) + world.getBoatCoords_Offset()) * 4, start, 4);
    world.setXBoat(start[0]);
    world.setYBoat(start[1] - 1);
    world.setBoatCounter(0);
    world.setBoatDirection(BoatDirection::Left);
    world.setGameState(GameState::Map_MoveBoat);
    world.setFrameCount(0);
    playSong(MusicSong::FastIntro);

}

void map_Tick() {

    const uint8_t pressed = getPressedButtons();
    const uint8_t justPressed = getJustPressedButtons();

    world.incFrameCount();

    switch (world.getGameState()) {

        case GameState::Map_MoveBoat:

            if (world.updateBoat() || (justPressed & (A_BUTTON | B_BUTTON))) {
                world.setGameState(GameState::Play_Init);
            }

            // Follow the boat.
            {
                const int16_t x = world.getXBoat() + 5 - GFX_W / 2 - world.getXMap(), y = world.getYBoat() + 8 - GFX_H / 2 - world.getYMap();
                clampedMove(x > 24 ? 1 : x < -24 ? -1 : 0, y > 24 ? 1 : y < -24 ? -1 : 0);
            }
            break;

        case GameState::Map:

            clampedMove((pressed & RIGHT_BUTTON) ? 1 : (pressed & LEFT_BUTTON) ? -1 : 0, (pressed & DOWN_BUTTON) ? 1 : (pressed & UP_BUTTON) ? -1 : 0);

            if (justPressed & B_BUTTON) {
                world.setGameState(GameState::Map_ShowMenu_Back);
            }
            else if (justPressed & A_BUTTON) {

                const uint8_t port = portInRing();

                if (port != Constants::NoPort) {
                    choosePort(port);
                }

            }
            break;

        case GameState::Map_ShowMenu_Back:
        case GameState::Map_ShowMenu_Exit:

            if (justPressed & (UP_BUTTON | LEFT_BUTTON)) {
                world.setGameState(GameState::Map_ShowMenu_Back);
            }
            else if (justPressed & (DOWN_BUTTON | RIGHT_BUTTON)) {
                world.setGameState(GameState::Map_ShowMenu_Exit);
            }
            else if (justPressed & B_BUTTON) {
                world.setGameState(GameState::Map);
            }
            else if (justPressed & A_BUTTON) {
                world.setGameState(world.getGameState() == GameState::Map_ShowMenu_Exit ? GameState::Title_Init : GameState::Map);
            }
            break;

        case GameState::Map_ShowDialogue:

            if (justPressed & B_BUTTON) {
                world.setGameState(GameState::Map);
            }
            else if (justPressed & A_BUTTON) {

                if (world.getCurrentPort() != world.getNextPort() && !world.getPortVisited(world.getNextPort()) &&
                    world.getPlayer().getChakanas() >= world.getNextPortCost()) {
                    setSail();
                }
                else {
                    world.setGameState(GameState::Map);
                }

            }
            else if (centring) {

                // Bring the port's beach into view beside the scroll.

                const Tables::Beach &beach = Tables::Beaches[world.getNextPort()];
                int16_t y = beach.y - 32;
                y = y < 0 ? 0 : y > 256 ? 256 : y;
                const int16_t dx = beach.x - world.getXMap(), dy = y - world.getYMap();
                clampedMove(dx > 0 ? (dx > 1 ? 2 : 1) : dx < 0 ? (dx < -1 ? -2 : -1) : 0, dy > 0 ? (dy > 1 ? 2 : 1) : dy < 0 ? (dy < -1 ? -2 : -1) : 0);
                centring = dx != 0 || dy != 0;

            }
            break;

        default: break;

    }

}


// -----------------------------------------------------------------------------

static void drawDialogue() {

    Player &player = world.getPlayer();
    const uint8_t port = world.getNextPort();
    const int16_t x = Tables::Beaches[port].right == 0 ? 2 : GFX_W - 74;
    const int16_t middle = x + 36;
    const int16_t h = world.getFrameCount() < 20 ? 22 + world.getFrameCount() * 3 : 82;
    constexpr int16_t Y = 22;

    Card::drawScroll(x, Y, 72, h);

    if (world.getFrameCount() < 22) {
        cover(x, Y, 72, h);                             // (its foot moves down)
    }

    Screen::setClip(x, Y + 11, x + 72, Y + h - 11);
    Screen::centred(middle, Y + 17, portName(port), Colour::Red);

    if (world.getCurrentPort() == port) {
        Screen::centred(middle, Y + 34, "You are", Colour::Ink);
        Screen::centred(middle, Y + 43, "already here!", Colour::Ink);
    }
    else if (world.getPortVisited(port)) {
        Screen::centred(middle, Y + 34, "You have been", Colour::Ink);
        Screen::centred(middle, Y + 43, "here before!", Colour::Ink);
    }
    else if (player.getChakanas() < world.getNextPortCost()) {
        Screen::centred(middle, Y + 31, "You need", Colour::Ink);
        drawCoins(middle - 11, Y + 41, world.getNextPortCost() - player.getChakanas(), Colour::Red);
        Screen::centred(middle, Y + 54, "more", Colour::Ink);
    }
    else {
        Screen::centred(middle, Y + 29, "Costs", Colour::Ink);
        drawCoins(middle - 11, Y + 38, world.getNextPortCost(), Colour::Ink);
        Screen::centred(middle, Y + 53, "A: sail", Colour::Green);
        Screen::centred(middle, Y + 62, "B: back", Colour::Brown);
    }

    Screen::noClip();

}

static void drawMenu() {

    Player &player = world.getPlayer();

    Card::drawScroll(4, 2, 120, 124);
    drawHearts(18, 16, player.getLives());
    drawHealth(45, 17, player.getHealth());
    drawCoins(85, 16, player.getChakanas(), Colour::Ink);

    uint8_t visited = 0;

    for (uint8_t i = 0; i < Constants::NoOfPorts; i++) {

        const bool been = world.getPortVisited(i);
        const int16_t x = i < 7 ? 19 : 69, y = 40 + (i % 7) * 9;
        Card::draw(x, y - 1, Picture::Port_Marks, been ? 1 : 0);
        Screen::text(x + 10, y, portName(i), been ? Colour::Green : Colour::Ink);
        visited += been;

    }

    Screen::text(24, 28, "Ports visited:", Colour::Brown);
    Screen::number(84, 28, visited, Colour::Red);
    Screen::text(94, 28, "/14", Colour::Brown);

    const bool back = world.getGameState() == GameState::Map_ShowMenu_Back;
    Screen::centred(44, 105, "BACK", back ? Colour::Red : Colour::Ink);
    Screen::centred(84, 105, "EXIT", back ? Colour::Ink : Colour::Red);

    if (world.getFrameCount() % 32 < 24) {
        Card::draw(back ? 32 : 72, 103, Picture::Cursor_Words);
    }

}

static void drawMap(int16_t xMap, int16_t yMap) {

    const int16_t dx = xMap - drawnX, dy = yMap - drawnY;

    if (abs(dx) >= 32 || abs(dy) >= 32) {
        mapWhole = true;
    }

    if (!mapWhole && (dx || dy)) {
        Screen::shift(dx, dy);
    }

    for (int16_t j = yMap / 32; j * 32 < yMap + GFX_H; j++) {
        for (int16_t i = xMap / 32; i * 32 < xMap + GFX_W; i++) {

            const int16_t x = i * 32 - xMap, y = j * 32 - yMap;

            const bool cameIn = (x < 0 ? 0 : x) + dx < 0 || (x > GFX_W - 32 ? GFX_W : x + 32) + dx > GFX_W ||
                                (y < 0 ? 0 : y) + dy < 0 || (y > GFX_H - 32 ? GFX_H : y + 32) + dy > GFX_H;

            if (mapWhole || cameIn || (covered[j] >> i & 1)) {
                Card::draw(x, y, Picture::Map, j * 12 + i);
            }

        }
    }

    memset(covered, 0, sizeof(covered));
    mapWhole = false;
    drawnX = xMap;
    drawnY = yMap;

}

void map_Render() {

    const int16_t xMap = world.getXMap(), yMap = world.getYMap();
    const GameState state = world.getGameState();

    // The menu's scroll hides all but the map's edge: it stays as it was.

    const bool menuOpen = state == GameState::Map_ShowMenu_Back || state == GameState::Map_ShowMenu_Exit;

    if (state != drawnState) {
        mapWhole = true;
        drawnState = state;
    }
    else if (menuOpen) {
        drawMenu();
        return;
    }

    drawMap(xMap, yMap);

    const uint8_t ring = state == GameState::Map ? portInRing() : state == GameState::Map_ShowDialogue ? world.getNextPort() : Constants::NoPort;

    for (uint8_t i = 0; i < Constants::NoOfPorts; i++) {

        const int16_t x = Tables::Ports[i].x - xMap - 1, y = Tables::Ports[i].y - yMap;

        if (x < -60 || y < -20 || x > GFX_W + 60 || y > GFX_H + 20) {
            continue;
        }

        Card::draw(x, y + (world.getFrameCount() / 26) % 2, Picture::Port_Marks, world.getPortVisited(i) ? 1 : 0);

        if (i == ring && world.getFrameCount() % 32 < 26) {
            Card::draw(x - 4, y - 4, Picture::Map_Ring);
        }

        cover(x - 4, y - 4, 15, 15);

        if (state == GameState::Map) {

            const int16_t nameX = Tables::PortNameSpots[i].x - xMap, nameY = Tables::PortNameSpots[i].y - yMap;

            cover(nameX - 1, nameY - 1, Screen::width(portName(i)) + 2, 9);
            Screen::text(nameX, nameY, portName(i),
                         i == ring ? Colour::Gold : world.getPortVisited(i) ? Colour::LightGreen : Colour::White, Colour::Ink);
        }

    }

    Card::draw(world.getXBoat() - xMap, world.getYBoat() - yMap - 1, Picture::Boat_Small, static_cast<uint8_t>(world.getBoatDirection()));
    cover(world.getXBoat() - xMap, world.getYBoat() - yMap - 1, 10, 16);

    if (state == GameState::Map || state == GameState::Map_ShowDialogue) {
        Screen::fill(0, 118, 30, 10, Colour::Ink);
        cover(0, 118, 30, 10);
        drawCoins(2, 119, world.getPlayer().getChakanas(), Colour::Gold);
    }

    if (state == GameState::Map_ShowDialogue) {
        drawDialogue();
    }
    else if (state == GameState::Map_ShowMenu_Back || state == GameState::Map_ShowMenu_Exit) {
        drawMenu();
    }

}
