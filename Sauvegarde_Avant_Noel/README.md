# Projet PCA — Follow (Comparateur de textes)

**Auteurs :** Léo LACROIX & Emeric CELLIER  
**Objectif :** Application GTK3 permettant de comparer deux fichiers texte et de mettre en évidence les mots identiques, modifiés, supprimés et ajoutés à l'aide de l'algorithme de la Plus Longue Sous-séquence Commune (PLSC).

---

## Compilation et exécution

Sous **MSYS2 UCRT64** (ou Linux avec `gtk+-3.0` installé) :

```bash
# Compiler et lancer l'application
make clean all && clear && ./follow.exe

# Compiler les tests unitaires des jalons 1 à 4
make tests
```

---

## Synthèse des différences entre l'ancienne et la nouvelle version

Toutes les structures de données et méthodes imposées par les sujets PDF sont strictement conservées (`char space[4]`, tampons de 512 octets dans le Jalon 3, matrice `int M[m + 1][n + 1]` dans le Jalon 4). Une copie de sauvegarde existe dans `Sauvegarde_Jalons/` (à supprimer avant le rendu final).

| Jalon | Fichiers modifiés | Résumé des changements |
| :---: | :--- | :--- |
| **Jalon 1** | `Jalon-1/list.h`, `Jalon-1/list.c` | Ajout de `const` sur `list_get_data` et `list_next` pour respecter exactement les prototypes du PDF (p. 4). |
| **Jalon 2** | `Jalon-2/strhash.h`, `Jalon-2/strhash.c` | Passage de `calculCle` en fonction privée (`static`) comme demandé par le PDF (p. 5), et calcul en `unsigned int` pour éviter les clés négatives sur les mots longs. |
| **Jalon 3** | `Jalon-3/texte.c` (`texte.h` inchangé) | Structure `token` (`char space[4]`) et tampons `512` octets **identiques à l'original** ; `calloc(1, sizeof(token))` dans `creation_token` (corrige `test_text`) + reconnaissance de `'\r'`. |
| **Jalon 4** | *(aucun)* | `Jalon-4/plsc.c` et `Jalon-4/plsc.h` **identiques à l'ancienne version** (matrice `int M[m + 1][n + 1]`). |
| **Jalon 5** | `Jalon-5/appData.c` | Refonte de `coloration()` en comparaison ligne par ligne basée sur les numéros de ligne absolus, `strncmp(..., 4)` pour `space[4]`, correction du bug GTK de nettoyage des tags et de la fuite mémoire sur `texteC`. |

---

## Détail des changements par jalon (et pourquoi)

### Jalon 1 — Module Liste (`Jalon-1/list.h`, `Jalon-1/list.c`)
- **Changement :**
  - `void * list_get_data(const s_node * node);` (ajout de `const`, retour `NULL` si `node == NULL`)
  - `s_node * list_next(const s_node * head);` (ajout de `const`, retour `NULL` si `head == NULL`)
- **Pourquoi :** Mettre les signatures en conformité exacte avec l'interface publique imposée sur le PDF des séances 1 et 2 (p. 4).

---

### Jalon 2 — Table de hachage (`Jalon-2/strhash.h`, `Jalon-2/strhash.c`)
- **Changements :**
  1. `calculCle` devient `static int calculCle(table_hash * tab, char * mot)` dans `strhash.c` et son prototype public est retiré de `strhash.h`.
  2. Dans `calculCle`, utilisation de `unsigned int cle = 0;` avec boucle `mot[i] != '\0'` et retour `(int)(cle % (unsigned int)tab->size)`.
- **Pourquoi :**
  1. Le PDF des séances 3 et 4 (p. 5) précise explicitement : *« Le calcul de la clef de hachage est implanté dans une fonction privée du module »*.
  2. En gardant exactement l'algorithme du sujet (`clef = clef * 2 + code ASCII`), le passage en `unsigned int` évite un dépassement signé (clé négative → plantage hors bornes dans `tab->adresses[cle]`) sur les mots de plus d'une vingtaine de caractères.

---

### Jalon 3 — Chargement et analyse des textes (`Jalon-3/texte.h`, `Jalon-3/texte.c`)
- **Ce qui reste identique à l'ancienne version :**
  - `Jalon-3/texte.h` est **strictement conforme** à la structure `token` imposée par le PDF de la séance 5 (p. 6), avec `char space[4];`.
  - `textToToken()` conserve les tampons fixes `tempWord[512]` et `tempSpaces[512]`.
- **Changements dans `Jalon-3/texte.c` :**
  1. Dans `creation_token()`, remplacement de `malloc(sizeof(token))` par `calloc(1, sizeof(token))`.
  2. Ajout de `'\r'` parmi les délimiteurs dans `textToToken()`.
- **Pourquoi :**
  1. Un jeton `SHORT_SPACE` d'exactement 4 caractères (ex. `" \n\n\t"` dans `testTexte.c`) remplit entièrement `space[4]`. Avec `malloc`, les octets restants de l'union `data` contenaient des valeurs aléatoires, faisant échouer `test_text` ligne 75. `calloc` initialise toute la structure à `0` tout en conservant exactement `char space[4]`.
  2. Reconnaître `'\r'` évite qu'un retour chariot Windows (`\r\n`) reste collé à la fin d'un mot lors d'une exécution sous Linux.

---

### Jalon 4 — Alignement PLSC (`Jalon-4/plsc.c`, `Jalon-4/plsc.h`)
- **Aucun changement :** version d'origine conservée telle quelle (`int M[m + 1][n + 1];`, chaînage arrière avec `WORD`, `ERASE`, `INSERT`, `REPLACE`, `SPACE`, `SHORT_SPACE`).

---

### Jalon 5 — Interface et coloration (`Jalon-5/appData.c`)

#### Problèmes de l'ancienne version
1. **Désynchronisation des lignes :** un PLSC global reliait des mots communs situés sur des lignes différentes, et le parcours « sous-ligne par sous-ligne » via `strchr(tk->data.space, '\n')` ignorait les sauts de ligne multiples regroupés dans un même `SHORT_SPACE` ainsi que les jetons `SPACE`. Résultat : décalages et faux surlignages orange.
2. **Excédents de longueur :** les lignes en trop à gauche ou à droite pouvaient être mélangées à des remplacements au lieu d'être intégralement en rouge (gauche) ou en vert (droite).
3. **Bug GTK de nettoyage des tags :** `gtk_text_buffer_remove_all_tags(bufRef, &b_start, &b_end)` utilisait les itérateurs déjà écrasés par `gtk_text_buffer_get_bounds(bufText, ...)`.
4. **Fuite mémoire sur `texteC` :** `liberer_texte_sans_jetons(texteC)` ne libérait pas les jetons alloués par `plsc()`.
5. **Comparaison de `SHORT_SPACE` :** `jetons_egaux()` utilisait `strcmp` au lieu de `strncmp(..., 4)` sur `char space[4]`.

#### Fonctionnement de la nouvelle version
1. **Nettoyage corrigé des tags :** chaque `GtkTextBuffer` est nettoyé immédiatement avec ses propres itérateurs.
2. **Calcul exact des lignes et offsets UTF-8 (`calcul_infos`) :** un parcours linéaire du texte brut compte les vrais `'\n'` (lignes vides et `SPACE` compris) et calcule l'offset caractère UTF-8 de chaque jeton.
3. **Coloration strictement alignée ligne par ligne (`colorier_ligne`) :**
   - Chaque ligne `L` de gauche est comparée à la ligne `L` de droite, de `0` jusqu'à la longueur maximale des deux fichiers.
   - Si une ligne n'a aucun mot en face (ligne vide ou dépassement de longueur), tous ses mots sont colorés en **rouge** (gauche) ou en **vert** (droite).
   - Si les deux lignes contiennent des mots, `plsc()` (Jalon 4) est exécuté sur cette paire de lignes : mots communs en **blanc**, remplacements 1-pour-1 en **orange**, surplus en **rouge** / **vert**. Un garde-fou (`nbRef * nbNew > 120 000`) protège la pile contre un débordement du VLA sur une ligne exceptionnellement longue.
4. **Compatibilité `space[4]` et libération mémoire :** `strncmp(t1->data.space, t2->data.space, 4)` dans `jetons_egaux()` et libération propre des jetons de `texteC` via `liberer_texteC()`.

---

## Vérification de conformité aux PDFs et tests

| Séance / PDF | Statut | Tests |
| :--- | :---: | :--- |
| **Séances 1–2 (p. 4)** — Module Liste (`Jalon-1`) | Conforme | `test_list` OK |
| **Séances 3–4 (p. 5)** — Table de hachage (`Jalon-2`) | Conforme | `test_hash` OK |
| **Séance 5 (p. 6)** — Chargement & jetons (`Jalon-3`) | Conforme (`char space[4]`) | `test_text` OK |
| **Séances 6–7 (p. 7)** — PLSC (`Jalon-4`) | Conforme (`int M[m+1][n+1]`) | `test_plsc` OK |
| **Séances 7–8 (p. 8–9)** — IHM Glade (`follow.glade`) | Conforme (voir points de finition) | Compilation OK (0 warning) |
| **Séances 8–10 (p. 10)** — Intégration (`main.c`, `Jalon-5`) | Conforme | `follow.exe` OK |
| **Séance de Noël (p. 10)** — Défilement ré-aligné *(facultatif)* | À faire plus tard | — |
