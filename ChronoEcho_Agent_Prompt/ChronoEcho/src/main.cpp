// CHRONO ECHO — C++ / Allegro 5 原創 2D 動作 RPG
#include <cstring>
#include "Game.h"

int main(int argc, char** argv) {
    Game game;
    if (!game.init()) return 1;
    // --shots：自動截圖巡覽（除錯用，見 ShotTour.h）
    for (int i = 1; i < argc; i++)
        if (std::strcmp(argv[i], "--shots") == 0) game.startShotTour();
    game.run();
    return 0;
}
