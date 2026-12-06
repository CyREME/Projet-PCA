#include "Jalon-5/appData.h"

int main(int argc, char *argv[]) {
    gtk_init(&argc, &argv);

    GtkBuilder *builder = gtk_builder_new_from_file("follow.glade");

    // 1. Initialisation de toutes les données et widgets via ta fonction
    AppData *app = cree_data(builder);

    // 2. Récupération des menus depuis builder
    GtkWidget *menuOpenRef  = GTK_WIDGET(gtk_builder_get_object(builder, "menuOpenRef"));
    GtkWidget *menuOpenText = GTK_WIDGET(gtk_builder_get_object(builder, "menuOpenText"));
    GtkWidget *menuSwap = GTK_WIDGET(gtk_builder_get_object(builder, "menuSwap"));
    GtkWidget *menuQuit     = GTK_WIDGET(gtk_builder_get_object(builder, "menuQuit"));
    GtkWidget *menuAbout    = GTK_WIDGET(gtk_builder_get_object(builder, "menuAbout"));

    // 3. Connexion des signaux en lui passant &app (ou app) comme user_data
    g_signal_connect(app->window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    g_signal_connect(menuOpenRef, "activate", G_CALLBACK(on_menuRef_activate), app);
    g_signal_connect(menuOpenText, "activate", G_CALLBACK(on_menuText_activate), app);
    g_signal_connect(menuSwap, "activate", G_CALLBACK(on_menuSwap_activate), app);
    g_signal_connect(menuQuit, "activate", G_CALLBACK(gtk_main_quit), NULL);
    g_signal_connect(menuAbout, "activate", G_CALLBACK(on_menuAbout_activate), app);

    // 4. Lancement
    gtk_widget_show_all(app->window);
    gtk_main();

    return 0;
}