#include "game.hpp"

#include <algorithm>
#include <future>
#include <iostream>
#include <map>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "night_actions.hpp"
#include "players.hpp"
#include "../core/formatter.hpp"
#include "../core/logger.hpp"
#include "../core/shared_pointer.hpp"
#include "../core/task.hpp"

template<PlayerConcept Player>
Game<Player>::Game(unsigned int players_num_, unsigned int mafia_modifier_)
    : players_num(players_num_),
      mafia_modifier(mafia_modifier_) {}

template<PlayerConcept Player>
void Game<Player>::add_random_roles(
        std::vector<std::string> roles,
        size_t limit,
        std::string default_role,
        std::vector<std::string>& result) {
    std::mt19937 g(rand());
    size_t i = 0;
    std::shuffle(roles.begin(), roles.end(), g);
    while (i < limit) {
        if (i < roles.size()) {
            result.push_back(roles[i]);
        } else {
            result.push_back(default_role);
        }
        i++;
    }
}

template<PlayerConcept Player>
std::vector<std::string> Game<Player>::get_random_roles() {
    unsigned int mafia_num = players_num / mafia_modifier;
    std::vector<std::string> random_roles;
    add_random_roles(mafia_roles, mafia_num, "mafia", random_roles);
    random_roles.push_back("maniac");
    add_random_roles(civilian_roles, players_num - mafia_num - 1, "civilian", random_roles);
    std::mt19937 g(rand());
    std::shuffle(random_roles.begin(), random_roles.end(), g);
    return random_roles;
}

template<PlayerConcept Player>
void Game<Player>::init_players(std::vector<std::string> roles) {
    players.clear();
    logger = new Logger{"init.log"};
    logger->log(Loglevel::INFO, "--- INIT ---");

    std::cout << "Do you want to play? Select the number of the player (from 0 to " << roles.size() - 1
              << ") you want to play or -1 if you don't want to." << std::endl;
    int choice;
    std::cin >> choice;
    std::vector<size_t> mafia_buf{};
    for (size_t i = 0; i < roles.size(); i++) {
        auto role = roles[i];
        Shared_pointer<Player> player;
        if (role == "civilian") {
            player = Shared_pointer<Player>(new Civilian{i});
        } else if (role == "mafia") {
            player = Shared_pointer<Player>(new Mafia{i});
            mafia_buf.push_back(i);
        } else if (role == "maniac") {
            player = Shared_pointer<Player>(new Maniac{i});
        } else if (role == "bull") {
            player = Shared_pointer<Player>(new Bull{i});
            mafia_buf.push_back(i);
            bull_id = i;
        } else if (role == "commissar") {
            player = Shared_pointer<Player>(new Commissar{i});
        } else if (role == "doctor") {
            player = Shared_pointer<Player>(new Doctor{i});
        } else if (role == "journalist") {
            player = Shared_pointer<Player>(new Journalist{i});
        } else if (role == "samurai") {
            player = Shared_pointer<Player>(new Samurai{i});
            samurai_id = i;
        }
        logger->log(Loglevel::INFO,
                TPrettyPrinter().f("Player ").f(i).f(" is ").f(role).Str());
        players.push_back(player);
        if (std::cmp_equal(choice, i)) {
            players[i]->is_real_player = true;
            std::cout << "You are " << players[i]->role << "!" << std::endl;
        }
    }
    for (auto i : mafia_buf) {
        players[i]->known_mafia.insert(players[i]->known_mafia.end(), mafia_buf.begin(), mafia_buf.end());
    }
    simple_shuffle(mafia_buf);
    players[mafia_buf[0]]->is_boss = true;
    delete logger;
}

template<PlayerConcept Player>
void Game<Player>::reelection_mafia_boss() {
    auto mafia = players |
                 view::filter([](auto p) { return p->alive; }) |
                 view::filter([](auto p) { return p->team == "mafia"; });
    if (!mafia.empty() &&
            (mafia | view::filter([](auto p) { return p->is_boss; })).empty()) {
        std::vector<Shared_pointer<Player>> mafia_vec{mafia.begin(), mafia.end()};
        simple_shuffle(mafia_vec);
        mafia_vec[0]->is_boss = true;
    }
}

template<PlayerConcept Player>
std::string Game<Player>::game_status() {
    auto alives = players | view::filter([](auto p) { return p->alive; });
    if (alives.empty()) {
        return "draw";
    } else {
        auto mafia = alives | view::filter([](auto p) { return p->team == "mafia"; });
        if (mafia.empty()) {
            if ((alives | view::filter([](auto p) { return p->team == "maniac"; })).empty()) {
                return "civilian";
            } else {
                if (std::ranges::distance(alives) >= 3) {
                    return "continue";
                } else {
                    return "maniac";
                }
            }
        } else {
            if ((alives | view::filter([](auto p) { return p->team == "maniac"; })).empty()) {
                auto alives_num = std::ranges::distance(alives);
                auto mafia_num = std::ranges::distance(mafia);
                if (alives_num <= mafia_num * 2) {
                    return "mafia";
                } else {
                    return "continue";
                }
            } else {
                return "continue";
            }
        }
    }
}

template<PlayerConcept Player>
void Game<Player>::main_loop() {
    unsigned int day_number = 0;
    std::string cur_status = "";
    while (true) {
        logger = new Logger{"day_" + std::to_string(day_number) + ".log"};
        logger->log(Loglevel::INFO, "--- DAY " + std::to_string(day_number) + " ---");
        day_vote();
        reelection_mafia_boss();
        cur_status = game_status();
        if (cur_status != "continue") {
            delete logger;
            break;
        }
        night_act();
        reelection_mafia_boss();
        cur_status = game_status();
        if (cur_status != "continue") {
            delete logger;
            break;
        }
        day_number++;
        delete logger;
    }
    logger = new Logger{"result.log"};
    if (cur_status == "draw") {
        logger->log(Loglevel::INFO, "DRAW!");
        logger->log(Loglevel::INFO, "Alives: ---");
        delete logger;
        return;
    }
    if (cur_status == "mafia") {
        logger->log(Loglevel::INFO, "MAFIA WIN");
    } else if (cur_status == "maniac") {
        logger->log(Loglevel::INFO, "MANIAC WINS");
    } else if (cur_status == "civilian") {
        logger->log(Loglevel::INFO, "CIVILIANS WIN");
    }
    logger->log(Loglevel::INFO, "Alives:");
    for (const auto& player : players) {
        if (player->alive) {
            logger->log(Loglevel::INFO, TPrettyPrinter().f("Player ").f(player->id).f(" - ").f(player->role).Str());
        }
    }
    delete logger;
}

template<PlayerConcept Player>
void Game<Player>::day_vote() {
    auto alives = players | view::filter([](auto p) { return p->alive; });
    auto alives_ids_rng = alives | view::transform([](auto p) { return p->id; });
    std::vector<size_t> alives_ids{alives_ids_rng.begin(), alives_ids_rng.end()};
    std::map<size_t, unsigned int> votes{};
    for (auto id : alives_ids) {
        votes[id] = 0;
    }

#ifndef DEBUG_RANDOM
    std::vector<std::future<void>> futures {};
    for (const auto& player : alives) {
        futures.push_back(
            std::async(std::launch::async, [&alives_ids, &player, &votes, this]() {
                size_t value = 0;
                player->vote(alives_ids, value);
                votes[value]++;
                logger->log(Loglevel::INFO,
                        TPrettyPrinter().f("Player ").f(player->id).f(" voted for player ").f(value).Str());
            })
        );
    }
    for (auto& future : futures) {
        future.get();
    }
#else
    std::vector<Shared_pointer<Player>> sh_alives{alives.begin(), alives.end()};
    simple_shuffle(sh_alives);
    for (const auto& player : sh_alives) {
        size_t value = 0;
        player->vote(alives_ids, value);
        votes[value]++;
        logger->log(Loglevel::INFO,
                TPrettyPrinter().f("Player ").f(player->id).f(" voted for player ").f(value).Str());
    }
#endif
    auto key_val = std::max_element(votes.begin(), votes.end(),
            [](const std::pair<int, int>& p1, const std::pair<int, int>& p2) {
                return p1.second < p2.second;
            });
    players[key_val->first]->alive = false;
    logger->log(Loglevel::INFO,
            TPrettyPrinter().f("Player ").f(key_val->first).f(" was executed by order of the city.").Str());
}

template<PlayerConcept Player>
void Game<Player>::night_act() {
    auto alives = players | view::filter([](auto p) { return p->alive; });
    auto alives_ids_rng = alives | view::transform([](auto p) { return p->id; });
    std::vector<size_t> alives_ids{alives_ids_rng.begin(), alives_ids_rng.end()};
    NightActions night_actions{players_num};
    night_actions.reset();

#ifndef DEBUG_RANDOM
    std::vector<std::future<void>> futures {};
    for (const auto& player : alives) {
        futures.push_back(
            std::async(std::launch::async, [&alives_ids, &player, &night_actions, this]() {
                player->act(alives_ids, night_actions, players);
            })
        );
    }
    for (auto& future : futures) {
        future.get();
    }
#else
    for (const auto& player : alives) {
        player->act(alives_ids, night_actions, players);
    }
#endif

    for (size_t i = 0; i < night_actions.killers[bull_id].size(); i++) {
        auto killer_id = night_actions.killers[bull_id][i];
        if (players[killer_id]->role == "maniac") {
            night_actions.killers[bull_id].erase(night_actions.killers[bull_id].begin() + i);
            break;
        }
    }
    if (night_actions.commissar_action) {
        logger->log(Loglevel::INFO, TPrettyPrinter().f("Commissar checked player ").f(night_actions.commissar_choice).f(
                    ". He was a ").f(players[night_actions.commissar_choice]->role).Str());
    }
    if (night_actions.doctors_action) {
        logger->log(Loglevel::INFO, TPrettyPrinter().f("Doctor healed player ").f(night_actions.doctors_choice).Str());
        night_actions.killers[night_actions.doctors_choice].clear();
    }
    if (night_actions.journalist_action) {
        logger->log(Loglevel::INFO, TPrettyPrinter().f("Journalist checked players ").f(
                    night_actions.journalist_choice.first).f(" and ").f(
                    night_actions.journalist_choice.second).Str());
    }
    if (night_actions.samurai_action) {
        logger->log(Loglevel::INFO, TPrettyPrinter().f("Samurai protected player ").f(night_actions.samurai_choice).Str());
        auto& killers_list = night_actions.killers[night_actions.samurai_choice];
        if (!killers_list.empty()) {
            simple_shuffle(killers_list);
            night_actions.killers[killers_list[0]].push_back(samurai_id);
            night_actions.killers[samurai_id].push_back(samurai_id);
            night_actions.killers[night_actions.samurai_choice].clear();
        }
    }

    for (size_t i = 0; i < players_num; i++) {
        if (!night_actions.killers[i].empty()) {
            auto log_message = TPrettyPrinter().f("Player ").f(i).f(" was killed by ").Str();
            for (size_t j = 0; j < night_actions.killers[i].size(); j++) {
                log_message += players[night_actions.killers[i][j]]->role;
                log_message += (j == night_actions.killers[i].size() - 1) ? "" : ", ";
            }
            players[i]->alive = false;
            logger->log(Loglevel::INFO, log_message);
        }
    }
}

template class Game<Player>;