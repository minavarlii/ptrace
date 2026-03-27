#ifndef TRACER_H
#define TRACER_H

#include <stdint.h>
#include <stddef.h>

#define MAX_VARS     64
#define MAX_NAME     32
#define HEAP_SIZE    256
#define NULL_ADDR    0xDEADBEEF
#define FREED_ADDR   0xDEADDEAD

typedef enum {
    TYPE_INT,
    TYPE_PTR
} VarType;

typedef struct Var {
    char     name[MAX_NAME];
    VarType  type;
    uint32_t addr;
    int      value;
    uint32_t points_to;
    int      is_freed;
    int      on_heap;
    size_t   heap_size;
} Var;

typedef struct {
    Var      vars[MAX_VARS];
    int      count;
    uint8_t  heap[HEAP_SIZE];
    uint32_t heap_base;
    uint32_t next_stack_addr;
    uint32_t next_heap_addr;
} State;

void  state_init(State *s);
Var  *find_var(State *s, const char *name);
Var  *new_var(State *s, const char *name, VarType type);
void  print_state(State *s);
void  print_var(Var *v);

#endif
