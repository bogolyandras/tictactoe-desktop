#include "mainwindow.h"

#include <adwaita.h>

#include "boardwidget.h"
#include "glibutil.h"

GtkWindow* main_window_new(GtkApplication* app)
{
    GtkWidget* window = adw_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "TicTacToe");
    gtk_window_set_default_size(GTK_WINDOW(window), 900, 700);

    GtkWidget* board = board_widget_new();

    GtkWidget* header = adw_header_bar_new();

    GtkWidget* newButton = gtk_button_new_with_label("New");
    Signal<void(GtkButton*)>::connect(newButton, "clicked",
        [board](GtkButton*) { board_widget_new_game(TTT_BOARD_WIDGET(board)); });
    adw_header_bar_pack_start(ADW_HEADER_BAR(header), newButton);

    GtkWidget* startToggle = gtk_toggle_button_new_with_label("I start");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(startToggle), board_widget_human_starts(TTT_BOARD_WIDGET(board)));
    Signal<void(GtkToggleButton*)>::connect(startToggle, "toggled", [board](GtkToggleButton* button) {
        board_widget_set_human_starts(TTT_BOARD_WIDGET(board), gtk_toggle_button_get_active(button));
    });
    adw_header_bar_pack_start(ADW_HEADER_BAR(header), startToggle);

    GtkWidget* view = adw_toolbar_view_new();
    adw_toolbar_view_add_top_bar(ADW_TOOLBAR_VIEW(view), header);
    adw_toolbar_view_set_content(ADW_TOOLBAR_VIEW(view), board);
    adw_application_window_set_content(ADW_APPLICATION_WINDOW(window), view);

    gtk_widget_grab_focus(board);
    return GTK_WINDOW(window);
}
