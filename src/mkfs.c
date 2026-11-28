#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <memory.h>
#include <uuid/uuid.h>

#include "fs.h"
#include "global.h"

#define DEFAULT_BLOCK_SIZE 1024

#define DISK_SIZE (1024 * 1024)

int main(int argc, char **argv) {
    char *disk_path = "";
    uint64_t target_block_size = DEFAULT_BLOCK_SIZE;

    for (int i = 0; i < argc; i++) {
        if (!strcmp(argv[i], "--disk") && i + 1 < argc) {
            disk_path = argv[++i];
        }

        if (!strcmp(argv[i], "--block_size") && i + 1 < argc) {
            target_block_size = atoi(argv[++i]);
        }

        if (!strcmp(argv[i], "--offset") && i + 1 < argc) {
            DISK_OFFSET = atoi(argv[++i]);
        }
        
        if (!strcmp(argv[i], "--verbose") || !strcmp(argv[i], "-v")) {
            verbose = true;
        }
    }

    if (
        target_block_size < (sizeof(struct block) + 64) ||
        target_block_size < (sizeof(struct meta_block) + 64) ||
        target_block_size < (sizeof(struct master_block) + 64)
    ) {
        printf("ERROR: Provided blocksize is too small to create a usable filesystem.\n");
        return 0;
    }

    FILE *disk = fopen(disk_path, "rb+");
    if (!disk) {
        printf("ERROR: Failed to open disk image.\n");
        return -1;
    }

    fseek(disk, 0, SEEK_END);
    uint64_t size = (uint64_t)ftell(disk) - DISK_OFFSET;

    if (size == 0 || size < target_block_size * 4) {
        printf("ERROR: Disk too small.\n");
        fclose(disk);
        return -1;
    }
    
    uint8_t zeros[4096] = {0};
    
    seek_to(disk, 0);
    size_t remaining = size;

    while (remaining > 0) {
        size_t chunk = remaining < sizeof(zeros) ? remaining : sizeof(zeros);
        if (fwrite(zeros, 1, chunk, disk) != chunk) {
            printf("ERROR: Failed to zero parition.\n");
            fclose(disk);
            return -1;
        }

        remaining -= chunk;
    }

    BLOCK_SIZE = target_block_size;
    DATA_SIZE = BLOCK_SIZE - BLOCK_DATA_OFFSET;
    uint64_t total_blocks =  size / BLOCK_SIZE;

    struct master_block block_1;

    block_1.first_block = 1;
    block_1.magic = NEOFS_MAGIC;
    block_1.block_count = total_blocks;
    printf("INFO: Total blocks on disk: %llu.\n", total_blocks);
    block_1.block_size = BLOCK_SIZE;
    block_1.bitmap_metablock = 1;

    uuid_generate_random(block_1.uuid);
    strncpy(block_1.volume_name, "Untitled", sizeof(block_1.volume_name));

    seek_to(disk, 0);
    fwrite(&block_1, 1, sizeof(block_1), disk);

    printf("INFO: Creating filesystem bitmap.\n");
    struct meta_block bitmap;
    memset(bitmap.filename, 0, sizeof(bitmap.filename));
    memset(bitmap.ext, 0, sizeof(bitmap.ext));
    strcpy(bitmap.filename, "bitmap");
    
    bitmap.is_dir = 0;
    bitmap.next = 0;
    bitmap.size = (total_blocks + 7) / 8;
    bitmap.start = 2;
    bitmap.flags = 0;
    bitmap.start = 2;
    bitmap.parent = 0;

    write_block(1, &bitmap, sizeof(bitmap), disk);

    struct block bitmap_block;
    memset(&bitmap_block, 0, sizeof(bitmap_block));
    write_block(2, &bitmap_block, sizeof(bitmap_block), disk);

    set_block_on_bitmap(0, true, disk);
    set_block_on_bitmap(1, true, disk);
    set_block_on_bitmap(2, true, disk);

    printf("INFO: Creating filesystem root.\n");
    struct meta_block root;
    int root_n = get_free_block(1, disk);
    memset(root.filename, 0, sizeof(root.filename));
    memset(root.ext, 0, sizeof(root.ext));
    strcpy(root.filename, "root");
    root.is_dir = 1;

    root.next = 0;
    root.size = 0;
    root.flags = 0;
    root.start = 0;
    root.parent = 0;

    write_block(root_n, &root, sizeof(root), disk);
    set_block_on_bitmap(root_n, true, disk);

    block_1.first_block = root_n;
    seek_to(disk, 0);
    fwrite(&block_1, 1, sizeof(block_1), disk);

    printf("INFO: Write done! Closing disk.\n");
    fclose(disk);
    
    printf("NeoFS filesystem successfully installed on %s.\n", disk_path);
    return 0;
}