#include "table.h"

Table::Table(const int fieldsX, const int fieldsY) :
	TableLayoutBase(fieldsX, fieldsY)
{
	for (size_t i = 0; i < numberOfFields; i++) {
		fields[i] = FieldStateWithProperties();
	}
	tableState = TableState::AnybodyToPlace;
	calculatePositionCombinations();
}

void Table::calculatePositionCombinations() {

	constexpr int inLineToCheck = getNumberOfPositionsToCheck();

	const size_t horizontal_possibilities = ((size_t)fieldsX - inLineToCheck + 1) * fieldsY;
	const size_t vertical_possibilities = fieldsX * ((size_t)fieldsY - inLineToCheck + 1);
	const size_t downwards_right = ((size_t)fieldsX - inLineToCheck + 1) * ((size_t)fieldsY - inLineToCheck + 1);
	const size_t downwards_left = ((size_t)fieldsX - inLineToCheck + 1) * ((size_t)fieldsY - inLineToCheck + 1);

	const size_t all_possibilities = horizontal_possibilities + vertical_possibilities + downwards_right + downwards_left;

	positionAndIndexCombinationsSize = all_possibilities;
	positionCombinations = std::shared_ptr<PositionCombinationContainer[]>(new PositionCombinationContainer[positionAndIndexCombinationsSize]);
	indexCombinations = std::shared_ptr<IndexCombinationContainer[]>(new IndexCombinationContainer[positionAndIndexCombinationsSize]);

	size_t z = 0;
	for (int x = 0; x < fieldsX; x++) {
		//For each column
		for (int y = 0; y < fieldsY; y++) {
			//For each field in the columns

			//Check Horizontally
			if (y < fieldsY - inLineToCheck + 1) {

				PositionCombinationContainer pc;
				IndexCombinationContainer ic;

				for (int k = 0; k < inLineToCheck; k++) {
					pc.positions[k] = Position(x, y + k);
					ic.indexes[k] = positionToIndex(pc.positions[k]).value();
				}

				positionCombinations.get()[z] = pc;
				indexCombinations.get()[z] = ic;

				z++;
			}

			//Check Veritically
			if (x < fieldsX - inLineToCheck + 1) {

				PositionCombinationContainer pc;
				IndexCombinationContainer ic;

				for (int k = 0; k < inLineToCheck; k++) {
					pc.positions[k] = Position(x + k, y);
					ic.indexes[k] = positionToIndex(pc.positions[k]).value();
				}

				positionCombinations.get()[z] = pc;
				indexCombinations.get()[z] = ic;

				z++;

			}

			//Check diagonally downwards-right
			if (y < fieldsY - inLineToCheck + 1 && x < fieldsX - inLineToCheck + 1) {

				PositionCombinationContainer pc;
				IndexCombinationContainer ic;

				for (int k = 0; k < inLineToCheck; k++) {
					pc.positions[k] = Position(x + k, y + k);
					ic.indexes[k] = positionToIndex(pc.positions[k]).value();
				}

				positionCombinations.get()[z] = pc;
				indexCombinations.get()[z] = ic;

				z++;
			}

			//Check diagonally downwards-left
			if (y < fieldsY - inLineToCheck + 1 && x < fieldsX - inLineToCheck + 1) {

				PositionCombinationContainer pc;
				IndexCombinationContainer ic;

				for (int k = 0; k < inLineToCheck; k++) {
					pc.positions[k] = Position(x + inLineToCheck - 1 - k, y + k);
					ic.indexes[k] = positionToIndex(pc.positions[k]).value();
				}

				positionCombinations.get()[z] = pc;
				indexCombinations.get()[z] = ic;

				z++;
			}
			
		}
	}

	if (z != all_possibilities) {
		throw std::invalid_argument("not expected number of positions!");
	}

}

auto Table::get(const Position position) const -> std::expected<FieldState, OutOfBounds>
{
	return positionToIndex(position).transform([this](const size_t index) {
		return fields[index].fieldState;
	});
}

TableState Table::getTableState()
{
	return tableState;
}

auto Table::mark(const Position position, const FieldState fieldState) -> std::expected<void, MarkError>
{
	if (tableState == TableState::CrossWins || tableState == TableState::NaughtWins) {
		return std::unexpected(MarkError::GameOver);
	}

	const bool anybodyToPlace = tableState == TableState::AnybodyToPlace;
	const bool crossCanPlace = fieldState == FieldState::Cross && tableState == TableState::CrossToPlace;
	const bool naughtCanPlace = fieldState == FieldState::Naught && tableState == TableState::NaughtToPlace;

	if (!anybodyToPlace && !crossCanPlace && !naughtCanPlace) {
		return std::unexpected(MarkError::NotYourTurn);
	}

	const auto index = positionToIndex(position);
	if (!index) {
		return std::unexpected(MarkError::OutOfBounds);
	}

	if (fields[*index].fieldState != FieldState::Empty) {
		return std::unexpected(MarkError::CellOccupied);
	}

	// lastMarkPosition is always a valid position (default (0, 0), or a previously accepted one).
	fields[positionToIndex(lastMarkPosition).value()].lastMove = false;
	fields[*index].fieldState = fieldState;
	fields[*index].lastMove = true;
	lastMarkPosition = position;

	if (fieldState == FieldState::Cross) {
		tableState = TableState::NaughtToPlace;
		checkWinSituation(FieldState::Cross);
	}
	else if (fieldState == FieldState::Naught) {
		tableState = TableState::CrossToPlace;
		checkWinSituation(FieldState::Naught);
	}

	return {};
}

void Table::reset()
{
	for (size_t i = 0; i < numberOfFields; i++) {
		fields[i] = {};
	}
	tableState = TableState::AnybodyToPlace;
}

PositionIndexCombinedContainer Table::getComboContainer()
{
	return PositionIndexCombinedContainer(positionAndIndexCombinationsSize, positionCombinations);
}

void Table::checkWinSituation(FieldState playerToBeChecked)
{
	constexpr int inLineToCheck = getNumberOfPositionsToCheck();
	bool foundWinningCombination = false;

	bool canWin;
	for (int i = 0; i < positionAndIndexCombinationsSize; i++) {
		canWin = true;
		for (int j = 0; j < inLineToCheck; j++) {
			if (fields[indexCombinations.get()[i].indexes[j]].fieldState != playerToBeChecked) {
				canWin = false;
				break;
			}
			
		}
		if (canWin) {
			foundWinningCombination = true;
			for (int j = 0; j < inLineToCheck; j++) {
				fields[indexCombinations.get()[i].indexes[j]].highlight = true;
			}
		}
	}

	if (foundWinningCombination) {
		if (playerToBeChecked == FieldState::Cross) {
			tableState = TableState::CrossWins;
		}
		else if (playerToBeChecked == FieldState::Naught) {
			tableState = TableState::NaughtWins;
		}
	}

}
