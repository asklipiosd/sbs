#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <threads.h>
#include <unistd.h>

typedef struct {
    char *compiler;
    char *file;
    char **args;
    int args_count;
} compileArgs;

void compile_file(char *file, char *compiler, char **args, int args_count) {
    pid_t pid = fork();
    if (pid == 0) {
        char out_name[strlen(file) + 1];
        strcpy(out_name, file);
        out_name[strlen(file) - 1] = 'o';
        char *output = malloc(strlen(file) + 1 + strlen(".sbs/"));
        sprintf(output, ".sbs/%s", out_name);
        char **exec_args = malloc((args_count + 5) * sizeof(*exec_args));
        exec_args[0] = compiler;
        for (int i = 0; i < args_count; i++)
            exec_args[i + 1] = args[i];
        exec_args[args_count + 1] = file;
        exec_args[args_count + 2] = "-o";
        exec_args[args_count + 3] = output;
        exec_args[args_count + 4] = NULL;
        execvp(compiler, exec_args);
        _exit(1);
    } else if (pid > 0) {
        int status;
        waitpid(pid, &status, 0);
    }
}

int compile_file_wrapper(void *arg) {
    compileArgs *a = (compileArgs *)arg;
    compile_file(a->file, a->compiler, a->args, a->args_count);
    return 1;
}

void compile_all(char **files, char **args, char *compiler, int file_count,
                 int args_count) {

    thrd_t threads[file_count];
    compileArgs args_array[file_count];
    for (int i = 0; i < file_count; i++) {
        args_array[i] = (compileArgs){
            .file = files[i],
            .compiler = compiler,
            .args = args,
            .args_count = args_count,
        };
        thrd_create(&threads[i], compile_file_wrapper,
                    ((void *)&args_array[i]));
    }

    for (int i = 0; i < file_count; i++) {
        int res;
        thrd_join(threads[i], &res);
    }
}
