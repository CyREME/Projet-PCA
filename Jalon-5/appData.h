#ifndef APPDATA_H
#define APPDATA_H

#include <gtk/gtk.h>
#include "../Jalon-4/plsc.h"

typedef struct {
    // Widgets GTK
    GtkWidget *window;
    GtkWidget *aboutDialog;
    GtkWidget *fileChooserDialog;
    GtkTextView *refTextView;
    GtkTextView *textView;
    GtkLabel *refLabel;
    GtkLabel *textLabel;
    
    table_hash *htable;   // Table de hachage
    texte *refText;       // Texte de référence structuré
    texte *newText;       // Nouveau texte structuré
} AppData;


AppData * creer_data(GtkBuilder *builder);

void on_menuAbout_activate(GtkMenuItem *menuitem, gpointer user_data);
void on_menuRef_activate(GtkMenuItem *menuitem, gpointer user_data);
void on_menuText_activate(GtkMenuItem *menuitem, gpointer user_data);
gchar *afficheChooserDialog(GtkWidget *dialog);







#endif