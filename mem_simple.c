#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

#define POOL_SIZE 4096  // one page

static char *pool = NULL;
static size_t offset = 0;

void *my_alloc(size_t size) {
    if (!pool) {
        pool = mmap(NULL, POOL_SIZE,
                    PROT_READ | PROT_WRITE,
                    MAP_PRIVATE | MAP_ANONYMOUS,
                    -1, 0);
        if (pool == MAP_FAILED) return NULL;
    }
    if (offset + size > POOL_SIZE) return NULL;  // out of space

    void *ptr = pool + offset;
    offset += size;
    return ptr;
}

void my_reset(void) {
    offset = 0;  // "free" everything at once
}

int main(void) {
    char *s = my_alloc(32);
    int  *n = my_alloc(sizeof(int));

    strcpy(s, "hello mmap");
    *n = 42;

    printf("s = %s\n", s);
    printf("n = %d\n", n ? *n : 0);
    printf("used %zu / %d bytes\n", offset, POOL_SIZE);

    my_reset();
    printf("after reset, used = %zu\n", offset);

    munmap(pool, POOL_SIZE);
    return 0;
}
/* mmap grabs one 4 KB page from the kernel the first time you allocate. Each call to my_alloc just hands out the next chunk by bumping 
an offset forward — that's it. You can't free individual allocations, but my_reset wipes everything at once by setting the offset back 
to zero. This pattern is called an arena or bump allocator and is actually used in real software (compilers, game engines) when you have 
a bunch of allocations that all share the same lifetime.*/
//gcc -Wall mem_simple.c -o mem_simple && ./mem_simple