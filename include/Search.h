#pragma once

#include "Board.h"
#include "Move.h"
#include <optional>
#include <cstdint>

struct SearchResult{
    std::optional<Move> bestMove;
    int score =0;
    uint64_t nodes =0;
};

class Search{
public :
    static std::optional<Move> randomMove(Board& board);
    static SearchResult minimax(Board& board,int depth,bool whiteToMove);
    static SearchResult negamax(Board& board,int depth,bool whiteToMove);
    static SearchResult alphaBeta(Board& board,int depth,bool whiteToMove);
};