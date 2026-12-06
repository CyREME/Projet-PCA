# Options de compilation
CC = gcc

# Inclusions des jalons + fanions GTK3
GTK_CFLAGS = $(shell pkg-config --cflags gtk+-3.0)
GTK_LIBS   = $(shell pkg-config --libs gtk+-3.0)

CFLAGS  = -Wall -Wextra -Wpedantic -Wshadow -g \
          -IJalon-1 -IJalon-2 -IJalon-3 -IJalon-4 -IJalon-5 \
          $(GTK_CFLAGS)
LDFLAGS = -lm $(GTK_LIBS)

# Options de débogage mémoire
SANFLAGS = -fsanitize=address,undefined -fno-omit-frame-pointer

# Nom des exécutables
EXEC_J1   = test_list
EXEC_J2   = test_hash
EXEC_J3   = test_text
EXEC_J4   = test_plsc
EXEC_J5   = test_appdata
EXEC_MAIN = follow

# Objets requis pour l'application principale follow
OBJS_MAIN = Jalon-1/list.o \
            Jalon-2/strhash.o \
            Jalon-3/texte.o \
            Jalon-4/plsc.o \
            Jalon-5/appData.o \
            main.o

# Règle par défaut : compile tout
all: $(EXEC_MAIN)
tests: $(EXEC_J1) $(EXEC_J2) $(EXEC_J3) $(EXEC_J4) $(EXEC_J5)

# --- Exécutable principal FOLLOW ---
$(EXEC_MAIN): $(OBJS_MAIN)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# --- Exécutable Jalon 1 ---
$(EXEC_J1): Jalon-1/list.o Jalon-1/testList.o
	$(CC) $(CFLAGS) -o $@ $^

# --- Exécutable Jalon 2 ---
$(EXEC_J2): Jalon-1/list.o Jalon-2/strhash.o Jalon-2/testHash.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# --- Exécutable Jalon 3 ---
$(EXEC_J3): Jalon-1/list.o Jalon-2/strhash.o Jalon-3/texte.o Jalon-3/testTexte.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# --- Exécutable Jalon 4 ---
$(EXEC_J4): Jalon-1/list.o Jalon-2/strhash.o Jalon-3/texte.o Jalon-4/plsc.o Jalon-4/testPlsc.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# --- Exécutable Jalon 5 ---
$(EXEC_J5): Jalon-1/list.o Jalon-2/strhash.o Jalon-3/texte.o Jalon-4/plsc.o Jalon-5/appData.o Jalon-5/testAppData.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Règle spéciale de débogage
debug: CFLAGS += $(SANFLAGS)
debug: LDFLAGS += $(SANFLAGS)
debug: re

# Règle de compilation des fichiers .c en .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Recompilation complète
re: clean all

# Nettoyage des fichiers objets et des exécutables
clean:
	rm -f Jalon-1/*.o Jalon-2/*.o Jalon-3/*.o Jalon-4/*.o Jalon-5/*.o main.o \
	$(EXEC_J1) $(EXEC_J2) $(EXEC_J3) $(EXEC_J4) $(EXEC_J5) $(EXEC_MAIN) $(EXEC_MAIN).exe \
	$(EXEC_J1).exe $(EXEC_J2).exe $(EXEC_J3).exe $(EXEC_J4).exe $(EXEC_J5).exe

.PHONY: all tests clean debug re