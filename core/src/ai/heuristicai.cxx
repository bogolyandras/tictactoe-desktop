#include "heuristicai.h"

bool ThreatProfile::isBetter(const ThreatProfile& a, const ThreatProfile& b, const int winLength)
{
	for (int k = winLength; k >= 0; k--) {
		if (a.theirs[k] != b.theirs[k]) {
			return a.theirs[k] < b.theirs[k];
		}
		if (a.mine[k] != b.mine[k]) {
			return a.mine[k] > b.mine[k];
		}
	}
	return false;
}

namespace {

// Adds (sign = +1) or removes (sign = -1) the contribution of one row.
void addLine(ThreatProfile& profile, const int mine, const int theirs, const int sign)
{
	if (theirs == 0) {
		profile.mine[0] += sign;
		for (int k = 1; k <= mine; k++) {
			profile.mine[k] += sign;
		}
	}
	if (mine == 0) {
		profile.theirs[0] += sign;
		for (int k = 1; k <= theirs; k++) {
			profile.theirs[k] += sign;
		}
	}
}

}

void HeuristicAi::newGame(std::shared_ptr<const WinLines> lines, const Mark)
{
	m_lines = std::move(lines);
	m_freeCells = m_lines->grid().cellCount();
	m_occupied.assign(m_freeCells, false);
	m_mineInLine.assign(m_lines->lineCount(), 0);
	m_theirsInLine.assign(m_lines->lineCount(), 0);
}

void HeuristicAi::apply(const size_t cellIndex, const bool mine)
{
	m_occupied[cellIndex] = true;
	m_freeCells--;
	for (const uint32_t id : m_lines->through(cellIndex)) {
		(mine ? m_mineInLine : m_theirsInLine)[id]++;
	}
}

// The change of the whole table's profile if I placed on the (empty) cell.
ThreatProfile HeuristicAi::scoreOf(const size_t cellIndex) const
{
	ThreatProfile change;
	for (const uint32_t id : m_lines->through(cellIndex)) {
		const int mine = m_mineInLine[id];
		const int theirs = m_theirsInLine[id];
		addLine(change, mine, theirs, -1);
		addLine(change, mine + 1, theirs, +1);
	}
	return change;
}

auto HeuristicAi::play(const std::optional<Position> opponent) -> std::expected<Position, AiError>
{
	if (!m_lines) {
		return std::unexpected(AiError::NotStarted);
	}
	const Grid& grid = m_lines->grid();
	const int winLength = m_lines->winLength();

	if (opponent) {
		const auto index = grid.index(*opponent);
		if (!index || m_occupied[*index]) {
			return std::unexpected(AiError::InvalidOpponentMove);
		}
		apply(*index, false);
	}

	if (m_freeCells == 0) {
		return std::unexpected(AiError::NoMovesLeft);
	}

	std::optional<size_t> best;
	ThreatProfile bestScore;
	// Among equally good cells pick one uniformly at random (reservoir sampling over the ties).
	size_t ties = 0;
	for (int x = 0; x < grid.width(); x++) {
		for (int y = 0; y < grid.height(); y++) {
			const size_t index = *grid.index({ x, y });
			if (m_occupied[index]) {
				continue;
			}
			const ThreatProfile score = scoreOf(index);
			if (!best || ThreatProfile::isBetter(score, bestScore, winLength)) {
				best = index;
				bestScore = score;
				ties = 1;
			} else if (!ThreatProfile::isBetter(bestScore, score, winLength)) {
				ties++;
				if (std::uniform_int_distribution<size_t>(0, ties - 1)(m_rng) == 0) {
					best = index;
				}
			}
		}
	}

	apply(*best, true);
	return grid.position(*best);
}
