#include "MoveOrdering.h"

#include <algorithm>
#include <cctype>
#include <utility>

int MoveOrdering::pieceValue(char piece){
    switch(piece){
        case 'P':
        case 'p':
            return 100;
        case 'N':
        case 'n':
            return 320;
        case 'B':
        case 'b':
            return 330;
        case 'R':
        case 'r':
            return 500;
        case 'Q':
        case 'q':
            return 900;
        case 'K':
        case 'k':
            return 20000;
        default :
            return 0;
    }
}

int MoveOrdering::scoreMove(const Board& board,const Move& move){
    int score =0;
    char attacker = board.getPiece(move.fromRow,move.fromCol);
    char victim = board.getPiece(move.toRow,move.toCol);

    int attackerValue = pieceValue(attacker);
    int victimValue = pieceValue(victim);

    //en passant capture
    if(std::toupper(static_cast<char>(attacker))=='P' && move.fromCol!=move.toCol&&board.isEmpty(move.toRow,move.toCol)){
        victimValue =100;
    }

    if(victimValue >0){
        score += 30000 + 10*victimValue -attackerValue;
        //30000 is added to make captures greater than quite moves
    }

    if(move.type == MoveType::Promotion){
        score += 20000;
        score += pieceValue(move.promotion);
    }
    return score;
}

void MoveOrdering::orderMoves(const Board& board,std::vector<Move>& moves){
    std::vector<std::pair<int,Move>> scoredMoves;
    scoredMoves.reserve(moves.size());

    for(const Move& move : moves){
        scoredMoves.push_back({scoreMove(board,move),move});
    }
    std::stable_sort(scoredMoves.begin(),scoredMoves.end(),[](const auto& a,const auto& b){
        return a.first > b.first;
    });

    for(std::size_t i =0; i<moves.size();i++){
        moves[i]=scoredMoves[i].second;
    }
}
