#include "vm.h"
#include "vmlib.h"

/**
 * Allocate a memory block with the given minimum size on the simulated heap.
 * If allocation succeeds, return a pointer to the start of the new block's
 * payload. If allocation fails due to insufficient free space, return NULL.
 *
 * Read the section for vmalloc in the PA writeup for how to implement this
 * function.
 */
#include <limits.h>

//static size_t get_size(size_t size){
//    return size & ~0xF;
//}

static void set_bit(size_t *x, int bit_index, int value){
    if(value == 1){
        *x |= (1 << bit_index);
    }
    else{
        *x &= ~(1 << bit_index);
    }
}

void *vmalloc(size_t size) {
    if(size <= 0){
        return NULL;
    }
    if(heapstart == NULL){
        return NULL;
    }

    int alligned_size = (size + 8)%16 + (16-(size+8)%16);
    if((size+8)%16 != 0){
        size = alligned_size; 
    }
    else{
        size += 8;
    }

    struct block_header *it = heapstart;
    int smallest_diff = INT_MAX;
    int current_diff;
    int current_size;
    int allocation_status;
    struct block_header *ptr = NULL;
    
    while(it->size_status != VM_ENDMARK){
        current_size = BLKSZ(it);
        allocation_status = it->size_status & 1;
        if(allocation_status == 1){
            it = (struct block_header *)((char *)it + current_size);
            continue;
        }
        if(size > current_size){
            it = (struct block_header *)((char *)it + current_size);
            continue;
        }
        current_diff = current_size - size;
        if(current_diff == 0){
            ptr = it;
            set_bit(&ptr->size_status, 0, 1);
            break;
        }
        else if(current_diff < smallest_diff){
            smallest_diff = current_diff;
            ptr = it;
        }
        it = (struct block_header *)((char *)it + current_size);
    }
    if(smallest_diff == INT_MAX){
        return NULL;
    }
    current_size = BLKSZ(ptr);
    //block split if needed
    if(current_size - size >= 16){
        int padding = 0;
        if((current_size - size)%16 != 0){
            padding = (current_size - size)%16;
        }
        int size_of_original = size+padding;
        struct block_header *new_block = (struct block_header *)((char *)ptr + size_of_original);
        new_block->size_status = (size_t) (current_size-size_of_original);
        int alloc_status_prev = (ptr->size_status >> 1) & 1;
        ptr->size_status = (size_t) size_of_original;
        set_bit(&ptr->size_status, 0, 1);
        set_bit(&ptr->size_status, 1, alloc_status_prev);
        set_bit(&new_block->size_status, 0, 0);
        set_bit(&new_block->size_status, 1, 1);
       
        //add footer
        struct block_footer *footer = (struct block_footer *)((char *)new_block + new_block->size_status - 8);
        footer->size = new_block->size_status;
        struct block_header *new_next = (struct block_header *)((char *)new_block + BLKSZ(new_block));
        if(new_next->size_status != VM_ENDMARK){
            struct block_header *next = (struct block_header *)((char *)new_block + BLKSZ(new_block));
            set_bit(&next->size_status, 1, 0);
        }
    }
    //end block split
    struct block_header *new_next = (struct block_header *)((char *)ptr + BLKSZ(ptr));
    if(new_next->size_status != VM_ENDMARK){
        struct block_header *next = (struct block_header *)((char *)ptr + BLKSZ(ptr));
        set_bit(&next->size_status, 1, 1);
    }

    return ptr+sizeof(struct block_header);
}

