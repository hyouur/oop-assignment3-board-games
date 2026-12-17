#include "EngineSession.h"

#include "../../5x5_game.h"
#include "../../Diamond_XO.h"
#include "../../FourByFour_game.h"
#include "../../FourInRow_Game.h"
#include "../../Infinity_game.h"
#include "../../Minimax_AI.h"
#include "../../Misere_XO.h"
#include "../../Numerical_XO.h"
#include "../../Pyramid_game.h"
#include "../../SUS_Game.h"
#include "../../Word_game.h"
#include "../../XO_Game.h"
#include "../../memory_XO.h"

#include <QFile>

namespace {

struct Request {
    Opponent opponent;
    std::string one;
    std::string two;
};

// Builds both players. makeRandom / makeSmart create the computer player.
template <typename T, typename BoardT, typename Smart, typename Random>
std::unique_ptr<GameSession> start(const Request& request, T first, T second,
                                   SessionRules<BoardT> rules, Smart makeSmart, Random makeRandom) {
    using Human = bgf::Player<T>;
    std::shared_ptr<Human> two;
    switch (request.opponent) {
    case Opponent::Friend:
        two = std::make_shared<Human>(request.two, second, bgf::PlayerType::HUMAN); break;
    case Opponent::Random:
        two = makeRandom(QStringLiteral("Random computer").toStdString(), second); break;
    case Opponent::Smart:
        two = makeSmart(QStringLiteral("Smart computer").toStdString(), second); break;
    }
    if (!two) return nullptr;
    std::array<std::shared_ptr<Human>, 2> players{
        std::make_shared<Human>(request.one, first, bgf::PlayerType::HUMAN), two };
    return std::make_unique<EngineSession<T, BoardT>>(std::make_shared<BoardT>(), players, std::move(rules));
}

template <typename T, typename BoardT, typename Smart>
std::unique_ptr<GameSession> start(const Request& request, T first, T second,
                                   SessionRules<BoardT> rules, Smart makeSmart) {
    return start<T, BoardT>(request, first, second, std::move(rules), makeSmart,
        [](const std::string& name, T symbol) -> std::shared_ptr<bgf::Player<T>> {
            return std::make_shared<bgf::RandomPlayer<T>>(name, symbol);
        });
}

template <typename PlayerT>
auto smart() {
    return [](const std::string& name, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        return std::make_shared<PlayerT>(name, symbol);
    };
}

// For games without a smart player.
template <typename T>
auto noSmart() {
    return [](const std::string&, T) -> std::shared_ptr<bgf::Player<T>> { return nullptr; };
}

template <typename BoardT>
SessionRules<BoardT> lineGame(int length) {
    SessionRules<BoardT> rules;
    rules.lineLength = length;
    return rules;
}

} // namespace

std::unique_ptr<GameSession> GameSessionFactory::create(GameId id, Opponent opponent,
                                                        const QString& playerOne, const QString& playerTwo,
                                                        QString* error) {
    const Request request{ opponent, playerOne.toStdString(), playerTwo.toStdString() };
    std::unique_ptr<GameSession> session;

    switch (id) {
    case GameId::ClassicXO:
        session = start<char, XOBoard>(request, 'X', 'O', lineGame<XOBoard>(3), smart<XOMinimaxPlayer>());
        break;

    case GameId::Sus: {
        SessionRules<SUSBoard> rules;
        rules.blank = SUSBoard::BLANK;
        rules.marks = { QStringLiteral("S"), QStringLiteral("U") };
        rules.scores = [](const SUSBoard& b) { return QVector<int>{ b.get_score('S'), b.get_score('U') }; };
        session = start<char, SUSBoard>(request, 'S', 'U', rules, smart<SUSMinimaxPlayer>());
        break;
    }
    case GameId::FourInRow: {
        auto rules = lineGame<FourInRowBoard>(4);
        rules.blank = FourInRowBoard::BLANK;
        rules.input = InputStyle::DropInColumn;
        session = start<char, FourInRowBoard>(request, 'X', 'O', rules, smart<FourInRowMinimaxPlayer>());
        break;
    }
    case GameId::FiveByFive: {
        SessionRules<FiveBoard> rules;
        rules.scores = [](const FiveBoard& b) { return QVector<int>{ b.score('X'), b.score('O') }; };
        session = start<char, FiveBoard>(request, 'X', 'O', rules, smart<FiveSmartPlayer>());
        break;
    }
    case GameId::Word: {
        // WordBoard reads "dic.txt" from the working directory (see main.cpp).
        if (!QFile::exists(QStringLiteral("dic.txt"))) {
            if (error) *error = QStringLiteral("The word list dic.txt is missing. Put it next to the program and try again.");
            return nullptr;
        }
        SessionRules<WordBoard> rules;
        rules.input = InputStyle::PickLetter;
        rules.marks = { QStringLiteral("A"), QStringLiteral("Z") };
        session = start<char, WordBoard>(request, 'X', 'O', rules, smart<WordSmartPlayer>(),
            [](const std::string& name, char symbol) -> std::shared_ptr<bgf::Player<char>> {
                return std::make_shared<WordRandomPlayer>(name, symbol);
            });
        break;
    }
    case GameId::Misere:
        session = start<char, MisereBoard>(request, 'X', 'O', lineGame<MisereBoard>(3),
            [](const std::string& name, char symbol) -> std::shared_ptr<bgf::Player<char>> {
                return std::make_shared<MinimaxPlayer>(name, symbol, 9);
            });
        break;

    case GameId::Diamond: {
        auto rules = lineGame<DiamondBoard>(3);
        rules.blank = '.';
        rules.outside = ' ';
        session = start<char, DiamondBoard>(request, 'X', 'O', rules,
            [](const std::string& name, char symbol) -> std::shared_ptr<bgf::Player<char>> {
                return std::make_shared<DiamondAIPlayer>(name, symbol, 3);
            });
        break;
    }
    case GameId::FourByFour: {
        auto rules = lineGame<FourByFourBoard>(3);
        rules.input = InputStyle::SlidePiece;
        session = start<char, FourByFourBoard>(request, 'X', 'O', rules, smart<FourByFourMinimaxPlayer>());
        break;
    }
    case GameId::Pyramid: {
        auto rules = lineGame<PyramidBoard>(3);
        rules.outside = '#';
        session = start<char, PyramidBoard>(request, 'X', 'O', rules, smart<PyramidMinimaxPlayer>());
        break;
    }
    case GameId::Numerical: {
        auto rules = lineGame<NumericalBoard>(3);
        rules.blank = NumericalBoard::BLANK;
        rules.input = InputStyle::PickNumber;
        rules.marks = { QStringLiteral("1"), QStringLiteral("2") };
        session = start<int, NumericalBoard>(request, 1, 2, rules, noSmart<int>());
        break;
    }
    case GameId::Infinity:
        session = start<char, InfinityBoard>(request, 'X', 'O', lineGame<InfinityBoard>(3), noSmart<char>());
        break;

    case GameId::Memory: {
        auto rules = lineGame<MemoryBoard>(3);
        rules.hideMarks = true;
        session = start<char, MemoryBoard>(request, 'X', 'O', rules, noSmart<char>());
        break;
    }
    }
    if (!session && error) *error = QStringLiteral("This opponent is not available in this game.");
    return session;
}
