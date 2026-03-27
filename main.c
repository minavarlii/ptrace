#include <stdio.h>
#include <string.h>
#include "tracer.h"
#include "repl.h"
#include "parser.h"

int main(int argc, char *argv[]) {
    if (argc == 2) {
        run_file(argv[1]);
    } else {
        printf("ptrace — pointer tracer\n");
        printf("type 'help' for commands\n\n");
        run_repl();
    }
    return 0;
}
