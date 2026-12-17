#include "../include/field.hpp"
#include <algorithm>
#include <queue>
#include <random>
#include <utility>

void Field::apply_difficulty(GameDifficulty game_difficulty) {
    if (game_difficulty == GameDifficulty::EASY) {
        field_config_ = {9, 9, 10};
    } else if (game_difficulty == GameDifficulty::MEDIUM) {
        field_config_ = {16, 16, 40};
    } else if (game_difficulty == GameDifficulty::HARD) {
        field_config_ = {16, 30, 99};
    } else {
        field_config_ = {0, 0, 0};
    }
}

void Field::init_grid() {
    cells_.assign(field_config_.n_rows, std::vector<Cell>(field_config_.n_columns));
    for (ushort r = 0; r < field_config_.n_rows; ++r) {
        for (ushort c = 0; c < field_config_.n_columns; ++c) {
            cells_[r][c].set_position(r, c);
            cells_[r][c].set_state(CellState::HIDDEN);
            cells_[r][c].set_mine(false);
            cells_[r][c].set_adjacent_mines(0);
        }
    }
}

Field::Field(GameDifficulty game_difficulty) {
    apply_difficulty(game_difficulty);
    init_grid();
}

void Field::reset() {
    init_grid();
}

bool Field::in_bounds(int row, int col) const {
    return row >= 0 && row < static_cast<int>(field_config_.n_rows) &&
           col >= 0 && col < static_cast<int>(field_config_.n_columns);
}

void Field::place_mines(ushort safe_row, ushort safe_col, bool safe_neighbors) {
    init_grid();

    std::vector<Position> candidates;
    candidates.reserve(static_cast<size_t>(field_config_.n_rows) * field_config_.n_columns);

    for (ushort r = 0; r < field_config_.n_rows; ++r) {
        for (ushort c = 0; c < field_config_.n_columns; ++c) {
            int dr = std::abs(static_cast<int>(r) - static_cast<int>(safe_row));
            int dc = std::abs(static_cast<int>(c) - static_cast<int>(safe_col));

            bool is_protected = safe_neighbors ? (dr <= 1 && dc <= 1) : (dr == 0 && dc == 0);
            if (!is_protected) {
                candidates.push_back({r, c});
            }
        }
    }

    static std::mt19937 rng(std::random_device{}());
    std::shuffle(candidates.begin(), candidates.end(), rng);

    ushort mines_to_place = std::min<ushort>(
        field_config_.n_mines,
        static_cast<ushort>(candidates.size())
    );

    for (ushort i = 0; i < mines_to_place; ++i) {
        Position p = candidates[i];
        cells_[p.row][p.col].set_mine(true);
    }

    compute_adjacent_mines();
}

void Field::compute_adjacent_mines() {
    for (ushort r = 0; r < field_config_.n_rows; ++r) {
        for (ushort c = 0; c < field_config_.n_columns; ++c) {
            if (cells_[r][c].is_mine()) {
                cells_[r][c].set_adjacent_mines(0);
                continue;
            }

            ushort count = 0;
            for (int dr = -1; dr <= 1; ++dr) {
                for (int dc = -1; dc <= 1; ++dc) {
                    if (dr == 0 && dc == 0) continue;
                    int nr = static_cast<int>(r) + dr;
                    int nc = static_cast<int>(c) + dc;
                    if (in_bounds(nr, nc) && cells_[nr][nc].is_mine()) {
                        ++count;
                    }
                }
            }
            cells_[r][c].set_adjacent_mines(count);
        }
    }
}

void Field::reveal_zero_area(ushort start_row, ushort start_col) {
    std::queue<Position> fila;
    fila.push({start_row, start_col});

    while (!fila.empty()) {
        Position curr = fila.front();
        fila.pop();

        for (int dr = -1; dr <= 1; ++dr) {
            for (int dc = -1; dc <= 1; ++dc) {
                if (dr == 0 && dc == 0) continue;

                int nr = static_cast<int>(curr.row) + dr;
                int nc = static_cast<int>(curr.col) + dc;
                if (!in_bounds(nr, nc)) continue;

                Cell& neighbor = cells_[nr][nc];
                if (neighbor.get_state() != CellState::HIDDEN || neighbor.is_mine()) {
                    continue;
                }

                neighbor.set_state(CellState::REVEALED);
                if (neighbor.get_adjacent_mines() == 0) {
                    neighbor.set_position(static_cast<ushort>(nr), static_cast<ushort>(nc));
                    fila.push(neighbor.get_position());
                }
            }
        }
    }
}

RevealResult Field::reveal_cell(ushort row, ushort col) {
    if (!in_bounds(row, col)) {
        return RevealResult::INVALID;
    }

    Cell& cell = cells_[row][col];
    if (cell.get_state() == CellState::FLAGGED) {
        return RevealResult::FLAGGED;
    }
    if (cell.get_state() == CellState::REVEALED) {
        return RevealResult::ALREADY_REVEALED;
    }

    cell.set_state(CellState::REVEALED);

    if (cell.is_mine()) {
        return RevealResult::HIT_MINE;
    }

    if (cell.get_adjacent_mines() == 0) {
        reveal_zero_area(row, col);
    }

    return RevealResult::SAFE;
}

bool Field::toggle_flag(ushort row, ushort col) {
    if (!in_bounds(row, col)) {
        return false;
    }

    Cell& cell = cells_[row][col];
    if (cell.get_state() == CellState::HIDDEN) {
        cell.set_state(CellState::FLAGGED);
        return true;
    }
    if (cell.get_state() == CellState::FLAGGED) {
        cell.set_state(CellState::HIDDEN);
        return true;
    }

    return false;
}

bool Field::all_safe_cells_revealed() const {
    for (ushort r = 0; r < field_config_.n_rows; ++r) {
        for (ushort c = 0; c < field_config_.n_columns; ++c) {
            const Cell& cell = cells_[r][c];
            if (!cell.is_mine() && cell.get_state() != CellState::REVEALED) {
                return false;
            }
        }
    }
    return true;
}

ushort Field::get_rows() const {
    return field_config_.n_rows;
}

ushort Field::get_columns() const {
    return field_config_.n_columns;
}

ushort Field::get_mine_count() const {
    return field_config_.n_mines;
}

const Cell& Field::get_cell(ushort row, ushort col) const {
    return cells_[row][col];
}

Cell& Field::get_cell(ushort row, ushort col) {
    return cells_[row][col];
}