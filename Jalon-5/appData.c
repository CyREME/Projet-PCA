/* -------------------------------------------------------------------
   LACROIX & CELLIER
   -------------------------------------------------------------------
   Module IHM et intégration (Jalon 5) - Implémentation
   -------------------------------------------------------------------
   04/12/26 SR creation
   -------------------------------------------------------------------
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "appData.h"


/* =================================================================
   1. INITIALISATION ET LIBÉRATION DE L'APPLICATION
   ================================================================= */

/* -----------------------------------------------------------------
   Initialise la structure app_data, récupère les widgets depuis Glade
   et configure les deux zones de texte (lecture seule + monospace)
   -----------------------------------------------------------------
   builder : objet GtkBuilder ayant chargé follow.glade
   -----------------------------------------------------------------
   retourne : pointeur vers app_data alloué, ou NULL en cas d'échec
   -----------------------------------------------------------------
*/
app_data * cree_data(GtkBuilder * builder) {
    if (builder == NULL) return NULL;

    app_data * app = calloc(1, sizeof(app_data));
    if (app == NULL) return NULL;

    // 1. Récupération des fenêtres et widgets depuis Glade
    app->window      = GTK_WIDGET(gtk_builder_get_object(builder, "mainWindow"));
    app->aboutDialog = GTK_WIDGET(gtk_builder_get_object(builder, "aProposWindow"));
    app->refTextView = GTK_TEXT_VIEW(gtk_builder_get_object(builder, "refTextView"));
    app->textView    = GTK_TEXT_VIEW(gtk_builder_get_object(builder, "textView"));
    app->refLabel    = GTK_LABEL(gtk_builder_get_object(builder, "refFileName"));
    app->textLabel   = GTK_LABEL(gtk_builder_get_object(builder, "fileName"));

    // 2. Récupération des barres de défilement et configuration des vues
    if (app->refTextView != NULL) {
        app->refVAdj = gtk_scrollable_get_vadjustment(GTK_SCROLLABLE(app->refTextView));
        gtk_text_view_set_editable(app->refTextView, FALSE);
        gtk_text_view_set_cursor_visible(app->refTextView, FALSE);
        gtk_text_view_set_monospace(app->refTextView, TRUE);
    }
    if (app->textView != NULL) {
        app->textVAdj = gtk_scrollable_get_vadjustment(GTK_SCROLLABLE(app->textView));
        gtk_text_view_set_editable(app->textView, FALSE);
        gtk_text_view_set_cursor_visible(app->textView, FALSE);
        gtk_text_view_set_monospace(app->textView, TRUE);
    }

    // 3. Initialisation du modèle de données
    app->htable  = createTableHash(503);
    app->refText = creation_texte();
    app->newText = creation_texte();
    if (app->htable == NULL || app->refText == NULL || app->newText == NULL) {
        liberer_data(app);
        return NULL;
    }

    if (app->window != NULL) {
        gtk_window_set_default_size(GTK_WINDOW(app->window), 1000, 650);
    }
    return app;
}

/* -----------------------------------------------------------------
   Libère proprement toutes les ressources allouées par app_data
   -----------------------------------------------------------------
   app : structure de données de l'application
   -----------------------------------------------------------------
*/
void liberer_data(app_data * app) {
    if (app == NULL) return;

    if (app->idIdleAlignement != 0) {
        g_source_remove(app->idIdleAlignement);
        app->idIdleAlignement = 0;
    }

    free(app->ancreRef);
    free(app->ancreNew);
    liberer_texte(app->refText);
    liberer_texte(app->newText);

    if (app->htable != NULL) {
        freeData(app->htable);
        freeTable(app->htable);
    }
    free(app);
}


/* =================================================================
   2. UTILITAIRES SUR LES JETONS ET LES DIALOGUES
   ================================================================= */

/* Ouvre un sélecteur de fichiers GTK et renvoie le chemin choisi (ou NULL) */
gchar * afficheChooserDialog(GtkWidget * parent) {
    GtkWidget * dialog = gtk_file_chooser_dialog_new(
        "Ouvrir un fichier texte",
        GTK_WINDOW(parent),
        GTK_FILE_CHOOSER_ACTION_OPEN,
        "_Annuler", GTK_RESPONSE_CANCEL,
        "_Ouvrir",  GTK_RESPONSE_ACCEPT,
        NULL
    );

    gchar * nomFichier = NULL;
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        nomFichier = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
    }
    gtk_widget_destroy(dialog);
    return nomFichier;
}

/* Libère une structure texte sans libérer individuellement les jetons */
void liberer_texte_sans_jetons(texte * t) {
    if (t == NULL) return;
    free(t->jetons);
    free(t);
}

/* Libère le résultat texteC renvoyé par plsc() sans toucher aux espaces partagés */
void liberer_texteC(texte * c) {
    if (c == NULL) return;
    for (int k = 0; k < c->cptJetons; k++) {
        if (c->jetons[k]->type != SPACE && c->jetons[k]->type != SHORT_SPACE) {
            free(c->jetons[k]);
        }
    }
    liberer_texte_sans_jetons(c);
}

/* Compare deux jetons (retourne 1 s'ils sont égaux, 0 sinon) */
int jetons_egaux(token * t1, token * t2) {
    if (t1 == NULL || t2 == NULL || t1->type != t2->type) return 0;
    if (t1->type == WORD) return (t1->data.word == t2->data.word);
    if (t1->type == SHORT_SPACE) return (strncmp(t1->data.space, t2->data.space, 4) == 0);
    return 1;
}


/* =================================================================
   3. ANALYSE PAR LIGNES ET ALIGNEMENT (ANCRES + PLSC)
   ================================================================= */

/* Calcule en un seul parcours le numéro de ligne réel et l'offset UTF-8 de chaque jeton */
info_jeton * calculer_infos_jetons(texte * t, char * str) {
    if (t == NULL || str == NULL) return NULL;

    int nb = (t->cptJetons > 0) ? t->cptJetons : 1;
    info_jeton * infos = malloc(nb * sizeof(info_jeton));
    if (infos == NULL) return NULL;

    int len = (int)strlen(str);
    int pos = 0;
    int ligne = 0;
    int car = 0;

    for (int k = 0; k < t->cptJetons; k++) {
        int off = t->jetons[k]->textOffset;
        if (off > len) off = len;
        while (pos < off) {
            unsigned char ch = (unsigned char)str[pos];
            if (ch == '\n') ligne++;
            if ((ch & 0xC0) != 0x80) car++; // compte uniquement le début de chaque caractère UTF-8
            pos++;
        }
        infos[k].ligne = ligne;
        infos[k].car = car;
    }
    return infos;
}

/* Regroupe les jetons d'un texte par ligne logique (0 .. nbLignes-1) */
plage_ligne * decouper_lignes(texte * t, info_jeton * infos, int * nbLignes) {
    *nbLignes = 0;
    if (t == NULL || infos == NULL || t->cptJetons == 0) return NULL;

    int n = infos[t->cptJetons - 1].ligne + 1;
    plage_ligne * lignes = calloc(n, sizeof(plage_ligne));
    if (lignes == NULL) return NULL;

    int p = 0;
    for (int L = 0; L < n; L++) {
        lignes[L].debut = p;
        while (p < t->cptJetons && infos[p].ligne == L) {
            if (t->jetons[p]->type == WORD) lignes[L].nbMots++;
            p++;
        }
        lignes[L].fin = p;
    }
    *nbLignes = n;
    return lignes;
}

/* Vérifie si deux lignes non vides partagent au moins 60 % de mots en commun */
int lignes_similaires(texte * txtA, plage_ligne ligA, texte * txtB, plage_ligne ligB) {
    int nbA = ligA.nbMots;
    int nbB = ligB.nbMots;
    if (nbA == 0 || nbB == 0 || nbB > 200) return 0;

    // 1. Rejet rapide si le seuil de 60 % (10 * communs >= 3 * (nbA + nbB)) est impossible
    int minMots = (nbA < nbB) ? nbA : nbB;
    if (10 * minMots < 3 * (nbA + nbB)) return 0;

    // 2. Comptage des mots communs (comparaison de pointeurs grâce à la table de hachage)
    int communs = 0;
    int dejaPris[200] = {0};
    char * premierMot = NULL;

    for (int i = ligA.debut; i < ligA.fin; i++) {
        if (txtA->jetons[i]->type != WORD) continue;
        char * motA = txtA->jetons[i]->data.word;
        if (premierMot == NULL) premierMot = motA;

        int idxB = 0;
        for (int j = ligB.debut; j < ligB.fin; j++) {
            if (txtB->jetons[j]->type != WORD) continue;
            if (!dejaPris[idxB] && txtB->jetons[j]->data.word == motA) {
                dejaPris[idxB] = 1;
                communs++;
                break;
            }
            idxB++;
        }
    }

    // 3. Évite qu'un mot isolé très court (ex. "-") crée une fausse correspondance
    if (nbA == 1 && nbB == 1) return (communs == 1 && premierMot != NULL && strlen(premierMot) >= 3);
    if (communs < 2 && nbA > 1 && nbB > 1) return 0;
    return (10 * communs >= 3 * (nbA + nbB));
}

/* Trouve les paires de lignes correspondantes par programmation dynamique (principe du PLSC) */
void calculer_ancres(app_data * app, plage_ligne * ligA, int nA, plage_ligne * ligB, int nB) {
    free(app->ancreRef);
    free(app->ancreNew);
    app->ancreRef = NULL;
    app->ancreNew = NULL;
    app->nbAncres = 0;

    if (nA <= 0 || nB <= 0 || (double)nA * (double)nB > 4000000.0) return;

    int cols = nB + 1;
    int * mat = calloc((nA + 1) * cols, sizeof(int));
    if (mat == NULL) return;

    // 1. Remplissage de la matrice des longueurs
    for (int i = 1; i <= nA; i++) {
        for (int j = 1; j <= nB; j++) {
            if (lignes_similaires(app->refText, ligA[i - 1], app->newText, ligB[j - 1])) {
                mat[i * cols + j] = mat[(i - 1) * cols + (j - 1)] + 1;
            } else {
                int haut   = mat[(i - 1) * cols + j];
                int gauche = mat[i * cols + (j - 1)];
                mat[i * cols + j] = (haut > gauche) ? haut : gauche;
            }
        }
    }

    int total = mat[nA * cols + nB];
    if (total <= 0) {
        free(mat);
        return;
    }

    // 2. Chaînage arrière pour récupérer les indices des lignes alignées
    app->ancreRef = malloc(total * sizeof(int));
    app->ancreNew = malloc(total * sizeof(int));
    if (app->ancreRef == NULL || app->ancreNew == NULL) {
        free(app->ancreRef);
        free(app->ancreNew);
        app->ancreRef = NULL;
        app->ancreNew = NULL;
        free(mat);
        return;
    }

    int i = nA;
    int j = nB;
    int k = total - 1;
    while (i > 0 && j > 0 && k >= 0) {
        if (lignes_similaires(app->refText, ligA[i - 1], app->newText, ligB[j - 1])) {
            app->ancreRef[k] = i - 1;
            app->ancreNew[k] = j - 1;
            k--;
            i--;
            j--;
        } else if (mat[(i - 1) * cols + j] >= mat[i * cols + (j - 1)]) {
            i--;
        } else {
            j--;
        }
    }

    app->nbAncres = total;
    free(mat);
}


/* =================================================================
   4. COLORATION DES MOTS ET DES LIGNES DANS GTK
   ================================================================= */

/* Applique un tag de couleur sur un mot précis d'un GtkTextBuffer */
void colorier_mot(GtkTextBuffer * buf, int carOffset, char * mot, const char * tag) {
    int len = (int)g_utf8_strlen(mot, -1);
    GtkTextIter debut, fin;
    gtk_text_buffer_get_iter_at_offset(buf, &debut, carOffset);
    gtk_text_buffer_get_iter_at_offset(buf, &fin, carOffset + len);
    gtk_text_buffer_apply_tag_by_name(buf, tag, &debut, &fin);
}

/* Applique un tag de couleur sur tous les mots d'une plage de jetons */
void colorier_plage(GtkTextBuffer * buf, info_jeton * infos, texte * t,
                    int deb, int fin, const char * tag) {
    for (int k = deb; k < fin; k++) {
        if (t->jetons[k]->type == WORD) {
            colorier_mot(buf, infos[k].car, t->jetons[k]->data.word, tag);
        }
    }
}

/* Colore un intervalle entre deux mots communs (orange 1-pour-1, surplus en rouge/vert) */
void colorier_intervalle(app_data * app,
                         GtkTextBuffer * bufRef, info_jeton * infRef, int iDeb, int iFin,
                         GtkTextBuffer * bufText, info_jeton * infText, int jDeb, int jFin) {
    int nbRef = 0;
    int nbNew = 0;
    for (int k = iDeb; k < iFin; k++) if (app->refText->jetons[k]->type == WORD) nbRef++;
    for (int k = jDeb; k < jFin; k++) if (app->newText->jetons[k]->type == WORD) nbNew++;
    int minK = (nbRef < nbNew) ? nbRef : nbNew;

    int idx = 0;
    for (int k = iDeb; k < iFin; k++) {
        if (app->refText->jetons[k]->type != WORD) continue;
        colorier_mot(bufRef, infRef[k].car, app->refText->jetons[k]->data.word,
                     (idx < minK) ? "modifie" : "supprime");
        idx++;
    }
    idx = 0;
    for (int k = jDeb; k < jFin; k++) {
        if (app->newText->jetons[k]->type != WORD) continue;
        colorier_mot(bufText, infText[k].car, app->newText->jetons[k]->data.word,
                     (idx < minK) ? "modifie" : "ajoute");
        idx++;
    }
}

/* Compare une paire de lignes mot à mot via le PLSC du Jalon 4 */
void colorier_paire_lignes(app_data * app,
                           GtkTextBuffer * bufRef, info_jeton * infRef, plage_ligne ligA,
                           GtkTextBuffer * bufText, info_jeton * infText, plage_ligne ligB) {
    if (ligA.nbMots == 0 || ligB.nbMots == 0) {
        colorier_plage(bufRef, infRef, app->refText, ligA.debut, ligA.fin, "supprime");
        colorier_plage(bufText, infText, app->newText, ligB.debut, ligB.fin, "ajoute");
        return;
    }

    // Sécurité pour le VLA de plsc() si une seule ligne contient énormément de mots
    if ((double)ligA.nbMots * (double)ligB.nbMots > 120000.0) {
        colorier_intervalle(app, bufRef, infRef, ligA.debut, ligA.fin,
                            bufText, infText, ligB.debut, ligB.fin);
        return;
    }

    // Construction des deux sous-textes de la ligne pour appeler plsc()
    texte * sa = creation_texte();
    texte * sb = creation_texte();
    if (sa == NULL || sb == NULL) {
        liberer_texte_sans_jetons(sa);
        liberer_texte_sans_jetons(sb);
        return;
    }
    for (int k = ligA.debut; k < ligA.fin; k++) addTokken(sa, app->refText->jetons[k]);
    for (int k = ligB.debut; k < ligB.fin; k++) addTokken(sb, app->newText->jetons[k]);

    texte * texteC = plsc(sa, sb);
    liberer_texte_sans_jetons(sa);
    liberer_texte_sans_jetons(sb);
    if (texteC == NULL) return;

    int i = ligA.debut;
    int j = ligB.debut;
    int ic = 0;
    while (i < ligA.fin || j < ligB.fin) {
        token * cible = NULL;
        while (ic < texteC->cptJetons) {
            if (texteC->jetons[ic]->type == WORD) {
                cible = texteC->jetons[ic];
                break;
            }
            ic++;
        }

        // Délimitation de l'intervalle avant le mot commun à gauche et à droite
        int iDeb = i;
        int jDeb = j;
        while (i < ligA.fin && (cible == NULL || !jetons_egaux(app->refText->jetons[i], cible))) i++;
        while (j < ligB.fin && (cible == NULL || !jetons_egaux(app->newText->jetons[j], cible))) j++;

        colorier_intervalle(app, bufRef, infRef, iDeb, i, bufText, infText, jDeb, j);

        // On saute le mot commun (qui reste en blanc)
        if (cible != NULL) {
            if (i < ligA.fin && jetons_egaux(app->refText->jetons[i], cible)) i++;
            if (j < ligB.fin && jetons_egaux(app->newText->jetons[j], cible)) j++;
            ic++;
        }
    }
    liberer_texteC(texteC);
}

/* Colore un bloc de lignes entre deux ancres (1-pour-1 + excédent rouge ou vert) */
void colorier_bloc(app_data * app,
                   GtkTextBuffer * bufRef, info_jeton * infRef, plage_ligne * ligA, int debA, int finA,
                   GtkTextBuffer * bufText, info_jeton * infText, plage_ligne * ligB, int debB, int finB) {
    int nbA = finA - debA;
    int nbB = finB - debB;
    int communs = (nbA < nbB) ? nbA : nbB;

    for (int k = 0; k < communs; k++) {
        colorier_paire_lignes(app, bufRef, infRef, ligA[debA + k], bufText, infText, ligB[debB + k]);
    }
    for (int k = communs; k < nbA; k++) {
        colorier_plage(bufRef, infRef, app->refText, ligA[debA + k].debut, ligA[debA + k].fin, "supprime");
    }
    for (int k = communs; k < nbB; k++) {
        colorier_plage(bufText, infText, app->newText, ligB[debB + k].debut, ligB[debB + k].fin, "ajoute");
    }
}


/* =================================================================
   5. UNIFORMISATION DES HAUTEURS ET COLORATION GLOBALE
   ================================================================= */

/* Uniformise la hauteur en pixels de chaque ligne des deux vues (alignement à 0 px) */
void uniformiser_hauteurs_lignes(app_data * app) {
    if (app == NULL || app->refTextView == NULL || app->textView == NULL) return;
    if (!gtk_widget_get_realized(GTK_WIDGET(app->refTextView)) ||
        !gtk_widget_get_realized(GTK_WIDGET(app->textView))) return;

    GtkTextView * vues[2] = { app->refTextView, app->textView };
    int hMax = 0;

    // 1. Chercher la hauteur maximale d'une ligne dans les deux vues
    for (int v = 0; v < 2; v++) {
        GtkTextBuffer * buf = gtk_text_view_get_buffer(vues[v]);
        int nb = gtk_text_buffer_get_line_count(buf);
        for (int L = 0; L < nb; L++) {
            GtkTextIter it;
            gint y = 0, h = 0;
            gtk_text_buffer_get_iter_at_line(buf, &it, L);
            gtk_text_view_get_line_yrange(vues[v], &it, &y, &h);
            if (h > hMax) hMax = h;
        }
    }

    // 2. Ajouter pixels-below-lines sur les lignes plus petites que hMax
    for (int v = 0; v < 2; v++) {
        GtkTextBuffer * buf = gtk_text_view_get_buffer(vues[v]);
        int nb = gtk_text_buffer_get_line_count(buf);
        for (int L = 0; L < nb; L++) {
            GtkTextIter debut, fin;
            gint y = 0, h = 0;
            gtk_text_buffer_get_iter_at_line(buf, &debut, L);
            gtk_text_view_get_line_yrange(vues[v], &debut, &y, &h);
            if (h > 0 && h < hMax) {
                int diff = hMax - h;
                char nomTag[32];
                snprintf(nomTag, sizeof(nomTag), "hauteur_%d", diff);

                GtkTextTag * tag = gtk_text_tag_table_lookup(gtk_text_buffer_get_tag_table(buf), nomTag);
                if (tag == NULL) {
                    tag = gtk_text_buffer_create_tag(buf, nomTag, "pixels-below-lines", diff, NULL);
                }

                // On étend le tag jusqu'au '\n' inclus pour couvrir aussi les lignes vides
                fin = debut;
                if (!gtk_text_iter_ends_line(&fin)) gtk_text_iter_forward_to_line_end(&fin);
                if (!gtk_text_iter_is_end(&fin)) gtk_text_iter_forward_char(&fin);
                gtk_text_buffer_apply_tag(buf, tag, &debut, &fin);
            }
        }
    }
}

/* Rappel différé : attend que GTK ait fini sa mise en page avant de mesurer les lignes */
gboolean idle_uniformiser_hauteurs(gpointer user_data) {
    app_data * app = (app_data *)user_data;
    app->idIdleAlignement = 0;
    uniformiser_hauteurs_lignes(app);
    on_refScroll_value_changed(app->refVAdj, app);
    return G_SOURCE_REMOVE;
}

/* Met à jour la coloration complète des deux vues, calcule les ancres et planifie l'alignement */
void coloration(app_data * app) {
    if (app == NULL || app->refTextView == NULL || app->textView == NULL) return;
    if (app->refText == NULL || app->newText == NULL) return;

    GtkTextBuffer * bufRef  = gtk_text_view_get_buffer(app->refTextView);
    GtkTextBuffer * bufText = gtk_text_view_get_buffer(app->textView);

    // 1. Nettoyage des anciens tags et récupération du texte brut
    GtkTextIter b_start, b_end;
    gtk_text_buffer_get_bounds(bufRef, &b_start, &b_end);
    gchar * strRef = gtk_text_buffer_get_text(bufRef, &b_start, &b_end, FALSE);
    gtk_text_buffer_remove_all_tags(bufRef, &b_start, &b_end);

    gtk_text_buffer_get_bounds(bufText, &b_start, &b_end);
    gchar * strText = gtk_text_buffer_get_text(bufText, &b_start, &b_end, FALSE);
    gtk_text_buffer_remove_all_tags(bufText, &b_start, &b_end);

    // 2. Initialisation des tags de couleur
    if (gtk_text_tag_table_lookup(gtk_text_buffer_get_tag_table(bufRef), "supprime") == NULL) {
        gtk_text_buffer_create_tag(bufRef, "supprime", "background", "#ffcccc", "foreground", "#990000", NULL);
        gtk_text_buffer_create_tag(bufRef, "modifie",  "background", "#ffe6cc", "foreground", "#cc6600", NULL);
    }
    if (gtk_text_tag_table_lookup(gtk_text_buffer_get_tag_table(bufText), "ajoute") == NULL) {
        gtk_text_buffer_create_tag(bufText, "ajoute",  "background", "#ccffcc", "foreground", "#006600", NULL);
        gtk_text_buffer_create_tag(bufText, "modifie", "background", "#ffe6cc", "foreground", "#cc6600", NULL);
    }

    // 3. Découpage en lignes, recherche des ancres et coloration bloc par bloc
    info_jeton * infRef  = calculer_infos_jetons(app->refText, strRef);
    info_jeton * infText = calculer_infos_jetons(app->newText, strText);

    free(app->ancreRef);
    free(app->ancreNew);
    app->ancreRef = NULL;
    app->ancreNew = NULL;
    app->nbAncres = 0;

    if (infRef != NULL && infText != NULL) {
        int nbLigRef = 0, nbLigNew = 0;
        plage_ligne * ligRef = decouper_lignes(app->refText, infRef, &nbLigRef);
        plage_ligne * ligNew = decouper_lignes(app->newText, infText, &nbLigNew);
        calculer_ancres(app, ligRef, nbLigRef, ligNew, nbLigNew);

        int curL = 0, curR = 0;
        for (int k = 0; k < app->nbAncres; k++) {
            int aL = app->ancreRef[k];
            int aR = app->ancreNew[k];
            colorier_bloc(app, bufRef, infRef, ligRef, curL, aL, bufText, infText, ligNew, curR, aR);
            colorier_paire_lignes(app, bufRef, infRef, ligRef[aL], bufText, infText, ligNew[aR]);
            curL = aL + 1;
            curR = aR + 1;
        }
        colorier_bloc(app, bufRef, infRef, ligRef, curL, nbLigRef, bufText, infText, ligNew, curR, nbLigNew);

        free(ligRef);
        free(ligNew);
    }

    free(infRef);
    free(infText);
    g_free(strRef);
    g_free(strText);

    // 4. Planification de l'alignement des hauteurs juste après le rendu GTK
    if (app->idIdleAlignement != 0) g_source_remove(app->idIdleAlignement);
    app->idIdleAlignement = g_idle_add_full(G_PRIORITY_LOW, idle_uniformiser_hauteurs, app, NULL);
}


/* =================================================================
   6. RÉ-ALIGNEMENT DYNAMIQUE AU DÉFILEMENT (SÉANCE DE NOËL)
   ================================================================= */

/* Ré-aligne la vue destination lorsqu'on fait défiler la vue source */
void synchroniser_defilement(app_data * app,
                             GtkTextView * srcView, GtkAdjustment * srcAdj,
                             GtkTextView * dstView, GtkAdjustment * dstAdj,
                             int * srcAncres, int * dstAncres) {
    if (app == NULL || app->enSynchronisation) return;
    if (srcView == NULL || dstView == NULL || srcAdj == NULL || dstAdj == NULL) return;

    // 1. Ligne actuellement en haut de la vue déplacée (partie entière + fraction)
    double ySrc = gtk_adjustment_get_value(srcAdj);
    GtkTextIter itSrc;
    gint lineTop = 0, yLig = 0, hLig = 0;
    gtk_text_view_get_line_at_y(srcView, &itSrc, (gint)ySrc, &lineTop);
    gtk_text_view_get_line_yrange(srcView, &itSrc, &yLig, &hLig);

    double frac = (hLig > 0) ? (ySrc - yLig) / (double)hLig : 0.0;
    if (frac < 0.0) frac = 0.0;
    if (frac > 1.0) frac = 1.0;
    double posSrc = gtk_text_iter_get_line(&itSrc) + frac;

    // 2. Calcul de la ligne correspondante dans l'autre vue via les ancres
    double posDst = posSrc;
    if (app->nbAncres > 0) {
        if (posSrc < srcAncres[0]) {
            posDst = (srcAncres[0] > 0) ? posSrc * ((double)dstAncres[0] / srcAncres[0]) : dstAncres[0];
        } else if (posSrc >= srcAncres[app->nbAncres - 1]) {
            posDst = dstAncres[app->nbAncres - 1] + (posSrc - srcAncres[app->nbAncres - 1]);
        } else {
            for (int k = 0; k < app->nbAncres - 1; k++) {
                if (posSrc >= srcAncres[k] && posSrc < srcAncres[k + 1]) {
                    int ds = srcAncres[k + 1] - srcAncres[k];
                    int dd = dstAncres[k + 1] - dstAncres[k];
                    posDst = dstAncres[k] + (posSrc - srcAncres[k]) * ((double)dd / ds);
                    break;
                }
            }
        }
    }

    GtkTextBuffer * dstBuf = gtk_text_view_get_buffer(dstView);
    int nbLignesDst = gtk_text_buffer_get_line_count(dstBuf);
    if (posDst < 0.0) posDst = 0.0;
    if (posDst > nbLignesDst - 1) posDst = nbLignesDst - 1;

    // 3. Conversion en pixels et application sans boucle infinie
    int ligDst = (int)posDst;
    double fracDst = posDst - ligDst;
    GtkTextIter itDst;
    gtk_text_buffer_get_iter_at_line(dstBuf, &itDst, ligDst);
    gtk_text_view_get_line_yrange(dstView, &itDst, &yLig, &hLig);

    double yDst = yLig + fracDst * hLig;
    double maxVal = gtk_adjustment_get_upper(dstAdj) - gtk_adjustment_get_page_size(dstAdj);
    if (yDst > maxVal) yDst = maxVal;
    if (yDst < 0.0) yDst = 0.0;

    app->enSynchronisation = TRUE;
    gtk_adjustment_set_value(dstAdj, yDst);
    app->enSynchronisation = FALSE;
}

/* Callback déclenché lors du défilement du texte de référence (gauche) */
void on_refScroll_value_changed(GtkAdjustment * adj, gpointer user_data) {
    (void)adj;
    app_data * app = (app_data *)user_data;
    if (app == NULL) return;
    synchroniser_defilement(app, app->refTextView, app->refVAdj,
                            app->textView, app->textVAdj, app->ancreRef, app->ancreNew);
}

/* Callback déclenché lors du défilement du nouveau texte (droite) */
void on_textScroll_value_changed(GtkAdjustment * adj, gpointer user_data) {
    (void)adj;
    app_data * app = (app_data *)user_data;
    if (app == NULL) return;
    synchroniser_defilement(app, app->textView, app->textVAdj,
                            app->refTextView, app->refVAdj, app->ancreNew, app->ancreRef);
}


/* =================================================================
   7. CALLBACKS DES MENUS (OUVRIR, INVERSER, À PROPOS)
   ================================================================= */

/* Affiche la fenêtre "À propos" puis la masque à sa fermeture */
void on_menuAbout_activate(GtkMenuItem * menuitem, gpointer user_data) {
    (void)menuitem;
    app_data * app = (app_data *)user_data;
    if (app == NULL || app->aboutDialog == NULL) return;
    gtk_dialog_run(GTK_DIALOG(app->aboutDialog));
    gtk_widget_hide(app->aboutDialog);
}

/* Charge un fichier dans le panneau gauche (estRef = 1) ou droit (estRef = 0) */
void charger_dans_panneau(app_data * app, int estRef) {
    if (app == NULL) return;

    gchar * filename = afficheChooserDialog(app->window);
    if (filename == NULL) return;

    char * chaine_brute = charger_fichier(filename);
    if (chaine_brute != NULL) {
        // Conversion UTF-8 si le fichier est encodé en ISO-8859-1 (ex. Windows)
        gchar * contenu = g_utf8_validate(chaine_brute, -1, NULL)
            ? g_strdup(chaine_brute)
            : g_convert(chaine_brute, -1, "UTF-8", "ISO-8859-1", NULL, NULL, NULL);
        free(chaine_brute);

        if (contenu != NULL) {
            // Si c'est le texte de référence, on le stocke dans refText
            // Sinon, on le stocke dans newText
            texte ** cibleTexte = estRef ? &app->refText : &app->newText;
            GtkTextView * vue   = estRef ? app->refTextView : app->textView;
            GtkLabel * label    = estRef ? app->refLabel : app->textLabel;

            liberer_texte(*cibleTexte);
            *cibleTexte = creation_texte();
            if (*cibleTexte != NULL) textToToken(app->htable, *cibleTexte, contenu);

            // Affichage du nom du fichier sans extension
            gchar * basename = g_path_get_basename(filename);
            char * dot = strrchr(basename, '.');
            if (dot != NULL) *dot = '\0';
            gtk_label_set_text(label, basename);
            g_free(basename);

            gtk_text_buffer_set_text(gtk_text_view_get_buffer(vue), contenu, -1);
            coloration(app);
            on_refScroll_value_changed(app->refVAdj, app);

            g_free(contenu);
        }
    }
    g_free(filename);
}

/* Callback : Ouvrir le texte de référence (panneau gauche) */
void on_menuRef_activate(GtkMenuItem * menuitem, gpointer user_data) {
    (void)menuitem;
    charger_dans_panneau((app_data *)user_data, 1);
}

/* Callback : Ouvrir le nouveau texte (panneau droit) */
void on_menuText_activate(GtkMenuItem * menuitem, gpointer user_data) {
    (void)menuitem;
    charger_dans_panneau((app_data *)user_data, 0);
}

/* Callback : Inverser les deux textes (gauche <-> droite) */
void on_menuSwap_activate(GtkMenuItem * menuitem, gpointer user_data) {
    (void)menuitem;
    app_data * app = (app_data *)user_data;
    if (app == NULL || app->refTextView == NULL || app->textView == NULL) return;

    // 1. Échange des structures texte
    texte * tmpText = app->refText;
    app->refText = app->newText;
    app->newText = tmpText;

    // 2. Échange des labels
    gchar * tmpLabel = g_strdup(gtk_label_get_text(app->refLabel));
    gtk_label_set_text(app->refLabel, gtk_label_get_text(app->textLabel));
    gtk_label_set_text(app->textLabel, tmpLabel);
    g_free(tmpLabel);

    // 3. Échange des contenus GTK
    GtkTextBuffer * bufRef  = gtk_text_view_get_buffer(app->refTextView);
    GtkTextBuffer * bufText = gtk_text_view_get_buffer(app->textView);
    GtkTextIter start, end;

    gtk_text_buffer_get_bounds(bufRef, &start, &end);
    gchar * contentRef = gtk_text_buffer_get_text(bufRef, &start, &end, FALSE);

    gtk_text_buffer_get_bounds(bufText, &start, &end);
    gchar * contentText = gtk_text_buffer_get_text(bufText, &start, &end, FALSE);

    gtk_text_buffer_set_text(bufRef, contentText, -1);
    gtk_text_buffer_set_text(bufText, contentRef, -1);

    g_free(contentRef);
    g_free(contentText);

    // 4. Recalcul de la coloration et du ré-alignement
    coloration(app);
    on_refScroll_value_changed(app->refVAdj, app);
}
