#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void link_all(char **files, int file_count, const char *compiler,
              const char *output_name, char **deps, int dep_count) {
    char **obj_files = NULL;
    obj_files = malloc(file_count * sizeof(char *));

    for (int i = 0; i < file_count; i++) {
        char out_name[strlen(files[i]) + 1];
        strcpy(out_name, files[i]);
        out_name[strlen(files[i]) - 1] = 'o';
        obj_files[i] = malloc(strlen(files[i]) + 1);
        strcpy(obj_files[i], out_name);
    }

    for (int i = 0; i < file_count; i++) {
        size_t len = strlen(obj_files[i]);
        char temp[strlen(".sbs/") + len + 1];
        strcpy(temp, obj_files[i]);
        free(obj_files[i]);
        obj_files[i] = malloc(len + strlen(".sbs/") + 1);
        sprintf(obj_files[i], ".sbs/%s", temp);
    }

    obj_files =
        realloc(obj_files, (file_count + dep_count + 4) * sizeof(char *));
    memmove(&obj_files[1], &obj_files[0], sizeof(char *) * file_count);
    obj_files[0] = compiler;
    obj_files[file_count + 1] = "-o";
    obj_files[file_count + 2] = output_name;
    obj_files[file_count + dep_count + 3] = NULL;
    for (int i = 0; i < dep_count; i++)
        obj_files[file_count + 3 + i] = deps[i];
    execvp(compiler, obj_files);
}
