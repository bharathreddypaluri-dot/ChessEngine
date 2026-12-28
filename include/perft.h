#pragma once

#include "Board.h"
#include "MoveGenerator.h"
#include <cstdint>

class Perft{
public :
    static uint64_t perft(Board& board, int depth);
    static uint64_t divide(Board& board, int depth);
};