#include "../include/engine.hpp"
#include <iostream>
#include <sstream>
#include <string>

void GameController::select_game_mode() {
    std::string option;
    std::cin >> option;
    int game_mode = 0;

    try {
        game_mode = std::stoi(option);
    } catch (...) {
        game_mode = 0;
    }

    if (game_mode == 1) {
        game_mode_ = GameMode::HUMAN_PLAYER;
        return;
    }
    if (game_mode == 2) {
        game_mode_ = GameMode::AI;
        return;
    }

    std::cout << "Opção inválida.\n";
    game_mode_ = GameMode::UNDEFINED;
}

void GameController::select_game_difficulty() {
    std::string option;
    std::cin >> option;
    int game_difficulty = 0;

    try {
        game_difficulty = std::stoi(option);
    } catch (...) {
        game_difficulty = 0;
    }

    if (game_difficulty == 1) {
        game_difficulty_ = GameDifficulty::EASY;
        field_ = Field(GameDifficulty::EASY);
        first_move_done_ = false;
        return;
    }
    if (game_difficulty == 2) {
        game_difficulty_ = GameDifficulty::MEDIUM;
        field_ = Field(GameDifficulty::MEDIUM);
        first_move_done_ = false;
        return;
    }
    if (game_difficulty == 3) {
        game_difficulty_ = GameDifficulty::HARD;
        field_ = Field(GameDifficulty::HARD);
        first_move_done_ = false;
        return;
    }

    std::cout << "Opção inválida.\n";
    game_difficulty_ = GameDifficulty::UNDEFINED;
}

void GameController::select_ai_mode() {
    std::string option;
    std::cin >> option;
    int mode = 0;

    try {
        mode = std::stoi(option);
    } catch (...) {
        mode = 0;
    }

    if (mode == 1) {
        ai_mode_ = AIMode::SINGLE_MATCH;
        return;
    }
    if (mode == 2) {
        ai_mode_ = AIMode::BATCH_SIMULATION;
        return;
    }

    std::cout << "Opção inválida.\n";
    ai_mode_ = AIMode::UNDEFINED;
}

void GameController::select_batch_games_count() {
    std::string input;
    std::cin >> input;
    int count = 0;

    try {
        count = std::stoi(input);
    } catch (...) {
        count = 0;
    }

    if (count > 0 && count <= Interface::MAX_BATCH_GAMES) {
        batch_games_ = count;
        return;
    }

    std::cout << "Quantidade inválida. Informe um número entre 1 e "
              << Interface::MAX_BATCH_GAMES << ".\n";
    batch_games_ = 0;
}

void GameController::pre_game_configs(const Interface& interface) {
    interface_ = interface;
    game_status_ = GameStatus::NOT_STARTED;
    ai_mode_ = AIMode::UNDEFINED;
    batch_games_ = 0;
    first_move_done_ = false;
    last_ai_move_.clear();

    interface_.print_welcome_screen();
    while (game_mode_ == GameMode::UNDEFINED) {
        select_game_mode();
    }

    interface_.print_difficulty_selection();
    while (game_difficulty_ == GameDifficulty::UNDEFINED) {
        select_game_difficulty();
    }

    if (game_mode_ == GameMode::AI) {
        interface_.print_ai_mode_selection();
        while (ai_mode_ == AIMode::UNDEFINED) {
            select_ai_mode();
        }

        if (ai_mode_ == AIMode::BATCH_SIMULATION) {
            while (batch_games_ <= 0) {
                interface_.print_batch_count_prompt();
                select_batch_games_count();
            }
        }
    }

    std::cin.ignore(10000, '\n');

    if (game_mode_ == GameMode::HUMAN_PLAYER) {
        std::cout << "\nBom jogo!\n";
        game_status_ = GameStatus::IN_PROGRESS;
    } else if (game_mode_ == GameMode::AI) {
        if (ai_mode_ == AIMode::SINGLE_MATCH) {
            std::cout << "\nIniciando simulação passo a passo da IA...\n";
            game_status_ = GameStatus::IN_PROGRESS;
        } else if (ai_mode_ == AIMode::BATCH_SIMULATION) {
            run_batch_simulation();
            game_status_ = GameStatus::QUIT;
        }
    }
}

PlayerCommand GameController::parse_command_line(const std::string& line) const {
    std::istringstream iss(line);
    std::string cmd;
    if (!(iss >> cmd)) {
        return {PlayerCommandType::NONE, 0, 0, ""};
    }

    if (cmd == "-q" || cmd == "--quit") {
        std::string extra;
        if (iss >> extra) {
            return {PlayerCommandType::INVALID, 0, 0, "Comando -q/--quit não recebe coordenadas."};
        }
        return {PlayerCommandType::QUIT, 0, 0, ""};
    }

    bool is_reveal = (cmd == "-r" || cmd == "--reveal");
    bool is_flag = (cmd == "-f" || cmd == "--flag");

    if (!is_reveal && !is_flag) {
        return {
            PlayerCommandType::INVALID,
            0,
            0,
            "Comando desconhecido. Use -r/--reveal <linha> <coluna>, -f/--flag <linha> <coluna> ou -q/--quit."
        };
    }

    int r = 0;
    int c = 0;
    std::string extra;
    if (!(iss >> r >> c) || (iss >> extra)) {
        return {
            PlayerCommandType::INVALID,
            0,
            0,
            "Formato inválido. Informe linha e coluna inteiras, ex.: -r 2 3"
        };
    }

    if (r < 0 || c < 0 ||
        r >= static_cast<int>(field_.get_rows()) ||
        c >= static_cast<int>(field_.get_columns())) {
        return {
            PlayerCommandType::INVALID,
            0,
            0,
            "Coordenada fora dos limites do tabuleiro."
        };
    }

    return {
        is_reveal ? PlayerCommandType::REVEAL : PlayerCommandType::TOGGLE_FLAG,
        static_cast<ushort>(r),
        static_cast<ushort>(c),
        ""
    };
}

PlayerCommand GameController::parse_ai_command_line(const std::string& line) const {
    std::istringstream iss(line);
    std::string cmd;
    if (!(iss >> cmd)) {
        return {PlayerCommandType::NONE, 0, 0, ""};
    }

    std::string extra;
    if (cmd == "-q" || cmd == "--quit") {
        if (iss >> extra) {
            return {PlayerCommandType::INVALID, 0, 0, "Comando -q/--quit não recebe argumentos."};
        }
        return {PlayerCommandType::QUIT, 0, 0, ""};
    }

    if (cmd == "-n" || cmd == "--next") {
        if (iss >> extra) {
            return {PlayerCommandType::INVALID, 0, 0, "Comando -n/--next não recebe argumentos."};
        }
        return {PlayerCommandType::AI_NEXT, 0, 0, ""};
    }

    return {
        PlayerCommandType::INVALID,
        0,
        0,
        "Comando inválido no modo IA. Use -n/--next para avançar ou -q/--quit para sair."
    };
}

bool GameController::is_running() const {
    return game_status_ == GameStatus::NOT_STARTED || game_status_ == GameStatus::IN_PROGRESS;
}

void GameController::process_event() {
    if (!is_running()) {
        pending_cmd_ = {PlayerCommandType::NONE, 0, 0, ""};
        return;
    }

    if (game_mode_ == GameMode::AI && ai_mode_ == AIMode::SINGLE_MATCH) {
        interface_.print_ai_command_prompt();
    } else {
        interface_.print_command_prompt();
    }

    std::string line;
    if (!std::getline(std::cin, line)) {
        pending_cmd_ = {PlayerCommandType::QUIT, 0, 0, ""};
        return;
    }

    if (game_mode_ == GameMode::AI && ai_mode_ == AIMode::SINGLE_MATCH) {
        pending_cmd_ = parse_ai_command_line(line);
    } else {
        pending_cmd_ = parse_command_line(line);
    }
}

void GameController::apply_ai_decision(const AIDecision& decision, bool silent) {
    if (decision.type == AIActionType::NONE) {
        game_status_ = GameStatus::QUIT;
        return;
    }

    std::string action_label = (decision.type == AIActionType::TOGGLE_FLAG)
        ? "Bandeira em ("
        : "Revelar (";
    action_label += std::to_string(decision.row) + ", " + std::to_string(decision.col) + ")";
    if (!decision.reason.empty()) {
        action_label += " — " + decision.reason;
    }
    if (!silent) {
        last_ai_move_ = action_label;
    }

    if (decision.type == AIActionType::TOGGLE_FLAG) {
        bool ok = field_.toggle_flag(decision.row, decision.col);
        if (!ok && !silent) {
            std::cout << "[Aviso] IA tentou alternar bandeira sem sucesso.\n";
        }
        return;
    }

    if (decision.type == AIActionType::REVEAL) {
        if (!first_move_done_) {
            field_.place_mines(decision.row, decision.col, true);
            first_move_done_ = true;
        }

        RevealResult res = field_.reveal_cell(decision.row, decision.col);
        if (res == RevealResult::HIT_MINE) {
            game_status_ = GameStatus::LOST;
        } else if (res == RevealResult::SAFE) {
            game_status_ = GameStatus::IN_PROGRESS;
            if (field_.all_safe_cells_revealed()) {
                game_status_ = GameStatus::WON;
            }
        }
    }
}

void GameController::update() {
    if (!is_running() || pending_cmd_.type == PlayerCommandType::NONE) {
        return;
    }

    if (pending_cmd_.type == PlayerCommandType::INVALID) {
        std::cout << "[Aviso] " << pending_cmd_.message << "\n";
        pending_cmd_ = {};
        return;
    }

    if (pending_cmd_.type == PlayerCommandType::QUIT) {
        game_status_ = GameStatus::QUIT;
        pending_cmd_ = {};
        return;
    }

    if (game_mode_ == GameMode::AI && ai_mode_ == AIMode::SINGLE_MATCH) {
        if (pending_cmd_.type == PlayerCommandType::AI_NEXT) {
            AIDecision decision = ai_.decide_move(field_, !first_move_done_);
            apply_ai_decision(decision, false);
        }
        pending_cmd_ = {};
        return;
    }

    if (pending_cmd_.type == PlayerCommandType::TOGGLE_FLAG) {
        bool ok = field_.toggle_flag(pending_cmd_.row, pending_cmd_.col);
        if (!ok) {
            std::cout << "[Aviso] Não é possível marcar/desmarcar bandeira nessa célula.\n";
        }
        pending_cmd_ = {};
        return;
    }

    if (pending_cmd_.type == PlayerCommandType::REVEAL) {
        if (!first_move_done_) {
            field_.place_mines(pending_cmd_.row, pending_cmd_.col, true);
            first_move_done_ = true;
        }

        RevealResult res = field_.reveal_cell(pending_cmd_.row, pending_cmd_.col);
        if (res == RevealResult::FLAGGED) {
            std::cout << "[Aviso] Célula com bandeira. Remova a bandeira (-f) antes de revelar.\n";
        } else if (res == RevealResult::ALREADY_REVEALED) {
            std::cout << "[Aviso] Essa célula já está revelada.\n";
        } else if (res == RevealResult::HIT_MINE) {
            game_status_ = GameStatus::LOST;
        } else if (res == RevealResult::SAFE) {
            game_status_ = GameStatus::IN_PROGRESS;
            if (field_.all_safe_cells_revealed()) {
                game_status_ = GameStatus::WON;
            }
        }
    }

    pending_cmd_ = {};
}

void GameController::run_batch_simulation() {
    int wins = 0;
    int losses = 0;

    for (int i = 0; i < batch_games_; ++i) {
        field_ = Field(game_difficulty_);
        first_move_done_ = false;
        game_status_ = GameStatus::IN_PROGRESS;

        while (game_status_ == GameStatus::IN_PROGRESS) {
            AIDecision decision = ai_.decide_move(field_, !first_move_done_);
            apply_ai_decision(decision, true);
        }

        if (game_status_ == GameStatus::WON) {
            ++wins;
        } else if (game_status_ == GameStatus::LOST) {
            ++losses;
        }
    }

    interface_.print_batch_summary(batch_games_, wins, losses);
}

void GameController::render() const {
    if (game_mode_ == GameMode::AI && ai_mode_ == AIMode::BATCH_SIMULATION) {
        return;
    }
    interface_.print_board(field_, game_status_, last_ai_move_);
}