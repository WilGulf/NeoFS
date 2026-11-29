#ifndef FS_H
#define FS_H

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>

#define NEOFS_MAGIC 0x4E454F46

#define MAX_PATH 256

#define BLOCK_STATUS_FREE 0x00
#define BLOCK_STATUS_USED 0x01

#define FLAG_R 0b00000001
#define FLAG_W 0b00000010
#define FLAG_X 0b00000100
#define FLAG_4 0b00001000
#define FLAG_5 0b00010000
#define FLAG_6 0b00100000
#define FLAG_7 0b01000000
#define FLAG_8 0b10000000

struct master_block {
    uint64_t magic;
    uint64_t block_size;
    uint64_t bitmap_metablock;

    uint64_t first_block;
    uint64_t block_count;

    uint8_t uuid[16];
    char volume_name[11];
} __attribute__((packed));

struct meta_block {
    char filename[8];
    char ext[3];

    uint8_t is_dir;
    uint64_t size;

    uint64_t start;
    uint64_t next;
    uint64_t parent;

    // OS
    uint8_t required_privilege_read;
    uint8_t required_privilege_write;
    uint8_t required_privilege_execute;
    uint64_t required_promises;

    uint32_t owner_pid;
    uint32_t owner_uid;
    uint32_t owner_gid;

    uint8_t permissions_owner;
    uint8_t permissions_group;
    uint8_t permissions_other;
} __attribute__((packed));

struct block {
    uint64_t next;
} __attribute__((packed));

struct path_root {
    char drive_id;
    struct path_part *first;
};

struct path_part {
    const char *part;
    struct path_part *next;
};

#define BLOCK_DATA_OFFSET (sizeof(struct block))
extern uint64_t BLOCK_SIZE;
extern uint64_t DATA_SIZE;

extern uint64_t DISK_OFFSET;

void seek_to(FILE *disk, uint64_t pos);

int fs_init(FILE *disk);

int get_master_block(struct master_block *out, FILE *disk);
int get_meta_block(uint64_t block, struct meta_block *out, FILE *disk);
int get_block(uint64_t block, struct block *out, FILE *disk);

int set_block_on_bitmap(uint64_t block, bool state, FILE *disk);

uint64_t get_next_block(uint64_t block, FILE *disk);
uint64_t get_next_neighbour(uint64_t block, FILE *disk);

int get_free_block(uint64_t start, FILE *disk);

int write_block(uint64_t block, void *val, size_t total, FILE *disk);
int read_block(uint64_t block, void *out, FILE *disk);

int read_file(struct meta_block *file_meta_block, void *out, FILE *disk);
int write_file(uint64_t file_meta_block_n, void *in, size_t total, FILE *disk);
int remove_file(uint64_t file_meta_block_n, FILE *disk);

#endif