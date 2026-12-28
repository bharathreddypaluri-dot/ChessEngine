#pragma once

#include <vector>
#include "Board.h"
#include "Move.h"

enum class GameStatus{
    Ongoing,WhiteWins,BlackWins,Stalemte,InsufficientMaterial,FivefoldRepetition
};
class MoveGenerator{
private :
    static bool isInside(int row,int col);
    static bool isWhite(char piece);
    static bool isBlack(char piece);
    static bool isEnemy(char piece,bool white);
    static std::vector<Move> generateSlidingMoves(const Board& board,int row,int col,const int dr[],const int dc[],int directions);
    static void addPawnMove(std::vector<Move>&moves,int row,int col,int newRow,int newCol,bool white);

public :
    static std::vector<Move> generatePawnMoves(const Board& board,int row,int col);
    static std::vector<Move> generateKnightMoves(const Board& board,int row,int col);
    static std::vector<Move> generateBishopMoves(const Board& board,int row,int col);
    static std::vector<Move> generateRookMoves(const Board& board,int row,int col);
    static std::vector<Move> generateQueenMoves(const Board& board,int row,int col);
    static std::vector<Move> generateKingMoves(const Board& board,int row,int col);
    static std::vector<Move> generateMoves(const Board& board, bool white);
    static bool isSquareAttacked(const Board& board,int row,int col,bool bywhite);
    static bool isInCheck(const Board& board,bool white);
    static std::vector<Move> generateLegalMoves(Board& board);
    static bool isCheckmate(Board& board);
    static bool isStalemate(Board& board);
    static GameStatus getGameStatus(Board& board);
    static bool canClaimDrawNow(Board& board);
    static bool canClaimDrawAfterMove(Board& board,const Move& requestedMove);
};