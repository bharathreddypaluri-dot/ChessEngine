#include "Search.h"
#include "Evaluator.h"
#include "MoveGenerator.h"
#include "MoveOrdering.h"
#include <vector>
#include <random>
#include <algorithm>
#include <stdexcept>

std::optional<Move> Search::randomMove(Board& board){
    std::vector<Move> moves = MoveGenerator::generateLegalMoves(board);
    if(moves.empty()){
        return std::nullopt;
    }
    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> dist(0,static_cast<int>(moves.size())-1);
    return moves[dist(rng)];
}

namespace{
    constexpr int INF = 2000000;
    constexpr int MATE = 1000000;

    bool isDraw(Board& board){
        return board.isInsufficientMaterial() || board.isFivefoldRepetition() || board.isThreefoldRepetition();
    }

    int terminalScore(Board& board,bool whiteToMove,int ply){
        if(MoveGenerator::isInCheck(board,whiteToMove)){
            return -MATE + ply;
        }
        return 0;
    }

    int minimaxImpl(Board& board,int depth,bool whiteToMove,int ply,uint64_t& nodes,std::optional<Move>* bestMove=nullptr){
        nodes++;
        std::vector<Move> moves = MoveGenerator::generateLegalMoves(board);
        if(moves.empty()){
            int score = terminalScore(board,whiteToMove,ply);
            return whiteToMove? score : -score;
        }
        if(isDraw(board)){
            return 0;
        }
        if(depth ==0){
            return Evaluator::evaluate(board);
        }
        int bestScore = whiteToMove ? -INF : INF;
        for(const Move& move : moves){
            board.makeMove(move);
            int score = minimaxImpl(board,depth-1,!whiteToMove,ply+1,nodes);
            board.undoMove();
            if(whiteToMove){
                if(score > bestScore){
                    bestScore = score;
                    if(bestMove != nullptr){
                        *bestMove = move;
                    }
                }
            }
            else{
                if(score < bestScore){
                    bestScore = score;
                    if(bestMove != nullptr){
                        *bestMove = move;
                    }
                }
            }
        }
        return bestScore;
    }
}

SearchResult Search::minimax(Board& board,int depth,bool whiteToMove){
    if(depth<1){
        throw std::invalid_argument("Depth must be positive");
    }
    SearchResult result{};
    int whiteScore = minimaxImpl(board,depth,whiteToMove,0,result.nodes,&result.bestMove);
    result.score = whiteToMove ? whiteScore : -whiteScore;
    return result;
}
namespace{
    int negamaxImpl(Board& board,int depth,bool whiteToMove,int ply,uint64_t& nodes,std::optional<Move>* bestMove = nullptr){
        nodes++;
        std::vector<Move> moves = MoveGenerator::generateLegalMoves(board);
        if(moves.empty()){
            return terminalScore(board,whiteToMove,ply);
        }
        if(isDraw(board)){
            return 0;
        }
        if(depth ==0){
            int score = Evaluator::evaluate(board);
            return whiteToMove?score : -score;
        }
        int bestScore = -INF;
        for(const Move& move : moves){
            board.makeMove(move);
            int score = -negamaxImpl(board,depth-1,!whiteToMove,ply+1,nodes);
            board.undoMove();
            if(score > bestScore){
                bestScore = score;
                if(bestMove != nullptr){
                    *bestMove = move;
                }
            }
        }
        return bestScore;
    }
}
SearchResult Search::negamax(Board& board,int depth,bool whiteToMove){
    if(depth <1){
        throw std::invalid_argument("depth must be positive");
    }
    SearchResult result{};
    result.score = negamaxImpl(board,depth,whiteToMove,0,result.nodes,&result.bestMove);
    return result;
}
namespace{
    bool isTacticalMove(Board& board,const Move& move){
        if(!board.isEmpty(move.toRow,move.toCol)){
            return true;
        }
        if(move.type == MoveType::Promotion){
            return true;
        }
        char piece = board.getPiece(move.fromRow,move.fromCol);

        if((piece=='p' || piece=='P')&& move.fromCol != move.toCol){
            return true;
        }
        return false;
    }
    int quiescenceImpl(Board& board,int alpha,int beta,bool whiteToMove,int ply,uint64_t& nodes,int qDepth =0){
        nodes++;
        constexpr int MAX_Q_DEPTH = 32;
        std::vector<Move> moves = MoveGenerator::generateLegalMoves(board);

        if(moves.empty()){
            return terminalScore(board,whiteToMove,ply);
        }
        if(isDraw(board)){
            return 0;
        }
        bool inCheck = MoveGenerator::isInCheck(board,whiteToMove);

        int eval = Evaluator::evaluate(board);
        int standpat =whiteToMove ? eval :-eval;

        if(qDepth >=MAX_Q_DEPTH){
            return standpat;
        }
        int bestScore = -INF;

        if(!inCheck){
            bestScore = standpat;
            if(standpat >= beta){
                return standpat;
            }
            alpha = std::max(alpha,standpat);
            moves.erase(std::remove_if(moves.begin(),moves.end(),[&](const Move& move){
                return !isTacticalMove(board,move);
            }),moves.end());
        }

        MoveOrdering::orderMoves(board,moves);
        for(const Move& move : moves){
            board.makeMove(move);
            int score = -quiescenceImpl(board,-beta,-alpha,!whiteToMove,ply+1,nodes,qDepth+1);
            board.undoMove();
            bestScore = std::max(bestScore,score);
            alpha = std::max(alpha,bestScore);
            if(alpha >=beta){
                break;
            }
        }
        return bestScore;
    }
}

namespace{
    int alphaBetaImpl(Board& board,int depth,int alpha,int beta,bool whiteToMove,int ply,uint64_t& nodes,std::optional<Move>* bestMove = nullptr){

        if(depth<=0){
            return quiescenceImpl(board,alpha,beta,whiteToMove,ply,nodes);
        }

        nodes++;
        std::vector<Move> moves = MoveGenerator::generateLegalMoves(board);
        if(moves.empty()){
            return terminalScore(board,whiteToMove,ply);
        }
        if(isDraw(board)){
            return 0;
        }

        MoveOrdering::orderMoves(board,moves);

        int bestScore = -INF;
        for(const Move& move : moves){
            board.makeMove(move);
            int score = -alphaBetaImpl(board,depth-1,-beta,-alpha,!whiteToMove,ply+1,nodes);
            board.undoMove();
            
            if(score > bestScore){
                bestScore = score;
                if(bestMove != nullptr){
                    *bestMove = move;
                }
            }
            alpha = std::max(alpha,score);
            if(alpha >= beta){
                break;
            }
        }
        return bestScore;
    }
}
SearchResult Search::alphaBeta(Board& board,int depth,bool whiteToMove){
    if(depth <1){
        throw std::invalid_argument("depth must be positive");
    }
    SearchResult result{} ;
    result.score = alphaBetaImpl(board,depth,-INF,INF,whiteToMove,0,result.nodes,&result.bestMove);
    return result;
}