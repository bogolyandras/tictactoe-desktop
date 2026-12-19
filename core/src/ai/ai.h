#ifndef AI_H
#define AI_H

#include "tableview.h"

class Ai {
public:
	[[nodiscard]] virtual auto calculateAnswer(TableView* tableView) -> std::expected<Position, AiError> = 0;

};

#endif // AI_H
