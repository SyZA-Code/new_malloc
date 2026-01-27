typedef struct block_data {
    size_t size;
    struct block_data *next;
    int free;
    int magic_num;
} block_data;