#ifndef TABLE_H
#define TABLE_H

#include "basetable.h"

enum class FieldState { Empty, Cross, Naught };

enum class TableState { AnybodyToPlace, CrossToPlace, NaughtToPlace, CrossWins, NaughtWins };

struct FieldStateWithProperties {
	
	FieldState fieldState = FieldState::Empty;

	bool lastMove = false;
	bool highlight = false;

};

class Table: public TableLayoutBase<FieldStateWithProperties> {

private:

	Position lastMarkPosition;
	TableState tableState;

	size_t positionAndIndexCombinationsSize;
	std::shared_ptr<PositionCombinationContainer[]> positionCombinations;
	std::shared_ptr<IndexCombinationContainer[]> indexCombinations;

	void checkWinSituation(FieldState playerToBeChecked);
	void calculatePositionCombinations();

public:
	
	Table(const int fieldsX, const int fieldsY);

	[[nodiscard]] auto get(Position position) const -> std::expected<FieldState, OutOfBounds>;
	TableState getTableState();
	[[nodiscard]] auto mark(Position position, FieldState fieldState) -> std::expected<void, MarkError>;
	void reset();
	PositionIndexCombinedContainer getComboContainer();

};

#endif // TABLE_H
