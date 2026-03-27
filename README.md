# ptrace — pointer tracer

A command-line tool for tracing pointer operations in C, built to make pointer logic and memory errors visible.

## Build

```
make
```

## Usage

**Interactive REPL:**
```
./ptrace
```

**Trace a file:**
```
./ptrace example.trace
```

## What it detects

| Error | Example |
|-------|---------|
| Null dereference | dereferencing an uninitialised pointer |
| Dangling pointer | using a pointer after `free()` |
| Double free | calling `free()` twice on the same pointer |
| Out-of-bounds arithmetic | moving a heap pointer past its allocation |

## Commands

```
int x              declare int
int x = 5          declare and assign
int* p             declare pointer
p = &x             point p at x
p = malloc(n)      heap allocate n bytes
free(p)            free heap pointer
*p = 10            write through pointer
deref p            read through pointer
p += n             pointer arithmetic
mem                show all variables and addresses
reset              clear all state
```

## Example session

```
ptrace> int x = 5
  declared int x = 5  (addr 0x7ffefffc)

ptrace> int* p
  declared int* p = NULL  (addr 0x7ffefff4)

ptrace> p = &x
  p now points to x  (0x7ffefffc)

ptrace> deref p
  *p = 5  (reading from x)

ptrace> free(p)
  error: 'p' is not a heap pointer

ptrace> int* buf
ptrace> buf = malloc(16)
  malloc(16) -> 0x00001000  assigned to buf

ptrace> free(buf)
  freed buf  (0x00001000)

ptrace> deref buf
  error: dangling pointer dereference on 'buf'
```
