#pragma once

#include "Board.h"

class Evaluator{
public :
    static int pieceValue(char piece);
    static int positionalValue(char piece,int row,int col);
    static int evaluate(Board& board);
};