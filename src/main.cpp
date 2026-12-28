#include <iostream>
#include <chrono>
#include <cassert>
#include <array>

#include "Board.h"
#include "MoveGenerator.h"
#include "Search.h"
#include "Evaluator.h"
#include "ChessGUI.h"

int main(){
    ChessGUI gui;
    gui.run();
    return 0;
}