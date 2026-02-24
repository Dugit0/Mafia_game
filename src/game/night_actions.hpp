#pragma once

#include <utility>
#include <vector>
#include <cstddef>

struct NightActions {
    unsigned int players_num;
    bool doctors_action;
    unsigned int doctors_choice;
    bool commissar_action;
    unsigned int commissar_choice;
    bool journalist_action;
    std::pair<unsigned int, unsigned int> journalist_choice;
    bool samurai_action;
    unsigned int samurai_choice;
    std::vector<std::vector<unsigned int>> killers;

    explicit NightActions(unsigned int players_num);
    void reset();
};