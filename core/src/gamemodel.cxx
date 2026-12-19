#include "gamemodel.h"

#include "ai/tableviewimpl.h"

GameModel::GameModel(const int fieldsX, const int fieldsY) :
    m_table(fieldsX, fieldsY)
{}

auto GameModel::opponentMove() -> std::expected<GameOutcome, GameError>
{
    TableViewImplementation tw(&m_table, FieldState::Cross);
    const auto answer = m_ai.calculateAnswer(&tw);
    if (!answer) {
        return std::unexpected(toGameError(answer.error()));
    }
    if (const auto marked = m_table.mark(*answer, FieldState::Cross); !marked) {
        return std::unexpected(toGameError(marked.error()));
    }
    return m_table.getTableState() == TableState::CrossWins ? GameOutcome::HumanLost : GameOutcome::None;
}

auto GameModel::placeHuman(const Position p) -> std::expected<GameOutcome, GameError>
{
    if (const auto marked = m_table.mark(p, FieldState::Naught); !marked) {
        return std::unexpected(toGameError(marked.error()));
    }
    if (m_table.getTableState() == TableState::NaughtWins) {
        // Game over: the opponent does not answer a winning move.
        return GameOutcome::HumanWon;
    }
    return opponentMove();
}

auto GameModel::newGame() -> std::expected<GameOutcome, GameError>
{
    m_table.reset();
    if (m_humanStarts) {
        return GameOutcome::None;
    }
    return opponentMove();
}

auto GameModel::setHumanStarts(const bool humanStarts) -> std::expected<GameOutcome, GameError>
{
    m_humanStarts = humanStarts;
    if (m_table.getTableState() == TableState::AnybodyToPlace) {
        return newGame();
    }
    return GameOutcome::None;
}
