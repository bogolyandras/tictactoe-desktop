#include "gamemodel.h"

#include "ai/tableviewimpl.h"

GameModel::GameModel(const int fieldsX, const int fieldsY) :
    m_table(fieldsX, fieldsY)
{}

GameOutcome GameModel::opponentMove()
{
    TableViewImplementation tw(&m_table, FieldState::Cross);
    const Position p = m_ai.calculateAnswer(&tw);
    m_table.mark(p, FieldState::Cross);
    return m_table.getTableState() == TableState::CrossWins ? GameOutcome::HumanLost : GameOutcome::None;
}

GameModel::MoveResult GameModel::placeHuman(const Position p)
{
    if (!m_table.mark(p, FieldState::Naught)) {
        return { false, GameOutcome::None };
    }
    if (m_table.getTableState() == TableState::NaughtWins) {
        // Game over: the opponent does not answer a winning move.
        return { true, GameOutcome::HumanWon };
    }
    return { true, opponentMove() };
}

GameOutcome GameModel::newGame()
{
    m_table.reset();
    return m_humanStarts ? GameOutcome::None : opponentMove();
}

GameOutcome GameModel::setHumanStarts(const bool humanStarts)
{
    m_humanStarts = humanStarts;
    if (m_table.getTableState() == TableState::AnybodyToPlace) {
        return newGame();
    }
    return GameOutcome::None;
}
