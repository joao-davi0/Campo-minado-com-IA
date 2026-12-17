#ifndef FIELD_HPP
#define FIELD_HPP

#include "cell.hpp"
#include <vector>

enum class GameDifficulty {
    EASY = 0,
    MEDIUM,
    HARD,
    UNDEFINED,
};

enum class RevealResult {
    INVALID,
    FLAGGED,
    ALREADY_REVEALED,
    SAFE,
    HIT_MINE,
};

struct FieldConfig {
    ushort n_rows{0};
    ushort n_columns{0};
    ushort n_mines{0};
};

class Field {
    private:
        FieldConfig field_config_;
        std::vector<std::vector<Cell>> cells_;

        void apply_difficulty(GameDifficulty game_difficulty);
        void init_grid();
        bool in_bounds(int row, int col) const;
        void compute_adjacent_mines();
        void reveal_zero_area(ushort start_row, ushort start_col);

    public:
        Field() = default;
        explicit Field(GameDifficulty game_difficulty);

        void reset();
        void place_mines(ushort safe_row, ushort safe_col, bool safe_neighbors = true);
        RevealResult reveal_cell(ushort row, ushort col);
        bool toggle_flag(ushort row, ushort col);
        bool all_safe_cells_revealed() const;

        ushort get_rows() const;
        ushort get_columns() const;
        ushort get_mine_count() const;

        const Cell& get_cell(ushort row, ushort col) const;
        Cell& get_cell(ushort row, ushort col);
};

#endif