#ifndef PATH_H
#define PATH_H

#include <stdio.h>
#include <stdbool.h>

int create_meta_block(int parent, bool is_dir, const char *name, FILE *disk);
int get_path_meta_block(char *path, bool allow_creation, FILE *disk);
int get_parent_path_meta_block(char *path, FILE *disk);

#endif