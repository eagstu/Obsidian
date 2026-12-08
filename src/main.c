#include "obsidian.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    if (argc < 2) return obsidian_repl();
    if (strcmp(argv[1], "--version") == 0) {
        printf("Obsidian 0.1.0-beta\n");
        return 0;
    }
    if (strcmp(argv[1], "--repl") == 0) return obsidian_repl();
    if (strcmp(argv[1], "-e") == 0) {
        if (argc < 3) {
            fprintf(stderr, "uso: obsidian -e '<codigo>'\n");
            return 1;
        }
        return obsidian_run_string(argv[2]);
    }
    return obsidian_run_file(argv[1]);
}
