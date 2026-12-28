#include "Board.h"
#include "Search.h"
#include "MoveGenerator.h"
#include "perft.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cctype>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using Clock = std::chrono::steady_clock;
constexpr int RUNS = 3;

struct Position {
    const char* name;
    const char* fen;
    std::array<std::uint64_t,4> expectedPerft;
    int perftDepth;
};

constexpr Position positions[] = {
    {"Starting position",
     "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
     {20,400,8902,197281},4},
    {"Kiwipete",
     "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
     {48,2039,97862,4085603},3},
    {"Rook and pawn endgame",
     "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
     {14,191,2812,43238},4}
};

std::string moveText(const Move& move) {
    std::string text;
    text += static_cast<char>('a' + move.fromCol);
    text += static_cast<char>('8' - move.fromRow);
    text += static_cast<char>('a' + move.toCol);
    text += static_cast<char>('8' - move.toRow);
    if (move.type == MoveType::Promotion)
        text += static_cast<char>(std::tolower(static_cast<unsigned char>(move.promotion)));
    return text;
}

void verifyRestored(Board& board, const std::string& before) {
    // Each benchmark starts with a fresh FEN and an empty move history.
    if (board.getFEN() != before || board.canUndo())
        throw std::runtime_error("Board or move history was not restored!");
}

bool runPerft() {
    bool allPassed = true;
    std::cout << "\nPERFT (legal move generation)\n";
    for (const Position& position : positions) {
        Board board;
        board.loadFEN(position.fen);
        const std::string before = board.getFEN();
        for (int depth = 1; depth <= position.perftDepth; ++depth) {
            const auto start = Clock::now();
            const std::uint64_t nodes = Perft::perft(board, depth);
            const auto finish = Clock::now();
            const double ms = std::chrono::duration<double,std::milli>(finish-start).count();
            verifyRestored(board, before);
            const bool pass = nodes == position.expectedPerft[depth-1];
            allPassed &= pass;
            std::cout << position.name << " | depth " << depth
                      << " | got " << nodes
                      << " | expected " << position.expectedPerft[depth-1]
                      << " | " << ms << " ms | " << (pass ? "PASS" : "FAIL") << '\n';
        }
    }
    return allPassed;
}

using SearchFunction = SearchResult (*)(Board&, int, bool);

int benchmarkSearch(const Position& position, const char* algorithm,
                    SearchFunction search, int depth) {
    std::array<double,RUNS> times{};
    SearchResult first{};
    for (int run = 0; run < RUNS; ++run) {
        Board board;
        board.loadFEN(position.fen);
        const std::string before = board.getFEN();
        const bool white = board.isWhiteToMove();

        const auto start = Clock::now();
        const SearchResult result = search(board, depth, white);
        const auto finish = Clock::now();
        times[run] = std::chrono::duration<double,std::milli>(finish-start).count();

        verifyRestored(board, before);
        if (run == 0) {
            first = result;
        } else if (result.nodes != first.nodes || result.score != first.score) {
            throw std::runtime_error("Non-repeatable node count or score; check initialization.");
        }
    }

    std::sort(times.begin(), times.end());
    const double ms = times[RUNS/2];
    const double nps = ms > 0.0 ? first.nodes * 1000.0 / ms : 0.0;
    std::cout << algorithm << " | depth " << depth
              << " | nodes " << first.nodes << " | median " << ms
              << " ms | NPS " << std::setprecision(0) << nps
              << std::setprecision(3) << " | score " << first.score << " | best "
              << (first.bestMove ? moveText(*first.bestMove) : "(none)") << '\n';
    return first.score;
}

bool runSearch(int maxDepth) {
    const Position searchPositions[] = {
        positions[0],
        {"Middlegame", "r3k2r/ppp2ppp/2n5/3pp3/3PP3/2N5/PPP2PPP/R3K2R w KQkq - 0 1", {}, 0},
        positions[2]
    };
    bool allPassed = true;
    for (const Position& position : searchPositions) {
        std::cout << "\nSEARCH: " << position.name << '\n';
        for (int depth = 1; depth <= maxDepth; ++depth) {
            // Exhaustive searches become expensive very quickly.
            if (depth <= 3) {
                const int a = benchmarkSearch(position, "Minimax", Search::minimax, depth);
                const int b = benchmarkSearch(position, "Negamax", Search::negamax, depth);
                if (a != b) {
                    std::cerr << "FAIL: minimax and negamax scores differ.\n";
                    allPassed = false;
                }
            }
            // This is the user's current alpha-beta + move ordering + quiescence.
            benchmarkSearch(position, "AlphaBeta+MVV-LVA+QS", Search::alphaBeta, depth);
        }
    }
    return allPassed;
}

bool runTactics() {
    struct Tactic { const char* name; const char* fen; const char* expected; bool mate; };
    constexpr Tactic tests[] = {
        {"White mate in one", "7k/8/5KQ1/8/8/8/8/8 w - - 0 1", "", true},
        {"Black mate in one", "8/8/8/8/8/5kq1/8/7K b - - 0 1", "", true},
        {"Capture hanging queen", "7k/q7/8/8/8/8/R7/7K w - - 0 1", "a2a7", false}
    };
    bool allPassed = true;
    std::cout << "\nTACTICS (depth 1)\n";
    for (const Tactic& test : tests) {
        Board board;
        board.loadFEN(test.fen);
        const std::string before = board.getFEN();
        const auto result = Search::alphaBeta(board, 1, board.isWhiteToMove());
        verifyRestored(board, before);
        bool pass = false;
        std::string move = "(none)";
        if (result.bestMove) {
            move = moveText(*result.bestMove);
            if (test.mate) {
                board.makeMove(*result.bestMove);
                pass = MoveGenerator::isCheckmate(board);
                board.undoMove();
                verifyRestored(board, before);
            } else {
                pass = move == test.expected;
            }
        }
        allPassed &= pass;
        std::cout << test.name << " | best " << move << " | "
                  << (pass ? "PASS" : "FAIL") << '\n';
    }
    return allPassed;
}
}

int main(int argc, char** argv) {
    try {
        const int maxDepth = argc > 1 ? std::stoi(argv[1]) : 3;
        if (maxDepth < 1 || maxDepth > 5) {
            std::cerr << "Usage: ./benchmark [maximum search depth: 1-5]\n";
            return 1;
        }
        std::cout << std::fixed << std::setprecision(3);
        const bool perftOK = runPerft();
        if (!perftOK) {
            std::cerr << "Fix move generation before measuring search.\n";
            return 1;
        }
        // Untimed warm-up of each search entry point.
        Board warmup;
        warmup.initializeBoard();
        Search::minimax(warmup, 1, true);
        Search::negamax(warmup, 1, true);
        Search::alphaBeta(warmup, 1, true);

        const bool searchOK = runSearch(maxDepth);
        const bool tacticsOK = runTactics();
        return searchOK && tacticsOK ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << "Benchmark failed: " << error.what() << '\n';
        return 1;
    }
}