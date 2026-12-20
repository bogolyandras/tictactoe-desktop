#include "boardwidget.h"

#include <adwaita.h>

#include <cmath>
#include <expected>
#include <memory>
#include <optional>
#include <string>

#include "gamemodel.h"
#include "gridgeometry.h"
#include "glibutil.h"

namespace {

constexpr int FallbackCells = 15;   // size hint while no game is running

constexpr float GridLineWidth = 1.0f;
constexpr float RingWidth = 2.0f;
constexpr float MarkerInset = 0.12f;   // of the cell, on each side
constexpr float MarkerStroke = 0.09f;  // of the cell

struct Theme {
    unsigned background, cellFill, gridLine, cross, naught, winFill, lastMove, hoverRing, hoverFill;
};

constexpr Theme LightTheme{ 0xF4F6F9, 0xFFFFFF, 0xD9DFE7, 0x15803D, 0xEA580C, 0xFEF3C7, 0xF59E0B, 0x5FBF8F, 0xEEF9F3 };
constexpr Theme DarkTheme{ 0x1E1F22, 0x2B2D30, 0x3C3F44, 0x4ADE80, 0xFB923C, 0x4A3B12, 0xF59E0B, 0x3F9F73, 0x2F3B35 };

GdkRGBA rgba(unsigned hex)
{
    return GdkRGBA{ static_cast<float>((hex >> 16) & 0xFF) / 255.0f, static_cast<float>((hex >> 8) & 0xFF) / 255.0f,
        static_cast<float>(hex & 0xFF) / 255.0f, 1.0f };
}

void fillRect(GtkSnapshot* snapshot, unsigned color, float x, float y, float w, float h)
{
    const GdkRGBA c = rgba(color);
    const graphene_rect_t r = GRAPHENE_RECT_INIT(x, y, w, h);
    gtk_snapshot_append_color(snapshot, &c, &r);
}

// A ring drawn inside the cell, as four thin rectangles.
void drawRing(GtkSnapshot* snapshot, unsigned color, const CellRect& cell, float offset)
{
    const float x = cell.x + offset;
    const float y = cell.y + offset;
    const float s = cell.size - 2.0f * offset;
    fillRect(snapshot, color, x, y, s, RingWidth);
    fillRect(snapshot, color, x, y + s - RingWidth, s, RingWidth);
    fillRect(snapshot, color, x, y + RingWidth, RingWidth, s - 2.0f * RingWidth);
    fillRect(snapshot, color, x + s - RingWidth, y + RingWidth, RingWidth, s - 2.0f * RingWidth);
}

} // namespace

struct BoardState {
    std::unique_ptr<GameModel> model;       // null until a game is started
    std::unique_ptr<GridGeometry> geometry;
    bool cursorVisible = false;
};

struct _BoardWidget {
    GtkWidget parent_instance;
    BoardState* state;
};

G_DEFINE_FINAL_TYPE(BoardWidget, board_widget, GTK_TYPE_WIDGET)

namespace {

void showMessage(BoardWidget* self, const char* heading, const std::string& body)
{
    AdwDialog* dialog = adw_alert_dialog_new(heading, body.c_str());
    adw_alert_dialog_add_response(ADW_ALERT_DIALOG(dialog), "ok", "OK");
    adw_dialog_present(dialog, GTK_WIDGET(self));
}

void handleResult(BoardWidget* self, const std::expected<TurnResult, GameError>& result)
{
    gtk_widget_queue_draw(GTK_WIDGET(self));
    if (!result) {
        // A rejected click changed nothing: ignore it. An AI fault may have changed the board.
        if (!result.error().isRejectedHumanMove()) {
            showMessage(self, "Internal error: start a new game", describe(result.error()));
        }
        return;
    }
    switch (result->outcome) {
    case GameOutcome::HumanWon: showMessage(self, "Game over", "You won!"); break;
    case GameOutcome::HumanLost: showMessage(self, "Game over", "You lost!"); break;
    case GameOutcome::Draw: showMessage(self, "Game over", "The board is full: it's a draw."); break;
    case GameOutcome::None: break;
    }
}

void place(BoardWidget* self, Position p)
{
    if (!self->state->model) {
        return;
    }
    handleResult(self, self->state->model->placeHuman(p));
}

bool onKey(BoardWidget* self, guint keyval)
{
    BoardState& s = *self->state;
    if (!s.model) {
        return false;
    }
    GridGeometry& geometry = *s.geometry;
    switch (keyval) {
    case GDK_KEY_Up: s.cursorVisible = true; geometry.moveCursor(0, -1); break;
    case GDK_KEY_Down: s.cursorVisible = true; geometry.moveCursor(0, 1); break;
    case GDK_KEY_Left: s.cursorVisible = true; geometry.moveCursor(-1, 0); break;
    case GDK_KEY_Right: s.cursorVisible = true; geometry.moveCursor(1, 0); break;
    case GDK_KEY_Return:
    case GDK_KEY_KP_Enter:
    case GDK_KEY_space:
        // The first press only brings a hidden cursor back; it does not place a mark blindly.
        if (!s.cursorVisible) {
            s.cursorVisible = true;
        } else {
            place(self, geometry.cursor());
        }
        break;
    default: return false;
    }
    gtk_widget_queue_draw(GTK_WIDGET(self));
    return true;
}

} // namespace

static void board_widget_snapshot(GtkWidget* widget, GtkSnapshot* snapshot)
{
    auto* self = TTT_BOARD_WIDGET(widget);
    const BoardState& s = *self->state;
    const Theme& theme = adw_style_manager_get_dark(adw_style_manager_get_default()) ? DarkTheme : LightTheme;

    if (!s.model) {
        fillRect(snapshot, theme.background, 0, 0, static_cast<float>(gtk_widget_get_width(widget)),
            static_cast<float>(gtk_widget_get_height(widget)));
        return;
    }
    const Board& board = s.model->board();
    const Grid& grid = board.grid();
    const GridGeometry& geometry = *s.geometry;
    const std::optional<Move> lastMove = board.lastMove();
    const std::optional<Position> hovered = geometry.hovered();
    const Position cursor = geometry.cursor();
    const bool showCursor = s.cursorVisible;

    // 1. Background
    fillRect(snapshot, theme.background, 0, 0, static_cast<float>(gtk_widget_get_width(widget)),
        static_cast<float>(gtk_widget_get_height(widget)));

    // 2. Cell fills and highlights
    for (size_t i = 0; i < grid.cellCount(); i++) {
        const Position position = grid.position(i);
        const CellRect cell = geometry.cellRect(position);
        unsigned fill = theme.cellFill;
        if (board.isWinningCell(i)) {
            fill = theme.winFill;
        } else if (hovered == position || (showCursor && cursor == position)) {
            fill = theme.hoverFill;
        }
        fillRect(snapshot, fill, cell.x, cell.y, cell.size, cell.size);
    }

    // 3. Grid lines, snapped to whole pixels so that 1px lines stay crisp
    {
        const CellRect first = geometry.cellRect({ 0, 0 });
        const float width = first.size * static_cast<float>(grid.width());
        const float height = first.size * static_cast<float>(grid.height());
        const float left = std::floor(first.x);
        const float top = std::floor(first.y);
        const float right = std::floor(first.x + width);
        const float bottom = std::floor(first.y + height);
        for (int column = 0; column <= grid.width(); column++) {
            const float x = std::floor(first.x + first.size * static_cast<float>(column));
            fillRect(snapshot, theme.gridLine, x, top, GridLineWidth, bottom - top + GridLineWidth);
        }
        for (int row = 0; row <= grid.height(); row++) {
            const float y = std::floor(first.y + first.size * static_cast<float>(row));
            fillRect(snapshot, theme.gridLine, left, y, right - left + GridLineWidth, GridLineWidth);
        }
    }

    // 4. Marks
    GskStroke* naughtStroke = gsk_stroke_new(1.0f);
    GskStroke* crossStroke = gsk_stroke_new(1.0f);
    gsk_stroke_set_line_cap(crossStroke, GSK_LINE_CAP_ROUND);
    const GdkRGBA naughtColor = rgba(theme.naught);
    const GdkRGBA crossColor = rgba(theme.cross);
    for (size_t i = 0; i < grid.cellCount(); i++) {
        const Cell mark = board.cellAt(i);
        if (mark != Cell::Naught && mark != Cell::Cross) {
            continue;
        }
        const CellRect cell = geometry.cellRect(grid.position(i));
        const float strokeWidth = cell.size * MarkerStroke;
        GskPathBuilder* builder = gsk_path_builder_new();
        if (mark == Cell::Naught) {
            const float radius = (cell.size * (1.0f - 2.0f * MarkerInset) - strokeWidth) / 2.0f;
            const graphene_point_t center = GRAPHENE_POINT_INIT(cell.x + cell.size / 2.0f, cell.y + cell.size / 2.0f);
            gsk_path_builder_add_circle(builder, &center, radius);
            GskPath* path = gsk_path_builder_free_to_path(builder);
            gsk_stroke_set_line_width(naughtStroke, strokeWidth);
            gtk_snapshot_append_stroke(snapshot, path, naughtStroke, &naughtColor);
            gsk_path_unref(path);
        } else {
            const float inset = cell.size * MarkerInset;
            const float x0 = cell.x + inset, y0 = cell.y + inset;
            const float x1 = cell.x + cell.size - inset, y1 = cell.y + cell.size - inset;
            gsk_path_builder_move_to(builder, x0, y0);
            gsk_path_builder_line_to(builder, x1, y1);
            gsk_path_builder_move_to(builder, x0, y1);
            gsk_path_builder_line_to(builder, x1, y0);
            GskPath* path = gsk_path_builder_free_to_path(builder);
            gsk_stroke_set_line_width(crossStroke, strokeWidth);
            gtk_snapshot_append_stroke(snapshot, path, crossStroke, &crossColor);
            gsk_path_unref(path);
        }
    }
    gsk_stroke_free(naughtStroke);
    gsk_stroke_free(crossStroke);

    // 5. Rings: last move, then hover and keyboard cursor on top. On the same cell the
    // last-move ring moves one ring width inward so that both stay visible.
    if (lastMove) {
        const Position p = lastMove->position;
        drawRing(snapshot, theme.lastMove, geometry.cellRect(p),
            (hovered == p || (showCursor && cursor == p)) ? RingWidth : 0.0f);
    }
    if (hovered) {
        drawRing(snapshot, theme.hoverRing, geometry.cellRect(*hovered), 0.0f);
    }
    if (showCursor) {
        drawRing(snapshot, theme.hoverRing, geometry.cellRect(cursor), 0.0f);
    }
}

static void board_widget_measure(GtkWidget* widget, GtkOrientation orientation, int, int* minimum, int* natural, int*, int*)
{
    const BoardState& s = *TTT_BOARD_WIDGET(widget)->state;
    const int cells = !s.model ? FallbackCells
        : orientation == GTK_ORIENTATION_HORIZONTAL ? s.model->board().grid().width()
                                                    : s.model->board().grid().height();
    *minimum = cells * 10;
    *natural = cells * 25;
}

static void board_widget_size_allocate(GtkWidget* widget, int width, int height, int)
{
    auto* self = TTT_BOARD_WIDGET(widget);
    if (self->state->geometry) {
        self->state->geometry->changeSize(static_cast<float>(width), static_cast<float>(height));
    }
}

static void board_widget_finalize(GObject* object)
{
    auto* self = TTT_BOARD_WIDGET(object);
    delete self->state;
    self->state = nullptr;
    G_OBJECT_CLASS(board_widget_parent_class)->finalize(object);
}

static void board_widget_class_init(BoardWidgetClass* klass)
{
    auto* widgetClass = GTK_WIDGET_CLASS(klass);
    widgetClass->snapshot = board_widget_snapshot;
    widgetClass->measure = board_widget_measure;
    widgetClass->size_allocate = board_widget_size_allocate;
    G_OBJECT_CLASS(klass)->finalize = board_widget_finalize;
}

static void board_widget_init(BoardWidget* self)
{
    self->state = new BoardState;
    GtkWidget* widget = GTK_WIDGET(self);
    gtk_widget_set_focusable(widget, true);
    gtk_widget_set_hexpand(widget, true);
    gtk_widget_set_vexpand(widget, true);

    GtkEventController* motion = gtk_event_controller_motion_new();
    Signal<void(GtkEventControllerMotion*, double, double)>::connect(motion, "motion",
        [self](GtkEventControllerMotion*, double x, double y) {
            if (!self->state->geometry) {
                return;
            }
            self->state->geometry->onMouseMove(static_cast<int>(x), static_cast<int>(y));
            gtk_widget_queue_draw(GTK_WIDGET(self));
        });
    Signal<void(GtkEventControllerMotion*)>::connect(motion, "leave", [self](GtkEventControllerMotion*) {
        if (!self->state->geometry) {
            return;
        }
        self->state->geometry->onMouseMove(-1, -1);
        gtk_widget_queue_draw(GTK_WIDGET(self));
    });
    gtk_widget_add_controller(widget, motion);

    GtkGesture* click = gtk_gesture_click_new();
    gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(click), GDK_BUTTON_PRIMARY);
    Signal<void(GtkGestureClick*, int, double, double)>::connect(click, "pressed",
        [self](GtkGestureClick*, int, double x, double y) {
            BoardState& s = *self->state;
            if (!s.model) {
                return;
            }
            gtk_widget_grab_focus(GTK_WIDGET(self));
            s.geometry->onMouseMove(static_cast<int>(x), static_cast<int>(y));
            const auto p = s.geometry->hovered();
            if (!p) {
                return;
            }
            s.cursorVisible = false;
            place(self, *p);
        });
    gtk_widget_add_controller(widget, GTK_EVENT_CONTROLLER(click));

    GtkEventController* keys = gtk_event_controller_key_new();
    Signal<gboolean(GtkEventControllerKey*, guint, guint, GdkModifierType)>::connect(keys, "key-pressed",
        [self](GtkEventControllerKey*, guint keyval, guint, GdkModifierType) -> gboolean { return onKey(self, keyval); });
    gtk_widget_add_controller(widget, keys);

    // Repaint when the light/dark preference changes.
    Signal<void(GObject*, GParamSpec*)>::connect(adw_style_manager_get_default(), "notify::dark",
        [self](GObject*, GParamSpec*) { gtk_widget_queue_draw(GTK_WIDGET(self)); });
}

GtkWidget* board_widget_new() { return GTK_WIDGET(g_object_new(TTT_TYPE_BOARD_WIDGET, nullptr)); }

void board_widget_start(BoardWidget* self, const GameSetup& setup)
{
    BoardState& s = *self->state;
    s.model = std::make_unique<GameModel>(setup.rules());
    s.geometry = std::make_unique<GridGeometry>(s.model->board().grid());
    s.geometry->changeSize(static_cast<float>(gtk_widget_get_width(GTK_WIDGET(self))),
        static_cast<float>(gtk_widget_get_height(GTK_WIDGET(self))));
    s.cursorVisible = false;
    gtk_widget_queue_resize(GTK_WIDGET(self));
    // With the human not starting, this lets the AI open and shows the result.
    handleResult(self, s.model->setHumanStarts(setup.humanStarts));
}
