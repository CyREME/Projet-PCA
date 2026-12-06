#ifndef APPDATA_H
#define APPDATA_H

#include <gtk/gtk.h>
#include "../Jalon-4/plsc.h"

typedef struct {
    // Widgets GTK
    GtkWidget *window;
    GtkWidget *fileChooserDialog;
    GtkWidget *aboutDialog;
    GtkTextView *refTextView;
    GtkTextView *textView;
    GtkLabel *refLabel;
    GtkLabel *textLabel;
    
    table_hash *htable;   // Table de hachage
    texte *refText;       // Texte de référence structuré
    texte *newText;       // Nouveau texte structuré
    char *bufRef;         // buffer texte de référence
    char *bufText;        // buffer nouveau texte
} AppData;

AppData *cree_data(GtkBuilder *builder);

void on_menuAbout_activate(GtkMenuItem *menuitem, gpointer user_data);
void on_menuRef_activate(GtkMenuItem *menuitem, gpointer user_data);
void on_menuText_activate(GtkMenuItem *menuitem, gpointer user_data);
void on_menuSwap_activate(GtkMenuItem *menuitem, gpointer user_data);
void coloration(AppData *app);
void liberer_texte_sans_jetons(texte *t);
int jetons_egaux(token *t1, token *t2);
gchar *afficheChooserDialog(GtkWidget *dialog);

#endif