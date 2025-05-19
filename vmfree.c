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


size_t get_size(size_t size){
    return size % ~0xF;
}

void vmfree(void *ptr) {
    if(ptr == NULL){
        return;
    }
    ptr = (struct block_header *) ptr;
    if((ptr->size_status) & 1 == 0){
        return;
    }
    struct block_footer *prev_footer = NULL;
    struct block_header *prev_header = NULL;
    if(ptr != heapstart){
        prev_footer = (struct block_footer *)((char *) ptr- sizeof(struct block_header) - sizeof(struct block_footer));
        prev_header = (struct block_header *)((char *)prev_footer - get_size(prev_footer->size_status));
    }
    struct block_header *next_header = (struct block_header *)((char *)ptr + get_size(ptr->size_status));
    if(next_header->size_status == VM_ENDMARK){
        next_header == NULL;
    }

    int merged_size = 0;
    int starts_at_prev = 0;
    if(prev_header == NULL && next_header == NULL){
        set_bit(ptr->size_status, 0, 0);
        return;
    }
    if(prev_header != NULL && next_header == NULL){
        if(get_bit(prev_header->size_status, 0) == 0){
            merged_size = get_size(prev_header->size_status) + get_size(ptr->size_status);
            ptr = prev_header;
            int prev_prev_alloc = get_bit(prev_header->size_status, 1);
            prev_header->size_status = (size_t) merged_size;
            set_bit(prev_header->size_status, 1, prev_prev_alloc);
        }
        return;
    }
    else if(prev_header == NULL && next_header != NULL){
        if(get_bit(next_header->size_status, 0) == 0){
            merged_size = get_size(next_header->size_status) + get_size(ptr->size_status);
            next_header = ptr;
            int ptr_prev_alloc = get_bit(ptr->size_status, 1);
            ptr->size_status = (size_t) merged_size; 
            set_bit(ptr->size_status, 1, ptr_prev_alloc);
        }
        return;
    }
    else{
        if(get_bit(prev_header->size_status, 0) == 0 && get_bit(next_header->size_status, 0) == 0){
            merged_size = get_size(prev_header->size_status) + get_size(ptr->size_status) + get_size(next_header->size_status);
            ptr = prev_header;
            int prev_prev_alloc = get_bit(prev_header->size_status, 1);
            prev_header->size_status = (size_t) merged_size;
            set_bit(prev_header->size_status, 1, prev_prev_alloc);
        }
        else if(get_bit(prev_header->size_status, 0) == 0){
            merged_size = get_size(prev_header->size_status) + get_size(ptr->size_status);
            ptr = prev_header;
            int prev_prev_alloc = get_bit(prev_header->size_status, 1);
            prev_header->size_status = (size_t) merged_size;
            set_bit(prev_header->size_status, 1, prev_prev_alloc);
        }
        else if(get_bit(next_header->size_status, 0) == 0){
            merged_size = get_size(next_header->size_status) + get_size(ptr->size_status);
            int ptr_prev_alloc = get_bit(ptr->size_status, 1);
            ptr->size_status = (size_t) merged_size;
            set_bit(ptr->size_status, 1, ptr_prev_alloc);
        }
        else{
            set_bit(ptr->size_status, 0, 0);
        }
    }
    //make sure that footer is added and that next block indicates that previous is free
}

void set_bit(size_t *x, int bit_index, int value){
    if(value == 1){
        *x |= (1 << bit_index);
    }
    else{
        *x &= ~(1 << bit_index);
    }
}

int get_bit(size_t x, int bit_index){
    return (x >> bit_index) & 1; 
}
