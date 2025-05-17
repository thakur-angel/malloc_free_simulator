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

size_t get_size(size_t size){
    return size % ~0xF;
}

void *vmalloc(size_t size) {
    if(size <= 0){
        return NULL;
    }
    if(heapstart == NULL){
        return NULL;
    }
    struct block_header *it = heapstart;
    int smallest_diff = INT_MAX;
    int current_diff;
    int current_size;
    int allocation_status;
    struct block_header *ptr = NULL;
    
    while(it->size_status != VM_ENDMARK){
        current_size = get_size(it->size_status);
        allocation_status = current_size & 1;
        if(allocation_status == 1){
            continue;
        }
        if(size > current_size){
            continue;
        }
        current_diff = current_size - block_size;
        if(current_diff = 0){
            ptr = it;
            it->size_status |= 1;
            break;
        }
        else if(current_diff < smallest_diff){
            current_diff = smallest_diff;
            ptr = it;
            it->size_status |= 1;
        }
        //change to next block
    }
    if(smallest_diff == INT_MAX){
        return NULL;
    }
    //block split if needed
    return ptr;
}
