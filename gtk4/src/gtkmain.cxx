#include <adwaita.h>

#include "glibutil.h"
#include "mainwindow.h"

int main(int argc, char** argv)
{
    ObjectPtr<AdwApplication> app(adw_application_new("com.bogolyandras.tictactoe.gtk", G_APPLICATION_DEFAULT_FLAGS));
    Signal<void(GApplication*)>::connect(app.get(), "activate", [](GApplication* application) {
        gtk_window_present(main_window_new(GTK_APPLICATION(application)));
    });
    return g_application_run(G_APPLICATION(app.get()), argc, argv);
}
