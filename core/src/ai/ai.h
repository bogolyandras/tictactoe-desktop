#ifndef AI_H
#define AI_H

#include <expected>
#include <memory>
#include <optional>

#include "../errors.h"
#include "../grid.h"
#include "../winlines.h"

// An opponent algorithm. It keeps its own representation of the game, in whatever form
// suits it (counters, bitboards, hashes, ...); it is only told about the moves.
class Ai {
public:
	virtual ~Ai() = default;

	// Starts a fresh game on the grid of the lines. Discards any previous state.
	virtual void newGame(std::shared_ptr<const WinLines> lines, Mark mySide) = 0;

	// Reports the opponent's move (nullopt only when the AI opens the game), then answers.
	// The AI applies its own answer to its state before returning it, so the caller
	// must place exactly that move.
	[[nodiscard]] virtual auto play(std::optional<Position> opponent) -> std::expected<Position, AiError> = 0;
};

#endif // AI_H
