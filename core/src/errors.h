#ifndef ERRORS_H
#define ERRORS_H

#include <cstddef>
#include <optional>
#include <string>

#include "grid.h"

// Error types returned through std::expected<T, E> by the core library.
// Each function declares the exact set of errors it can produce in its signature.
// Exceptions are reserved for broken invariants (e.g. a Grid with no cells)
// and allocation failure.

// A Position does not lie on the table.
struct OutOfBounds {};

// Board::place
enum class MoveError { OutOfBounds, GameOver, NotYourTurn, CellOccupied };

// Ai::play
enum class AiError {
	NotStarted,            // play() before newGame()
	InvalidOpponentMove,   // the reported opponent move is out of bounds or on an occupied cell
	NoMovesLeft            // no empty cell to answer on
};

enum class GameErrorKind {
	// The human's move was rejected; nothing changed.
	OutOfBounds, GameOver, NotYourTurn, CellOccupied,
	// AI faults. The AI and the board may disagree from here on: the game is faulted
	// and every operation fails with the same error until newGame().
	AiFailed,        // the AI itself returned an AiError
	AiInvalidMove    // the AI answered with a move the board rejected
};

// Errors of GameModel operations, with enough context to debug them.
struct GameError {
	GameErrorKind kind = GameErrorKind::OutOfBounds;
	std::optional<Position> position;   // the offending cell: the human's or the AI's
	std::optional<MoveError> moveCause; // AiInvalidMove: why the board rejected the AI's move
	std::optional<AiError> aiCause;     // AiFailed: what the AI reported
	size_t moveNumber = 0;              // number of moves on the board when the error happened

	// True for the errors that only mean "this click was not a legal move".
	[[nodiscard]] constexpr bool isRejectedHumanMove() const
	{
		return kind != GameErrorKind::AiFailed && kind != GameErrorKind::AiInvalidMove;
	}
};

[[nodiscard]] const char* describe(MoveError e);
[[nodiscard]] const char* describe(AiError e);
// Human readable one-line description, e.g. "AI proposed (7,3) after 14 moves: CellOccupied".
[[nodiscard]] std::string describe(const GameError& e);

#endif // ERRORS_H
