#include "MoveGenerator.h"
#include <stdexcept>

bool MoveGenerator::isInside(int row,int col){
    return row >=0 && row<8 && col>=0 && col<8;
}

bool MoveGenerator::isWhite(char piece){
    return piece>='A' && piece<='Z';
}

bool MoveGenerator::isBlack(char piece){
    return piece>='a' && piece<='z';
}

bool MoveGenerator::isEnemy(char piece, bool white){
    if(white){
        return isBlack(piece);
    }
    return isWhite(piece);
}

std::vector<Move> MoveGenerator::generatePawnMoves(const Board& board,int row,int col){
    std::vector<Move>moves;

    if(!isInside(row,col)){
        return moves;
    }
    char piece = board.getPiece(row,col);
    if(piece!='P'&&piece!='p'){
        return moves;
    }
    bool white = (piece=='P');
    int direction = white? -1 :1;
    int startRow = white? 6:1;

    int newRow = row+direction;
    if(isInside(newRow,col) && board.isEmpty(newRow,col)){
        addPawnMove(moves,row,col,newRow,col,white);

        int twosteps= row+2*direction;
        if(row==startRow &&isInside(twosteps,col)&& board.isEmpty(twosteps,col)){
            moves.push_back({row,col,twosteps,col});
        }
    }

    for(int dc :{1,-1}){
        int newCol = col+dc;
        if(!isInside(newRow,newCol)){
            continue;
        }
        char target = board.getPiece(newRow,newCol);
        if(isEnemy(target,white) && target!='K' && target!='k'){
            addPawnMove(moves,row,col,newRow,newCol,white);
        }

        int enPassantFromRow = white?3:4;
        if(row==enPassantFromRow && newRow==board.getEnPassantRow() && newCol==board.getEnPassantCol()&&target=='.'){
            char adjacentPawn = board.getPiece(row,newCol);
            if(adjacentPawn==(white?'p':'P')){
                moves.push_back({row,col,newRow,newCol,MoveType::Enpassant});
            }
        }
    }
    return moves;
}

std::vector<Move> MoveGenerator::generateKnightMoves(const Board& board,int row,int col){
    std::vector<Move>moves;

    if(!isInside(row,col)){
        return moves;
    }
    char piece = board.getPiece(row,col);
    if(piece!='N' && piece!='n'){
        return moves;
    }
    bool white =(piece=='N');

    int dr[8]={2,2,-2,-2,1,-1,1,-1};
    int dc[8]={1,-1,1,-1,2,2,-2,-2};

    for(int i=0;i<8;i++){
        int newRow = row+dr[i];
        int newCol = col+dc[i];
        if(!isInside(newRow,newCol)){
            continue;
        }
        char target = board.getPiece(newRow,newCol);
        if(target=='.' || (isEnemy(target,white)&&target!='K'&&target!='k')){
            moves.push_back({row,col,newRow,newCol});
        }
    }
    return moves;
}

std::vector<Move> MoveGenerator::generateKingMoves(const Board& board,int row,int col){
    std::vector<Move>moves;

    if(!isInside(row,col)){
        return moves;
    }
    char piece = board.getPiece(row,col);
    if(piece!='K' && piece!='k'){
        return moves;
    }
    bool white =(piece=='K');

    int dr[8]={1,-1,1,-1,1,-1,0,0};
    int dc[8]={1,-1,-1,1,0,0,-1,1};

    for(int i=0;i<8;i++){
        int newRow = row+dr[i];
        int newCol = col+dc[i];
        if(!isInside(newRow,newCol)){
            continue;
        }
        char target = board.getPiece(newRow,newCol);
        if(target=='.' || (isEnemy(target,white)&&target!='K'&&target!='k')){
            moves.push_back({row,col,newRow,newCol});
        }
    }
    int homeRow = white?7:0;
    char rook = white?'R':'r';
    if(row!=homeRow || col!=4){
        return moves;
    }

    if(isSquareAttacked(board,row,col,!white)){
        return moves;
    }
    if(board.canCastle(white,true) && board.getPiece(homeRow,7)==rook && board.isEmpty(homeRow,5)&&board.isEmpty(homeRow,6)&&
        !isSquareAttacked(board,homeRow,5,!white) &&!isSquareAttacked(board,homeRow,6,!white)){
            moves.push_back({homeRow,4,homeRow,6,MoveType::CastleKingside});
        }
    if(board.canCastle(white,false) && board.getPiece(homeRow,0)==rook && board.isEmpty(homeRow,1)&&board.isEmpty(homeRow,2)&&board.isEmpty(homeRow,3)&&
        !isSquareAttacked(board,homeRow,2,!white) && !isSquareAttacked(board,homeRow,3,!white)){
            moves.push_back({homeRow,4,homeRow,2,MoveType::CastleQueenside});
        }
    return moves;
}

std::vector<Move> MoveGenerator::generateSlidingMoves(const Board& board,int row,int col,const int dr[],const int dc[],int directions){
    std::vector<Move> moves;

    char piece = board.getPiece(row,col);
    bool white = isWhite(piece);

    for(int i=0;i<directions;i++){
        int newRow = row+dr[i];
        int newCol = col+dc[i];
        while(isInside(newRow,newCol)){
            char target = board.getPiece(newRow,newCol);
            if(target=='.'){
                moves.push_back({row,col,newRow,newCol});
            }
            else if(isEnemy(target,white)){
                if(target!='k'&&target!='K'){
                    moves.push_back({row,col,newRow,newCol});
                }
                break;
            }
            else{
                break;
            }
            newRow+=dr[i];
            newCol+=dc[i];
        }
    }
    return moves;
}

std::vector<Move> MoveGenerator::generateBishopMoves(const Board& board,int row,int col){
    if(!isInside(row,col)){
        return {};
    }
    char piece = board.getPiece(row,col);
    if(piece!='b'&&piece!='B'){
        return {};
    }
    int dr[4]={1,-1,1,-1};
    int dc[4]={1,-1,-1,1};

    return generateSlidingMoves(board,row,col,dr,dc,4);
}

std::vector<Move> MoveGenerator::generateRookMoves(const Board& board,int row,int col){
    if(!isInside(row,col)){
        return {};
    }
    char piece = board.getPiece(row,col);
    if(piece!='r'&&piece!='R'){
        return {};
    }
    int dr[4]={1,-1,0,0};
    int dc[4]={0,0,-1,1};

    return generateSlidingMoves(board,row,col,dr,dc,4);
}

std::vector<Move> MoveGenerator::generateQueenMoves(const Board& board,int row,int col){
    if(!isInside(row,col)){
        return {};
    }
    char piece = board.getPiece(row,col);
    if(piece!='q'&&piece!='Q'){
        return {};
    }
    int dr[8]={1,-1,1,-1,1,-1,0,0};
    int dc[8]={1,-1,-1,1,0,0,-1,1};

    return generateSlidingMoves(board,row,col,dr,dc,8);
}
std::vector<Move> MoveGenerator::generateMoves(const Board& board, bool white){
    std::vector<Move> moves;

    for(int row=0;row<8;row++){
        for(int col=0;col<8;col++){
            char piece = board.getPiece(row,col);
            if(white && !isWhite(piece)){
                continue;
            }
            if(!white && !isBlack(piece)){
                continue;
            }
            std::vector<Move> pieceMoves;
            switch (piece)
            {
                case 'P':
                case 'p':
                    pieceMoves = generatePawnMoves(board,row,col);
                    break;
                case 'N':
                case 'n':
                    pieceMoves = generateKnightMoves(board,row,col);
                    break;
                case 'R':
                case 'r':
                    pieceMoves = generateRookMoves(board,row,col);
                    break;
                case 'B':
                case 'b':
                    pieceMoves = generateBishopMoves(board,row,col);
                    break;
                case 'Q':
                case 'q':
                    pieceMoves = generateQueenMoves(board,row,col);
                    break;
                case 'K':
                case 'k':
                    pieceMoves = generateKingMoves(board,row,col);
                    break;
            }
            moves.insert(moves.end(),pieceMoves.begin(),pieceMoves.end());
        }
    }
    return moves;
}

bool MoveGenerator::isSquareAttacked(const Board& board,int row,int col,bool bywhite){
    if(!isInside(row,col)){
        return false;
    }

    int pawnRow = row+(bywhite ? 1 :-1);
    char pawn = bywhite ? 'P' :'p';
    for(int dc :{-1,1}){
        int pawnCol=col+dc;
        if(isInside(pawnRow,pawnCol) && board.getPiece(pawnRow,pawnCol)==pawn){
            return true;
        }
    }
    int knightDr[8] = {-2,-2,-1,-1,1,1,2,2};
    int knightDc[8] = {-1,1,-2,2,-2,2,-1,1};
    char knight =bywhite?'N' :'n';
    for(int i=0;i<8;i++){
        int newRow = row +knightDr[i];
        int newCol = col +knightDc[i];
        if(isInside(newRow,newCol)&& board.getPiece(newRow,newCol)==knight){
            return true;
        }
    }
    int bishopDr[4]={1,1,-1,-1};
    int bishopDc[4]={-1,1,-1,1};
    char bishop = bywhite?'B':'b';
    char queen = bywhite?'Q':'q';
    for(int i=0;i<4;i++){
        int newRow = row+bishopDr[i];
        int newCol = col+bishopDc[i];
        while(isInside(newRow,newCol)){
            char piece = board.getPiece(newRow,newCol);
            if(piece!='.'){
                if(piece==bishop || piece==queen){
                    return true;
                }
                break;
            }
            newRow += bishopDr[i];
            newCol += bishopDc[i];
        }
    }
    int rookDr[4]={-1,1,0,0};
    int rookDc[4]={0,0,1,-1};
    char rook = bywhite?'R':'r';
    for(int i=0;i<4;i++){
        int newRow = row+rookDr[i];
        int newCol = col+rookDc[i];
        while(isInside(newRow,newCol)){
            char piece = board.getPiece(newRow,newCol);
            if(piece!='.'){
                if(piece==rook || piece==queen){
                    return true;
                }
                break;
            }
            newRow += rookDr[i];
            newCol += rookDc[i];
        }
    }
    int kingDr[8] = {-1,1,0,0,-1,-1,1,1};
    int kingDc[8] = {0,0,-1,1,-1,1,-1,1};
    char king = bywhite?'K':'k';
    for(int i=0;i<8;i++){
        int newRow = row +kingDr[i];
        int newCol = col +kingDc[i];
        if(isInside(newRow,newCol)&& board.getPiece(newRow,newCol)==king){
            return true;
        }
    }
    return false;

}

bool MoveGenerator::isInCheck(const Board& board,bool white){
    char king =white? 'K':'k';
    for(int row=0;row<8;row++){
        for(int col=0;col<8;col++){
            if(board.getPiece(row,col)==king){
                return isSquareAttacked(board,row,col,!white);
            }
        }
    }
    throw std::logic_error("king not found");
}

std::vector<Move> MoveGenerator::generateLegalMoves(Board& board){
    std::vector<Move> legalMoves;
    bool white = board.isWhiteToMove();
    isInCheck(board,white);
    std::vector<Move> pseudoMoves = generateMoves(board,white);
    for(const Move& move : pseudoMoves){
        board.makeMove(move);
        bool check = isInCheck(board,white);
        board.undoMove();
        if(!check){
            legalMoves.push_back(move);
        }
    }
    return legalMoves;
}

void MoveGenerator::addPawnMove(std::vector<Move>&moves,int row,int col,int newRow,int newCol,bool white){
    int promotionRow = white?0:7;
    if(newRow==promotionRow){
        const char whitePieces[]={'Q','R','B','N'};
        const char blackPieces[]={'q','r','b','n'};
        for(int i=0;i<4;i++){
            char promotion = white ?whitePieces[i] : blackPieces[i];
            moves.push_back({row,col,newRow,newCol,MoveType::Promotion,promotion});
        }
    }
    else{
        moves.push_back({row,col,newRow,newCol});
    }
}

bool MoveGenerator::isCheckmate(Board& board){
    bool white = board.isWhiteToMove();
    if(!isInCheck(board,white)){
        return false;
    }
    return generateLegalMoves(board).empty();
}

bool MoveGenerator::isStalemate(Board& board){
    bool white = board.isWhiteToMove();
    if(isInCheck(board,white)){
        return false;
    }
    return generateLegalMoves(board).empty();
}

GameStatus MoveGenerator::getGameStatus(Board& board){
    bool white = board.isWhiteToMove();
    std::vector<Move> legalMoves = generateLegalMoves(board);

    if(legalMoves.empty()){
        if(isInCheck(board,white)){
            return white?GameStatus::BlackWins :GameStatus::WhiteWins;
        }
        return GameStatus::Stalemte;
    }
    if(board.isInsufficientMaterial()){
        return GameStatus::InsufficientMaterial;
    }
    if(board.isFivefoldRepetition()){
        return GameStatus::FivefoldRepetition;
    }
    return GameStatus::Ongoing;

}

bool MoveGenerator::canClaimDrawNow(Board& board){
    if(getGameStatus(board)!=GameStatus::Ongoing){
        return false;
    }
    return board.isThreefoldRepetition();
}

bool MoveGenerator::canClaimDrawAfterMove(Board& board,const Move& requestedMove){
    if(getGameStatus(board)!=GameStatus::Ongoing){
        return false;
    }
    std::vector<Move> legalMoves = generateLegalMoves(board);
    for(const Move& move : legalMoves){
        if(move.fromRow!=requestedMove.fromRow || move.fromCol!=requestedMove.fromCol || move.toRow!=requestedMove.toRow || move.toCol!=requestedMove.toCol||
        move.type!=requestedMove.type || move.promotion!=requestedMove.promotion){
            continue;
        }
        board.makeMove(move);
        bool canClaim = board.isThreefoldRepetition();
        board.undoMove();
        return canClaim;
    }
    return false;
}