#include "vm.h"
#include "vmlib.h"

/**
 * The vmfree() function frees the memory space pointed to by ptr,
 * which must have been returned by a previous call to vmalloc().
 * Otherwise, or if vmfree(ptr) has already been called before,
 * undefined behavior occurs.
 *
 * If ptr is NULL, no operation is performed.
 */

void vmfree(void *ptr) {
    if(ptr == NULL){
        return;
    }
    struct block_header *ptr_header = (struct block_header *)((char *)ptr - sizeof(struct block_header));
    if((ptr_header->size_status & 1) == 0){
        return;
    }
    struct block_footer *prev_footer = NULL;
    struct block_header *prev_header = NULL;
    int prev_free = 0;
    if(ptr_header->size_status != VM_ENDMARK && !(ptr_header->size_status & VM_PREVBUSY)){
        prev_footer = (struct block_footer *)((char *)ptr_header - sizeof(struct block_footer));
        prev_header = (struct block_header *)((char *)ptr_header - prev_footer->size);
        prev_free = 1;
    }
    struct block_header *next_header = (struct block_header *)((char *)ptr_header + BLKSZ(ptr_header));
    int next_free = 1;
    if(next_header->size_status == VM_ENDMARK || (next_header->size_status & VM_BUSY) != 0){
        next_free = 0;
    }
    int merged_size = 0;
    //no merge
    if(!prev_free && !next_free){
        ptr_header->size_status &= ~VM_BUSY;
    }
    //merge with prev
    else if(prev_free && !next_free){       
        merged_size = BLKSZ(prev_header) + BLKSZ(ptr_header);
        size_t prev_prev_alloc = prev_header->size_status & VM_PREVBUSY;
        prev_header->size_status = (merged_size | prev_prev_alloc) & ~VM_BUSY;
        ptr_header = prev_header;
    }
    //merge with next
    else if(!prev_free && next_free){
        merged_size = BLKSZ(next_header) + BLKSZ(ptr_header);
        size_t ptr_prev_alloc = ptr_header->size_status & VM_PREVBUSY;
        ptr_header->size_status = (merged_size | ptr_prev_alloc) & ~VM_BUSY; 
        next_header = ptr_header;
    }
    //merge with both
    else{
        merged_size = BLKSZ(prev_header) + BLKSZ(ptr_header) + BLKSZ(next_header);
        size_t prev_prev_alloc = prev_header->size_status & VM_PREVBUSY;
        prev_header->size_status = (merged_size | prev_prev_alloc) & ~VM_BUSY;
        ptr_header = prev_header;
    }
    //make sure that footer is added and that next block indicates that previous is free
    struct block_footer *new_footer = (struct block_footer *)((char *)ptr_header + BLKSZ(ptr_header) - sizeof(struct block_footer));
    new_footer->size = BLKSZ(ptr_header);
    struct block_header *post_free_next = (struct block_header *)((char *)ptr_header + BLKSZ(ptr_header));
    if(post_free_next->size_status != VM_ENDMARK){
        post_free_next->size_status &= ~VM_PREVBUSY;
    }
}
