#ifndef GAMESETUP_H
#define GAMESETUP_H

#include <algorithm>

#include "gamerules.h"

// What the start screen edits. Plain value with no UI dependency, shared by all frontends so
// none of them re-implements the clamping.
enum class GameMode { ThreeInARow, FourInARow, FiveInARow };

// Allowed board side for a mode (for spinners): 3 in a row is fixed at 3x3.
struct SideRange {
	int min;
	int max;
};

[[nodiscard]] constexpr int winLengthOf(const GameMode mode)
{
	switch (mode) {
	case GameMode::ThreeInARow: return 3;
	case GameMode::FourInARow: return 4;
	case GameMode::FiveInARow: return 5;
	}
	return MaxWinLength;
}

[[nodiscard]] constexpr SideRange sideRange(const GameMode mode)
{
	if (mode == GameMode::ThreeInARow) {
		return { 3, 3 };
	}
	return { winLengthOf(mode), MaxBoardSide };
}

struct GameSetup {
	GameMode mode = GameMode::FiveInARow;
	int width = 35;
	int height = 25;          // width and height are ignored for ThreeInARow
	bool humanStarts = true;

	// Always valid: the size is clamped to the mode's range.
	[[nodiscard]] constexpr GameRules rules() const
	{
		const SideRange range = sideRange(mode);
		return { std::clamp(width, range.min, range.max), std::clamp(height, range.min, range.max),
				 winLengthOf(mode) };
	}
};

// Switches the mode and resets the size to that mode's default (3x3, 15x15, 35x25).
[[nodiscard]] constexpr GameSetup withMode(GameSetup setup, const GameMode mode)
{
	GameRules defaults;
	switch (mode) {
	case GameMode::ThreeInARow: defaults = GameRules::threeInARow(); break;
	case GameMode::FourInARow: defaults = GameRules::fourInARow(); break;
	case GameMode::FiveInARow: defaults = GameRules::fiveInARow(); break;
	}
	setup.mode = mode;
	setup.width = defaults.width;
	setup.height = defaults.height;
	return setup;
}

#endif // GAMESETUP_H
