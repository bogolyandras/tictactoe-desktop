#ifndef TURNRESULT_H
#define TURNRESULT_H

#include <optional>

#include "grid.h"

enum class GameOutcome { None, HumanWon, HumanLost, Draw };

// What a GameModel operation reports: the new moves, in the order
// they were made, and how the game stands afterwards. The state itself is read from board().
struct TurnResult {
	std::optional<Move> human;   // empty when the operation placed no human move
	std::optional<Move> ai;      // empty when the AI did not answer
	GameOutcome outcome = GameOutcome::None;
};

#endif // TURNRESULT_H
