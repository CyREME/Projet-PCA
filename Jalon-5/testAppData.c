/* -------------------------------------------------------------------
   LACROIX & CELLIER
   -------------------------------------------------------------------
   Test unitaire du module IHM et intégration (Jalon 5)
   -------------------------------------------------------------------
   06/12/26 SR creation
   -------------------------------------------------------------------
*/

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "appData.h"

int main(void) {
    /* =================================================================
       SECTION 1. INITIALISATION ET PROTECTION NULL
       ================================================================= */

    // 1.1 : Création et libération sur NULL
    assert(cree_data(NULL) == NULL);
    liberer_data(NULL);

    // 1.2 : Callbacks protégés contre NULL
    on_menuAbout_activate(NULL, NULL);
    on_menuSwap_activate(NULL, NULL);
    on_refScroll_value_changed(NULL, NULL);
    on_textScroll_value_changed(NULL, NULL);


    /* =================================================================
       SECTION 2. INITIALISATION AVEC GTK ET FOLLOW.GLADE
       ================================================================= */

    if (gtk_init_check(NULL, NULL)) {
        // 2.1 : Chargement de follow.glade
        GtkBuilder * builder = gtk_builder_new_from_file("follow.glade");
        assert(builder != NULL);

        // 2.2 : Création de app_data et vérification des widgets et du modèle
        app_data * app = cree_data(builder);
        assert(app != NULL);
        assert(app->window != NULL);
        assert(app->aboutDialog != NULL);
        assert(app->refTextView != NULL);
        assert(app->textView != NULL);
        assert(app->refLabel != NULL);
        assert(app->textLabel != NULL);
        assert(app->htable != NULL);
        assert(app->refText != NULL);
        assert(app->newText != NULL);

        // 2.3 : Nettoyage
        g_object_unref(builder);
        liberer_data(app);
    }

    return 0;
}
