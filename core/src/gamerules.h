#ifndef GAMERULES_H
#define GAMERULES_H

#include <optional>

// The longest and shortest supported winning row. Sized arrays (the AI's threat histogram)
// use MaxWinLength; everything else takes the actual length at runtime.
inline constexpr int MinWinLength = 3;
inline constexpr int MaxWinLength = 5;
// Largest supported board side; keeps the AI's per-move scan fast.
inline constexpr int MaxBoardSide = 50;

enum class RulesError {
	WinLengthOutOfRange,   // not within MinWinLength..MaxWinLength
	BoardTooSmall,         // a side shorter than the winning row: nobody could ever win
	BoardTooLarge,         // a side above MaxBoardSide
};

// Everything that defines one variant of the game. Plain value, cheap to copy.
struct GameRules {
	int width = 35;
	int height = 25;
	int winLength = 5;

	// The standard 3x3 game, 3 in a row. The board size is fixed.
	[[nodiscard]] static constexpr GameRules threeInARow() { return { 3, 3, 3 }; }
	[[nodiscard]] static constexpr GameRules fourInARow(const int width = 15, const int height = 15)
	{
		return { width, height, 4 };
	}
	[[nodiscard]] static constexpr GameRules fiveInARow(const int width = 35, const int height = 25)
	{
		return { width, height, 5 };
	}

	// nullopt when the rules are playable.
	[[nodiscard]] constexpr auto validate() const -> std::optional<RulesError>
	{
		if (winLength < MinWinLength || winLength > MaxWinLength) {
			return RulesError::WinLengthOutOfRange;
		}
		if (width < winLength || height < winLength) {
			return RulesError::BoardTooSmall;
		}
		if (width > MaxBoardSide || height > MaxBoardSide) {
			return RulesError::BoardTooLarge;
		}
		return std::nullopt;
	}

	constexpr bool operator==(const GameRules&) const = default;
};

#endif // GAMERULES_H
