// Smoke test of the rule variants: line counts, rule validation, and full games of a random
// "human" against the AI in every mode (no fault, every game ends).
#include <cstdio>
#include <random>
#include <vector>

#include "gamemodel.h"
#include "gamesetup.h"
#include "winlines.h"

namespace {

int failures = 0;

void check(const bool ok, const char* what)
{
	if (!ok) {
		std::printf("FAIL: %s\n", what);
		failures++;
	}
}

void lineCounts()
{
	check(WinLines(Grid(3, 3), 3).lineCount() == 8, "3x3 / 3 has 8 rows");
	check(WinLines(Grid(4, 4), 4).lineCount() == 10, "4x4 / 4 has 10 rows");
	check(WinLines(Grid(5, 5), 5).lineCount() == 12, "5x5 / 5 has 12 rows");
	check(WinLines(Grid(5, 5), 3).line(0).size() == 3, "rows are winLength long");
	bool threw = false;
	try { WinLines(Grid(5, 5), 6); } catch (const std::invalid_argument&) { threw = true; }
	check(threw, "win length above MaxWinLength is rejected");
}

void validation()
{
	check(!GameRules::threeInARow().validate(), "3-in-a-row preset is valid");
	check(!GameRules::fourInARow().validate(), "4-in-a-row preset is valid");
	check(!GameRules::fiveInARow().validate(), "5-in-a-row preset is valid");
	check(GameRules{ 3, 3, 4 }.validate() == RulesError::BoardTooSmall, "board shorter than the row");
	check(GameRules{ 10, 10, 2 }.validate() == RulesError::WinLengthOutOfRange, "win length 2");
	check(GameRules{ 51, 10, 5 }.validate() == RulesError::BoardTooLarge, "board too large");
	bool threw = false;
	try { GameModel model(GameRules{ 2, 2, 3 }); } catch (const std::invalid_argument&) { threw = true; }
	check(threw, "GameModel rejects invalid rules");
}

void setup()
{
	const GameMode modes[] = { GameMode::ThreeInARow, GameMode::FourInARow, GameMode::FiveInARow };
	const int sizes[] = { -5, 0, 3, 4, 5, 10, 50, 51, 1000 };
	for (const GameMode mode : modes) {
		for (const int w : sizes) {
			for (const int h : sizes) {
				GameSetup s;
				s.mode = mode;
				s.width = w;
				s.height = h;
				const GameRules rules = s.rules();
				check(!rules.validate(), "rules() of any setup validates");
				check(rules.winLength == winLengthOf(mode), "rules() uses the mode's win length");
			}
		}
		const SideRange range = sideRange(mode);
		check(range.min == winLengthOf(mode), "side range starts at the win length");
		check(!withMode(GameSetup{}, mode).rules().validate(), "withMode gives valid rules");
	}
	check(withMode(GameSetup{}, GameMode::ThreeInARow).rules() == GameRules::threeInARow(), "withMode 3: 3x3");
	check(withMode(GameSetup{}, GameMode::FourInARow).rules() == GameRules::fourInARow(), "withMode 4: 15x15");
	check(withMode(GameSetup{}, GameMode::FiveInARow).rules() == GameRules::fiveInARow(), "withMode 5: 35x25");
	GameSetup custom;
	custom.humanStarts = false;
	check(!withMode(custom, GameMode::FourInARow).humanStarts, "withMode keeps humanStarts");
}

// Plays random human moves against the AI until the game ends. Returns false on any fault.
bool playOut(const GameRules rules, std::mt19937& rng, const bool humanStarts)
{
	GameModel model(rules);
	if (!model.setHumanStarts(humanStarts)) {
		return false;
	}
	const Board& board = model.board();
	while (board.status() == GameStatus::InProgress) {
		std::vector<Position> free;
		for (size_t i = 0; i < board.grid().cellCount(); i++) {
			if (board.cellAt(i) == Cell::Empty) {
				free.push_back(board.grid().position(i));
			}
		}
		const Position move = free[std::uniform_int_distribution<size_t>(0, free.size() - 1)(rng)];
		if (!model.placeHuman(move)) {
			return false;
		}
	}
	return true;
}

void games()
{
	std::mt19937 rng(12345);
	const GameRules variants[] = {
		GameRules::threeInARow(), GameRules::fourInARow(), GameRules::fourInARow(4, 4),
		GameRules::fourInARow(30, 8), GameRules::fiveInARow(), GameRules::fiveInARow(5, 5),
	};
	for (const GameRules& rules : variants) {
		for (int game = 0; game < 20; game++) {
			if (!playOut(rules, rng, game % 2 == 0)) {
				std::printf("  variant %dx%d / %d, game %d\n", rules.width, rules.height, rules.winLength, game);
				check(false, "a random game ran to the end without a fault");
				break;
			}
		}
	}
}

}

int main()
{
	lineCounts();
	validation();
	setup();
	games();
	if (failures == 0) {
		std::printf("all smoke checks passed\n");
	}
	return failures == 0 ? 0 : 1;
}
