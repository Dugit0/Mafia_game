#include "players.hpp"

#include <algorithm>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

#include "night_actions.hpp"
#include "../core/shared_pointer.hpp"
#include "../core/task.hpp"

Task Player::vote(std::vector<size_t> alive_ids, size_t& value) {
    if (is_real_player) {
        vote_player(alive_ids, value);
        co_return;
    } else {
        vote_ai(alive_ids, value);
        co_return;
    }
}

Task Player::act(std::vector<size_t> alive_ids,
                 NightActions& night_actions,
                 std::vector<Shared_pointer<Player>> players) {
    if (is_real_player) {
        act_player(alive_ids, night_actions, players);
        co_return;
    } else {
        act_ai(alive_ids, night_actions, players);
        co_return;
    }
}

void Player::vote_player(std::vector<size_t>& alive_ids, size_t& value) {
    std::cout << "Voting! Choose which candidate to vote for from the following:" << std::endl;
    for (auto i : alive_ids) {
        std::cout << i << " ";
    }
    std::cout << std::endl;
    size_t res;
    std::cin >> res;
    value = res;
}

Civilian::Civilian(size_t id_p) : Player(id_p) {
    team = "civilian";
    role = "civilian";
}

void Civilian::vote_ai(std::vector<size_t>& alive_ids, size_t& value) {
    simple_shuffle(alive_ids);
    for (size_t i = 0; i < alive_ids.size(); i++) {
        if (alive_ids[i] != id) {
            value = alive_ids[i];
            return;
        }
    }
    value = 0;
}

void Civilian::act_ai(std::vector<size_t>&, NightActions&, std::vector<Shared_pointer<Player>>) {}

void Civilian::act_player(std::vector<size_t>&, NightActions&, std::vector<Shared_pointer<Player>>) {}

Commissar::Commissar(size_t id_p) : Civilian(id_p) {
    already_checked = {id};
    known_civilian = {id};
    role = "commissar";
}

void Commissar::vote_ai(std::vector<size_t>& alive_ids, size_t& value) {
    simple_shuffle(alive_ids);
    for (size_t i = 0; i < known_mafia.size(); i++) {
        if (std::find(alive_ids.begin(), alive_ids.end(), known_mafia[i]) != alive_ids.end()) {
            value = known_mafia[i];
            return;
        }
    }
    Civilian::vote_ai(alive_ids, value);
}

void Commissar::act_ai(std::vector<size_t>& alive_ids,
                       NightActions& night_actions,
                       std::vector<Shared_pointer<Player>> players) {
    for (size_t i = 0; i < known_mafia.size(); i++) {
        if (std::find(alive_ids.begin(), alive_ids.end(), known_mafia[i]) != alive_ids.end()) {
            night_actions.killers[known_mafia[i]].push_back(id);
            return;
        }
    }
    auto max_id = *std::max_element(alive_ids.begin(), alive_ids.end());
    for (size_t i = 0; i <= max_id; i++) {
        if (std::find(already_checked.begin(), already_checked.end(), i) == already_checked.end()) {
            already_checked.push_back(i);
            if (players[i]->team == "mafia") {
                known_mafia.push_back(i);
            } else {
                known_civilian.push_back(i);
            }
            night_actions.commissar_action = true;
            night_actions.commissar_choice = i;
            return;
        }
    }
}

void Commissar::act_player(std::vector<size_t>& alive_ids,
                           NightActions& night_actions,
                           std::vector<Shared_pointer<Player>> players) {
    while (true) {
        std::cout << "Choose an action: shoot (s) or check (c)." << std::endl;
        std::string choice;
        std::cin >> choice;
        std::cout << "Choose one of:" << std::endl;
        for (auto i : alive_ids) {
            std::cout << i << " ";
        }
        std::cout << std::endl;
        size_t shoot_check;
        std::cin >> shoot_check;
        if (choice == "shoot" || choice == "s") {
            night_actions.killers[shoot_check].push_back(id);
            return;
        } else if (choice == "check" || choice == "c") {
            std::cout << "Player " << shoot_check << " is "
                      << ((players[shoot_check]->team == "mafia") ? "mafia" : "not mafia") << std::endl;
            night_actions.commissar_action = true;
            night_actions.commissar_choice = shoot_check;
            return;
        } else {
            std::cout << "Incorrect action!" << std::endl;
        }
    }
}

Doctor::Doctor(size_t id_p) : Civilian(id_p) {
    role = "doctor";
    last_heal = std::numeric_limits<size_t>::max();
}

void Doctor::act_ai(std::vector<size_t>& alive_ids,
                    NightActions& night_actions,
                    std::vector<Shared_pointer<Player>>) {
    simple_shuffle(alive_ids);
    for (size_t i = 0; i < alive_ids.size(); i++) {
        if (alive_ids[i] != last_heal) {
            night_actions.doctors_action = true;
            night_actions.doctors_choice = alive_ids[i];
            last_heal = alive_ids[i];
            return;
        }
    }
}

void Doctor::act_player(std::vector<size_t>& alive_ids,
                        NightActions& night_actions,
                        std::vector<Shared_pointer<Player>>) {
    std::cout << "Who do you want to heal?" << std::endl
              << "Choose one of:" << std::endl;
    for (auto i : alive_ids) {
        std::cout << i << " ";
    }
    std::cout << std::endl;
    std::cout << "But it shouldn't be the same player you healed last time." << std::endl;
    while (true) {
        size_t choice;
        std::cin >> choice;
        if (last_heal == choice) {
            std::cout << "You already healed this player last time." << std::endl;
            continue;
        } else {
            night_actions.doctors_action = true;
            night_actions.doctors_choice = choice;
            last_heal = choice;
            return;
        }
    }
}

Journalist::Journalist(size_t id_p) : Civilian(id_p) {
    role = "journalist";
}

void Journalist::act_ai(std::vector<size_t>& alive_ids,
                        NightActions& night_actions,
                        std::vector<Shared_pointer<Player>>) {
    simple_shuffle(alive_ids);
    for (size_t i = 0; i < alive_ids.size() - 1; i++) {
        for (size_t j = i + 1; j < alive_ids.size(); j++) {
            if (i != id && j != id) {
                night_actions.journalist_action = true;
                night_actions.journalist_choice = {i, j};
            }
        }
    }
}

void Journalist::act_player(std::vector<size_t>& alive_ids,
                            NightActions& night_actions,
                            std::vector<Shared_pointer<Player>> players) {
    std::cout << "Choose two of:" << std::endl;
    for (auto i : alive_ids) {
        std::cout << i << " ";
    }
    std::cout << std::endl;
    std::cout << "Who do you want to check?" << std::endl
              << "But it shouldn't be you." << std::endl;
    while (true) {
        size_t i, j;
        std::cin >> i >> j;
        if (i != id && j != id) {
            if (players[i]->team == players[j]->team) {
                std::cout << "These players are from the same team" << std::endl;
            } else {
                std::cout << "These players are from different teams" << std::endl;
            }
            night_actions.journalist_action = true;
            night_actions.journalist_choice = {i, j};
            return;
        } else {
            std::cout << "It shouldn't be you!" << std::endl;
            continue;
        }
    }
}

Samurai::Samurai(size_t id_p) : Civilian(id_p) {
    role = "samurai";
}

void Samurai::act_ai(std::vector<size_t>& alive_ids,
                     NightActions& night_actions,
                     std::vector<Shared_pointer<Player>>) {
    simple_shuffle(alive_ids);
    for (size_t i = 0; i < alive_ids.size(); i++) {
        night_actions.samurai_action = true;
        night_actions.samurai_choice = i;
    }
}

void Samurai::act_player(std::vector<size_t>& alive_ids,
                         NightActions& night_actions,
                         std::vector<Shared_pointer<Player>>) {
    std::cout << "Who do you want to protect?" << std::endl
              << "Choose one of:" << std::endl;
    for (auto i : alive_ids) {
        std::cout << i << " ";
    }
    std::cout << std::endl;
    size_t choice;
    std::cin >> choice;
    night_actions.samurai_action = true;
    night_actions.samurai_choice = choice;
}

Mafia::Mafia(size_t id_p) : Player(id_p) {
    team = "mafia";
    role = "mafia";
}

void Mafia::vote_ai(std::vector<size_t>& alive_ids, size_t& value) {
    simple_shuffle(alive_ids);
    for (size_t i = 0; i < alive_ids.size(); i++) {
        if (std::find(known_mafia.begin(), known_mafia.end(), alive_ids[i]) == known_mafia.end()) {
            value = alive_ids[i];
            return;
        }
    }
    value = 0;
}

void Mafia::act_ai(std::vector<size_t>& alive_ids,
                   NightActions& night_actions,
                   std::vector<Shared_pointer<Player>>) {
    if (is_boss) {
        simple_shuffle(alive_ids);
        for (size_t i = 0; i < alive_ids.size(); i++) {
            if (std::find(known_mafia.begin(), known_mafia.end(), alive_ids[i]) == known_mafia.end()) {
                night_actions.killers[alive_ids[i]].push_back(id);
                return;
            }
        }
    }
}

void Mafia::act_player(std::vector<size_t>& alive_ids,
                       NightActions& night_actions,
                       std::vector<Shared_pointer<Player>>) {
    std::cout << "Mafia:" << std::endl;
    for (auto i : known_mafia) {
        std::cout << i << " ";
    }
    std::cout << std::endl;
    if (is_boss) {
        std::cout << "You are a mafia boss. Who will the mafia kill on your orders?" << std::endl
                  << "Choose one of:" << std::endl;
        for (auto i : alive_ids) {
            std::cout << i << " ";
        }
        std::cout << std::endl;
        size_t choice;
        std::cin >> choice;
        night_actions.killers[choice].push_back(id);
    } else {
        std::cout << "You are not a mafia boss. Tonight you will not decide who the mafia will kill."
                  << std::endl;
    }
}

Bull::Bull(size_t id_p) : Mafia(id_p) {
    role = "bull";
}

Maniac::Maniac(size_t id_p) : Player(id_p) {
    team = "maniac";
    role = "maniac";
}

void Maniac::vote_ai(std::vector<size_t>& alive_ids, size_t& value) {
    simple_shuffle(alive_ids);
    for (size_t i = 0; i < alive_ids.size(); i++) {
        if (alive_ids[i] != id) {
            value = alive_ids[i];
            return;
        }
    }
    value = 0;
}

void Maniac::act_ai(std::vector<size_t>& alive_ids,
                    NightActions& night_actions,
                    std::vector<Shared_pointer<Player>>) {
    simple_shuffle(alive_ids);
    for (size_t i = 0; i < alive_ids.size(); i++) {
        if (alive_ids[i] != id) {
            night_actions.killers[alive_ids[i]].push_back(id);
            return;
        }
    }
}

void Maniac::act_player(std::vector<size_t>& alive_ids,
                        NightActions& night_actions,
                        std::vector<Shared_pointer<Player>>) {
    std::cout << "Choose one of:" << std::endl;
    for (auto i : alive_ids) {
        std::cout << i << " ";
    }
    std::cout << std::endl;
    size_t choice;
    std::cin >> choice;
    night_actions.killers[choice].push_back(id);
}