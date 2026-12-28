#pragma once

#include <vector>
#include "Board.h"

class MoveOrdering{
private :
    static int pieceValue(char piece);

public :
    static int scoreMove(const Board& board,const Move& move);
    static void orderMoves(const Board& board,std::vector<Move>& moves);
};