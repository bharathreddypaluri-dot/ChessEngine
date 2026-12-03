#include "Board.h"
#include <iostream>
#include <stdexcept>
#include <string>

Board::Board(){
    squares.fill('.');
}

int Board::index(int row ,int col){
    if(row<0 || row >=8 || col<0 || col>=8){
        throw std::out_of_range("Invalid square");
    }
    return (row*8)+col;
}

void Board::setPiece(int row,int col,char piece){
    squares[index(row,col)]=piece;
}

char Board::getPiece(int row,int col)const{
    return squares[index(row,col)];
}

void Board::makeMove(const Move& move){
    int from = index(move.fromRow,move.fromCol);
    int to = index(move.toRow,move.toCol);

    if(from == to || squares[from]=='.'){
        throw std::invalid_argument("Invalid move");
    }
    squares[to]=squares[from];
    squares[from]='.';
}
void Board::initializeBoard() {
    squares.fill('.');

    std::string black = "rnbqkbnr";
    std::string white = "RNBQKBNR";

    for (int j=0;j<8;j++) {
        setPiece(0,j,black[j]);
        setPiece(1,j,'p');

        setPiece(6,j,'P');
        setPiece(7,j,white[j]);
    }
}

void Board::display() const{
    for(int row=0;row<8;row++){
        for(int col=0;col<8;col++){
            std::cout << getPiece(row,col)<<' ';
        }
        std::cout <<'\n';
    }
}