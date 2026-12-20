#ifndef BOARDWIDGET_H
#define BOARDWIDGET_H

#include <gtk/gtk.h>

#include "gamesetup.h"

// The playing field: owns the GameModel and GridGeometry, paints with GSK and handles input.
G_BEGIN_DECLS
#define TTT_TYPE_BOARD_WIDGET (board_widget_get_type())
G_DECLARE_FINAL_TYPE(BoardWidget, board_widget, TTT, BOARD_WIDGET, GtkWidget)
G_END_DECLS

GtkWidget* board_widget_new();
// Replaces the game with a new one built from the setup (the AI opens if the human does not start).
void board_widget_start(BoardWidget* self, const GameSetup& setup);

#endif // BOARDWIDGET_H
