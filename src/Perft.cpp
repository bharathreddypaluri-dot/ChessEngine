#include "perft.h"
#include <iostream>
#include <vector>

uint64_t Perft::perft(Board& board,int depth){
    if(depth ==0){
        return 1;
    }
    std::vector<Move> moves = MoveGenerator::generateLegalMoves(board);
    uint64_t nodes =0;
    for(const Move& move : moves){
        board.makeMove(move);
        nodes += perft(board,depth-1);
        board.undoMove();
    }
    return nodes;
}

uint64_t Perft::divide(Board& board,int depth){
    if(depth <=0){
        return (depth ==0)? 1 :0;
    }
    std::vector<Move> moves = MoveGenerator::generateLegalMoves(board);
    uint64_t totalNodes =0;
    for(const Move& move : moves){
        board.makeMove(move);
        uint64_t nodes = perft(board,depth-1);
        board.undoMove();
        std::cout << "Move" << move.fromRow <<","<<move.fromCol<<"->"<<move.toRow<<","<<move.toCol<<":"<<nodes<<'\n';
        totalNodes += nodes;
    }
    std::cout <<"\nToatl nodes: "<<totalNodes<<'\n';
    return totalNodes;
}