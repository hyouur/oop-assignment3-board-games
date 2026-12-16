#pragma once

#include "BoardGame_Framework.h"
#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Smart AI لاعب ذكي بيستخدم خوارزمية Minimax
// نفس اللاعب ده بيشتغل في Misere وفي Diamond من غير أي تعديل،
// لأنه بيتعامل مع البورد عن طريق الدوال العامة بتاعة bgf::Board بس
// (get_valid_moves, update_board, undo_move, is_win, is_lose, is_draw, clone)
class MinimaxPlayer : public bgf::Player<char> {
private:
    int max_depth; // أقصى عدد حركات قدام الـ AI بيفكر فيهم

protected:
    // رمز الخصم: لو أنا X يبقى هو O والعكس
    char opponent_symbol() const {
        return (symbol == 'X') ? 'O' : 'X';
    }

    // تقييم البورد لما الـ AI يوصل لآخر عمق واللعبة لسه ما خلصتش
    // هنا بترجع 0 (يعني "مش عارف")، وأي لعبة محتاجة تقييم أذكى تعمل override ليها
    virtual int evaluate(const bgf::Board<char>&) const {
        return 0;
    }

private:
    // قلب الخوارزمية: بتجرب كل الحركات الجاية وترجع تقييم البورد من ناحية الـ AI
    // رقم موجب = كويس للـ AI، سالب = وحش، 0 = تعادل
    // ai_turn: هل الدور دلوقتي على الـ AI ولا على الخصم
    // alpha و beta: بيخلونا نوقف بدري لما نعرف إن فرع معين مش هيفرق (alpha-beta pruning)
    int minimax(bgf::Board<char>& b, int depth, bool ai_turn, int alpha, int beta) const {
        bgf::Player<char> me("me", symbol, bgf::PlayerType::AI);
        bgf::Player<char> opp("opp", opponent_symbol(), bgf::PlayerType::AI);

        // الأول نشوف آخر واحد لعب: كسب؟ خسر؟ تعادل؟
        // (بنطرح depth عشان الـ AI يفضّل يكسب بدري ويأخر الخسارة)
        const bgf::Player<char>& last = ai_turn ? opp : me;
        int sign = ai_turn ? -1 : 1; // لو آخر واحد لعب هو الـ AI يبقى نتيجته موجبة
        if (b.is_win(last))  return sign * (1000 - depth);
        if (b.is_lose(last)) return -sign * (1000 - depth);
        if (b.is_draw(last)) return 0;
        if (depth == max_depth) return evaluate(b); // وصلنا لآخر عمق: نقيّم البورد بالتقريب

        char s = ai_turn ? symbol : opponent_symbol();
        std::vector<bgf::Move<char>> moves = b.get_valid_moves(s);
        if (moves.empty()) return 0;

        // الـ AI بيدور على أكبر تقييم، والخصم (المفروض بيلعب أحسن لعب) بيدور على أصغر تقييم
        int best = ai_turn ? -100000 : 100000;
        for (const auto& m : moves) {
            b.update_board(m);                                     // جرّب الحركة
            int score = minimax(b, depth + 1, !ai_turn, alpha, beta);
            b.undo_move(m);                                        // رجّعها زي ما كانت

            if (ai_turn) { best = std::max(best, score); alpha = std::max(alpha, best); }
            else         { best = std::min(best, score); beta = std::min(beta, best); }
            if (beta <= alpha) break; // باقي الحركات مش هتغيّر القرار
        }
        return best;
    }

public:
    MinimaxPlayer(std::string name, char symbol, int max_depth)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI), max_depth(max_depth) {}

    // بيجرب كل حركة متاحة على نسخة من البورد، ويختار الحركة اللي ليها أعلى تقييم
    std::optional<bgf::Move<char>> choose_move() override {
        const bgf::Board<char>* board = get_board_ptr();
        if (!board) return std::nullopt;

        std::unique_ptr<bgf::Board<char>> sim = board->clone(); // نسخة عشان منبوظش البورد الحقيقي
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
