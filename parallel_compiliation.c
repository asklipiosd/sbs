#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <threads.h>
#include <unistd.h>

typedef struct {
    char *compiler;
    char *file;
    char **args;
} compileArgs;

void compile_file(char *file, char *compiler, char **args) {
    args = realloc(args, strlen(file) + 1);
    args[sizeof(args)] = file;
    execvp(compiler, args);
}

int compile_file_wrapper(void *arg) {
    compileArgs *args = (compileArgs *)arg;
    compile_file(args->compiler, args->file, args->args);
    return 1;
}

void compile_all(char **files, char **args, char *compiler, int file_count) {

    thrd_t threads[file_count];
    compileArgs args_array[file_count];
    for (int i = 0; i < file_count; i++) {
        args_array[i] = (compileArgs){
            .file = files[i],
            .compiler = compiler,
            .args = args,
        };
        thrd_create(&threads[i], compile_file_wrapper,
                    ((void *)&args_array[i]));
    }

    for (int i = 0; i < file_count; i++) {
        int res;
        thrd_join(threads[i], &res);
    }
}
