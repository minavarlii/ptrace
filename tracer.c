#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "tracer.h"

void state_init(State *s) {
    memset(s, 0, sizeof(State));
    s->heap_base       = 0x1000;
    s->next_stack_addr = 0x7fff0000;
    s->next_heap_addr  = s->heap_base;
}

Var *find_var(State *s, const char *name) {
    for (int i = 0; i < s->count; i++) {
        if (strcmp(s->vars[i].name, name) == 0)
            return &s->vars[i];
    }
    return NULL;
}

Var *new_var(State *s, const char *name, VarType type) {
    if (s->count >= MAX_VARS) {
        printf("error: too many variables\n");
        return NULL;
    }
    Var *v = &s->vars[s->count++];
    memset(v, 0, sizeof(Var));
    strncpy(v->name, name, MAX_NAME - 1);
    v->type    = type;
    v->addr    = s->next_stack_addr;
    s->next_stack_addr -= 8;
    return v;
}

void print_var(Var *v) {
    if (v->type == TYPE_INT) {
        printf("  %-12s  int     addr=0x%08x  value=%d\n",
               v->name, v->addr, v->value);
    } else {
        if (v->points_to == NULL_ADDR) {
            printf("  %-12s  ptr     addr=0x%08x  -> NULL\n",
                   v->name, v->addr);
        } else if (v->points_to == FREED_ADDR) {
            printf("  %-12s  ptr     addr=0x%08x  -> 0xDEADDEAD  [DANGLING]\n",
                   v->name, v->addr);
        } else {
            printf("  %-12s  ptr     addr=0x%08x  -> 0x%08x\n",
                   v->name, v->addr, v->points_to);
        }
    }
}

void print_state(State *s) {
    if (s->count == 0) {
        printf("  (no variables)\n");
        return;
    }
    printf("  %-12s  %-6s  %-20s  %s\n", "name", "type", "address", "value / points to");
    printf("  %s\n", "-------------------------------------------------------");
    for (int i = 0; i < s->count; i++)
        print_var(&s->vars[i]);
}
