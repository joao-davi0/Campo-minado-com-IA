#include "../include/ai.hpp"
#include <algorithm>
#include <limits>
#include <vector>

namespace {

struct Constraint {
    ushort src_row{0};
    ushort src_col{0};
    int remaining_mines{0};
    std::vector<Position> hidden_cells{};
};

bool same_pos(Position a, Position b) {
    return a.row == b.row && a.col == b.col;
}

bool contains_pos(const std::vector<Position>& vec, Position p) {
    return std::any_of(vec.begin(), vec.end(), [&](Position item) {
        return same_pos(item, p);
    });
}

} // namespace

bool MinesweeperAI::in_bounds(int r, int c, const Field& field) const {
    return r >= 0 && r < static_cast<int>(field.get_rows()) &&
           c >= 0 && c < static_cast<int>(field.get_columns());
}

AIDecision MinesweeperAI::decide_move(const Field& field, bool first_move) const {
    ushort rows = field.get_rows();
    ushort cols = field.get_columns();

    if (first_move) {
        ushort center_r = static_cast<ushort>(rows / 2);
        ushort center_c = static_cast<ushort>(cols / 2);
        return {
            AIActionType::REVEAL,
            center_r,
            center_c,
            "Movimento inicial no centro do tabuleiro."
        };
    }

    std::vector<Constraint> constraints;

    // 1. Regras locais diretas sobre células reveladas com número > 0
    for (ushort r = 0; r < rows; ++r) {
        for (ushort c = 0; c < cols; ++c) {
            const Cell& cell = field.get_cell(r, c);
            if (cell.get_state() != CellState::REVEALED) {
                continue;
            }

            ushort adj = cell.get_adjacent_mines();
            if (adj == 0) {
                continue;
            }

            int flagged_count = 0;
            std::vector<Position> hidden_neighbors;

            for (int dr = -1; dr <= 1; ++dr) {
                for (int dc = -1; dc <= 1; ++dc) {
                    if (dr == 0 && dc == 0) continue;
                    int nr = static_cast<int>(r) + dr;
                    int nc = static_cast<int>(c) + dc;
                    if (!in_bounds(nr, nc, field)) continue;

                    CellState n_state = field.get_cell(static_cast<ushort>(nr), static_cast<ushort>(nc)).get_state();
                    if (n_state == CellState::FLAGGED) {
                        ++flagged_count;
                    } else if (n_state == CellState::HIDDEN) {
                        hidden_neighbors.push_back({static_cast<ushort>(nr), static_cast<ushort>(nc)});
                    }
                }
            }

            int hidden_count = static_cast<int>(hidden_neighbors.size());
            if (hidden_count == 0) {
                continue;
            }

            int remaining_mines = static_cast<int>(adj) - flagged_count;

            // Todas as células ocultas ao redor precisam ser minas
            if (hidden_count == remaining_mines) {
                Position target = hidden_neighbors.front();
                return {
                    AIActionType::TOGGLE_FLAG,
                    target.row,
                    target.col,
                    "Regra direta em (" + std::to_string(r) + ", " + std::to_string(c) +
                        "): ocultos restantes completam " + std::to_string(adj) + " mina(s)."
                };
            }

            // Todas as minas ao redor já foram marcadas; ocultos restantes são seguros
            if (remaining_mines == 0) {
                Position target = hidden_neighbors.front();
                return {
                    AIActionType::REVEAL,
                    target.row,
                    target.col,
                    "Regra direta em (" + std::to_string(r) + ", " + std::to_string(c) +
                        "): " + std::to_string(adj) + " bandeira(s) já marcam as minas; célula segura."
                };
            }

            constraints.push_back({r, c, remaining_mines, std::move(hidden_neighbors)});
        }
    }

    // 1.5. Dedução geral por diferença entre quaisquer duas restrições sobrepostas
    for (size_t i = 0; i < constraints.size(); ++i) {
        for (size_t j = 0; j < constraints.size(); ++j) {
            if (i == j) continue;

            const Constraint& a = constraints[i];
            const Constraint& b = constraints[j];

            std::vector<Position> only_in_a;
            std::vector<Position> only_in_b;
            bool has_overlap = false;

            for (Position p : a.hidden_cells) {
                if (contains_pos(b.hidden_cells, p)) {
                    has_overlap = true;
                } else {
                    only_in_a.push_back(p);
                }
            }

            if (!has_overlap) {
                continue;
            }

            for (Position p : b.hidden_cells) {
                if (!contains_pos(a.hidden_cells, p)) {
                    only_in_b.push_back(p);
                }
            }

            int diff_mines = b.remaining_mines - a.remaining_mines;

            // Caso 1: b \ a precisa estar todo cheio de minas (e a \ b fica todo seguro)
            if (!only_in_b.empty() && diff_mines == static_cast<int>(only_in_b.size())) {
                Position target = only_in_b.front();
                return {
                    AIActionType::TOGGLE_FLAG,
                    target.row,
                    target.col,
                    "Dedução por sobreposição entre (" + std::to_string(a.src_row) + "," +
                        std::to_string(a.src_col) + ") e (" + std::to_string(b.src_row) + "," +
                        std::to_string(b.src_col) + "): mina deduzida."
                };
            }

            if (!only_in_a.empty() && diff_mines == static_cast<int>(only_in_b.size())) {
                Position target = only_in_a.front();
                return {
                    AIActionType::REVEAL,
                    target.row,
                    target.col,
                    "Dedução por sobreposição entre (" + std::to_string(a.src_row) + "," +
                        std::to_string(a.src_col) + ") e (" + std::to_string(b.src_row) + "," +
                        std::to_string(b.src_col) + "): célula segura."
                };
            }
        }
    }

    // 2. Sem dedução certa: escolhe célula HIDDEN de menor risco estimado
    int total_flags = 0;
    int total_hidden = 0;
    for (ushort r = 0; r < rows; ++r) {
        for (ushort c = 0; c < cols; ++c) {
            CellState st = field.get_cell(r, c).get_state();
            if (st == CellState::FLAGGED) ++total_flags;
            else if (st == CellState::HIDDEN) ++total_hidden;
        }
    }

    int remaining_mines = static_cast<int>(field.get_mine_count()) - total_flags;
    if (remaining_mines < 0) remaining_mines = 0;

    double base_risk = (total_hidden > 0)
        ? static_cast<double>(remaining_mines) / static_cast<double>(total_hidden)
        : 1.0;

    double best_risk = std::numeric_limits<double>::infinity();
    Position best_pos{0, 0};
    bool found_hidden = false;

    for (ushort r = 0; r < rows; ++r) {
        for (ushort c = 0; c < cols; ++c) {
            if (field.get_cell(r, c).get_state() != CellState::HIDDEN) {
                continue;
            }

            double risk = base_risk;
            int adj_constraints = 0;
            double max_local_risk = 0.0;

            for (int dr = -1; dr <= 1; ++dr) {
                for (int dc = -1; dc <= 1; ++dc) {
                    if (dr == 0 && dc == 0) continue;
                    int nr = static_cast<int>(r) + dr;
                    int nc = static_cast<int>(c) + dc;
                    if (!in_bounds(nr, nc, field)) continue;

                    const Cell& n_cell = field.get_cell(static_cast<ushort>(nr), static_cast<ushort>(nc));
                    if (n_cell.get_state() == CellState::REVEALED && n_cell.get_adjacent_mines() > 0) {
                        int n_flags = 0;
                        int n_hidden = 0;
                        for (int dr2 = -1; dr2 <= 1; ++dr2) {
                            for (int dc2 = -1; dc2 <= 1; ++dc2) {
                                if (dr2 == 0 && dc2 == 0) continue;
                                int r2 = nr + dr2;
                                int c2 = nc + dc2;
                                if (!in_bounds(r2, c2, field)) continue;
                                CellState st2 = field.get_cell(static_cast<ushort>(r2), static_cast<ushort>(c2)).get_state();
                                if (st2 == CellState::FLAGGED) ++n_flags;
                                else if (st2 == CellState::HIDDEN) ++n_hidden;
                            }
                        }

                        int needed = static_cast<int>(n_cell.get_adjacent_mines()) - n_flags;
                        if (n_hidden > 0 && needed >= 0) {
                            double local_p = static_cast<double>(needed) / static_cast<double>(n_hidden);
                            if (local_p > max_local_risk) max_local_risk = local_p;
                            ++adj_constraints;
                        }
                    }
                }
            }

            if (adj_constraints > 0) {
                risk = max_local_risk;
            }

            if (!found_hidden || risk < best_risk) {
                found_hidden = true;
                best_risk = risk;
                best_pos = {r, c};
            }
        }
    }

    if (found_hidden) {
        return {
            AIActionType::REVEAL,
            best_pos.row,
            best_pos.col,
            "Sem dedução certa: menor risco estimado (~" +
                std::to_string(static_cast<int>(best_risk * 100.0)) + "%)."
        };
    }

    return {AIActionType::NONE, 0, 0, "Nenhuma ação disponível."};
}