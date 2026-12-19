#ifndef TABLEVIEW_H
#define TABLEVIEW_H


#include "../basetable.h"

enum class FieldView { Empty, Mine, Opponent };

class TableView {
public:
	virtual int fieldsX() = 0;
	virtual int fieldsY() = 0;
	[[nodiscard]] virtual auto get(Position position) -> std::expected<FieldView, OutOfBounds> = 0;
	virtual PositionIndexCombinedContainer getPositionIndexCombinedContainer() = 0;
};

#endif // TABLEVIEW_H
