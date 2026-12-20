#ifndef HEURISTICAI_H
#define HEURISTICAI_H

#include "ai.h"

#include <array>
#include <cstdint>
#include <random>
#include <vector>

// How many winning rows are still open, counted by how many marks they hold:
// index 0 = every open row, index k = open rows holding at least k marks.
using ThreatHistogram = std::array<int, MaxWinLength + 1>;

struct ThreatProfile {
	ThreatHistogram mine{};     // rows only I can still complete
	ThreatHistogram theirs{};   // rows only the opponent can still complete

	// Lexicographic from the longest rows down: fewer opponent threats first, then more of mine.
	// winLength is the winning row length of the game being played.
	[[nodiscard]] static bool isBetter(const ThreatProfile& a, const ThreatProfile& b, int winLength);
};

// Greedy one-ply AI: places on the cell that most reduces the opponent's open rows
// and most extends its own. Keeps, per winning row, how many marks each side holds,
// so scoring a candidate only looks at the rows through it.
class HeuristicAi : public Ai {
	std::shared_ptr<const WinLines> m_lines;
	std::vector<bool> m_occupied;
	std::vector<uint8_t> m_mineInLine;
	std::vector<uint8_t> m_theirsInLine;
	size_t m_freeCells = 0;
	std::mt19937 m_rng{ std::random_device{}() };

	void apply(size_t cellIndex, bool mine);
	[[nodiscard]] ThreatProfile scoreOf(size_t cellIndex) const;

public:
	void newGame(std::shared_ptr<const WinLines> lines, Mark mySide) override;
	[[nodiscard]] auto play(std::optional<Position> opponent) -> std::expected<Position, AiError> override;
};

#endif // HEURISTICAI_H
