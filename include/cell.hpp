#ifndef CELL_HPP
#define CELL_HPP

using ushort = unsigned short;

enum class CellState {
    HIDDEN = 0,
    REVEALED,
    FLAGGED,
};

struct Position {
    ushort row{0};
    ushort col{0};
};

class Cell {
    private:
        Position pos_{};
        CellState state_{CellState::HIDDEN};
        bool has_mine_{false};
        ushort adjacent_mines_{0};

    public:
        Cell() = default;
        Cell(ushort row, ushort col);

        Position get_position() const;
        CellState get_state() const;
        bool is_mine() const;
        ushort get_adjacent_mines() const;

        void set_position(ushort row, ushort col);
        void set_state(CellState state);
        void set_mine(bool has_mine);
        void set_adjacent_mines(ushort count);
};

#endif