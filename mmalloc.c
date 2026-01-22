#include <assert.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/mman.h> 
#include "newmalloc.h"
#include <stdio.h>
#define META_SIZE sizeof(block_data)

void *global_base_pointer = NULL;

void *my_malloc(size_t size) {
    if (size == 0) {
        return NULL;
    }
    
    size_t total_size_to_ask = size+ META_SIZE;

    void *requested_block = mmap(NULL, total_size_to_ask,
         PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS,
          -1, 0);


    
    if (requested_block == MAP_FAILED) {
        return NULL;
    }

    block_data *data_header = (block_data *)requested_block;
    data_header->size = size;
    data_header->next = NULL;
    data_header->free = 0;

    return (void *)(data_header + 1);


}

void my_free(void *ptr) {
    if (ptr == NULL) {
        return;
    }
    block_data *header = (block_data *)ptr - 1;


    // Calculate total size to unmap (header + data)
    size_t total_size_to_unmap = header->size + META_SIZE;

    if (munmap(header, total_size_to_unmap) == -1) {
        perror("munmap");
    }
}

block_data *find_free_block(block_data **last, size_t size) {
    block_data *current = global_base_pointer;

    while (current != NULL) {

        if (current->free && current->size >= size) {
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
