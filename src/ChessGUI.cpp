#include "ChessGUI.h"
#include "MoveGenerator.h"
#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <iostream>

ChessGUI::ChessGUI() : window(sf::VideoMode(BOARD_SIZE,BOARD_SIZE),"Chess Engine",sf::Style::Titlebar | sf::Style::Close){
    window.setFramerateLimit(60);
    board.initializeBoard();
    loadAssets();
    refreshStatus();
}

void ChessGUI::drawBoard(){
    sf::RectangleShape square(sf::Vector2f(TILE_SIZE,TILE_SIZE));

    for(int row =0;row<8;row++){
        for(int col =0;col<8;col++){
            square.setPosition(col*TILE_SIZE,row*TILE_SIZE);
            if((row+col)%2 ==0){
                square.setFillColor(sf::Color(240,217,181));
            }
            else{
                square.setFillColor(sf::Color(181,136,99));
            }
            window.draw(square);
        }
    }
}

void ChessGUI::run(){
    while(window.isOpen()){
        sf::Event event;
        while(window.pollEvent(event)){
            if(event.type == sf::Event::Closed){
                window.close();
            }
            else if(event.type == sf::Event::MouseButtonPressed){
                if(event.mouseButton.button == sf::Mouse::Left){
                    handleClick(event.mouseButton.x,event.mouseButton.y);
                }
            }
            else if(event.type == sf::Event::KeyPressed){
                handleKey(event.key.code);
            }
        }
        if(!window.isOpen()){
            break;
        }
        window.clear();
        drawBoard();
        drawHighlights();
        drawPieces();
        drawPromotionMenu();
        drawGameStatus();
        window.display();
        updateEngine();
    }
}
void ChessGUI::loadAssets(){
    if(!font.loadFromFile("assets/fonts/DejaVuSans.ttf")){
        throw std::runtime_error("Failed to load font");
    }
    const std::map<char, std::string> files ={
        {'P', "white_pawn"},
        {'N', "white_knight"},
        {'B', "white_bishop"},
        {'R', "white_rook"},
        {'Q', "white_queen"},
        {'K', "white_king"},

        {'p', "black_pawn"},
        {'n', "black_knight"},
        {'b', "black_bishop"},
        {'r', "black_rook"},
        {'q', "black_queen"},
        {'k', "black_king"}
    };
    for(const auto& [piece,name] : files){
        std::string path = "assets/pieces/" + name + ".png";
        if(textures[piece].loadFromFile(path)){
            textures[piece].setSmooth(true);
            std::cout <<"Loaded: "<< path <<"\n";
        }
        else{
            textures.erase(piece);
            std::cerr <<"Failed to load: "<<path<<"\n"; 
        }
    }
}

void ChessGUI::drawPiece(char piece,float x,float y){
    auto it = textures.find(piece);
    if(it != textures.end()){
        sf::Sprite sprite(it->second);
        auto size = it->second.getSize();
        float scale = std::min(70.f/size.x,70.f/size.y);
        sprite.setScale(scale,scale);
        sprite.setPosition(x+(TILE_SIZE - size.x*scale)/2.f ,y+(TILE_SIZE- size.y*scale)/2.f);
        window.draw(sprite);
        return;
    }
    
}

void ChessGUI::drawPieces(){
    for(int row =0;row<8;row++){
        for(int col =0;col<8;col++){
            char piece = board.getPiece(row,col);
            if(piece =='.'){
                continue;
            }
            drawPiece(piece,col*TILE_SIZE,row*TILE_SIZE);
        }
    }
}

void ChessGUI::clearSelection(){
    selectedRow =-1;
    selectedCol =-1;
    selectedMoves.clear();
}

void ChessGUI::applyMove(Move move){
    board.makeMove(move);
    clearSelection();
    pendingPromotions.clear();
    refreshStatus();
}

void ChessGUI::handleClick(int x ,int y){
    if(!status.empty()){
        return;
    }
    if(!board.isWhiteToMove()){
        return;
    }
    if(!pendingPromotions.empty()){
        handlePromotionClick(x,y);
        return;
    }
    if(x<0 || x>=BOARD_SIZE || y<0 ||  y>=BOARD_SIZE){
        return;
    }
    int row = y/TILE_SIZE;
    int col = x/TILE_SIZE;
    
    if(row == selectedRow && col ==selectedCol){
        clearSelection();
        return;
    }
    std::vector<Move> candidates;
    for(const Move& move : selectedMoves){
        if(move.toRow == row && move.toCol == col){
            candidates.push_back(move);
        }
    }
    if(!candidates.empty()){
        if(candidates.front().type == MoveType::Promotion){
            pendingPromotions = candidates;
        }
        else{
            applyMove(candidates.front());
        }
        return;
    }
    clearSelection();
    char piece = board.getPiece(row,col);
    bool white = board.isWhiteToMove();
    bool ownPiece = white ? (piece>='A' && piece<='Z') :(piece>='a' && piece<='z');
    if(!ownPiece){
        return;
    }

    selectedRow = row;
    selectedCol = col;
    auto moves = MoveGenerator::generateLegalMoves(board);

    for(const Move& move : moves){
        if(move.fromRow == row && move.fromCol ==col){
            selectedMoves.push_back(move);
        }
    }

}

void ChessGUI::drawHighlights(){
    if(selectedRow ==-1){
        return;
    }
    sf::RectangleShape highlight(sf::Vector2f(TILE_SIZE,TILE_SIZE));
    highlight.setPosition(selectedCol*TILE_SIZE,selectedRow*TILE_SIZE);
    highlight.setFillColor(sf::Color(246,230,60,150));
    window.draw(highlight);

    bool drawn[8][8]={};
    for(const Move& move : selectedMoves){
        int row = move.toRow;
        int col = move.toCol;

        if(drawn[row][col]){
            continue;
        }
        drawn[row][col]=true;
        if(board.isEmpty(row,col)){
            sf::CircleShape dot(10.f);
            dot.setFillColor(sf::Color(25,80,35,145));
            dot.setPosition(col*TILE_SIZE+30.f ,row*TILE_SIZE +30.f);
            window.draw(dot);
        }
        else{
            sf::CircleShape ring(35.f);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(3.f);
            ring.setOutlineColor(sf::Color(25,80,35,190));
            ring.setPosition(col*TILE_SIZE + 5.f , row*TILE_SIZE + 5.f);
            window.draw(ring);
        }
    }
}

void ChessGUI::refreshStatus(){
    status.clear();
    bool white = board.isWhiteToMove();
    std::vector<Move> moves = MoveGenerator::generateLegalMoves(board);

    if(moves.empty()){
        if(MoveGenerator::isInCheck(board,white)){
            status = white ? "Checkmate: Black wins" : "Checkmate: White wins";
        }
        else{
            status ="Draw: stalemate";
        }
    }
    else if(board.isInsufficientMaterial()){
        status = "Draw: Insufficient material";
    }
    else if(board.isThreefoldRepetition()){
        status = "Draw: threefold repetition";
    }
}

void ChessGUI::updateEngine(){
    if(!status.empty()){
        return;
    }
    if(board.isWhiteToMove()){
        return;
    }
    SearchResult result = Search::alphaBeta(board,SEARCH_DEPTH,false);
    if(result.bestMove.has_value()){
        applyMove(result.bestMove.value());
    }
    else{
        status = "Engine returned no move";
    }
}

void ChessGUI::drawText(const sf::String& value,float x,float y,unsigned size,sf::Color color){
    sf::Text text(value,font,size);
    text.setFillColor(color);
    text.setPosition(x,y);
    window.draw(text);
}

void ChessGUI::drawPromotionMenu(){
    if(pendingPromotions.empty()){
        return;
    }
    sf::RectangleShape shade(sf::Vector2f(BOARD_SIZE,BOARD_SIZE));
    shade.setFillColor(sf::Color(0,0,0,125));
    window.draw(shade);

    sf::RectangleShape panel(sf::Vector2f(320.f,120.f));
    panel.setPosition(160.f,240.f);
    panel.setFillColor(sf::Color(45,45,45));
    window.draw(panel);
    drawText("Choose promotion",175.f,245.f,20);

    for(std::size_t i=0;i<pendingPromotions.size();i++){
        float x = 160.f + i*TILE_SIZE;
        sf::RectangleShape tile(sf::Vector2f(TILE_SIZE,TILE_SIZE));
        tile.setPosition(x,280.f);
        tile.setFillColor(i%2 ==0 ? sf::Color(240,217,181) : sf::Color(181,136,99));
        window.draw(tile);
        drawPiece(pendingPromotions[i].promotion,x,280.f);
    }
}

void ChessGUI::handlePromotionClick(int x,int y){
    if(x<160 || x>=480 || y<280 || y>=360){
        return ;
    }
    int idx = (x-160)/TILE_SIZE;

    if(idx < static_cast<int>(pendingPromotions.size())){
        applyMove(pendingPromotions[idx]);
    }
}

void ChessGUI::drawGameStatus(){
    if(status.empty()){
        return;
    }
    sf::RectangleShape banner(sf::Vector2f(BOARD_SIZE,80.f));
    banner.setPosition(0.f,280.f);
    banner.setFillColor(sf::Color(20,20,20,225));
    window.draw(banner);
    drawText(status,20.f,292.f,24);
}

void ChessGUI::undoTurn(){
    pendingPromotions.clear();
    clearSelection();
    int count = board.isWhiteToMove() ? 2 :1;
    while(count >0 && board.canUndo()){
        board.undoMove();
        count--;
    }
    refreshStatus();
}

void ChessGUI::restartGame(){
    board.initializeBoard();
    pendingPromotions.clear();
    clearSelection();
    refreshStatus();
}

void ChessGUI::handleKey(sf::Keyboard::Key key){
    if(key == sf::Keyboard::U){
        undoTurn();
    }
    else if(key == sf::Keyboard::R){
        restartGame();
    }
    else if(key == sf::Keyboard::Escape){
        pendingPromotions.clear();
        clearSelection();
    }
}