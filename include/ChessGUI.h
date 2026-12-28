#pragma once

#include <vector>
#include <SFML/Graphics.hpp>
#include "Board.h"
#include "Search.h"
#include <map>
#include <string>
#include <cstdint>

class ChessGUI{
private :
    static constexpr int TILE_SIZE = 80;
    static constexpr int BOARD_SIZE = 640;
    static constexpr int SEARCH_DEPTH = 4;

    sf::RenderWindow window;
    Board board;
    void drawBoard();
    sf::Font font;
    std::map<char,sf::Texture> textures;
    void loadAssets();
    void drawPieces();
    void drawPiece(char piece,float x,float y);
    int selectedRow =-1;
    int selectedCol =-1;
    std::vector<Move> selectedMoves;
    void handleClick(int x,int y);
    void clearSelection();
    void applyMove(Move move);
    void drawHighlights();
    std::string status;
    void updateEngine();
    void refreshStatus();
    std::vector<Move> pendingPromotions;
    void drawPromotionMenu();
    void handlePromotionClick(int x,int y);
    void drawGameStatus();
    void drawText(const sf::String& value ,float x,float y,unsigned size=20,sf::Color color=sf::Color::White);
    void undoTurn();
    void restartGame();
    void handleKey(sf::Keyboard::Key key);
public :
    ChessGUI();
    void run();
};