#ifndef BOARDWIDGET_H
#define BOARDWIDGET_H

#include <gtk/gtk.h>

// The playing field: owns the GameModel and GridGeometry, paints with GSK and handles input.
G_BEGIN_DECLS
#define TTT_TYPE_BOARD_WIDGET (board_widget_get_type())
G_DECLARE_FINAL_TYPE(BoardWidget, board_widget, TTT, BOARD_WIDGET, GtkWidget)
G_END_DECLS

GtkWidget* board_widget_new();
void board_widget_new_game(BoardWidget* self);
void board_widget_set_human_starts(BoardWidget* self, bool humanStarts);
bool board_widget_human_starts(BoardWidget* self);

#endif // BOARDWIDGET_H
