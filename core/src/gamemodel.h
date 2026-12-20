#ifndef GAMEMODEL_H
#define GAMEMODEL_H

#include <expected>
#include <memory>
#include <optional>

#include "ai/ai.h"
#include "board.h"
#include "errors.h"
#include "gamerules.h"
#include "turnresult.h"
#include "winlines.h"

// Pure game logic: no windowing / UI dependencies. It owns the board (the rules) and an AI,
// and is the only code that moves information between them.
class GameModel
{
    GameRules m_rules;
    std::shared_ptr<const WinLines> m_lines;
    Board m_board;
    std::unique_ptr<Ai> m_ai;
    Mark m_humanMark = Mark::Naught;
    bool m_humanStarts = true;
    std::optional<GameError> m_fault;

    [[nodiscard]] auto fault(GameError error) -> std::unexpected<GameError>;
    [[nodiscard]] auto answer(TurnResult turn, std::optional<Position> humanMove) -> std::expected<TurnResult, GameError>;

public:
    // Plays against the given AI, a HeuristicAi by default.
    // Throws std::invalid_argument if the rules do not validate().
    explicit GameModel(GameRules rules, std::unique_ptr<Ai> ai = nullptr);

    [[nodiscard]] const GameRules& rules() const { return m_rules; }

    // Places the human mark, then lets the AI answer.
    // Errors: OutOfBounds, GameOver, NotYourTurn, CellOccupied (the human's move was
    // rejected, nothing changed); AiFailed, AiInvalidMove (the human's move was placed,
    // the AI broke down: the game is faulted until newGame()).
    [[nodiscard]] auto placeHuman(Position p) -> std::expected<TurnResult, GameError>;
    // Resets the board and the AI; the AI opens if the human does not start.
    // Errors: AiFailed, AiInvalidMove.
    [[nodiscard]] auto newGame() -> std::expected<TurnResult, GameError>;
    // Restarts the game only if the board is untouched. Errors: as newGame.
    [[nodiscard]] auto setHumanStarts(bool humanStarts) -> std::expected<TurnResult, GameError>;
    [[nodiscard]] bool humanStarts() const { return m_humanStarts; }

    [[nodiscard]] const Board& board() const { return m_board; }
};

#endif // GAMEMODEL_H
