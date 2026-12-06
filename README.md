# Projet PCA — Follow (Comparateur de textes)

**Auteurs :** Léo LACROIX & Emeric CELLIER  
**Objectif :** Application graphique GTK3 permettant de comparer deux fichiers texte côte à côte, de surligner les différences mot par mot (inchangé, modifié, supprimé, ajouté) grâce à l'algorithme de la Plus Longue Sous-séquence Commune (**PLSC**), et de ré-aligner dynamiquement l'affichage lors du défilement (**Séance de Noël**).

---

## Environnement, compilation et exécution

### Sous Windows (environnement utilisé pour le développement)
Le projet a été développé, compilé et testé sur **Windows** avec **MSYS2** dans le terminal **UCRT64** (qui fournit la chaîne de compilation `gcc`, `make`, `pkg-config` ainsi que les bibliothèques `gtk+-3.0`).

Depuis un terminal **MSYS2 UCRT64** placé à la racine du projet :

```bash
# Recompiler proprement et lancer l'application
make clean all && clear && ./follow.exe

# Compiler les exécutables de tests unitaires (Jalons 1 à 4)
make tests
```

### Sous Linux (salles UBO / GTK3 natif)
Le code C et le `Makefile` sont portables et compilent également directement sous Linux (avec `gtk+-3.0` installé) :

```bash
make clean all && ./follow
```

---

## Vue d'ensemble des évolutions entre l'ancienne et la nouvelle version

Deux sauvegardes locales (`Sauvegarde_Jalons/` et `Sauvegarde_Avant_Noel/`) ont été réalisées par sécurité avant les modifications *(à retirer avant de créer l'archive finale)*.

| Jalon | Fichiers concernés | Évolution principale |
| :---: | :--- | :--- |
| **Jalon 1** | `Jalon-1/list.h`, `list.c` | Qualification `const` sur les accesseurs en lecture seule (`list_get_data`, `list_next`). |
| **Jalon 2** | `Jalon-2/strhash.h`, `strhash.c` | Encapsulation de `calculCle` en `static`, passage en `unsigned int` et parcours sans `strlen` répété. |
| **Jalon 3** | `Jalon-3/texte.c` (`texte.h` intact) | Conservation de `char space[4]` et des tampons `512` ; initialisation via `calloc` + gestion de `'\r'`. |
| **Jalon 4** | *(inchangé)* | `Jalon-4/plsc.c` et `plsc.h` conservés dans leur version d'origine (`int M[m + 1][n + 1]`). |
| **Jalon 5 + IHM + Noël** | `follow.glade`, `Jalon-5/appData.h`, `appData.c`, `main.c` | Refonte lisible et commentée de l'alignement/coloration, alignement vertical à **0 px** (monospace + égalisation des lignes vides), barres de défilement visibles, nettoyage mémoire et **ré-alignement dynamique au défilement (Séance de Noël)**. |

---

## Détail des changements par jalon et justifications techniques

### Jalon 1 — Module Liste (`Jalon-1/list.h`, `Jalon-1/list.c`)

#### Changements
- Passage des paramètres de `list_get_data` et `list_next` en pointeurs constants :
  - `void * list_get_data(const s_node * node);`
  - `s_node * list_next(const s_node * head);`
- Renvoi explicite de `NULL` lorsque le nœud reçu est `NULL` (au lieu de retourner `node` / `head`).

#### Pourquoi ce changement est pertinent
- **Contrat de lecture seule vérifié à la compilation :** ces deux fonctions ne font que consulter un nœud sans jamais le modifier. Qualifier leur paramètre en `const` empêche toute modification accidentelle du nœud à l'intérieur de la fonction.
- **Compatibilité accrue :** en C, une fonction qui attend un `const s_node *` accepte sans avertissement aussi bien un `s_node *` modifiable qu'un pointeur `const` détenu par un module appelant (l'inverse génère un avertissement `-Wdiscarded-qualifiers`). C'est également pour cette raison que le cahier des charges prévoit ce `const` dans l'interface publique.
- **Propreté du retour :** retourner explicitement `NULL` au lieu du pointeur `const` évite de perdre le qualificateur `const` lors du retour.

---

### Jalon 2 — Table de hachage (`Jalon-2/strhash.h`, `Jalon-2/strhash.c`)

#### Changements
1. `calculCle()` est passée en `static int calculCle(table_hash * tab, char * mot)` dans `strhash.c` et retirée de `strhash.h`.
2. Dans `calculCle()`, l'accumulateur passe de `int` à `unsigned int`, la boucle teste `mot[i] != '\0'` au lieu de `i < strlen(mot)`, et le modulo est effectué en non signé (`cle % (unsigned int)tab->size`).

#### Pourquoi ces changements sont pertinents
1. **Encapsulation et modularité (`static`) :** la façon dont une chaîne est transformée en indice de tableau est un détail purement interne au module `strhash`. Masquer `calculCle` à l'extérieur empêche un autre fichier d'en dépendre, évite les conflits de noms à l'édition de liens et garantit que toute interaction avec la table passe par ses fonctions publiques (`tableAppendWord`, `tableGetWord`, `tableDeleteWord`), conformément au principe d'encapsulation attendu dans le module.
2. **Sécurité sur les mots longs (`unsigned int`) :** l'algorithme multiplie `cle` par 2 à chaque caractère (`cle = cle * 2 + code ASCII`). Avec un `int` signé, tout mot dépassant une vingtaine de caractères fait déborder le bit de signe (comportement indéfini en C) et produit une clé **négative**, entraînant un accès hors bornes `tab->adresses[cle]` (plantage mémoire). En `unsigned int`, la formule donne exactement le même résultat sur les mots courts tout en garantissant une valeur toujours comprise dans `[0, tab->size - 1]`.
3. **Efficacité algorithmique :** tester `mot[i] != '\0'` évite de recalculer `strlen(mot)` à chaque itération de la boucle, passant d'un coût quadratique $O(n^2)$ à un coût linéaire $O(n)$ sur la longueur du mot.

---

### Jalon 3 — Chargement et découpage en jetons (`Jalon-3/texte.h`, `Jalon-3/texte.c`)

#### Ce qui est conservé
- La structure `token` dans `texte.h` conserve exactement **`char space[4];`**.
- `textToToken()` conserve les tampons fixes `tempWord[512]` et `tempSpaces[512]`.

#### Changements dans `Jalon-3/texte.c`
1. Dans `creation_token()`, remplacement de `malloc(sizeof(token))` par `calloc(1, sizeof(token))`.
2. Prise en compte de `'\r'` (retour chariot) parmi les délimiteurs dans `textToToken()`.

#### Pourquoi ces changements sont pertinents (et réflexion sur `space[4]` vs `space[5]`)
- **Le problème de `char space[4]` sans octet nul :** une zone blanche courte (`SHORT_SPACE`) peut contenir jusqu'à **4 délimiteurs** (par exemple `" \n\n\t"` dans `testTexte.c`). Dans un tableau de 4 octets, il n'y a alors plus de place pour le `'\0'` final. Avec `malloc`, les octets suivants de l'union `data` (qui mesure 8 octets sur architecture 64 bits à cause de `char *word`) contenaient des données aléatoires, faisant échouer toute lecture de chaîne (`strcmp` dans `testTexte.c`).
- **Pourquoi `calloc` + `strncmp(..., 4)` plutôt que `char space[5]` :**
  - Passer à `char space[5]` aurait été une piste possible pour toujours stocker un `'\0'` après 4 délimiteurs, mais cela modifie la définition exacte de `struct token` attendue pour le module.
  - Utiliser `calloc(1, sizeof(token))` (qui initialise toute la structure à zéro) combiné à `strncmp(t1->data.space, t2->data.space, 4)` côté Jalon 5 élimine totalement les lectures de mémoire non initialisée et rend `test_text` fiable tout en gardant la structure `char space[4]` intacte.
- **Portabilité Windows / Linux (`'\r'`) :** les fichiers texte Windows terminent leurs lignes par `\r\n` (`CRLF`). Si un tel fichier est ouvert sous Linux (où `fopen(..., "r")` ne retire pas `'\r'`), le caractère `'\r'` resterait collé au dernier mot de chaque ligne et empêcherait sa correspondance avec le même mot issu d'un fichier Unix (`LF`). Reconnaître `'\r'` comme délimiteur assure le même découpage sur les deux systèmes.

---

### Jalon 4 — Alignement PLSC (`Jalon-4/plsc.c`, `Jalon-4/plsc.h`)

- **Conservé tel quel :** la matrice `int M[m + 1][n + 1]` et le chaînage arrière d'origine sont intacts et passent `test_plsc`. Comme le Jalon 5 appelle désormais `plsc()` paire de lignes par paire de lignes, la taille de chaque matrice reste très faible et sûre sur la pile.

---

### Jalon 5, IHM et Séance de Noël (`follow.glade`, `Jalon-5/appData.h`, `Jalon-5/appData.c`, `main.c`)

#### 1. Interface graphique (`follow.glade`)
- **Deux ajustements verticaux distincts (`adjustment1` et `adjustment2`) et barres visibles (`vscrollbar-policy="automatic"`) :** auparavant, les deux `GtkScrolledWindow` partageaient un unique `adjustment1` avec des barres cachées (`external`). Cela empêchait de scroller sans molette, bloquait parfois le bas du fichier le plus long à cause du conflit entre deux hauteurs différentes, et rendait impossible le décalage indépendant nécessaire au ré-alignement de la Séance de Noël.
- **Défilement horizontal volontaire (sans retour à la ligne automatique) :** garder une barre horizontale sur les lignes longues est préférable au *word-wrap* : si une longue ligne était découpée visuellement en 3 ou 4 lignes d'un seul côté, toutes les lignes en face seraient immédiatement décalées.
- **Finitions IHM :** titre de fenêtre `Follow`, icônes GTK valides (`document-open`, `view-refresh`, `accessories-text-editor`), correction de la faute de frappe dans *À propos* et libellés initiaux explicites.

#### 2. Alignement vertical à 0 pixel d'écart (`gtk_text_view_set_monospace` + `uniformiser_hauteurs_lignes`)
- **Constat :** sur deux fichiers dont l'un contient de nombreuses lignes vides (ex. *Présentation E5* face à *Hier_Encore_2*), un décalage vertical progressif apparaissait au fil des lignes.
- **Cause réelle mesurée :** dans GTK3/Pango, même avec une police monospace, une ligne vide mesure `17 px` de haut contre `18 px` pour une ligne contenant du texte. Après 19 lignes vides, cet écart de `1 px` par ligne s'accumule jusqu'à `19 px` (soit une ligne entière de décalage).
- **Solution :**
  1. Activation de la police à chasse fixe (`gtk_text_view_set_monospace(TRUE)`) sur les deux vues pour une lecture homogène caractère par caractère.
  2. Ajout de `uniformiser_hauteurs_lignes()`, déclenchée en rappel différé (`g_idle_add_full` en priorité basse, juste après que GTK/Pango a calculé les vraies hauteurs) : elle mesure la hauteur maximale réelle d'une ligne (`hMax`) et applique un tag `pixels-below-lines` sur les lignes plus fines (notamment les lignes vides). L'écart vertical mesuré entre gauche et droite est désormais strictement égal à **0 px**.

#### 3. Alignement par ancres de lignes et coloration (`coloration`)
- **Correction des défauts de l'ancienne version :**
  - Nettoyage des tags corrigé : l'ancienne version appelait `gtk_text_buffer_remove_all_tags(bufRef, ...)` avec les itérateurs déjà écrasés par `bufText`.
  - Libération mémoire corrigée (`liberer_texteC`) : les jetons alloués par `plsc()` sont libérés sans toucher aux jetons d'espacement partagés avec `newText`, et `liberer_data()` libère proprement `AppData`, la table de hachage et les textes à la fermeture dans `main.c`.
  - Comptage exact des lignes (`calculer_infos_jetons`) : le numéro de ligne absolu et l'offset en caractères UTF-8 sont calculés en un seul parcours du buffer brut (en comptant les vrais `'\n'`), ce qui gère correctement les lignes vides multiples et les jetons `SPACE`.
- **Principe d'alignement en deux niveaux :**
  1. **Niveau lignes (`calculer_ancres_lignes`) :** un PLSC sur les lignes repère les paires de lignes correspondantes (identiques ou partageant au moins 60 % de mots communs).
  2. **Niveau mots (`colorier_paire_lignes`) :** pour chaque paire de lignes alignées, le PLSC du Jalon 4 est exécuté mot à mot (blanc = identique, orange = remplacé 1 pour 1, rouge = supprimé, vert = ajouté). Les lignes excédentaires sans vis-à-vis (fin de fichier plus longue ou paragraphe inséré/supprimé au milieu) sont intégralement rouges à gauche ou vertes à droite.

#### 4. Ré-alignement dynamique au défilement — Séance de Noël (`synchroniser_defilement`)
- Les deux barres de défilement verticales sont connectées aux callbacks `on_refScroll_value_changed` et `on_textScroll_value_changed`.
- Lorsque l'utilisateur fait défiler l'un des deux textes (molette, barre de défilement ou sélection), l'application identifie la ligne affichée en haut de la vue déplacée, calcule la ligne correspondante dans l'autre vue à l'aide des ancres d'alignement (`convertir_position_ligne`), puis repositionne automatiquement l'autre vue au pixel près. Un verrou booléen (`enSynchronisation`) empêche toute boucle infinie entre les deux callbacks.
- Sur deux fichiers sans lignes communes, la correspondance reste 1 pour 1 jusqu'à la fin du fichier le plus court tout en laissant défiler le plus long jusqu'en bas ; sur deux versions d'un même texte avec un paragraphe ajouté ou supprimé au milieu, le défilement saute ou compense le bloc décalé pour garder les passages correspondants face à face.

#### 5. Lisibilité et homogénéité du code (Jalon 5)
- `appData.h`, `appData.c` et `main.c` ont été restructurés dans le même style que le Jalon 1 (en-têtes `LACROIX & CELLIER`, sections numérotées, blocs de commentaires détaillant rôle, paramètres et retour de chaque fonction).

---

## État des tests

Compilation stricte avec `-Wall -Wextra -Wpedantic -Wshadow -g` : **0 avertissement**.

- `test_list` (Jalon 1) : **OK**
- `test_hash` (Jalon 2) : **OK**
- `test_text` (Jalon 3) : **OK**
- `test_plsc` (Jalon 4) : **OK**
- `follow.exe` (Jalon 5 + IHM + Séance de Noël) :
  - *Présentation E5* vs *Hier_Encore_2* : **0 px d'écart vertical** de la ligne 0 à la ligne 47, lignes excédentaires intégralement en rouge.
  - *Hier_Encore* vs *Hier_Encore_2* : coloration exacte des mots modifiés, insérés et supprimés.
  - *Séance de Noël* (test avec +20 lignes insérées en ligne 15) : bloc inséré intégralement vert, suite inchangée en blanc, défilement gauche L15 → ré-alignement automatique droite L35, et défilement droite L40 → ré-alignement automatique gauche L20.
