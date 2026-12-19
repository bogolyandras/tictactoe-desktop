#ifndef GAMEMODEL_H
#define GAMEMODEL_H

#include <expected>

#include "errors.h"
#include "table.h"
#include "ai/heuristicai.h"

enum class GameOutcome { None, HumanWon, HumanLost };

// Pure game logic: no windowing / UI dependencies.
class GameModel
{
    Table m_table;
    HeuristicAi m_ai;
    bool m_humanStarts = true;

    [[nodiscard]] auto opponentMove() -> std::expected<GameOutcome, GameError>;

public:
    GameModel(int fieldsX, int fieldsY);

    // Places the human mark (Naught), then lets the AI answer.
    // Errors: OutOfBounds, GameOver, NotYourTurn, CellOccupied (the human's move was
    // rejected, nothing changed); NoMovesLeft (the human's move was placed, the board is full).
    [[nodiscard]] auto placeHuman(Position p) -> std::expected<GameOutcome, GameError>;
    // Resets the table; the AI opens if the human does not start.
    // Errors: NoMovesLeft (only possible if the AI cannot open on the fresh table).
    [[nodiscard]] auto newGame() -> std::expected<GameOutcome, GameError>;
    // Restarts the game only if the table is untouched. Errors: as newGame.
    [[nodiscard]] auto setHumanStarts(bool humanStarts) -> std::expected<GameOutcome, GameError>;
    bool humanStarts() const { return m_humanStarts; }

    Table& table() { return m_table; }
};

#endif // GAMEMODEL_H
