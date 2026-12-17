#ifndef ENGINE_HPP
#define ENGINE_HPP

#include "ai.hpp"
#include "field.hpp"
#include "interface.hpp"
#include <string>

enum class GameStatus {
    NOT_STARTED = 0,
    IN_PROGRESS,
    WON,
    LOST,
    QUIT,
};

enum class GameMode {
    HUMAN_PLAYER = 0,
    AI,
    UNDEFINED,
};

enum class AIMode {
    SINGLE_MATCH = 0,
    BATCH_SIMULATION,
    UNDEFINED,
};

enum class PlayerCommandType {
    NONE = 0,
    INVALID,
    REVEAL,
    TOGGLE_FLAG,
    AI_NEXT,
    QUIT,
};

struct PlayerCommand {
    PlayerCommandType type{PlayerCommandType::NONE};
    ushort row{0};
    ushort col{0};
    std::string message{};
};

class GameController {
private:
    GameDifficulty game_difficulty_ = GameDifficulty::UNDEFINED;
    GameMode game_mode_ = GameMode::UNDEFINED;
    AIMode ai_mode_ = AIMode::UNDEFINED;
    GameStatus game_status_ = GameStatus::NOT_STARTED;
    Field field_;
    Interface interface_;
    MinesweeperAI ai_;
    PlayerCommand pending_cmd_{};
    int batch_games_{0};
    bool first_move_done_{false};
    std::string last_ai_move_{};

    PlayerCommand parse_command_line(const std::string& line) const;
    PlayerCommand parse_ai_command_line(const std::string& line) const;
    void apply_ai_decision(const AIDecision& decision, bool silent);
    void run_batch_simulation();

public:
    void select_game_difficulty();
    void select_game_mode();
    void select_ai_mode();
    void select_batch_games_count();
    void pre_game_configs(const Interface& interface);

    bool is_running() const;
    void process_event();
    void update();
    void render() const;
};

#endif