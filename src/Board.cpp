#include "Board.h"
#include "MoveGenerator.h"
#include <iostream>
#include <stdexcept>
#include <string>
#include <cstdlib>
#include <sstream>
#include <charconv>
#include <utility>
#include <limits>


Board::Board(){
    clear();
}

int Board::index(int row ,int col){
    if(row<0 || row >=8 || col<0 || col>=8){
        throw std::out_of_range("Invalid square");
    }
    return (row*8)+col;
}

void Board::setPiece(int row,int col,char piece){
    if(!isInside(row,col)){
        throw std::out_of_range("Invalid square");
    }
    squares[index(row,col)]=piece;
    history.clear();
    castlingrights.fill(false);
    enPassantSquare=-1;
}

char Board::getPiece(int row,int col)const{
    if(!isInside(row,col)){
        throw std::out_of_range("Invalid square");
    }
    return squares[index(row,col)];
}

void Board::makeMove(const Move& move){
    if (!isInside(move.fromRow, move.fromCol) || !isInside(move.toRow, move.toCol)) {
        throw std::out_of_range("Invalid move coordinates");
    }
    int from = index(move.fromRow,move.fromCol);
    int to = index(move.toRow,move.toCol);

    char movedPiece = squares[from];
    char capturedPiece=squares[to];
    int capturedIndex =to;
    if(movedPiece=='.'){
        throw std::invalid_argument("Starting square is empty");
    }
    bool movingWhite = (movedPiece>='A' && movedPiece<='Z');
    
    if(movingWhite!=whiteToMove){
        throw std::invalid_argument("Wrong player's turn");
    }

    if(capturedPiece!='.'){
        bool targetWhite=(capturedPiece>='A'&&capturedPiece<='Z');

        if(movingWhite==targetWhite){
            throw std::invalid_argument("Cannot capture a friendly piece");
        }
        if(capturedPiece=='K'||capturedPiece=='k'){
            throw std::invalid_argument("Cannot capture a king");
        }
    }
    bool isPawn = movedPiece=='P' || movedPiece=='p';
    int direction = movingWhite? -1 :1;
    int lastRow = movingWhite?0 :7;
    int homeRow = movingWhite?7:0;

    switch(move.type){
        case MoveType::Normal:
            if(isPawn && move.toRow==lastRow){
                throw std::invalid_argument("Promotion piece required");
            }
            break;
        case MoveType::Enpassant:
            if(!isPawn || move.fromRow!=(movingWhite?3 :4) || move.toRow!=move.fromRow+direction||
                std::abs(move.toCol-move.fromCol) !=1 || to !=enPassantSquare||squares[to]!='.'){
                    throw std::invalid_argument("Invalid en passant move");
                }
            capturedIndex=index(move.fromRow,move.toCol);
            capturedPiece = squares[capturedIndex];
            if(capturedPiece!=(movingWhite?'p':'P')){
                throw std::invalid_argument("No pawn available for en passant");
            }
            break;
        case MoveType::Promotion:
            if(!isPawn || move.toRow!=lastRow || move.toRow!=move.fromRow+direction||std::abs(move.toCol-move.fromCol)>1){
                throw std::invalid_argument("Invalid promotion move");
            }
            if((move.fromCol==move.toCol && capturedPiece!='.') || (move.fromCol!=move.toCol && capturedPiece=='.')){
                throw std::invalid_argument("Invalid promotion destination");
            }
            if(movingWhite){
                if(move.promotion !='Q'&&move.promotion!='R'&&move.promotion!='B'&&move.promotion!='N'){
                    throw std::invalid_argument("Invalid white promotion piece");
                }
            }
            else{
                if(move.promotion !='q'&&move.promotion!='r'&&move.promotion!='b'&&move.promotion!='n'){
                    throw std::invalid_argument("Invalid black promotion piece");
                }
            }
            break;
        case MoveType::CastleKingside:
        case MoveType::CastleQueenside:{
            bool kingside = move.type==MoveType::CastleKingside;
            int rookCol = kingside?7:0;
            if(movedPiece!=(movingWhite?'K':'k') || move.fromRow!=homeRow||move.fromCol!=4||move.toRow != homeRow || move.toCol!=(kingside ? 6:2)||
                !canCastle(movingWhite,kingside) || getPiece(homeRow,rookCol)!=(movingWhite?'R':'r')){
                    throw std::invalid_argument("Invalid castling move");
                }
            int firstCol = kingside?5:1;
            int lastcol = kingside?6:3;
            for(int col=firstCol;col<=lastcol;col++){
                if(!isEmpty(homeRow,col)){
                    throw std::invalid_argument("Castling path is blocked");
                }
            }
        }
        break;
        default :
            throw std::invalid_argument("Unkown move type");
    }

    history.push_back({move,movedPiece,capturedPiece,capturedIndex,whiteToMove,castlingrights,enPassantSquare,getPositionKey()});

    squares[to]=movedPiece;
    squares[from]='.';

    switch(move.type){
        case MoveType::Enpassant:
            squares[capturedIndex]='.';
            break;
        case MoveType::Promotion:
            squares[to]=move.promotion;
            break;
        case MoveType::CastleKingside:
            squares[index(homeRow,5)]=squares[index(homeRow,7)];
            squares[index(homeRow,7)]='.';
            break;
        case MoveType::CastleQueenside:
            squares[index(homeRow,3)]=squares[index(homeRow,0)];
            squares[index(homeRow,0)]='.';
            break;
        case MoveType::Normal:
            break;
    }
    if(movedPiece=='K'){
        castlingrights[0]=false;
        castlingrights[1]=false;
    }
    if(movedPiece=='k'){
        castlingrights[2]=false;
        castlingrights[3]=false;
    }
    revokeRookCastlingRight(from,movedPiece);
    revokeRookCastlingRight(capturedIndex,capturedPiece);

    enPassantSquare=-1;
    int startRow = movingWhite?6:1;
    
    if(move.type ==MoveType::Normal && isPawn && move.fromRow==startRow&&move.fromCol==move.toCol&&move.toRow==move.fromRow+2*direction){
        int middleRow = (move.fromRow+move.toRow)/2;
        enPassantSquare=index(middleRow,move.fromCol);
    }
    whiteToMove = !whiteToMove;
}
void Board::initializeBoard() {
    clear();

    std::string black = "rnbqkbnr";
    std::string white = "RNBQKBNR";

    for (int j=0;j<8;j++) {
        setPiece(0,j,black[j]);
        setPiece(1,j,'p');

        setPiece(6,j,'P');
        setPiece(7,j,white[j]);
    }
    castlingrights.fill(true);
}

void Board::display() const{
    for(int row=0;row<8;row++){
        for(int col=0;col<8;col++){
            std::cout << getPiece(row,col)<<' ';
        }
        std::cout <<'\n';
    }
}

void Board::clear(){
    squares.fill('.');
    history.clear();
    whiteToMove = true;
    castlingrights.fill(false);
    enPassantSquare =-1;
}

bool Board::isEmpty(int row,int col)const{
    return squares[index(row,col)]=='.';
}

int Board::countPieces()const{
    int ans=0;
    for(int i=0;i<64;i++){
        if(squares[i]!='.'){
            ans++;
        }
    }
    return ans;
}
bool Board::isInside(int row,int col){
    return row>=0 && row<8 && col>=0 && col<8;
}

void Board::undoMove(){
    if(history.empty()){
        throw std::logic_error("No moves to undo");
    }

    UndoInfo info = history.back();
    int from = index(info.move.fromRow,info.move.fromCol);
    int to = index(info.move.toRow,info.move.toCol);

    const Move& move = info.move;
    squares[from]=info.movedPiece;
    squares[to]='.';
    squares[info.capturedIndex]=info.capturedPiece;

    int homeRow =move.fromRow;
    if(move.type==MoveType::CastleKingside){
        squares[index(homeRow,7)]=squares[index(homeRow,5)];
        squares[index(homeRow,5)]='.';
    }
    else if(move.type==MoveType::CastleQueenside){
        squares[index(homeRow,0)]=squares[index(homeRow,3)];
        squares[index(homeRow,3)]='.';
    }

    castlingrights= info.previousCastlingRights;
    enPassantSquare= info.previousEnPassantSquare;
    whiteToMove= info.previousTurn;

    history.pop_back();
}

bool Board::canUndo()const{
    return !history.empty();
}

bool Board::isWhiteToMove()const{
    return whiteToMove;
}

bool Board::canCastle(bool white,bool kingside)const{
    int idx = white ?(kingside?0 :1) : (kingside?2:3);
    return castlingrights[idx];
}
int Board::getEnPassantRow()const{
    if(enPassantSquare==-1){
        return -1;
    }
    return enPassantSquare/8;
}

int Board::getEnPassantCol()const{
    if(enPassantSquare==-1){
        return -1;
    }
    return enPassantSquare%8;
}
void Board::setCastlingRights(bool wk,bool wq,bool bk,bool bq){
    castlingrights ={wk,wq,bk,bq};
    history.clear();
}

void Board::revokeRookCastlingRight(int square,char piece){
    if(piece=='R'){
        if(square == index(7,7)){
            castlingrights[0]=false;
        }
        if(square == index(7,0)){
            castlingrights[1]=false;
        }
    }
    if(piece=='r'){
        if(square == index(0,7)){
            castlingrights[2]=false;
        }
        if(square == index(0,0)){
            castlingrights[3]=false;
        }
    }
}

void Board::loadFEN(const std::string& fen){
    std::istringstream ss(fen);

    std::string placement;
    std::string turn;
    std::string rights;
    std::string enPassant;
    std::string halfmove;
    std::string fullmove;
    std::string extra;

    if(!(ss>>placement>>turn>>rights>>enPassant>>halfmove>>fullmove) || (ss>>extra)){
        throw std::invalid_argument("FEN must contain exactly six fields");
    }
    Board parsed;
    int row=0;
    int col=0;
    int whiteKings =0;
    int blackKings =0;

    const std::string validPieces ="PNBRQKpnbrqk";
    for(char ch :placement){
        if(ch=='/'){
            if(col!=8 || row >=7){
                throw std::invalid_argument("Invalid FEN rank");
            }
            row++;
            col=0;
        }
        else if(ch>='1' && ch<='8'){
            col += ch-'0';
            if(col>8){
                throw std::invalid_argument("Too many squares in FEN rank");
            }
        }
        else if(validPieces.find(ch)!=std::string::npos){
            if(!isInside(row,col)){
                throw std::invalid_argument("Invalid FEN piece positon");
            }
            if((ch=='p'||ch=='P') && (row==0 || row==7)){
                throw std::invalid_argument("Invalid pawn rank");
            }
            parsed.squares[index(row,col)]=ch;
            if(ch=='K'){
                whiteKings++;
            }
            if(ch=='k'){
                blackKings++;
            }
            col++;
        }
        else{
            throw std::invalid_argument("Invalid FEN character");
        }
    }
    if(row!=7 || col!=8){
        throw std::invalid_argument("FEN must represent an 8x8 board");
    }
    if(whiteKings !=1 || blackKings !=1){
        throw std::invalid_argument("FEN must contain one king of each colour");
    }

    if(turn=="w"){
        parsed.whiteToMove=true;
    }
    else if(turn=="b"){
        parsed.whiteToMove=false;
    }
    else{
        throw std::invalid_argument("Invalid active colour");
    }

    parsed.castlingrights.fill(false);
    if(rights!="-"){
        for(char ch : rights){
            int idx;
            switch (ch)
            {
                case 'K': idx=0;break;
                case 'Q': idx=1;break;
                case 'k': idx=2;break;
                case 'q': idx=3;break;

                default:
                    throw std::invalid_argument("Invalid castling rights");
            }
            if(parsed.castlingrights[idx]){
                throw std::invalid_argument("Duplicate castling right");
            }
            parsed.castlingrights[idx]=true;
        }
    }

    parsed.enPassantSquare =-1;
    if(enPassant !="-"){
        if (enPassant.size()!=2 ||enPassant[0]<'a' ||enPassant[0]>'h' ||
            (enPassant[1]!='3' &&enPassant[1]!='6')){
            throw std::invalid_argument("Invalid en passant square");
        }
        int epCol = enPassant[0]-'a';
        int epRow = 8-(enPassant[1]-'0');
        if(!isInside(epRow,epCol)){
            throw std::invalid_argument("En passant square out of bounds");
        }
        parsed.enPassantSquare=index(epRow,epCol);
    }
    *this = std::move(parsed);
}

std::string Board::fenCore(bool includeEnPassant)const{
    std::string fen;
    for(int row=0;row<8;row++){
        int emptycol=0;
        for(int col=0;col<8;col++){
            char piece = getPiece(row,col);
            if(piece=='.'){
                emptycol++;
            }
            else{
                if(emptycol>0){
                    fen += std::to_string(emptycol);
                    emptycol =0;
                }
                fen +=piece;
            }
        }
        if(emptycol>0){
            fen+=std::to_string(emptycol);
        }
        if(row!=7){
            fen +='/';
        }
    }
    fen += whiteToMove ? " w ":" b ";
    std::string rights;
    const char symbols[]={'K','Q','k','q'};
    for(int i=0;i<4;i++){
        if(castlingrights[i]){
            rights += symbols[i];
        }
    }
    fen += rights.empty()?"-":rights;
    fen +=' ';

    if(enPassantSquare ==-1 || !includeEnPassant){
        fen +='-';
    }
    else{
        int row = getEnPassantRow();
        int col = getEnPassantCol();
        fen += static_cast<char>('a'+col);
        fen += std::to_string(8-row);
    }
    return fen;
}

std::string Board::getFEN() const{
    return fenCore(true)+" "+"0"+" "+"1";
}

bool Board::hasLegalEnPassant() const{
    if(enPassantSquare == -1){
        return false;
    }
    int targetRow = getEnPassantRow();
    int targetCol = getEnPassantCol();
    int expectedRow = whiteToMove ? 2 : 5;
    if(targetRow!=expectedRow || !isEmpty(targetRow,targetCol)){
        return false;
    }
    int pawnRow = targetRow + (whiteToMove ? 1 : -1);
    char ownPawn = whiteToMove ? 'P' :'p';
    char enemyPawn = whiteToMove ? 'p' :'P';
    if(getPiece(pawnRow,targetCol) !=enemyPawn){
        return false;
    }

    for(int dc :{-1,1}){
        int fromCol = targetCol + dc;
        if(!isInside(pawnRow,fromCol)){continue;}
        if(getPiece(pawnRow,fromCol)!=ownPawn){continue;}
        Board temp;
        temp.squares = squares;
        temp.squares[index(pawnRow,fromCol)]='.';
        temp.squares[index(targetRow,targetCol)]=ownPawn;
        temp.squares[index(pawnRow,targetCol)]='.';

        if(!MoveGenerator::isInCheck(temp,whiteToMove)){
            return true;
        }
    }
    return false;
}

std::string Board::getPositionKey() const{
    return fenCore(hasLegalEnPassant());
}

int Board::repetitionCount()const{
    std::string currentKey = getPositionKey();
    int count =1;
    for(const UndoInfo& info : history){
        if(info.previousPositionKey == currentKey){
            count++;
        }
    }
    return count;
}

bool Board::isThreefoldRepetition() const{
    return repetitionCount() >=3;
}
bool Board::isFivefoldRepetition() const{
    return repetitionCount() >=5;
}

bool Board::isInsufficientMaterial() const{
    int bishops=0;
    int knights=0;
    int bishopsquarecolor=-1;
    bool samecolorbishops=true;

    for(int row =0;row<8;row++){
        for(int col=0;col<8;col++){
            char piece = getPiece(row,col);
            switch (piece)
            {
            case '.':
            case 'k':
            case 'K':
                break;
            case 'N':
            case 'n':
                knights++;
                break;
            case 'b':
            case 'B':{
                bishops++;
                int squarecolor = (row+col)%2;
                if(bishopsquarecolor == -1){
                    bishopsquarecolor=squarecolor;
                }
                else if(bishopsquarecolor!=squarecolor){
                    samecolorbishops=false;
                }
                break;
            }
            default:
                return false;
            }
        }
    }
    if(bishops+knights<=1){
        return true;
    }
    if(knights==0 && samecolorbishops){
        return true;
    }
    return false;
}
