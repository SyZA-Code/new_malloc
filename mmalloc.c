#include <assert.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/mman.h> 
#include "newmalloc.h"
#include <stdio.h>
#define META_SIZE sizeof(block_data)
#define MAGIC_NUM 0x0000DECAF

void *global_base_pointer = NULL;

/**returns null upon failure like real malloc */
void *my_malloc(size_t size) {
    if (size == 0) {
        return NULL;
    }
    block_data *block;
    if (global_base_pointer == NULL) {
        block = request_space(NULL, size);
        global_base_pointer = block;
    } else {
        block_data *last = global_base_pointer;
        block = find_free_block(&last, size);
        if (!block) {
            block = request_space(last, size);
            if (!block) {
                return NULL; /* failure */
            }
        }
        else {
            block->free = 0;
        }
    }


    return (void *)(block + 1);


    
    


}

void my_free(void *ptr) {
    if (ptr == NULL) {
        return;
    }
    block_data *header = (block_data *)ptr - 1;

    if (header->magic_num != MAGIC_NUM) {
        printf("Heap is corrupted\n");
        return;
    }
    header->free = 1;
    coalesce(header);
}

block_data *find_free_block(block_data **last, size_t size) {
    block_data *current = global_base_pointer;

    while (current != NULL) {

        if (current->free && current->size >= size) {
            split_block_data(current, size);
            return current;
        }
        *last = current;
        current = current->next;
    }
    return NULL;
}

block_data *request_space(block_data *last, size_t size) {
    size_t total_size_to_ask = size + META_SIZE;

    block_meta *block = mmap(NULL, total_size_to_ask,
         PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS,
          -1, 0);

    

    block->size = size;
    block->next = NULL;
    block->free = 0;
    block->magic_num = MAGIC_NUM; // canary number  for checking if heap is corrupted

    if (last) {
        last->next = block;
    }
    return block;
}

void split_block_data(block_data *block, size_t size) {
    if (block->size > size + META_SIZE + 4) {
        block_data *split_block = (block_data *)((char *)block + size + META_SIZE);
        split_block->size = block->size - size - META_SIZE;
        split_block->next = block->next;
        split_block->free = 1;
        block->size = size;
        block->next = split_block;
    }
}

void coalesce(block_data *block) {
    block_data *curr = global_base_pointer;
    while (curr && curr->next) {
        if (curr->free && curr->next->free) {
            // merge the next block
            curr->size += curr->next->size + META_SIZE;
            // remove the next block
            curr->next = curr->next->next;
        }
        else {
            curr = curr->next;
        }
    }

}

void *my_calloc(size_t num, size_t size) {
    size_t  total_size = num * size; //total size to calloc

    if (size != 0 && (total_size / size) != num) {
        return NULL;
    }
    void *ptr = my_malloc(total_size); // malloc the memory
    if (ptr) {
        memset(ptr, 0, total_size); // set the memory to 0
    }
    return ptr;
}
int main() {
    printf("Requesting 10 integers...\n");
    int *arr = (int*)my_malloc(10 * sizeof(int));
    
    if (arr == NULL) {
        printf("Malloc failed!\n");
        return 1;
    }

    // Verify we can write to it
    for (int i = 0; i < 10; i++) {
        arr[i] = i * 10;
    }

    // Verify we can read from it
    for (int i = 0; i < 10; i++) {
        printf("%d ", arr[i]);
    }
    printf("\n");

    printf("Freeing memory...\n");
    my_free(arr);
    printf("Done.\n");

    return 0;
}
