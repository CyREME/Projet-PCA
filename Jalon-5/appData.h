/* -------------------------------------------------------------------
   LACROIX & CELLIER
   -------------------------------------------------------------------
   Module IHM et intégration (Jalon 5) - Fichier d'en-tête
   -------------------------------------------------------------------
   04/12/26 SR creation
   -------------------------------------------------------------------
*/

#ifndef APPDATA_H
#define APPDATA_H

#include <gtk/gtk.h>
#include "../Jalon-4/plsc.h"


/* =================================================================
   1. STRUCTURES DE DONNÉES
   ================================================================= */

/* ---------------------------------------------------------
   Structure principale de l'application
   ---------------------------------------------------------
*/
typedef struct {
   // Widgets GTK
   GtkWidget * window;
   GtkWidget * aboutDialog;
   GtkTextView * refTextView;
   GtkTextView * textView;
   GtkLabel * refLabel;
   GtkLabel * textLabel;
   GtkAdjustment * refVAdj;
   GtkAdjustment * textVAdj;

   // Modèle de données
   table_hash * htable;
   texte * refText;
   texte * newText;

   // Alignement pour le défilement synchronisé (Séance de Noël)
   int * ancreRef;
   int * ancreNew;
   int nbAncres;
   gboolean enSynchronisation;
   guint idIdleAlignement;
} app_data;

/* ---------------------------------------------------------
   Position d'un jeton dans le texte affiché par GTK
   ---------------------------------------------------------
*/
typedef struct {
   int ligne;  // Numéro de ligne absolu (0 pour la première ligne)
   int car;    // Décalage en caractères UTF-8 dans le buffer GTK
} info_jeton;

/* ---------------------------------------------------------
   Plage d'indices de jetons appartenant à une même ligne
   ---------------------------------------------------------
*/
typedef struct {
   int debut;  // Indice du premier jeton de la ligne
   int fin;    // Indice juste après le dernier jeton de la ligne
   int nbMots; // Nombre de mots (type WORD) sur cette ligne
} plage_ligne;


/* =================================================================
   2. INITIALISATION ET LIBÉRATION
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
app_data * cree_data(GtkBuilder * builder);

/* -----------------------------------------------------------------
   Libère proprement toutes les ressources allouées par app_data
   -----------------------------------------------------------------
   app : structure de données de l'application
   -----------------------------------------------------------------
*/
void liberer_data(app_data * app);


/* =================================================================
   3. UTILITAIRES SUR LES JETONS ET LES DIALOGUES
   ================================================================= */

// Ouvre un sélecteur de fichiers GTK et renvoie le chemin choisi (ou NULL)
gchar * afficheChooserDialog(GtkWidget * parent);

// Libère une structure texte sans libérer individuellement les jetons
void liberer_texte_sans_jetons(texte * t);

// Libère le résultat texteC renvoyé par plsc() sans toucher aux espaces partagés
void liberer_texteC(texte * c);

// Compare deux jetons (retourne 1 s'ils sont égaux, 0 sinon)
int jetons_egaux(token * t1, token * t2);


/* =================================================================
   4. ANALYSE PAR LIGNES, ALIGNEMENT ET COLORATION
   ================================================================= */

// Calcule le numéro de ligne réel et l'offset UTF-8 de chaque jeton
info_jeton * calculer_infos_jetons(texte * t, char * str);

// Regroupe les jetons d'un texte par ligne logique (0 .. nbLignes-1)
plage_ligne * decouper_lignes(texte * t, info_jeton * infos, int * nbLignes);

// Vérifie si deux lignes non vides partagent au moins 60 % de mots communs
int lignes_similaires(texte * txtA, plage_ligne ligA, texte * txtB, plage_ligne ligB);

// Trouve les paires de lignes correspondantes par programmation dynamique
void calculer_ancres(app_data * app, plage_ligne * ligA, int nA, plage_ligne * ligB, int nB);

// Applique un tag de couleur sur un mot précis d'un GtkTextBuffer
void colorier_mot(GtkTextBuffer * buf, int carOffset, char * mot, const char * tag);

// Applique un tag de couleur sur tous les mots d'une plage de jetons
void colorier_plage(GtkTextBuffer * buf, info_jeton * infos, texte * t,
                    int deb, int fin, const char * tag);

// Colore un intervalle entre deux mots communs (orange 1-pour-1, surplus rouge/vert)
void colorier_intervalle(app_data * app,
                         GtkTextBuffer * bufRef, info_jeton * infRef, int iDeb, int iFin,
                         GtkTextBuffer * bufText, info_jeton * infText, int jDeb, int jFin);

// Compare une paire de lignes mot à mot via le PLSC
void colorier_paire_lignes(app_data * app,
                           GtkTextBuffer * bufRef, info_jeton * infRef, plage_ligne ligA,
                           GtkTextBuffer * bufText, info_jeton * infText, plage_ligne ligB);

// Colore un bloc de lignes entre deux ancres
void colorier_bloc(app_data * app,
                   GtkTextBuffer * bufRef, info_jeton * infRef, plage_ligne * ligA, int debA, int finA,
                   GtkTextBuffer * bufText, info_jeton * infText, plage_ligne * ligB, int debB, int finB);

// Uniformise la hauteur en pixels de chaque ligne des deux vues
void uniformiser_hauteurs_lignes(app_data * app);

// Rappel différé après mise en page GTK pour uniformiser les hauteurs
gboolean idle_uniformiser_hauteurs(gpointer user_data);

// Met à jour la coloration complète des deux vues et calcule les ancres
void coloration(app_data * app);


/* =================================================================
   5. DÉFILEMENT SYNCHRONISÉ ET CALLBACKS GTK
   ================================================================= */

// Ré-aligne la vue destination lorsqu'on fait défiler la vue source
void synchroniser_defilement(app_data * app,
                             GtkTextView * srcView, GtkAdjustment * srcAdj,
                             GtkTextView * dstView, GtkAdjustment * dstAdj,
                             int * srcAncres, int * dstAncres);

// Charge un fichier dans le panneau gauche (estRef = 1) ou droit (estRef = 0)
void charger_dans_panneau(app_data * app, int estRef);

// Affiche la fenêtre "À propos" puis la masque à sa fermeture
void on_menuAbout_activate(GtkMenuItem * menuitem, gpointer user_data);

// Ouvre un fichier dans le panneau de référence (gauche)
void on_menuRef_activate(GtkMenuItem * menuitem, gpointer user_data);

// Ouvre un fichier dans le panneau du nouveau texte (droite)
void on_menuText_activate(GtkMenuItem * menuitem, gpointer user_data);

// Inverse les deux textes affichés (gauche <-> droite)
void on_menuSwap_activate(GtkMenuItem * menuitem, gpointer user_data);

// Ré-aligne le texte droit lors du défilement du texte gauche
void on_refScroll_value_changed(GtkAdjustment * adj, gpointer user_data);

// Ré-aligne le texte gauche lors du défilement du texte droit
void on_textScroll_value_changed(GtkAdjustment * adj, gpointer user_data);

#endif
