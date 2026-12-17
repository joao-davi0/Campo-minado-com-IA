#include "../include/cell.hpp"

Cell::Cell(ushort row, ushort col) : pos_{row, col} {}

Position Cell::get_position() const {
    return pos_;
}

CellState Cell::get_state() const {
    return state_;
}

bool Cell::is_mine() const {
    return has_mine_;
}

ushort Cell::get_adjacent_mines() const {
    return adjacent_mines_;
}

void Cell::set_position(ushort row, ushort col) {
    pos_ = {row, col};
}

void Cell::set_state(CellState state) {
    state_ = state;
}

void Cell::set_mine(bool has_mine) {
    has_mine_ = has_mine;
}

void Cell::set_adjacent_mines(ushort count) {
    adjacent_mines_ = count;
}