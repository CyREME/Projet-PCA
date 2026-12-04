#include "appData.h"

AppData * cree_data(GtkBuilder *builder) {

    AppData * app = malloc(sizeof(AppData));
    if (app == NULL) return NULL;
    
    // 1. Récupération des fenêtres
    GtkWidget *window = GTK_WIDGET(gtk_builder_get_object(builder, "mainWindow"));
    GtkWidget *aboutDialog = GTK_WIDGET(gtk_builder_get_object(builder, "aProposWindow"));
    GtkWidget *fileChooserDialog = GTK_WIDGET(gtk_builder_get_object(builder, "fileChooserDialog"));

    app->window = window;
    app->fileChooserDialog = fileChooserDialog;
    app->aboutDialog = aboutDialog;

    GtkTextView *refTextView = GTK_WIDGET(gtk_builder_get_object(builder, "refTextView"));
    GtkTextView *textView = GTK_WIDGET(gtk_builder_get_object(builder, "textView"));
    GtkLabel *refLabel = GTK_WIDGET(gtk_builder_get_object(builder, "refFileName"));
    GtkLabel *textLabel = GTK_WIDGET(gtk_builder_get_object(builder, "fileName"));

    

    app->refTextView = refTextView;
    app->textView = textView;
    app->refLabel = refLabel;
    app->textLabel = textLabel;


    table_hash * htable = createTableHash(503);
    texte * refText = creation_texte();
    texte * newText = creation_texte();

    app->htable = htable;
    app->refText = refText;
    app->newText = newText;

}

// Callback pour afficher la boîte "À propos"
void on_menuAbout_activate(GtkMenuItem *menuitem, gpointer user_data) {
    GtkAboutDialog *about = GTK_ABOUT_DIALOG(user_data);
    gtk_dialog_run(GTK_DIALOG(about));
    gtk_widget_hide(GTK_WIDGET(about));
}

// Utilise "fileChooserDialog" pour choisir le fichier de référence et l'ajouter au bon endroit
void on_menuRef_activate(GtkMenuItem *menuitem, gpointer user_data, AppData *app) {

    GtkFileChooserDialog *fileChooserDialog = GTK_FILE_CHOOSER(user_data);

    gchar * filename = afficheChooserDialog(fileChooserDialog);

    if (filename == NULL) {
        return NULL;
    }

    char * texteRef  = charger_fichier(filename);
    texte * text = creation_texte();
    textToToken(app->htable, text, texteRef);

    GtkLabel labelref = gtkget
    GtkTextView 

}

// Utilise "fileChooserDialog" pour choisir le nouveau fichier et l'ajouter au bon endroit
void on_menuText_activate(GtkMenuItem *menuitem, gpointer user_data) {
}

// Affiche la fenêtre "fileChooserDialog"
gchar * afficheChooserDialog(GtkWidget *dialog) {
        
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        return gtk_file_chooser_get_filename(dialog);
    } else {
        return null;
    }

    gtk_widget_hide(GTK_WIDGET(dialog));
}


