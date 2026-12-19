#include "errors.h"

const char* describe(const MoveError e)
{
	switch (e) {
	case MoveError::OutOfBounds: return "OutOfBounds";
	case MoveError::GameOver: return "GameOver";
	case MoveError::NotYourTurn: return "NotYourTurn";
	case MoveError::CellOccupied: return "CellOccupied";
	}
	return "UnknownMoveError";
}

const char* describe(const AiError e)
{
	switch (e) {
	case AiError::NotStarted: return "NotStarted";
	case AiError::InvalidOpponentMove: return "InvalidOpponentMove";
	case AiError::NoMovesLeft: return "NoMovesLeft";
	}
	return "UnknownAiError";
}

std::string describe(const GameError& e)
{
	std::string text;
	switch (e.kind) {
	case GameErrorKind::OutOfBounds: text = "Move outside of the table"; break;
	case GameErrorKind::GameOver: text = "The game is over"; break;
	case GameErrorKind::NotYourTurn: text = "Not your turn"; break;
	case GameErrorKind::CellOccupied: text = "The cell is occupied"; break;
	case GameErrorKind::AiFailed:
		text = "The AI failed";
		if (e.aiCause) {
			text += std::string(" (") + describe(*e.aiCause) + ")";
		}
		break;
	case GameErrorKind::AiInvalidMove:
		text = "The AI proposed an invalid move";
		if (e.moveCause) {
			text += std::string(" (") + describe(*e.moveCause) + ")";
		}
		break;
	}
	if (e.position) {
		text += " at (" + std::to_string(e.position->x) + "," + std::to_string(e.position->y) + ")";
	}
	text += " after " + std::to_string(e.moveNumber) + " moves";
	return text;
}
