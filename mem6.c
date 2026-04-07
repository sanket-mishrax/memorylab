#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

#define PAGE_SIZE  4096
#define NUM_PAGES  8
#define POOL_SIZE  (PAGE_SIZE * NUM_PAGES)

static char *pool = NULL;
static int  used[NUM_PAGES] = {0};  // 0 = free, 1 = allocated

// Allocate one page, return its address (or NULL if none free)
void *page_alloc(void) {
    if (!pool) {
        pool = mmap(NULL, POOL_SIZE,
                    PROT_READ | PROT_WRITE,
                    MAP_PRIVATE | MAP_ANONYMOUS,
                    -1, 0);
        if (pool == MAP_FAILED) return NULL;
    }

    for (int i = 0; i < NUM_PAGES; i++) {
        if (!used[i]) {
            used[i] = 1;
            return pool + (i * PAGE_SIZE);
        }
    }
    return NULL;  // no free pages
}

// Free a previously allocated page
void page_free(void *ptr) {
    if (!ptr) return;
    int index = ((char *)ptr - pool) / PAGE_SIZE;
    if (index >= 0 && index < NUM_PAGES) {
        used[index] = 0;
    }
}

// Show which pages are free vs used
void page_dump(void) {
    printf("pages: ");
    for (int i = 0; i < NUM_PAGES; i++)
        printf("%c ", used[i] ? 'U' : '.');
    printf("\n");
}

int main(void) {
    char *p1 = page_alloc();
    char *p2 = page_alloc();
    char *p3 = page_alloc();

    strcpy(p1, "page one");
    strcpy(p2, "page two");
    strcpy(p3, "page three");

    printf("p1 = %s\n", p1);
    printf("p2 = %s\n", p2);
    printf("p3 = %s\n", p3);
    page_dump();

    page_free(p2);
    printf("after freeing p2:\n");
    page_dump();

    char *p4 = page_alloc();  // should reuse p2's slot
    strcpy(p4, "reused!");
    printf("p4 = %s\n", p4);
    page_dump();

    munmap(pool, POOL_SIZE);
    return 0;
}
/*e ask mmap for a pool of 8 pages (32 KB total). The used[] array tracks which pages are taken. page_alloc scans for the first free slot, 
marks it used, and returns its address. page_free does the reverse — it computes the page index from the pointer and clears the slot.
 Each allocation always returns exactly one page.
The page_dump output uses U for used and . for free, so you can watch slots fill and empty as the program runs.*/