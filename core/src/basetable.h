#ifndef BASETABLE_H
#define BASETABLE_H

#include <expected>
#include <iostream>
#include <memory>
#include <stdexcept>

#include "errors.h"

struct Position {
public:
	int X = 0;
	int Y = 0;
	Position() : X{ 0 }, Y{ 0 } {}
	Position(int X, int Y) : X{ X }, Y{ Y } {}
	Position(const Position& p) {
		X = p.X;
		Y = p.Y;
	}

	Position& operator=(const Position& a)
	{
		X = a.X;
		Y = a.Y;
		return *this;
	}
};

constexpr int getNumberOfPositionsToCheck() {
	return 5;
};

struct PositionCombinationContainer {
	Position positions[getNumberOfPositionsToCheck()];
};

struct IndexCombinationContainer {
	size_t indexes[getNumberOfPositionsToCheck()];
};

struct PositionIndexCombinedContainer {

	size_t const positionAndIndexCombinationsSize;
	std::shared_ptr<const PositionCombinationContainer[]> positionCombinations;

	PositionIndexCombinedContainer(size_t const positionAndIndexCombinationsSize,
	std::shared_ptr<const PositionCombinationContainer[]> positionCombinations) :
		positionAndIndexCombinationsSize { positionAndIndexCombinationsSize },
		positionCombinations { positionCombinations }
	{}
};

template <class T>
class TableLayoutBase {

public:
	const int fieldsX;
	const int fieldsY;
	const size_t numberOfFields;
	std::unique_ptr<T[]> fields;

	TableLayoutBase(const int fieldsX, const int fieldsY):
		fieldsX { fieldsX },
		fieldsY{ fieldsY },
		numberOfFields{ (size_t)fieldsX * fieldsY },
		fields{ new T[numberOfFields] }
	{
		//Intentionally empty constructor body
	}

protected:
	[[nodiscard]] inline auto positionToIndex(Position position) const -> std::expected<size_t, OutOfBounds> {
		if (position.X < 0 || position.Y < 0 || position.X >= fieldsX || position.Y >= fieldsY) {
			return std::unexpected(OutOfBounds{});
		}
		return (size_t)position.Y * fieldsX + position.X;
	}

};

#endif // BASETABLE_H
