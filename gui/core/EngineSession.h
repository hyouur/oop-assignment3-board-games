#pragma once

#include "GameSession.h"
#include "../../BoardGame_Framework.h"
#include <QThread>
#include <array>
#include <functional>
#include <type_traits>

enum class InputStyle { Place, DropInColumn, SlidePiece, PickNumber, PickLetter };

// The few things about a board that its class does not expose publicly.
template <typename BoardT>
struct SessionRules {
    InputStyle input = InputStyle::Place;
    int blank = ' ';
    int outside = -1;             // value of cells that are not part of the board
    int lineLength = 0;           // line to highlight when the game ends, 0 = none
    bool hideMarks = false;       // Memory
    std::array<QString, 2> marks{ QStringLiteral("X"), QStringLiteral("O") };
    std::function<QVector<int>(const BoardT&)> scores;
};

template <typename T, typename BoardT>
class EngineSession final : public GameSession {
public:
    using PlayerPtr = std::shared_ptr<bgf::Player<T>>;

    EngineSession(std::shared_ptr<BoardT> board, std::array<PlayerPtr, 2> players,
                  SessionRules<BoardT> rules)
        : m_board(board), m_players(players), m_rules(std::move(rules)),
          m_engine(std::make_shared<bgf::GameEngine<T>>(board, players)) {
        m_cells.resize(rows() * columns());
        takeSnapshot();
    }

    int rows() const override { return m_board->get_rows(); }
    int columns() const override { return m_board->get_columns(); }
    CellView cell(int r, int c) const override { return m_cells.at(r * columns() + c); }

    int currentSide() const override { return m_side; }
    bool isFinished() const override { return m_finished; }
    int winner() const override { return m_winner; }
    bool isComputerTurn() const override {
        return !m_finished && m_players[m_side]->get_type() != bgf::PlayerType::HUMAN;
    }
    QString playerName(int side) const override {
        return QString::fromStdString(m_players[side]->get_name());
    }
    QString sideMark(int side) const override { return m_rules.marks[side]; }
    QVector<int> scores() const override { return m_scores; }
    QPoint lastMove() const override { return m_last; }

    QStringList tokens() const override { return m_tokens; }
    QString token() const override { return m_token; }
    void setToken(const QString& token) override {
        if (!m_tokens.contains(token) || token == m_token) return;
        m_token = token;
        emit changed();
    }

    void activateCell(int r, int c) override {
        if (m_busy || m_finished || isComputerTurn() || !m_board->in_bounds(r, c)) return;
        const T symbol = m_players[m_side]->get_symbol();

        switch (m_rules.input) {
        case InputStyle::Place:
            submit(bgf::Move<T>(r, c, symbol), QStringLiteral("That cell is taken."));
            break;
        case InputStyle::DropInColumn: {
            int row = -1;
            for (int i = 0; i < rows(); ++i)
                if (cell(i, c).kind == CellView::Empty) row = i;   // lowest empty one
            submit(bgf::Move<T>(row, c, symbol), QStringLiteral("That column is full."));
            break;
        }
        case InputStyle::SlidePiece:
            slide(r, c, symbol);
            break;
        case InputStyle::PickNumber:
            if (m_token.isEmpty()) { emit rejected(QStringLiteral("Pick a number first.")); return; }
            submit(bgf::Move<T>(r, c, static_cast<T>(m_token.toInt())), QStringLiteral("That cell is taken."));
            break;
        case InputStyle::PickLetter:
            if (m_token.isEmpty()) { emit rejected(QStringLiteral("Pick a letter first.")); return; }
            submit(bgf::Move<T>(r, c, static_cast<T>(m_token.at(0).toLatin1())), QStringLiteral("That cell is taken."));
            break;
        }
    }

    void playComputerTurn() override {
        if (m_busy || !isComputerTurn()) return;
        m_busy = true;
        // The views only read the snapshot, so the engine is free to think in
        // the background. The lambda keeps the engine alive if we are closed.
        auto engine = m_engine;
        QThread* worker = QThread::create([engine] { engine->step_ai(); });
        connect(worker, &QThread::finished, this, [this] {
            m_busy = false;
            takeSnapshot();
            emit changed();
        });
        connect(worker, &QThread::finished, worker, &QObject::deleteLater);
        worker->start();
    }

private:
    void submit(const bgf::Move<T>& move, const QString& reason) {
        if (!m_engine->submit_move(move)) { emit rejected(reason); return; }
        m_origin = QPoint(-1, -1);
        takeSnapshot();
        emit changed();
    }

    void slide(int r, int c, T symbol) {
        const CellView clicked = cell(r, c);
        if (clicked.kind == CellView::Mark && clicked.owner == m_side) {
            m_origin = QPoint(c, r);
            markSlideTargets(symbol);
            emit changed();
        } else if (m_origin.x() < 0) {
            emit rejected(QStringLiteral("Pick one of your pieces first."));
        } else {
            submit(bgf::Move<T>(r, c, symbol, m_origin.y(), m_origin.x()),
                   QStringLiteral("Pieces move one cell up, down, left or right."));
        }
    }

    void markSlideTargets(T symbol) {
        for (CellView& view : m_cells) view.selected = view.target = false;
        m_cells[m_origin.y() * columns() + m_origin.x()].selected = true;
        for (const auto& move : m_board->get_valid_moves(symbol))
            if (*move.get_from_x() == m_origin.y() && *move.get_from_y() == m_origin.x())
                m_cells[move.get_x() * columns() + move.get_y()].target = true;
    }

    int ownerOf(T value, int mover) const {
        if constexpr (std::is_same_v<T, int>) return value % 2 == 1 ? 0 : 1;
        else {
            if (m_rules.input == InputStyle::PickLetter) return mover;
            return value == m_players[0]->get_symbol() ? 0 : 1;
        }
    }

    static QString textOf(T value) {
        if constexpr (std::is_same_v<T, int>) return QString::number(value);
        else return QString(QLatin1Char(value)).toUpper();
    }

    // Copies everything the views need out of the engine.
    void takeSnapshot() {
        const int mover = m_side;
        const auto shown = m_board->get_display_matrix();
        const auto& real = m_board->get_board_matrix();
        m_finished = m_engine->get_status() != bgf::GameStatus::IN_PROGRESS;

        for (int r = 0; r < rows(); ++r) {
            for (int c = 0; c < columns(); ++c) {
                CellView& view = m_cells[r * columns() + c];
                const CellView::Kind oldKind = view.kind;
                const T value = real[r][c];
                const int oldOwner = view.owner;
                view = CellView();
                if (value == static_cast<T>(m_rules.blank)) { view.kind = CellView::Empty; }
                else if (m_rules.outside >= 0 && value == static_cast<T>(m_rules.outside)) { continue; }
                else {
                    const bool isNew = oldKind == CellView::Empty;
                    view.kind = CellView::Mark;
                    view.text = textOf(value);
                    view.owner = isNew || oldOwner < 0 ? ownerOf(value, mover) : oldOwner;
                    view.fading = shown[r][c] != value && !m_rules.hideMarks;
                    if (m_rules.hideMarks && !m_finished) {
                        view.kind = CellView::Hidden;
                        view.text = QStringLiteral("?");
                    }
                    if (isNew) m_last = QPoint(c, r);
                }
            }
        }

        m_scores = m_rules.scores ? m_rules.scores(*m_board) : QVector<int>();
        m_side = &m_engine->get_current_player() == m_players[0].get() ? 0 : 1;

        if (m_finished) {
            // After a WIN or LOSE the engine keeps the turn on the last mover.
            switch (m_engine->get_status()) {
            case bgf::GameStatus::WIN:  m_winner = m_side; break;
            case bgf::GameStatus::LOSE: m_winner = 1 - m_side; break;
            default:                    m_winner = -1; break;
            }
            if (m_winner >= 0) highlightLines();
        }
        refreshTokens();
    }

    void highlightLines() {
        const int n = m_rules.lineLength;
        if (n == 0) return;
        const int owner = m_side;   // the line always belongs to the last mover
        const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
        auto at = [&](int r, int c) -> CellView* {
            return m_board->in_bounds(r, c) ? &m_cells[r * columns() + c] : nullptr;
        };
        for (int r = 0; r < rows(); ++r)
            for (int c = 0; c < columns(); ++c)
                for (const auto& d : dirs) {
                    QVector<CellView*> line;
                    int sum = 0;
                    for (int k = 0; k < n; ++k) {
                        CellView* view = at(r + k * d[0], c + k * d[1]);
                        if (!view || view->kind != CellView::Mark) break;
                        if (m_rules.input != InputStyle::PickNumber && view->owner != owner) break;
                        sum += view->text.toInt();
                        line << view;
                    }
                    if (line.size() < n) continue;
                    if (m_rules.input == InputStyle::PickNumber && sum != 15) continue;
                    for (CellView* view : line) view->highlighted = true;
                }
    }

    void refreshTokens() {
        m_tokens.clear();
        if (!m_finished && !isComputerTurn()) {
            if (m_rules.input == InputStyle::PickLetter) {
                for (char letter = 'A'; letter <= 'Z'; ++letter) m_tokens << QString(QLatin1Char(letter));
            } else if (m_rules.input == InputStyle::PickNumber) {
                for (const auto& move : m_board->get_valid_moves(m_players[m_side]->get_symbol())) {
                    const QString number = textOf(move.get_symbol());
                    if (!m_tokens.contains(number)) m_tokens << number;
                }
            }
        }
        if (!m_tokens.contains(m_token)) m_token.clear();
    }

    std::shared_ptr<BoardT> m_board;
    std::array<PlayerPtr, 2> m_players;
    SessionRules<BoardT> m_rules;
    std::shared_ptr<bgf::GameEngine<T>> m_engine;

    QVector<CellView> m_cells;
    QVector<int> m_scores;
    QStringList m_tokens;
    QString m_token;
    QPoint m_origin{ -1, -1 };
    QPoint m_last{ -1, -1 };
    int m_side = 0;
    int m_winner = -1;
    bool m_finished = false;
    bool m_busy = false;
};
