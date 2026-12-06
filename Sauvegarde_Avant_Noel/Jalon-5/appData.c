#include <stdlib.h>
#include <string.h>
#include "appData.h"

AppData *cree_data(GtkBuilder *builder) {
    AppData *app = malloc(sizeof(AppData));
    if (app == NULL) return NULL;

    // 1. Récupération des fenêtres
    app->window = GTK_WIDGET(gtk_builder_get_object(builder, "mainWindow"));
    app->aboutDialog = GTK_WIDGET(gtk_builder_get_object(builder, "aProposWindow"));
    app->fileChooserDialog = GTK_WIDGET(gtk_builder_get_object(builder, "fileChooserDialog"));

    // 2. Récupération des zones de texte et étiquettes
    app->refTextView = GTK_TEXT_VIEW(gtk_builder_get_object(builder, "refTextView"));
    app->textView = GTK_TEXT_VIEW(gtk_builder_get_object(builder, "textView"));
    app->refLabel = GTK_LABEL(gtk_builder_get_object(builder, "refFileName"));
    app->textLabel = GTK_LABEL(gtk_builder_get_object(builder, "fileName"));

    // 3. Initialisation du modèle de données
    app->htable = createTableHash(503);
    app->refText = creation_texte();
    app->newText = creation_texte();

    // 4. Paramétrages des widgets
    if (app->refTextView != NULL) {
        gtk_text_view_set_editable(app->refTextView, FALSE); 
        gtk_text_view_set_cursor_visible(app->refTextView, FALSE); 
    }
    
    if (app->textView != NULL) {
        gtk_text_view_set_editable(app->textView, FALSE); 
        gtk_text_view_set_cursor_visible(app->textView, FALSE);    
    }
    gtk_window_set_default_size(GTK_WINDOW(app->window), 800, 600);

    return app;
}

void on_menuAbout_activate(GtkMenuItem *menuitem, gpointer user_data) {
    (void)menuitem;
    AppData *app = (AppData *)user_data;
    gtk_dialog_run(GTK_DIALOG(app->aboutDialog));
    gtk_widget_hide(app->aboutDialog);
}

gchar *afficheChooserDialog(GtkWidget *parent) {
    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        "Ouvrir un fichier texte",
        GTK_WINDOW(parent),
        GTK_FILE_CHOOSER_ACTION_OPEN,
        "_Annuler", GTK_RESPONSE_CANCEL,
        "_Ouvrir",  GTK_RESPONSE_ACCEPT,
        NULL
    );

    gchar *filename = NULL;
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
    }

    gtk_widget_destroy(dialog);
    return filename;
}

void liberer_texte_sans_jetons(texte *t) {
    if (t == NULL) return;
    free(t->jetons);
    free(t);
}

int jetons_egaux(token *t1, token *t2) {
    if (t1 == NULL || t2 == NULL) return 0;
    if (t1->type != t2->type) return 0;
    
    if (t1->type == WORD) {
        return (t1->data.word == t2->data.word);
    } else if (t1->type == SHORT_SPACE) {
        return (strncmp(t1->data.space, t2->data.space, 4) == 0);
    }
    return 1;
}

/* ---------------------------------------------------------------------
   Coloration STRICTEMENT alignée ligne par ligne.

   Principe : la ligne n°L du texte de gauche n'est comparée qu'avec la
   ligne n°L du texte de droite (même niveau spatial dans les deux vues).

     - Les deux lignes ont des mots : PLSC sur ces deux lignes seulement.
         * mots communs         -> blanc
         * mots qui se font face dans un même intervalle -> orange (1-pour-1)
         * mots restants à gauche -> rouge, à droite -> vert
     - Une ligne n'a pas de mot en face (ligne vide, ou le texte d'en face
       est plus court : "débordement") -> tous ses mots sont rouges (gauche)
       ou verts (droite).

   Le numéro de ligne d'un jeton est calculé en comptant les '\n' RÉELS du
   buffer brut jusqu'à son textOffset : on ne se fie jamais au contenu des
   jetons d'espacement (un jeton peut contenir plusieurs '\n', et un jeton
   SPACE ne conserve qu'un début de chaîne).
   --------------------------------------------------------------------- */

typedef struct {
    int ligne;  // numéro de ligne absolu (0-based)
    int car;    // offset en caractères UTF-8 (pas en octets) dans le buffer GTK
} infoJeton;

static infoJeton *calcul_infos(const texte *t, const char *str) {
    infoJeton *infos = malloc((t->cptJetons > 0 ? t->cptJetons : 1) * sizeof(infoJeton));
    if (infos == NULL) return NULL;

    size_t len = strlen(str);
    size_t pos = 0;
    int ligne = 0;
    int car = 0;

    for (int k = 0; k < t->cptJetons; k++) {
        size_t off = (size_t)t->jetons[k]->textOffset;
        if (off > len) off = len;
        if (off < pos) { pos = 0; ligne = 0; car = 0; } // sécurité : offsets non croissants
        while (pos < off) {
            unsigned char ch = (unsigned char)str[pos];
            if (ch == '\n') ligne++;
            if ((ch & 0xC0) != 0x80) car++; // début d'un caractère UTF-8
            pos++;
        }
        infos[k].ligne = ligne;
        infos[k].car = car;
    }
    return infos;
}

static void colorier_mot(GtkTextBuffer *buf, const infoJeton *inf, const token *tk, const char *tag) {
    glong char_len = g_utf8_strlen(tk->data.word, -1);
    GtkTextIter m_start, m_end;
    gtk_text_buffer_get_iter_at_offset(buf, &m_start, inf->car);
    gtk_text_buffer_get_iter_at_offset(buf, &m_end, inf->car + char_len);
    gtk_text_buffer_apply_tag_by_name(buf, tag, &m_start, &m_end);
}

// Colore tous les mots de [debut, fin[ avec le même tag.
static void colorier_plage(GtkTextBuffer *buf, const infoJeton *infos, const texte *t,
                           int debut, int fin, const char *tag) {
    for (int k = debut; k < fin; k++) {
        if (t->jetons[k]->type == WORD) colorier_mot(buf, &infos[k], t->jetons[k], tag);
    }
}

static int compte_mots(const texte *t, int debut, int fin) {
    int n = 0;
    for (int k = debut; k < fin; k++) {
        if (t->jetons[k]->type == WORD) n++;
    }
    return n;
}

// Intervalle (entre deux mots communs, sur UNE seule ligne) :
// remplacement 1-pour-1 en orange, le surplus en rouge / vert.
static void colorier_intervalle(AppData *app,
                                GtkTextBuffer *bufRef, const infoJeton *infRef,
                                GtkTextBuffer *bufText, const infoJeton *infText,
                                int i_start, int i, int j_start, int j) {
    int words_ref = compte_mots(app->refText, i_start, i);
    int words_new = compte_mots(app->newText, j_start, j);
    int min_k = (words_ref < words_new) ? words_ref : words_new;

    int idx = 0;
    for (int k = i_start; k < i; k++) {
        token *tk = app->refText->jetons[k];
        if (tk->type != WORD) continue;
        colorier_mot(bufRef, &infRef[k], tk, (idx < min_k) ? "modifie" : "supprime");
        idx++;
    }
    idx = 0;
    for (int k = j_start; k < j; k++) {
        token *tk = app->newText->jetons[k];
        if (tk->type != WORD) continue;
        colorier_mot(bufText, &infText[k], tk, (idx < min_k) ? "modifie" : "ajoute");
        idx++;
    }
}

// Sous-texte qui PARTAGE les jetons de t entre [debut, fin[ (ne possède rien).
static texte *sous_texte(const texte *t, int debut, int fin) {
    texte *s = creation_texte();
    if (s == NULL) return NULL;
    for (int k = debut; k < fin; k++) {
        if (!addTokken(s, t->jetons[k])) break;
    }
    return s;
}

// Libère un texteC produit par plsc : les jetons d'espacement sont partagés avec
// le texte B (à ne pas libérer), les autres ont été alloués par plsc.
static void liberer_texteC(texte *c) {
    if (c == NULL) return;
    for (int k = 0; k < c->cptJetons; k++) {
        if (c->jetons[k]->type != SPACE && c->jetons[k]->type != SHORT_SPACE) free(c->jetons[k]);
    }
    liberer_texte_sans_jetons(c);
}

// Compare la ligne [a, b[ du texte de gauche avec la ligne [c, d[ du texte de droite.
static void colorier_ligne(AppData *app,
                           GtkTextBuffer *bufRef, const infoJeton *infRef,
                           GtkTextBuffer *bufText, const infoJeton *infText,
                           int a, int b, int c, int d) {
    int nbRef = compte_mots(app->refText, a, b);
    int nbNew = compte_mots(app->newText, c, d);

    // Pas de mot en face : tout est supprimé (gauche) ou ajouté (droite)
    if (nbRef == 0 || nbNew == 0) {
        colorier_plage(bufRef, infRef, app->refText, a, b, "supprime");
        colorier_plage(bufText, infText, app->newText, c, d, "ajoute");
        return;
    }

    // Ligne très longue (matrice VLA sur la pile > ~120 000 cases, soit ~480 Ko) :
    // on évite un dépassement de pile et on traite la ligne en remplacement 1-pour-1.
    if ((double)nbRef * (double)nbNew > 120000.0) {
        colorier_intervalle(app, bufRef, infRef, bufText, infText, a, b, c, d);
        return;
    }

    texte *sa = sous_texte(app->refText, a, b);
    texte *sb = sous_texte(app->newText, c, d);
    texte *texteC = (sa != NULL && sb != NULL) ? plsc(sa, sb) : NULL;
    if (sa != NULL) liberer_texte_sans_jetons(sa);
    if (sb != NULL) liberer_texte_sans_jetons(sb);

    if (texteC == NULL) { // repli : toute la ligne est un remplacement
        colorier_intervalle(app, bufRef, infRef, bufText, infText, a, b, c, d);
        return;
    }

    int i = a;  // indice refText
    int j = c;  // indice newText
    int ic = 0; // indice texteC

    while (i < b || j < d) {
        // Recherche du prochain mot commun dans texteC
        token *target = NULL;
        while (ic < texteC->cptJetons) {
            if (texteC->jetons[ic]->type == WORD) {
                target = texteC->jetons[ic];
                break;
            }
            ic++;
        }

        // Intervalle jusqu'au mot commun, à gauche puis à droite
        int i_start = i;
        while (i < b && (target == NULL || !jetons_egaux(app->refText->jetons[i], target))) i++;
        int j_start = j;
        while (j < d && (target == NULL || !jetons_egaux(app->newText->jetons[j], target))) j++;

        colorier_intervalle(app, bufRef, infRef, bufText, infText, i_start, i, j_start, j);

        // Avancer au-delà du mot commun (qui conserve son fond blanc)
        if (target != NULL) {
            if (i < b && jetons_egaux(app->refText->jetons[i], target)) i++;
            if (j < d && jetons_egaux(app->newText->jetons[j], target)) j++;
            ic++;
        }
    }

    liberer_texteC(texteC);
}

void coloration(AppData *app) {
    if (app->refText == NULL || app->newText == NULL) return;
    if (app->refText->cptJetons == 0 || app->newText->cptJetons == 0) return;

    GtkTextBuffer *bufRef  = gtk_text_view_get_buffer(app->refTextView);
    GtkTextBuffer *bufText = gtk_text_view_get_buffer(app->textView);

    GtkTextIter b_start, b_end;
    gtk_text_buffer_get_bounds(bufRef, &b_start, &b_end);
    gchar *strRef = gtk_text_buffer_get_text(bufRef, &b_start, &b_end, FALSE);
    // 1. Nettoyage des anciens tags
    gtk_text_buffer_remove_all_tags(bufRef, &b_start, &b_end);

    gtk_text_buffer_get_bounds(bufText, &b_start, &b_end);
    gchar *strText = gtk_text_buffer_get_text(bufText, &b_start, &b_end, FALSE);
    gtk_text_buffer_remove_all_tags(bufText, &b_start, &b_end);

    // 2. Initialisation des 3 tags de couleur
    if (gtk_text_tag_table_lookup(gtk_text_buffer_get_tag_table(bufRef), "supprime") == NULL) {
        gtk_text_buffer_create_tag(bufRef, "supprime", "background", "#ffcccc", "foreground", "#990000", NULL);
        gtk_text_buffer_create_tag(bufRef, "modifie",  "background", "#ffe6cc", "foreground", "#cc6600", NULL);
    }
    if (gtk_text_tag_table_lookup(gtk_text_buffer_get_tag_table(bufText), "ajoute") == NULL) {
        gtk_text_buffer_create_tag(bufText, "ajoute",  "background", "#ccffcc", "foreground", "#006600", NULL);
        gtk_text_buffer_create_tag(bufText, "modifie", "background", "#ffe6cc", "foreground", "#cc6600", NULL);
    }

    // 3. Numéro de ligne absolu + offset caractère de chaque jeton
    infoJeton *infRef  = calcul_infos(app->refText, strRef);
    infoJeton *infText = calcul_infos(app->newText, strText);

    if (infRef != NULL && infText != NULL) {
        int cptRef = app->refText->cptJetons;
        int cptNew = app->newText->cptJetons;

        // Longueur de chaque texte en lignes : on parcourt jusqu'à la plus longue,
        // la plus courte n'a alors plus de mots en face (-> rouge / vert intégral).
        int dernierRef = infRef[cptRef - 1].ligne;
        int dernierNew = infText[cptNew - 1].ligne;
        int maxLigne = (dernierRef > dernierNew) ? dernierRef : dernierNew;

        int pa = 0; // premier jeton de la ligne courante à gauche
        int pb = 0; // idem à droite

        for (int L = 0; L <= maxLigne; L++) {
            int a = pa;
            while (pa < cptRef && infRef[pa].ligne == L) pa++;
            int c = pb;
            while (pb < cptNew && infText[pb].ligne == L) pb++;

            colorier_ligne(app, bufRef, infRef, bufText, infText, a, pa, c, pb);
        }
    }

    free(infRef);
    free(infText);
    g_free(strRef);
    g_free(strText);
}

// Callback Ouvrir Référence
void on_menuRef_activate(GtkMenuItem *menuitem, gpointer user_data) {
    (void)menuitem;
    AppData *app = (AppData *)user_data;

    gchar *filename = afficheChooserDialog(app->window);
    if (filename == NULL) return;

    char *chaine_brute = charger_fichier(filename);
    if (chaine_brute != NULL) {

        if (app->refText != NULL) {
            liberer_texte(app->refText);
        }

        app->refText = creation_texte();

        textToToken(app->htable, app->refText, chaine_brute);

        gchar *basename = g_path_get_basename(filename);
        char *dot = strrchr(basename, '.');
        if (dot != NULL) *dot = '\0';
        gtk_label_set_text(app->refLabel, basename);
        g_free(basename);

        GtkTextBuffer *buffer = gtk_text_view_get_buffer(app->refTextView);
        gtk_text_buffer_set_text(buffer, chaine_brute, -1);

        coloration(app);

        free(chaine_brute);
    }
    g_free(filename);
}

// Callback Ouvrir Nouveau Texte
void on_menuText_activate(GtkMenuItem *menuitem, gpointer user_data) {
    (void)menuitem;
    AppData *app = (AppData *)user_data;

    gchar *filename = afficheChooserDialog(app->window);
    if (filename == NULL) return;

    char *chaine_brute = charger_fichier(filename);
    if (chaine_brute != NULL) {

        if (app->newText != NULL) {
            liberer_texte(app->newText);
        }
        
        app->newText = creation_texte();

        textToToken(app->htable, app->newText, chaine_brute);

        gchar *basename = g_path_get_basename(filename);
        char *dot = strrchr(basename, '.');
        if (dot != NULL) *dot = '\0';
        gtk_label_set_text(app->textLabel, basename);
        g_free(basename);

        GtkTextBuffer *buffer = gtk_text_view_get_buffer(app->textView);
        gtk_text_buffer_set_text(buffer, chaine_brute, -1);

        coloration(app);

        free(chaine_brute);
    }
    g_free(filename);
}

// Callback Inverser (Swap)
void on_menuSwap_activate(GtkMenuItem *menuitem, gpointer user_data) {
    (void)menuitem;
    AppData *app = (AppData *)user_data;

    // 1. Échange des structures de données
    texte *tmpText = app->refText;
    app->refText = app->newText;
    app->newText = tmpText;

    // 2. Échange des étiquettes (labels)
    const gchar *labelRef = gtk_label_get_text(app->refLabel);
    const gchar *labelText = gtk_label_get_text(app->textLabel);
    gchar *tmpLabel = g_strdup(labelRef);
    gtk_label_set_text(app->refLabel, labelText);
    gtk_label_set_text(app->textLabel, tmpLabel);
    g_free(tmpLabel);

    // 3. Échange des contenus des GtkTextBuffer
    GtkTextBuffer *bufRef  = gtk_text_view_get_buffer(app->refTextView);
    GtkTextBuffer *bufText = gtk_text_view_get_buffer(app->textView);

    GtkTextIter start, end;
    gtk_text_buffer_get_bounds(bufRef, &start, &end);
    gchar *contentRef = gtk_text_buffer_get_text(bufRef, &start, &end, FALSE);

    gtk_text_buffer_get_bounds(bufText, &start, &end);
    gchar *contentText = gtk_text_buffer_get_text(bufText, &start, &end, FALSE);

    gtk_text_buffer_set_text(bufRef, contentText, -1);
    gtk_text_buffer_set_text(bufText, contentRef, -1);

    g_free(contentRef);
    g_free(contentText);

    coloration(app);
}