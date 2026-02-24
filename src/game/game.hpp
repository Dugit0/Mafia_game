#pragma once

#include <iostream>
#include <ranges>
#include <string>
#include <vector>

#include "night_actions.hpp"
#include "players.hpp"
#include "../core/formatter.hpp"
#include "../core/logger.hpp"
#include "../core/shared_pointer.hpp"
#include "../core/task.hpp"

namespace view = std::ranges::views;

template<typename T>
void print(T value) {
    std::cout << Format(value) << std::endl;
}

template<typename T>
concept PlayerConcept = requires(T player,
                                 std::vector<size_t> ids,
                                 size_t value,
                                 NightActions night_actions,
                                 std::vector<Shared_pointer<Player>> players) {
    { player.vote(ids, value) } -> std::same_as<Task>;
    { player.act(ids, night_actions, players) } -> std::same_as<Task>;
};

template<PlayerConcept Player>
class Game {
public:
    Logger* logger;
    std::vector<Shared_pointer<Player>> players {};
    unsigned int players_num;
    unsigned int mafia_modifier;
    std::vector<std::string> civilian_roles {"commissar", "doctor", "journalist", "samurai"};
    std::vector<std::string> mafia_roles {"bull"};
    size_t samurai_id;
    size_t bull_id;

    explicit Game(unsigned int players_num_, unsigned int mafia_modifier_ = 3);

    void add_random_roles(
            std::vector<std::string> roles,
            size_t limit,
            std::string default_role,
            std::vector<std::string>& result);
    std::vector<std::string> get_random_roles();
    void init_players(std::vector<std::string> roles);
    void reelection_mafia_boss();
    std::string game_status();
    void main_loop();
    void day_vote();
    void night_act();
};