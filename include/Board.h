#pragma once

#include<array>
#include "Move.h"

class Board{
private :
    std::array<char,64> squares;
    static int index(int row,int col);

public :
    Board();
    void setPiece(int row, int col, char piece);
    char getPiece(int row, int col) const;
    void makeMove(const Move& move);
    void initializeBoard();
    void display() const;
};