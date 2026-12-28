#pragma once

enum class MoveType{
    Normal,CastleKingside,CastleQueenside,Enpassant,Promotion
};
struct Move{
    int fromRow;
    int fromCol;
    int toRow;
    int toCol;
    MoveType type = MoveType::Normal;
    char promotion ='.';
};