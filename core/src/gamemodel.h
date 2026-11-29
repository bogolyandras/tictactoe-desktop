#ifndef GAMEMODEL_H
#define GAMEMODEL_H

#include "table.h"
#include "ai/heuristicai.h"

enum class GameOutcome { None, HumanWon, HumanLost };

// Pure game logic: no windowing / UI dependencies.
class GameModel
{
    Table m_table;
    HeuristicAi m_ai;
    bool m_humanStarts = true;

    GameOutcome opponentMove();

public:
    GameModel(int fieldsX, int fieldsY);

    struct MoveResult
    {
        bool accepted;
        GameOutcome outcome;
    };

    // Places the human mark (Naught), then lets the AI answer.
    MoveResult placeHuman(Position p);
    // Resets the table; the AI opens if the human does not start.
    GameOutcome newGame();
    // Restarts the game only if the table is untouched.
    GameOutcome setHumanStarts(bool humanStarts);
    bool humanStarts() const { return m_humanStarts; }

    Table& table() { return m_table; }
};

#endif // GAMEMODEL_H
