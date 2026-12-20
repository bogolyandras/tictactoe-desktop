#include "gamemodel.h"

#include <stdexcept>

#include "ai/heuristicai.h"

namespace {

GameErrorKind toKind(const MoveError e)
{
    switch (e) {
    case MoveError::OutOfBounds: return GameErrorKind::OutOfBounds;
    case MoveError::GameOver: return GameErrorKind::GameOver;
    case MoveError::NotYourTurn: return GameErrorKind::NotYourTurn;
    case MoveError::CellOccupied: return GameErrorKind::CellOccupied;
    }
    return GameErrorKind::OutOfBounds;
}

GameRules checked(const GameRules& rules)
{
    if (rules.validate()) {
        throw std::invalid_argument("invalid game rules");
    }
    return rules;
}

}

GameModel::GameModel(const GameRules rules, std::unique_ptr<Ai> ai) :
    m_rules{ checked(rules) },
    m_lines{ std::make_shared<const WinLines>(Grid(rules.width, rules.height), rules.winLength) },
    m_board(m_lines),
    m_ai{ ai ? std::move(ai) : std::make_unique<HeuristicAi>() }
{
    m_ai->newGame(m_lines, opposite(m_humanMark));
}

auto GameModel::fault(GameError error) -> std::unexpected<GameError>
{
    error.moveNumber = m_board.history().size();
    m_fault = error;
    return std::unexpected(error);
}

// Lets the AI answer the given human move (nullopt: the AI opens) and fills in the turn.
auto GameModel::answer(TurnResult turn, const std::optional<Position> humanMove) -> std::expected<TurnResult, GameError>
{
    const Mark aiMark = opposite(m_humanMark);

    const auto position = m_ai->play(humanMove);
    if (!position) {
        return fault({ .kind = GameErrorKind::AiFailed, .aiCause = position.error() });
    }

    // The AI has applied its answer to its own state already: if the board does not
    // accept it, the two have diverged for good.
    const auto placed = m_board.place({ *position, aiMark });
    if (!placed) {
        return fault({ .kind = GameErrorKind::AiInvalidMove, .position = *position, .moveCause = placed.error() });
    }

    turn.ai = placed->move;
    switch (placed->status) {
    case GameStatus::Won: turn.outcome = GameOutcome::HumanLost; break;
    case GameStatus::Draw: turn.outcome = GameOutcome::Draw; break;
    case GameStatus::InProgress: turn.outcome = GameOutcome::None; break;
    }
    return turn;
}

auto GameModel::placeHuman(const Position p) -> std::expected<TurnResult, GameError>
{
    if (m_fault) {
        return std::unexpected(*m_fault);
    }

    const auto placed = m_board.place({ p, m_humanMark });
    if (!placed) {
        return std::unexpected(GameError{
            .kind = toKind(placed.error()),
            .position = p,
            .moveNumber = m_board.history().size() });
    }

    TurnResult turn;
    turn.human = placed->move;
    if (placed->status == GameStatus::Won) {
        // Game over: the opponent does not answer a winning move.
        turn.outcome = GameOutcome::HumanWon;
        return turn;
    }
    if (placed->status == GameStatus::Draw) {
        turn.outcome = GameOutcome::Draw;
        return turn;
    }
    return answer(std::move(turn), p);
}

auto GameModel::newGame() -> std::expected<TurnResult, GameError>
{
    m_fault.reset();
    m_board.reset();
    m_ai->newGame(m_lines, opposite(m_humanMark));
    if (m_humanStarts) {
        return TurnResult{};
    }
    return answer(TurnResult{}, std::nullopt);
}

auto GameModel::setHumanStarts(const bool humanStarts) -> std::expected<TurnResult, GameError>
{
    m_humanStarts = humanStarts;
    if (m_board.history().empty()) {
        return newGame();
    }
    return TurnResult{};
}
