#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

#define PAGE_SIZE  4096
#define NUM_PAGES  8

// One entry per virtual page
typedef struct {
    void *phys_addr;  // physical address of the page
    int   present;    // 1 if mapped, 0 if not
} pte_t;

static pte_t page_table[NUM_PAGES];
static char *pool = NULL;

// Set up the pool and page table
void paging_init(void) {
    pool = mmap(NULL, PAGE_SIZE * NUM_PAGES,
                PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS,
                -1, 0);

    for (int i = 0; i < NUM_PAGES; i++) {
        page_table[i].phys_addr = pool + (i * PAGE_SIZE);
        page_table[i].present   = 0;
    }
}

// Allocate a page: returns virtual page number, or -1 if full
int alloc_page(void) {
    for (int i = 0; i < NUM_PAGES; i++) {
        if (!page_table[i].present) {
            page_table[i].present = 1;
            return i;
        }
    }
    return -1;
}

// Translate a virtual page number to its physical address
void *translate(int vpn) {
    if (vpn < 0 || vpn >= NUM_PAGES) return NULL;
    if (!page_table[vpn].present)    return NULL;
    return page_table[vpn].phys_addr;
}

// Free a page by virtual page number
void free_page(int vpn) {
    if (vpn >= 0 && vpn < NUM_PAGES)
        page_table[vpn].present = 0;
}

// Print the page table
void dump_table(void) {
    printf("---- page table @ %p ----\n", (void *)page_table);
    for (int i = 0; i < NUM_PAGES; i++) {
        printf("  VPN %d -> %p [%s]\n",
               i,
               page_table[i].phys_addr,
               page_table[i].present ? "PRESENT" : "free");
    }
    printf("--------------------------\n");
}

int main(void) {
    paging_init();

    int v1 = alloc_page();
    int v2 = alloc_page();
    int v3 = alloc_page();

    strcpy((char *)translate(v1), "data in page 1");
    strcpy((char *)translate(v2), "data in page 2");
    strcpy((char *)translate(v3), "data in page 3");

    printf("VPN %d -> %s\n", v1, (char *)translate(v1));
    printf("VPN %d -> %s\n", v2, (char *)translate(v2));
    printf("VPN %d -> %s\n", v3, (char *)translate(v3));
    dump_table();

    free_page(v2);
    printf("\nafter freeing VPN %d:\n", v2);
    dump_table();

    munmap(pool, PAGE_SIZE * NUM_PAGES);
    return 0;
}

/*paging_init mmaps a pool of 8 physical pages and builds a page table where each entry holds a physical address and a present bit. 
Instead of returning raw pointers, alloc_page hands back a virtual page number (just an index), 
and translate converts that VPN into the actual physical address by looking it up in the table — exactly how a real MMU works, 
just without the hardware. dump_table prints the address of the page table itself along with each VPN-to-physical mapping, so you c
an see the translation layer clearly.The key idea this version adds over the previous one: there's now a clear separation between 
the virtual address space (the VPNs your program uses) and the physical memory (the actual mmap'd pages), with the page table acting 
as the bridge between them.*/