#include "vm.h"
#include "vmlib.h"
#include "stdio.h"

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

void *vmalloc(size_t size) {
    if(size <= 0){
        return NULL;
    }
    if(heapstart == NULL){
        return NULL;
    }

    int total_size = size + sizeof(struct block_header);
    if (total_size % 16 != 0) {
        total_size += 16 - (total_size % 16);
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
        if(total_size > current_size){
            it = (struct block_header *)((char *)it + current_size);
            continue;
        }
        current_diff = current_size - total_size;
        if(current_diff == 0){
            ptr = it;
            ptr->size_status = (size_t) total_size | VM_BUSY;
            struct block_header *next = (struct block_header *)((char *)ptr + BLKSZ(ptr));
            if(next->size_status != VM_ENDMARK){
                next->size_status |= VM_PREVBUSY;
            }
            return (void *)((char *)ptr + sizeof(struct block_header));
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
    printf("%d",current_size);
    printf("%d", total_size);
    //block split if needed
    if(current_size > total_size){
        printf("%s","split");
        struct block_header *new_block = (struct block_header *)((char *)ptr + total_size);
        new_block->size_status = (size_t) ((current_size - total_size)) | VM_PREVBUSY;
        ptr->size_status = (size_t) ((total_size) | VM_BUSY);
        ptr->size_status = (size_t) (ptr->size_status | VM_PREVBUSY);

        //add footer
        struct block_footer *footer = (struct block_footer *)((char *)new_block + BLKSZ(new_block) -sizeof(struct block_footer));
        struct block_header *new_next = (struct block_header *)((char *)new_block + BLKSZ(new_block));
        if(new_next->size_status != VM_ENDMARK){
            new_next->size_status = (size_t) (new_next->size_status & (~VM_PREVBUSY));
        }
        footer->size = (size_t) (current_size-total_size);
    }
    //end block split 
     else{
        printf("%s","not split");
        ptr->size_status = (size_t) ((total_size) | VM_BUSY); 
        ptr->size_status = (size_t) (ptr->size_status | VM_PREVBUSY);
        struct block_header *ptr_next = (struct block_header *)((char *)ptr + BLKSZ(ptr));
        if(ptr_next->size_status != VM_ENDMARK){
            ptr_next->size_status = (size_t) (ptr_next->size_status | VM_PREVBUSY);
        }
    }
    return (void *)((char*)ptr + sizeof(struct block_header));
}

