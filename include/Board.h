#pragma once

#include<array>
#include<vector>
#include<string>
#include "Move.h"
#include<sstream>

class Board{
private :
    std::array<char,64> squares;
    std::array<bool,4> castlingrights;
    int enPassantSquare;

    struct UndoInfo{
        Move move;
        char movedPiece;
        char capturedPiece;
        int capturedIndex;
        bool previousTurn;
        std::array<bool,4> previousCastlingRights;
        int previousEnPassantSquare;

        std::string previousPositionKey;
    };
    std::vector<UndoInfo> history;
    bool whiteToMove;

    static int index(int row,int col);
    static bool isInside(int row,int col);
    void revokeRookCastlingRight(int square,char piece);

    std::string fenCore(bool includeEnPassant)const;
    bool hasLegalEnPassant()const;

public :
    Board();
    void setPiece(int row, int col, char piece);
    char getPiece(int row, int col) const;
    void makeMove(const Move& move);
    void initializeBoard();
    void display() const;
    void clear();
    bool isEmpty(int row,int col) const;
    int countPieces() const;
    void undoMove();
    bool canUndo() const;
    bool isWhiteToMove() const;
    bool canCastle(bool white,bool kingside) const;
    int getEnPassantRow() const;
    int getEnPassantCol() const;
    void setCastlingRights(bool wk,bool wq,bool bk,bool bq);

    void loadFEN(const std::string& fen);
    std::string getFEN() const;
    std::string getPositionKey() const;

    int repetitionCount() const;
    bool isThreefoldRepetition()const;
    bool isFivefoldRepetition() const;
    bool isInsufficientMaterial() const;

};