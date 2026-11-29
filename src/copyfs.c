#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <memory.h>
#include <getopt.h>

#include "fs.h"
#include "path.h"
#include "global.h"

enum {
    OPT_FLAGS = 256,
    OPT_PRIV,
    OPT_PROM,
    OPT_OFFSET,
    OPT_IF,
    OPT_TRGT
};

static struct option long_options[] = {
    {"help", no_argument, NULL, 'h'},
    {"verbose", no_argument, NULL, 'v'},
    {"disk", required_argument, NULL, 'd'},
    {"flags", required_argument, NULL, OPT_FLAGS},
    {"priv", required_argument, NULL, OPT_PRIV},
    {"prom", required_argument, NULL, OPT_PROM},
    {"offset", required_argument, NULL, OPT_OFFSET},

    {"if", required_argument, NULL, OPT_IF},
    {"trgt", required_argument, NULL, OPT_TRGT},
    {NULL, 0, NULL, 0}
};

void print_help(void) {

}

int main(int argc, char **argv) {
    int opt;

    char *disk_path = "";
    char *flags = "";

    char *input = "";
    char *target_path = "";

    uint8_t priv_r = 0;
    uint8_t priv_w = 0;
    uint8_t priv_x = 0;
    uint64_t prom = 0;

    while ((opt = getopt_long(argc, argv, "hvd:", long_options, NULL)) != -1) {
        switch (opt) {
            case 'h':
                print_help();
                return 0;

            case 'v':
                verbose = true;
                break;

            case 'd':
                disk_path = optarg;
                break;

            case OPT_FLAGS:
                flags = optarg;
                break;

            case OPT_PRIV:
                if (strlen(optarg) < 3) {
                    printf("INVALID PRIVILGES\n");
                    break;
                }
                
                priv_r = optarg[0] - '0';
                priv_w = optarg[1] - '0';
                priv_x = optarg[2] - '0';
                break;

            case OPT_PROM:
                prom = atoi(optarg);
                break;

            case OPT_OFFSET:
                DISK_OFFSET = atoi(optarg);
                break;

            case OPT_IF:
                input = optarg;
                break;

            case OPT_TRGT:
                target_path = optarg;
                break;
        }
    }

    FILE *file = fopen(input, "rb");
    if (!file) {
        return -1;
    }

    fseek(file, 0L, SEEK_END);
    long int res = ftell(file);
    fseek(file, 0, SEEK_SET);

    char file_buffer[res];
    memset(&file_buffer, 0, sizeof(file_buffer));
    fread(file_buffer, 1, sizeof(file_buffer), file);
    fclose(file);   

    FILE *disk = fopen(disk_path, "rb+");
    if (disk) {
        if (fs_init(disk) != 0) {
            fclose(disk);
            return -1;
        }

        int meta_block_n = get_path_meta_block(target_path, true, disk);
        if (meta_block_n < 0) {
            printf("FAILED TO OPEN FILE ON DISK\n");
            return -1;
        }

        write_file(meta_block_n, file_buffer, sizeof(file_buffer), disk);

        struct meta_block meta_block;
        get_meta_block(meta_block_n, &meta_block, disk);
        
        meta_block.permissions_owner = ((flags[0] == 'r') ? FLAG_R : 0) | ((flags[1] == 'w') ? FLAG_W : 0) | ((flags[2] == 'x') ? FLAG_X : 0);
        meta_block.permissions_group = ((flags[3] == 'r') ? FLAG_R : 0) | ((flags[4] == 'w') ? FLAG_W : 0) | ((flags[5] == 'x') ? FLAG_X : 0);
        meta_block.permissions_other = ((flags[6] == 'r') ? FLAG_R : 0) | ((flags[7] == 'w') ? FLAG_W : 0) | ((flags[8] == 'x') ? FLAG_X : 0);

        meta_block.required_privilege_read = priv_r;
        meta_block.required_privilege_write = priv_w;
        meta_block.required_privilege_execute = priv_x;
        meta_block.required_promises = prom;

        write_block(meta_block_n, &meta_block, sizeof(meta_block), disk);


        fclose(disk);
    }

    return 0;
}