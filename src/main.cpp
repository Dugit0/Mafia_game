#define DEBUG_MODE
#define DEBUG_RANDOM

#include <iostream>
#include <string>

#include "game/game.hpp"
#include "game/players.hpp"
#include "core/formatter.hpp"
#include "core/shared_pointer.hpp"
#include "core/task.hpp"

int main(void) {
    for (int i = 0; i < 200; i++) {
        std::srand(5);
        std::cout << "========== SRAND = " << i << " ==========" << std::endl;
        auto game = Game<Player>(10);
        auto roles = game.get_random_roles();
        game.init_players(roles);
        game.main_loop();
        break;
    }
    return 0;
}