#include "../include/interface.hpp"
#include "../include/engine.hpp"
#include <iomanip>
#include <iostream>

void Interface::print_welcome_screen() const {
    std::cout << "Bem-vindo(a) ao Campo Minado com IA.\n\n"
              << "No campo minado, o objetivo é revelar todas as casas sem mina no campo sem selecionar uma casa com mina.\n"
              << "Quem vai jogar?\n"
              << "  (1) - Você\n"
              << "  (2) - IA\n";
}

void Interface::print_difficulty_selection() const {
    std::cout << "\nSelecione a dificuldade do jogo.\n"
              << "  (1) - Fácil: campo 9x9 com 10 minas.\n"
              << "  (2) - Intermediário: campo 16x16 com 40 minas.\n"
              << "  (3) - Difícil: campo 16x30 com 99 minas.\n";
}

void Interface::print_ai_mode_selection() const {
    std::cout << "\nComo você quer observar a IA?\n"
              << "  (1) - Simular uma partida passo a passo (exibe o campo e cada jogada).\n"
              << "  (2) - Simular várias partidas em lote (exibe apenas as estatísticas finais).\n";
}

void Interface::print_batch_count_prompt() const {
    std::cout << "\nQuantas partidas você deseja simular? (1 a " << MAX_BATCH_GAMES << "): ";
}

void Interface::print_batch_summary(int total_games, int wins, int losses) const {
    double win_rate = (total_games > 0)
        ? (static_cast<double>(wins) / static_cast<double>(total_games)) * 100.0
        : 0.0;

    std::cout << "\n--- Estatísticas da simulação em lote ---\n"
              << "Total de partidas: " << total_games << "\n"
              << "Vitórias:          " << wins << "\n"
              << "Derrotas:          " << losses << "\n"
              << "Taxa de vitória:   " << std::fixed << std::setprecision(2) << win_rate << "%\n";
}

void Interface::print_command_prompt() const {
    std::cout << "\nComandos:\n"
              << "  -r <linha> <coluna> ou --reveal <linha> <coluna> (revela uma casa)\n"
              << "  -f <linha> <coluna> ou --flag <linha> <coluna> (coloca uma bandeira)\n"
              << "  -q ou --quit para sair do jogo\n"
              << ": ";
}

void Interface::print_board(const Field& field, GameStatus status, const std::string& last_move_info) const {
    ushort rows = field.get_rows();
    ushort cols = field.get_columns();

    std::cout << "\n     ";
    for (ushort c = 0; c < cols; ++c) {
        std::cout << std::setw(3) << c;
    }
    std::cout << "\n";

    std::cout << "    +" << std::string(cols * 3 + 1, '-') << "+\n";

    for (ushort r = 0; r < rows; ++r) {
        std::cout << std::setw(2) << r << "  | ";
        for (ushort c = 0; c < cols; ++c) {
            const Cell& cell = field.get_cell(r, c);
            CellState state = cell.get_state();

            if (status == GameStatus::LOST && cell.is_mine()) {
                std::cout << "💣 ";
            } else if (state == CellState::FLAGGED) {
                std::cout << "🚩 ";
            } else if (state == CellState::HIDDEN) {
                std::cout << " # ";
            } else {
                ushort adj = cell.get_adjacent_mines();
                if (adj == 0) {
                    std::cout << "   ";
                } else {
                    std::cout << " " << adj << " ";
                }
            }
        }
        std::cout << "| " << std::setw(2) << r << "\n";
    }

    std::cout << "    +" << std::string(cols * 3 + 1, '-') << "+\n";

    std::cout << "     ";
    for (ushort c = 0; c < cols; ++c) {
        std::cout << std::setw(3) << c;
    }
    std::cout << "\n";

    if (!last_move_info.empty()) {
        std::cout << "\nÚltima jogada da IA: " << last_move_info << "\n";
    }

    if (status == GameStatus::WON) {
        std::cout << "\nParabéns! Você revelou todas as casas seguras e venceu!\n";
    } else if (status == GameStatus::LOST) {
        std::cout << "\nBoom! Você selecionou uma casa com mina. Fim de jogo.\n";
    } else if (status == GameStatus::QUIT) {
        std::cout << "\nJogo encerrado.\n";
    }
}

void Interface::print_ai_command_prompt() const {
    std::cout << "\nComandos (IA):\n"
              << "  -n ou --next (executa a próxima jogada da IA)\n"
              << "  -q ou --quit (encerra o jogo)\n"
              << ": ";
}