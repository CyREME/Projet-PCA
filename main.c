/* -------------------------------------------------------------------
   LACROIX & CELLIER
   -------------------------------------------------------------------
   Point d'entrée de l'application Follow - Programme principal
   -------------------------------------------------------------------
   04/12/26 SR creation
   -------------------------------------------------------------------
   Charge l'interface GTK3 (follow.glade), initialise les données de
   l'application, connecte l'ensemble des signaux et lance la boucle GTK.
   -------------------------------------------------------------------
*/

#include "Jalon-5/appData.h"

int main(int argc, char * argv[]) {
    gtk_init(&argc, &argv);

    // 1. Chargement de l'interface graphique depuis follow.glade
    GtkBuilder * builder = gtk_builder_new_from_file("follow.glade");
    if (builder == NULL) return 1;

    // 2. Initialisation de toutes les données et widgets
    app_data * app = cree_data(builder);
    if (app == NULL) {
        // Décrémente le compteur de références du builder : à 0 il est
        // détruit et libéré de la mémoire
        g_object_unref(builder);
        return 1;
    }

    // 3. Récupération des éléments de menu
    GtkWidget * menuOpenRef  = GTK_WIDGET(gtk_builder_get_object(builder, "menuOpenRef"));
    GtkWidget * menuOpenText = GTK_WIDGET(gtk_builder_get_object(builder, "menuOpenText"));
    GtkWidget * menuSwap     = GTK_WIDGET(gtk_builder_get_object(builder, "menuSwap"));
    GtkWidget * menuQuit     = GTK_WIDGET(gtk_builder_get_object(builder, "menuQuit"));
    GtkWidget * menuAbout    = GTK_WIDGET(gtk_builder_get_object(builder, "menuAbout"));

    // 4. Connexion des signaux (fenêtre et menus)
    g_signal_connect(app->window,  "destroy",  G_CALLBACK(gtk_main_quit),         NULL);
    g_signal_connect(menuOpenRef,  "activate", G_CALLBACK(on_menuRef_activate),   app);
    g_signal_connect(menuOpenText, "activate", G_CALLBACK(on_menuText_activate),  app);
    g_signal_connect(menuSwap,     "activate", G_CALLBACK(on_menuSwap_activate),  app);
    g_signal_connect(menuQuit,     "activate", G_CALLBACK(gtk_main_quit),         NULL);
    g_signal_connect(menuAbout,    "activate", G_CALLBACK(on_menuAbout_activate), app);

    // 5. Défilement synchronisé dans les deux sens (Séance de Noël)
    if (app->refVAdj != NULL) {
        g_signal_connect(app->refVAdj, "value-changed",
                         G_CALLBACK(on_refScroll_value_changed), app);
    }
    if (app->textVAdj != NULL) {
        g_signal_connect(app->textVAdj, "value-changed",
                         G_CALLBACK(on_textScroll_value_changed), app);
    }

    // Les widgets restent référencés par la fenêtre : le builder peut être libéré
    g_object_unref(builder);

    // 6. Affichage de la fenêtre et lancement de la boucle principale
    gtk_widget_show_all(app->window);
    gtk_main();

    // 7. Nettoyage complet de la mémoire à la fermeture
    liberer_data(app);

    return 0;
}
