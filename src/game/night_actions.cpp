#include "night_actions.hpp"

NightActions::NightActions(unsigned int players_num_)
    : players_num(players_num_) {
    for (size_t i = 0; i < players_num; i++) {
        killers.push_back({});
    }
    reset();
}

void NightActions::reset() {
    for (size_t i = 0; i < killers.size(); i++) {
        killers[i].clear();
    }
    commissar_action = false;
    doctors_action = false;
    journalist_action = false;
    samurai_action = false;
}