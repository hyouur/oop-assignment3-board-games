#pragma once

#include "BoardGame_Framework.h"
#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Smart AI - minimax + alpha beta
// شغال في اللعبتين لأنه بيستخدم functions البورد بس
class MinimaxPlayer : public bgf::Player<char> {
private:
    int max_depth;

protected:
    char opponent_symbol() const {
        return (symbol == 'X') ? 'O' : 'X';
    }

    // لما نوصل للـ max depth، default بترجع 0
    virtual int evaluate(const bgf::Board<char>&) const {
        return 0;
    }

private:
    // موجب = كويس للـ ai , سالب = وحش
    int minimax(bgf::Board<char>& b, int depth, bool ai_turn, int alpha, int beta) const {
        bgf::Player<char> me("me", symbol, bgf::PlayerType::AI);
        bgf::Player<char> opp("opp", opponent_symbol(), bgf::PlayerType::AI);

        // نشوف آخر واحد لعب كسب ولا خسر
        // - depth عشان يكسب أسرع
        const bgf::Player<char>& last = ai_turn ? opp : me;
        int sign = ai_turn ? -1 : 1;
        if (b.is_win(last))  return sign * (1000 - depth);
        if (b.is_lose(last)) return -sign * (1000 - depth);
        if (b.is_draw(last)) return 0;
        if (depth == max_depth) return evaluate(b);

        char s = ai_turn ? symbol : opponent_symbol();
        std::vector<bgf::Move<char>> moves = b.get_valid_moves(s);
        if (moves.empty()) return 0;

        // ai = max , الخصم = min
        int best = ai_turn ? -100000 : 100000;
        for (const auto& m : moves) {
            b.update_board(m);
            int score = minimax(b, depth + 1, !ai_turn, alpha, beta);
            b.undo_move(m); // undo

            if (ai_turn) { best = std::max(best, score); alpha = std::max(alpha, best); }
            else         { best = std::min(best, score); beta = std::min(beta, best); }
            if (beta <= alpha) break; // pruning
        }
        return best;
    }

public:
    MinimaxPlayer(std::string name, char symbol, int max_depth)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI), max_depth(max_depth) {}

    std::optional<bgf::Move<char>> choose_move() override {
        const bgf::Board<char>* board = get_board_ptr();
        if (!board) return std::nullopt;

        std::unique_ptr<bgf::Board<char>> sim = board->clone(); // copy عشان منبوظش البورد
        if (!sim) return std::nullopt;

        std::vector<bgf::Move<char>> moves = sim->get_valid_moves(symbol);
        if (moves.empty()) return std::nullopt;

        int best_score = -100000;
        bgf::Move<char> best_move = moves[0];
        for (const auto& m : moves) {
            sim->update_board(m);
            int score = minimax(*sim, 1, false, -100000, 100000);
            sim->undo_move(m);
            if (score > best_score) { best_score = score; best_move = m; }
        }
        return best_move;
    }
};
