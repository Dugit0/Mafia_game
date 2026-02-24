#pragma once

#include <algorithm>
#include <cstddef>
#include <random>
#include <string>
#include <vector>

#include "night_actions.hpp"
#include "../core/shared_pointer.hpp"
#include "../core/task.hpp"

template<typename T>
void simple_shuffle(T& container) {
    std::mt19937 g(rand());
    std::shuffle(container.begin(), container.end(), g);
}

class Player {
public:
    Player(size_t id_p) : id(id_p) {
        alive = true;
        is_real_player = false;
        is_boss = false;
    };
    virtual ~Player() {};

    virtual Task vote(std::vector<size_t> alive_ids, size_t& value);
    virtual Task act(std::vector<size_t> alive_ids,
                     NightActions& night_actions,
                     std::vector<Shared_pointer<Player>> players);
    virtual void vote_ai(std::vector<size_t>& alive_ids, size_t& value) = 0;
    virtual void vote_player(std::vector<size_t>& alive_ids, size_t& value);
    virtual void act_ai(std::vector<size_t>& alive_ids,
                        NightActions& night_actions,
                        std::vector<Shared_pointer<Player>> players) = 0;
    virtual void act_player(std::vector<size_t>& alive_ids,
                            NightActions& night_actions,
                            std::vector<Shared_pointer<Player>> players) = 0;

    bool alive;
    bool is_real_player;
    bool is_boss;
    size_t id;
    std::vector<size_t> known_mafia{};
    std::string team;
    std::string role;
};

class Civilian : public Player {
public:
    Civilian(size_t id_p);
    virtual ~Civilian() {};

    virtual void vote_ai(std::vector<size_t>& alive_ids, size_t& value) override;
    virtual void act_ai(std::vector<size_t>& alive_ids,
                        NightActions& night_actions,
                        std::vector<Shared_pointer<Player>> players) override;
    virtual void act_player(std::vector<size_t>& alive_ids,
                            NightActions& night_actions,
                            std::vector<Shared_pointer<Player>> players) override;
};

class Commissar : public Civilian {
    std::vector<size_t> already_checked;
    std::vector<size_t> known_civilian;
public:
    Commissar(size_t id_p);
    virtual ~Commissar() {};

    virtual void vote_ai(std::vector<size_t>& alive_ids, size_t& value) override;
    virtual void act_ai(std::vector<size_t>& alive_ids,
                        NightActions& night_actions,
                        std::vector<Shared_pointer<Player>> players) override;
    virtual void act_player(std::vector<size_t>& alive_ids,
                            NightActions& night_actions,
                            std::vector<Shared_pointer<Player>> players) override;
};

class Doctor : public Civilian {
    size_t last_heal;
public:
    Doctor(size_t id_p);
    virtual ~Doctor() {}

    virtual void act_ai(std::vector<size_t>& alive_ids,
                        NightActions& night_actions,
                        std::vector<Shared_pointer<Player>> players) override;
    virtual void act_player(std::vector<size_t>& alive_ids,
                            NightActions& night_actions,
                            std::vector<Shared_pointer<Player>> players) override;
};

class Journalist : public Civilian {
public:
    Journalist(size_t id_p);
    virtual ~Journalist() {}

    virtual void act_ai(std::vector<size_t>& alive_ids,
                        NightActions& night_actions,
                        std::vector<Shared_pointer<Player>> players) override;
    virtual void act_player(std::vector<size_t>& alive_ids,
                            NightActions& night_actions,
                            std::vector<Shared_pointer<Player>> players) override;
};

class Samurai : public Civilian {
public:
    Samurai(size_t id_p);
    virtual ~Samurai() {}

    virtual void act_ai(std::vector<size_t>& alive_ids,
                        NightActions& night_actions,
                        std::vector<Shared_pointer<Player>> players) override;
    virtual void act_player(std::vector<size_t>& alive_ids,
                            NightActions& night_actions,
                            std::vector<Shared_pointer<Player>> players) override;
};

class Mafia : public Player {
public:
    Mafia(size_t id_p);
    virtual ~Mafia() {}

    virtual void vote_ai(std::vector<size_t>& alive_ids, size_t& value) override;
    virtual void act_ai(std::vector<size_t>& alive_ids,
                        NightActions& night_actions,
                        std::vector<Shared_pointer<Player>> players) override;
    virtual void act_player(std::vector<size_t>& alive_ids,
                            NightActions& night_actions,
                            std::vector<Shared_pointer<Player>> players) override;
};

class Bull : public Mafia {
public:
    Bull(size_t id_p);
    virtual ~Bull() {}
};

class Maniac : public Player {
public:
    Maniac(size_t id_p);
    virtual ~Maniac() {};

    virtual void vote_ai(std::vector<size_t>& alive_ids, size_t& value) override;
    virtual void act_ai(std::vector<size_t>& alive_ids,
                        NightActions& night_actions,
                        std::vector<Shared_pointer<Player>> players) override;
    virtual void act_player(std::vector<size_t>& alive_ids,
                            NightActions& night_actions,
                            std::vector<Shared_pointer<Player>> players) override;
};