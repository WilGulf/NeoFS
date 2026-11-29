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
    OPT_TRGT,
    OPT_NAME
};

static struct option long_options[] = {
    {"help", no_argument, NULL, 'h'},
    {"verbose", no_argument, NULL, 'v'},
    {"disk", required_argument, NULL, 'd'},
    {"flags", required_argument, NULL, OPT_FLAGS},
    {"priv", required_argument, NULL, OPT_PRIV},
    {"prom", required_argument, NULL, OPT_PROM},
    {"offset", required_argument, NULL, OPT_OFFSET},

    {"trgt", required_argument, NULL, OPT_TRGT},
    {"name", required_argument, NULL, OPT_NAME},
    {NULL, 0, NULL, 0}
};

void print_help(void) {

}

int main(int argc, char **argv) {
    int opt;

    char *disk_path = "";
    char *flags = "";

    char *name = "";
    char *target_path = "";

    uint8_t priv = 0;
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
                priv = atoi(optarg);
                break;

            case OPT_PROM:
                prom = atoi(optarg);
                break;

            case OPT_OFFSET:
                DISK_OFFSET = atoi(optarg);
                break;

            case OPT_TRGT:
                target_path = optarg;
                break;

            case OPT_NAME:
                name = optarg;
                break;
        }
    }

    FILE *disk = fopen(disk_path, "rb+");
    if (disk) {
        if (fs_init(disk) != 0) {
            fclose(disk);
            return -1;
        }

        int parent_n = get_parent_path_meta_block(target_path, disk);
        if (parent_n < 0) {
            printf("PARENT OF NEW DISK NOT FOUND\n");
            return -1;
        }

        int meta_block_n = create_meta_block(parent_n, true, name, disk);
        if (meta_block_n < 0) {
            printf("FAILED TO CREATE DIR\n");
            return -1;
        }

        struct meta_block meta_block;
        get_meta_block(meta_block_n, &meta_block, disk);
        if (flags[0]) {
            char *read = strchr(flags, 'r');
            char *write = strchr(flags, 'w');
            char *exec = strchr(flags, 'x');

            if (read) {
                meta_block.flags |= FLAG_R;
            }
            if (write) {
                printf("DIRECTORY CAN'T BE WRITABLE\n");
                return -1;
            }
            if (exec) {
                printf("DIRECTORY CAN'T BE EXECUTABLE\n");
                return -1;
            }
        }

        meta_block.required_privilege = priv;
        meta_block.required_promises = prom;

        write_block(meta_block_n, &meta_block, sizeof(meta_block), disk);


        fclose(disk);
    }

    return 0;
}