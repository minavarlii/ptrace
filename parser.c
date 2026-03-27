#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "tracer.h"

static void cmd_int(State *s, const char *line) {
    char name[MAX_NAME];
    int  val = 0;
    int  has_val = 0;

    if (sscanf(line, "int %31s = %d", name, &val) == 2) has_val = 1;
    else if (sscanf(line, "int %31s", name) != 1) {
        printf("error: bad int declaration\n");
        return;
    }

    if (find_var(s, name)) {
        printf("error: '%s' already declared\n", name);
        return;
    }

    Var *v = new_var(s, name, TYPE_INT);
    if (!v) return;
    v->value = has_val ? val : 0;
    printf("  declared int %s = %d  (addr 0x%08x)\n", name, v->value, v->addr);
}

static void cmd_ptr(State *s, const char *line) {
    char name[MAX_NAME];
    if (sscanf(line, "int* %31s", name) != 1 &&
        sscanf(line, "int *%31s", name) != 1) {
        printf("error: bad pointer declaration\n");
        return;
    }

    if (find_var(s, name)) {
        printf("error: '%s' already declared\n", name);
        return;
    }

    Var *v = new_var(s, name, TYPE_PTR);
    if (!v) return;
    v->points_to = NULL_ADDR;
    printf("  declared int* %s = NULL  (addr 0x%08x)\n", name, v->addr);
}

static void cmd_assign(State *s, const char *line) {
    char lhs[MAX_NAME], rhs[MAX_NAME];

    if (sscanf(line, "%31s = &%31s", lhs, rhs) == 2) {
        Var *ptr    = find_var(s, lhs);
        Var *target = find_var(s, rhs);
        if (!ptr)    { printf("error: '%s' not declared\n", lhs); return; }
        if (!target) { printf("error: '%s' not declared\n", rhs); return; }
        if (ptr->type != TYPE_PTR) { printf("error: '%s' is not a pointer\n", lhs); return; }
        ptr->points_to = target->addr;
        printf("  %s now points to %s  (0x%08x)\n", lhs, rhs, target->addr);
        return;
    }

    if (sscanf(line, "*%31s = %31s", lhs, rhs) == 2) {
        Var *ptr = find_var(s, lhs);
        if (!ptr)                         { printf("error: '%s' not declared\n", lhs); return; }
        if (ptr->type != TYPE_PTR)        { printf("error: '%s' is not a pointer\n", lhs); return; }
        if (ptr->points_to == NULL_ADDR)  { printf("error: null dereference on '%s'\n", lhs); return; }
        if (ptr->points_to == FREED_ADDR) { printf("error: dangling pointer dereference on '%s'\n", lhs); return; }

        int val;
        Var *src = find_var(s, rhs);
        if (src) val = src->value;
        else if (sscanf(rhs, "%d", &val) != 1) { printf("error: bad rhs '%s'\n", rhs); return; }

        Var *target = NULL;
        for (int i = 0; i < s->count; i++) {
            if (s->vars[i].addr == ptr->points_to) { target = &s->vars[i]; break; }
        }
        if (!target) { printf("error: pointer points to unknown address\n"); return; }
        target->value = val;
        printf("  *%s = %d  (wrote to %s)\n", lhs, val, target->name);
        return;
    }

    char rhs_full[64];
    if (sscanf(line, "%31s = %63[^\n]", lhs, rhs_full) == 2) {
        Var *v = find_var(s, lhs);
        if (!v) { printf("error: '%s' not declared\n", lhs); return; }

        int val;
        Var *src = find_var(s, rhs_full);
        if (src && v->type == TYPE_INT) {
            v->value = src->value;
            printf("  %s = %d  (copied from %s)\n", lhs, v->value, rhs_full);
        } else if (sscanf(rhs_full, "%d", &val) == 1 && v->type == TYPE_INT) {
            v->value = val;
            printf("  %s = %d\n", lhs, val);
        } else if (strcmp(rhs_full, "NULL") == 0 && v->type == TYPE_PTR) {
            v->points_to = NULL_ADDR;
            printf("  %s = NULL\n", lhs);
        } else {
            printf("error: bad assignment\n");
        }
    }
}

static void cmd_malloc(State *s, const char *line) {
    char name[MAX_NAME];
    int  n;
    if (sscanf(line, "%31s = malloc(%d)", name, &n) != 2) {
        printf("error: usage: <ptr> = malloc(<n>)\n");
        return;
    }

    Var *ptr = find_var(s, name);
    if (!ptr)                  { printf("error: '%s' not declared\n", name); return; }
    if (ptr->type != TYPE_PTR) { printf("error: '%s' is not a pointer\n", name); return; }

    if (s->next_heap_addr - s->heap_base + n > HEAP_SIZE) {
        printf("error: out of heap space\n");
        return;
    }

    ptr->points_to    = s->next_heap_addr;
    ptr->on_heap      = 1;
    ptr->heap_size    = n;
    s->next_heap_addr += n;
    printf("  malloc(%d) -> 0x%08x  assigned to %s\n", n, ptr->points_to, name);
}

static void cmd_free(State *s, const char *line) {
    char name[MAX_NAME];
    if (sscanf(line, "free(%31[^)])", name) != 1) {
        printf("error: usage: free(<ptr>)\n");
        return;
    }

    Var *ptr = find_var(s, name);
    if (!ptr)                  { printf("error: '%s' not declared\n", name); return; }
    if (ptr->type != TYPE_PTR) { printf("error: '%s' is not a pointer\n", name); return; }
    if (ptr->points_to == NULL_ADDR)  { printf("error: freeing NULL pointer '%s'\n", name); return; }
    if (ptr->points_to == FREED_ADDR) { printf("error: double free on '%s'\n", name); return; }

    uint32_t freed_addr = ptr->points_to;
    ptr->points_to = FREED_ADDR;
    ptr->is_freed  = 1;

    for (int i = 0; i < s->count; i++) {
        if (s->vars[i].type == TYPE_PTR &&
            s->vars[i].points_to == freed_addr &&
            &s->vars[i] != ptr) {
            s->vars[i].points_to = FREED_ADDR;
            printf("  warning: '%s' is now a dangling pointer\n", s->vars[i].name);
        }
    }

    printf("  freed %s  (0x%08x)\n", name, freed_addr);
}

static void cmd_deref(State *s, const char *line) {
    char name[MAX_NAME];
    if (sscanf(line, "deref %31s", name) != 1) {
        printf("error: usage: deref <ptr>\n");
        return;
    }

    Var *ptr = find_var(s, name);
    if (!ptr)                  { printf("error: '%s' not declared\n", name); return; }
    if (ptr->type != TYPE_PTR) { printf("error: '%s' is not a pointer\n", name); return; }

    if (ptr->points_to == NULL_ADDR)  { printf("error: null dereference on '%s'\n", name); return; }
    if (ptr->points_to == FREED_ADDR) { printf("error: dangling pointer dereference on '%s'\n", name); return; }

    Var *target = NULL;
    for (int i = 0; i < s->count; i++) {
        if (s->vars[i].addr == ptr->points_to) { target = &s->vars[i]; break; }
    }

    if (target) printf("  *%s = %d  (reading from %s)\n", name, target->value, target->name);
    else        printf("  *%s = ?  (points to heap/unknown addr 0x%08x)\n", name, ptr->points_to);
}

static void cmd_arith(State *s, const char *line) {
    char name[MAX_NAME];
    int  offset;
    char op;

    if (sscanf(line, "%31s %c= %d", name, &op, &offset) != 3 ||
        (op != '+' && op != '-')) {
        printf("error: usage: <ptr> += <n>  or  <ptr> -= <n>\n");
        return;
    }
    if (op == '-') offset = -offset;

    Var *ptr = find_var(s, name);
    if (!ptr)                  { printf("error: '%s' not declared\n", name); return; }
    if (ptr->type != TYPE_PTR) { printf("error: '%s' is not a pointer\n", name); return; }
    if (ptr->points_to == NULL_ADDR)  { printf("error: arithmetic on NULL pointer '%s'\n", name); return; }
    if (ptr->points_to == FREED_ADDR) { printf("error: arithmetic on dangling pointer '%s'\n", name); return; }

    if (ptr->on_heap) {
        uint32_t newp = ptr->points_to + offset * 4;
        if (newp < s->heap_base || newp >= s->next_heap_addr) {
            printf("error: out-of-bounds pointer arithmetic on '%s'\n", name);
            return;
        }
        ptr->points_to = newp;
    } else {
        ptr->points_to += offset * 4;
    }

    printf("  %s %c= %d  -> now points to 0x%08x\n",
           name, op, offset < 0 ? -offset : offset, ptr->points_to);
}

void execute(State *s, const char *raw) {
    char line[256];
    strncpy(line, raw, 255);

    char *semi = strchr(line, ';');
    if (semi) *semi = '\0';

    char *p = line;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '\0' || *p == '/') return;

    if (strncmp(p, "int*", 4) == 0 || strncmp(p, "int *", 5) == 0) { cmd_ptr(s, p);    return; }
    if (strncmp(p, "int ",  4) == 0)                                 { cmd_int(s, p);    return; }
    if (strstr(p, "= malloc("))                                       { cmd_malloc(s, p); return; }
    if (strncmp(p, "free(", 5) == 0)                                  { cmd_free(s, p);   return; }
    if (strncmp(p, "deref ", 6) == 0)                                 { cmd_deref(s, p);  return; }
    if (strstr(p, "+=") || strstr(p, "-="))                           { cmd_arith(s, p);  return; }
    if (strchr(p, '='))                                               { cmd_assign(s, p); return; }

    printf("error: unknown command '%s'\n", p);
}
