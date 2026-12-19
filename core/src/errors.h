#ifndef ERRORS_H
#define ERRORS_H

// Error types returned through std::expected<T, E> by the core library.
// Each function declares the exact set of errors it can produce in its signature.
// Exceptions are reserved for broken invariants (e.g. a Table constructed with an
// impossible size) and allocation failure.

// A Position does not lie on the table.
struct OutOfBounds {};

// Table::mark
enum class MarkError { OutOfBounds, GameOver, NotYourTurn, CellOccupied };

// Ai::calculateAnswer
enum class AiError { OutOfBounds, NoMovesLeft };

// GameModel operations: the union of the errors of everything they call.
enum class GameError { OutOfBounds, GameOver, NotYourTurn, CellOccupied, NoMovesLeft };

constexpr GameError toGameError(const MarkError e)
{
	switch (e) {
	case MarkError::OutOfBounds: return GameError::OutOfBounds;
	case MarkError::GameOver: return GameError::GameOver;
	case MarkError::NotYourTurn: return GameError::NotYourTurn;
	case MarkError::CellOccupied: return GameError::CellOccupied;
	}
	return GameError::OutOfBounds;
}

constexpr GameError toGameError(const AiError e)
{
	switch (e) {
	case AiError::OutOfBounds: return GameError::OutOfBounds;
	case AiError::NoMovesLeft: return GameError::NoMovesLeft;
	}
	return GameError::OutOfBounds;
}

#endif // ERRORS_H
