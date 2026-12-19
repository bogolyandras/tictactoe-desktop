#include "mainwindow.h"

#include <adwaita.h>

#include "boardwidget.h"
#include "glibutil.h"

static void show_about_dialog(GtkWidget* parent)
{
    static const char* const website = "https://www.bogolyandras.com/";

    AdwDialog* dialog = adw_dialog_new();
    adw_dialog_set_title(dialog, "About the author of TicTacToe");

    GtkWidget* text = gtk_label_new(nullptr);
    gtk_label_set_markup(GTK_LABEL(text), "András Bögöly\n<a href=\"https://www.bogolyandras.com/\">https://www.bogolyandras.com/</a>");
    gtk_label_set_xalign(GTK_LABEL(text), 0.0f);
    gtk_widget_set_hexpand(text, TRUE);
    gtk_widget_set_valign(text, GTK_ALIGN_START);

    GtkWidget* visit = gtk_button_new_with_mnemonic("Visit _website");
    Signal<void(GtkButton*)>::connect(visit, "clicked", [parent](GtkButton*) {
        GtkUriLauncher* launcher = gtk_uri_launcher_new(website);
        gtk_uri_launcher_launch(launcher, GTK_WINDOW(gtk_widget_get_root(parent)), nullptr, nullptr, nullptr);
        g_object_unref(launcher);
    });
    GtkWidget* close = gtk_button_new_with_mnemonic("Cl_ose");
    gtk_widget_add_css_class(close, "suggested-action");
    Signal<void(GtkButton*)>::connect(close, "clicked", [dialog](GtkButton*) { adw_dialog_close(dialog); });

    GtkWidget* buttons = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_box_append(GTK_BOX(buttons), close);
    gtk_box_append(GTK_BOX(buttons), visit);

    GtkWidget* row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 24);
    gtk_widget_set_margin_top(row, 18);
    gtk_widget_set_margin_bottom(row, 18);
    gtk_widget_set_margin_start(row, 18);
    gtk_widget_set_margin_end(row, 18);
    gtk_box_append(GTK_BOX(row), text);
    gtk_box_append(GTK_BOX(row), buttons);

    GtkWidget* view = adw_toolbar_view_new();
    adw_toolbar_view_add_top_bar(ADW_TOOLBAR_VIEW(view), adw_header_bar_new());
    adw_toolbar_view_set_content(ADW_TOOLBAR_VIEW(view), row);
    adw_dialog_set_child(dialog, view);
    adw_dialog_set_default_widget(dialog, close);
    adw_dialog_present(dialog, parent);
}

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

    // Primary (hamburger) menu at the right end of the header bar, per the GNOME HIG.
    GSimpleAction* aboutAction = g_simple_action_new("about", nullptr);
    Signal<void(GSimpleAction*, GVariant*)>::connect(aboutAction, "activate",
        [window](GSimpleAction*, GVariant*) { show_about_dialog(window); });
    g_action_map_add_action(G_ACTION_MAP(window), G_ACTION(aboutAction));
    g_object_unref(aboutAction);

    GMenu* menu = g_menu_new();
    g_menu_append(menu, "_About TicTacToe", "win.about");
    GtkWidget* menuButton = gtk_menu_button_new();
    gtk_menu_button_set_icon_name(GTK_MENU_BUTTON(menuButton), "open-menu-symbolic");
    gtk_menu_button_set_primary(GTK_MENU_BUTTON(menuButton), TRUE);
    gtk_menu_button_set_menu_model(GTK_MENU_BUTTON(menuButton), G_MENU_MODEL(menu));
    g_object_unref(menu);
    adw_header_bar_pack_end(ADW_HEADER_BAR(header), menuButton);

    GtkWidget* view = adw_toolbar_view_new();
    adw_toolbar_view_add_top_bar(ADW_TOOLBAR_VIEW(view), header);
    adw_toolbar_view_set_content(ADW_TOOLBAR_VIEW(view), board);
    adw_application_window_set_content(ADW_APPLICATION_WINDOW(window), view);

    gtk_widget_grab_focus(board);
    return GTK_WINDOW(window);
}
