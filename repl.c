#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "repl.h"
#include "tracer.h"
#include "parser.h"

static void print_help(void) {
    printf("commands:\n");
    printf("  int x              declare int\n");
    printf("  int x = 5          declare and assign\n");
    printf("  int* p             declare pointer\n");
    printf("  p = &x             point p at x\n");
    printf("  p = malloc(n)      heap allocate n bytes\n");
    printf("  free(p)            free heap pointer\n");
    printf("  *p = 10            write through pointer\n");
    printf("  deref p            read through pointer\n");
    printf("  p += n             pointer arithmetic\n");
    printf("  mem                show all variables\n");
    printf("  reset              clear all state\n");
    printf("  help               show this\n");
    printf("  quit               exit\n\n");
}

void run_repl(void) {
    State s;
    state_init(&s);
    print_help();

    char line[256];
    while (1) {
        printf("ptrace> ");
        fflush(stdout);

        if (!fgets(line, sizeof(line), stdin)) break;

        line[strcspn(line, "\n")] = '\0';

        if (strcmp(line, "quit") == 0 || strcmp(line, "exit") == 0) break;
        if (strcmp(line, "help") == 0) { print_help(); continue; }
        if (strcmp(line, "mem")  == 0) { print_state(&s); continue; }
        if (strcmp(line, "reset") == 0) { state_init(&s); printf("  state cleared\n"); continue; }
        if (line[0] == '\0') continue;

        execute(&s, line);
    }
}

void run_file(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) {
        printf("error: could not open '%s'\n", path);
        return;
    }

    State s;
    state_init(&s);

    char line[256];
    int  lineno = 0;
    while (fgets(line, sizeof(line), f)) {
        lineno++;
        line[strcspn(line, "\n")] = '\0';

        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\0' || *p == '/') continue;

        printf("[%d] %s\n", lineno, line);
        execute(&s, line);
    }

    printf("\n--- final memory state ---\n");
    print_state(&s);
    fclose(f);
}
