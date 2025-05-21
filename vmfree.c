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

static void set_bit(size_t *x, int bit_index, int value){
    if(value == 1){
        *x |= (1 << bit_index);
    }
    else{
        *x &= ~(1 << bit_index);
    }
}

static int get_bit(size_t x, int bit_index){
    return (x >> bit_index) & 1; 
}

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
    if(ptr_header != heapstart && get_bit(ptr_header->size_status, 1) == 0){
        prev_footer = (struct block_footer *)((char *)ptr_header - sizeof(struct block_footer));
        prev_header = (struct block_header *)((char *)prev_footer - prev_footer->size);
    }
    struct block_header *next_header = (struct block_header *)((char *)ptr_header + BLKSZ(ptr_header));
    if(next_header->size_status == VM_ENDMARK || get_bit(next_header->size_status, 0) == 1){
        next_header = NULL;
    }
    int merged_size = 0;
    if(prev_header == NULL && next_header == NULL){
        //ptr_header->size_status &= ~VM_BUSY;
        //size_t ptr_prev_alloc = ptr_header->size_status & VM_PREVBUSY;
        ptr_header->size_status &= ~VM_BUSY;
    }
    else if(prev_header != NULL && next_header == NULL){       
        merged_size = BLKSZ(prev_header) + BLKSZ(ptr_header);
        size_t prev_prev_alloc = prev_header->size_status & VM_PREVBUSY;
        //prev_header->size_status = (size_t) merged_size;
        prev_header->size_status = merged_size | prev_prev_alloc;
        ptr_header = prev_header;
    }
    else if(prev_header == NULL && next_header != NULL){
        merged_size = BLKSZ(next_header) + BLKSZ(ptr_header);
        size_t ptr_prev_alloc = ptr_header->size_status & VM_PREVBUSY;
        ptr_header->size_status = merged_size | ptr_prev_alloc; 
        //ptr_header->size_status |= VM_PREVBUSY;
        next_header = ptr_header;
    }
    else{
        merged_size = BLKSZ(prev_header) + BLKSZ(ptr_header) + BLKSZ(next_header);
        size_t prev_prev_alloc = prev_header->size_status & VM_PREVBUSY;
        prev_header->size_status = merged_size | prev_prev_alloc;
        //prev_header->size_status |= VM_PREVBUSY;
        ptr_header = prev_header;
    }
    //make sure that footer is added and that next block indicates that previous is free
    ptr_header->size_status &= ~VM_BUSY;
    struct block_footer *new_footer = (struct block_footer *)((char *)ptr_header + BLKSZ(ptr_header) - sizeof(struct block_footer));
    new_footer->size = BLKSZ(ptr_header);
    struct block_header *post_coal_next = (struct block_header *)((char *)ptr_header + BLKSZ(ptr_header));
    if(post_coal_next->size_status != VM_ENDMARK){
        post_coal_next->size_status &= ~VM_PREVBUSY;
    }
    //make sure freed block is indicated as such
    //ptr_header->size_status &= ~VM_BUSY;
}
