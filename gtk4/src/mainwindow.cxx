#include "mainwindow.h"

#include <adwaita.h>

#include <memory>
#include <string>

#include "boardwidget.h"
#include "gamesetup.h"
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

namespace {

const char* const ModeLabels[] = { "3 in a row (3 x 3 board)", "4 in a row", "5 in a row", nullptr };

GameMode modeAt(guint index)
{
    switch (index) {
    case 0: return GameMode::ThreeInARow;
    case 1: return GameMode::FourInARow;
    default: return GameMode::FiveInARow;
    }
}

guint indexOf(GameMode mode) { return mode == GameMode::ThreeInARow ? 0 : mode == GameMode::FourInARow ? 1 : 2; }

std::string modeTitle(const GameRules& rules)
{
    return std::to_string(rules.winLength) + " in a row, " + std::to_string(rules.width) + " x " + std::to_string(rules.height);
}

// The start screen: edits a GameSetup. The last setup is kept here and pre-fills the controls.
struct StartPage {
    GtkWidget* root = nullptr;
    GtkWidget* group = nullptr;
    GtkWidget* mode = nullptr;
    GtkWidget* width = nullptr;
    GtkWidget* height = nullptr;
    GtkWidget* humanStarts = nullptr;
    GameSetup setup;

    GameSetup read() const
    {
        GameSetup result = setup;
        result.mode = modeAt(adw_combo_row_get_selected(ADW_COMBO_ROW(mode)));
        result.width = static_cast<int>(adw_spin_row_get_value(ADW_SPIN_ROW(width)));
        result.height = static_cast<int>(adw_spin_row_get_value(ADW_SPIN_ROW(height)));
        result.humanStarts = adw_switch_row_get_active(ADW_SWITCH_ROW(humanStarts));
        return result;
    }

    // Shows the setup in the controls: ranges, enabled state, hint.
    void show(const GameSetup& value)
    {
        setup = value;
        const SideRange range = sideRange(value.mode);
        const GameRules rules = value.rules();
        for (GtkWidget* spin : { width, height }) {
            adw_spin_row_set_range(ADW_SPIN_ROW(spin), range.min, range.max);
            gtk_widget_set_sensitive(spin, range.min != range.max);
        }
        adw_spin_row_set_value(ADW_SPIN_ROW(width), rules.width);
        adw_spin_row_set_value(ADW_SPIN_ROW(height), rules.height);
        adw_combo_row_set_selected(ADW_COMBO_ROW(mode), indexOf(value.mode));
        adw_switch_row_set_active(ADW_SWITCH_ROW(humanStarts), value.humanStarts);
        const std::string hint = range.min == range.max ? "The board is always 3 x 3."
            : "Board side: " + std::to_string(range.min) + " to " + std::to_string(range.max) + " cells.";
        adw_preferences_group_set_description(ADW_PREFERENCES_GROUP(group), hint.c_str());
    }
};

} // namespace

GtkWindow* main_window_new(GtkApplication* app)
{
    GtkWidget* window = adw_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "TicTacToe");
    gtk_window_set_default_size(GTK_WINDOW(window), 900, 700);

    GtkWidget* board = board_widget_new();
    GtkWidget* stack = gtk_stack_new();

    // ---- Start page
    auto page = std::make_shared<StartPage>();
    page->mode = adw_combo_row_new();
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(page->mode), "Rules");
    GtkStringList* labels = gtk_string_list_new(ModeLabels);
    adw_combo_row_set_model(ADW_COMBO_ROW(page->mode), G_LIST_MODEL(labels));
    g_object_unref(labels);

    auto makeSpin = [](const char* title) {
        GtkWidget* row = adw_spin_row_new_with_range(3, MaxBoardSide, 1);
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(row), title);
        return row;
    };
    page->width = makeSpin("Width");
    page->height = makeSpin("Height");
    page->humanStarts = adw_switch_row_new();
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(page->humanStarts), "I start the game");

    page->group = adw_preferences_group_new();
    adw_preferences_group_set_title(ADW_PREFERENCES_GROUP(page->group), "New game");
    for (GtkWidget* row : { page->mode, page->width, page->height, page->humanStarts }) {
        adw_preferences_group_add(ADW_PREFERENCES_GROUP(page->group), row);
    }

    GtkWidget* startButton = gtk_button_new_with_label("Start");
    gtk_widget_add_css_class(startButton, "suggested-action");
    gtk_widget_add_css_class(startButton, "pill");
    gtk_widget_set_halign(startButton, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_top(startButton, 12);

    GtkWidget* column = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_box_append(GTK_BOX(column), page->group);
    gtk_box_append(GTK_BOX(column), startButton);
    gtk_widget_set_margin_top(column, 24);
    gtk_widget_set_margin_bottom(column, 24);
    gtk_widget_set_margin_start(column, 12);
    gtk_widget_set_margin_end(column, 12);

    GtkWidget* clamp = adw_clamp_new();
    adw_clamp_set_maximum_size(ADW_CLAMP(clamp), 460);
    adw_clamp_set_child(ADW_CLAMP(clamp), column);
    gtk_widget_set_valign(clamp, GTK_ALIGN_CENTER);
    page->root = gtk_scrolled_window_new();
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(page->root), clamp);

    page->show(GameSetup{});
    // Choosing another mode resets the size to that mode's default.
    Signal<void(GObject*, GParamSpec*)>::connect(page->mode, "notify::selected", [page](GObject*, GParamSpec*) {
        const GameMode mode = modeAt(adw_combo_row_get_selected(ADW_COMBO_ROW(page->mode)));
        if (mode != page->setup.mode) {
            page->show(withMode(page->read(), mode));
        }
    });

    gtk_stack_add_named(GTK_STACK(stack), page->root, "start");
    gtk_stack_add_named(GTK_STACK(stack), board, "game");
    gtk_stack_set_visible_child_name(GTK_STACK(stack), "start");

    // ---- Header bar
    GtkWidget* header = adw_header_bar_new();

    GtkWidget* newButton = gtk_button_new_with_label("New");
    gtk_actionable_set_action_name(GTK_ACTIONABLE(newButton), "win.new");
    gtk_widget_set_tooltip_text(newButton, "New game (Ctrl+N)");
    adw_header_bar_pack_start(ADW_HEADER_BAR(header), newButton);
    gtk_widget_set_visible(newButton, FALSE);

    // "New" returns to the start screen; it is disabled and hidden while that is shown.
    GSimpleAction* newAction = g_simple_action_new("new", nullptr);
    g_simple_action_set_enabled(newAction, FALSE);
    Signal<void(GSimpleAction*, GVariant*)>::connect(newAction, "activate",
        [window, stack, page, newButton, newAction, startButton](GSimpleAction*, GVariant*) {
            page->show(page->setup);
            gtk_stack_set_visible_child_name(GTK_STACK(stack), "start");
            gtk_window_set_title(GTK_WINDOW(window), "TicTacToe");
            gtk_widget_set_visible(newButton, FALSE);
            g_simple_action_set_enabled(newAction, FALSE);
            gtk_window_set_default_widget(GTK_WINDOW(window), startButton);
            gtk_widget_grab_focus(startButton);
        });
    g_action_map_add_action(G_ACTION_MAP(window), G_ACTION(newAction));
    const char* const newAccels[] = { "<Control>n", nullptr };
    gtk_application_set_accels_for_action(app, "win.new", newAccels);

    Signal<void(GtkButton*)>::connect(startButton, "clicked",
        [window, board, stack, page, newButton, newAction](GtkButton*) {
            page->setup = page->read();
            const GameSetup setup = page->setup;
            gtk_window_set_title(GTK_WINDOW(window), modeTitle(setup.rules()).c_str());
            gtk_stack_set_visible_child_name(GTK_STACK(stack), "game");
            gtk_widget_set_visible(newButton, TRUE);
            g_simple_action_set_enabled(newAction, TRUE);
            gtk_window_set_default_widget(GTK_WINDOW(window), nullptr);
            gtk_widget_grab_focus(board);
            board_widget_start(TTT_BOARD_WIDGET(board), setup);
        });
    gtk_window_set_default_widget(GTK_WINDOW(window), startButton);
    g_object_unref(newAction);   // the window's action map keeps it alive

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
    adw_toolbar_view_set_content(ADW_TOOLBAR_VIEW(view), stack);
    adw_application_window_set_content(ADW_APPLICATION_WINDOW(window), view);

    // Unlike the other frontends, GTK4 skips the start screen on launch and opens the default
    // game (5 in a row, 35 x 25, human starts). "New" still leads to the start screen.
    gtk_window_set_title(GTK_WINDOW(window), modeTitle(page->setup.rules()).c_str());
    gtk_stack_set_visible_child_name(GTK_STACK(stack), "game");
    gtk_widget_set_visible(newButton, TRUE);
    g_simple_action_set_enabled(newAction, TRUE);
    gtk_window_set_default_widget(GTK_WINDOW(window), nullptr);
    board_widget_start(TTT_BOARD_WIDGET(board), page->setup);
    gtk_widget_grab_focus(board);
    return GTK_WINDOW(window);
}
