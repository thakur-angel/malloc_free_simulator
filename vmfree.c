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
static size_t get_size(size_t size){
    return size % ~0xF;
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
        prev_header = (struct block_header *)((char *)prev_footer - get_size(prev_footer->size));
    }
    struct block_header *next_header = (struct block_header *)((char *)ptr_header + get_size(ptr_header->size_status));
    if(next_header->size_status == VM_ENDMARK || get_bit(next_header->size_status, 0) == 1){
        next_header = NULL;
    }
    int merged_size = 0;
    if(prev_header == NULL && next_header == NULL){
        set_bit(&ptr_header->size_status, 0, 0);
    }
    else if(prev_header != NULL && next_header == NULL){       
        merged_size = get_size(prev_header->size_status) + get_size(ptr_header->size_status);
        int prev_prev_alloc = get_bit(prev_header->size_status, 1);
        prev_header->size_status = (size_t) merged_size;
        set_bit(&prev_header->size_status, 1, prev_prev_alloc);
        ptr_header = prev_header;
    }
    else if(prev_header == NULL && next_header != NULL){
        merged_size = get_size(next_header->size_status) + get_size(ptr_header->size_status);
        int ptr_prev_alloc = get_bit(ptr_header->size_status, 1);
        ptr_header->size_status = (size_t) merged_size; 
        set_bit(&ptr_header->size_status, 1, ptr_prev_alloc);
        next_header = ptr_header;
    }
    else{
        merged_size = get_size(prev_header->size_status) + get_size(ptr_header->size_status) + get_size(next_header->size_status);
        int prev_prev_alloc = get_bit(prev_header->size_status, 1);
        prev_header->size_status = (size_t) merged_size;
        set_bit(&prev_header->size_status, 1, prev_prev_alloc);
        ptr_header = prev_header;
    }
    //make sure that footer is added and that next block indicates that previous is free
    struct block_footer *new_footer = (struct block_footer *)((char *)ptr_header + get_size(ptr_header->size_status) - sizeof(struct block_footer*));
    new_footer->size = get_size(ptr_header->size_status);
    struct block_header *post_coal_next = (struct block_header *)((char *)ptr_header + get_size(ptr_header->size_status));
    set_bit(&post_coal_next->size_status, 1, 0);
    //make sure freed block is indicated as such
    set_bit(&ptr_header->size_status, 0, 0);
}
