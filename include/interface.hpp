#ifndef INTERFACE_HPP
#define INTERFACE_HPP

#include "field.hpp"
#include <string>

enum class GameStatus;

class Interface {
public:
    static constexpr int MAX_BATCH_GAMES = 500;

    void print_welcome_screen() const;
    void print_difficulty_selection() const;
    void print_ai_mode_selection() const;
    void print_batch_count_prompt() const;
    void print_batch_summary(int total_games, int wins, int losses) const;
    void print_command_prompt() const;
    void print_ai_command_prompt() const;
    void print_board(const Field& field, GameStatus status, const std::string& last_move_info = "") const;
};

#endif