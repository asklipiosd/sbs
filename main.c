#include "link.h"
#include "parallel_compilation.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <tomlc17.h>
#include <unistd.h>

static void error(const char *msg, const char *msg1) {
    fprintf(stderr, "ERROR: %s%s\n", msg, msg1 ? msg1 : "");
    exit(1);
}

int main(int argc, char *argv[]) {
    mkdir(".sbs", 0755);
    toml_result_t result = toml_parse_file_ex("sbs.toml");
    char **src_files = NULL;
    char **depes = NULL;
    char **flags_list = NULL;
    char *flag_query = NULL;
    char *output_query = NULL;

    if (!result.ok) {
        error("aaa", NULL);
    }

    // files
    toml_datum_t src = toml_seek(result.toptab, "src.files");

    if (src.type != TOML_ARRAY) {
        error("no files to be compiled", 0);
    }

    src_files = malloc(src.u.arr.size * sizeof(*src_files));

    for (int i = 0; i < src.u.arr.size; i++) {
        toml_datum_t elem = src.u.arr.elem[i];
        if (elem.type != TOML_STRING) {
            error("src not array of strings", 0);
        } else {
            src_files[i] = malloc(strlen(elem.u.s) + 1);
            strcpy(src_files[i], elem.u.s);
        }
    }

    // compiler
    char *query = malloc(strlen(argv[1]) + strlen(".compiler") + 1);
    sprintf(query, "%s.compiler", argv[1]);
    toml_datum_t compiler = toml_seek(result.toptab, query);

    if (compiler.type != TOML_STRING) {
        error("missing or invalid compiler setting", 0);
    }

    // flags
    flag_query = malloc(strlen(argv[1]) + strlen(".flags") + 1);
    sprintf(flag_query, "%s.flags", argv[1]);
    toml_datum_t flag_toml = toml_seek(result.toptab, flag_query);

    if (flag_toml.type != TOML_ARRAY) {
        error("no files to be compiled", 0);
    }

    flags_list = malloc(flag_toml.u.arr.size * sizeof(*flags_list));

    for (int i = 0; i < flag_toml.u.arr.size; i++) {
        toml_datum_t elem = flag_toml.u.arr.elem[i];
        if (elem.type != TOML_STRING) {
            error("src not array of strings", 0);
        } else {
            flags_list[i] = malloc(strlen(elem.u.s) + 1);
            strcpy(flags_list[i], elem.u.s);
        }
    }

    // output

    output_query = malloc(strlen(argv[1]) + strlen(".output") + 1);
    sprintf(output_query, "%s.output", argv[1]);
    toml_datum_t output = toml_seek(result.toptab, output_query);

    if (output.type != TOML_STRING) {
        error("missing or invalid output name", 0);
    }

    // dependencies

    toml_datum_t deps = toml_seek(result.toptab, "src.dependencies");

    if (deps.type != TOML_ARRAY) {
        error("no deps array found", 0);
    }

    depes = malloc(deps.u.arr.size * sizeof(*depes));

    for (int i = 0; i < deps.u.arr.size; i++) {
        toml_datum_t elem = deps.u.arr.elem[i];
        if (elem.type != TOML_STRING) {
            error("deps not array of strings", 0);
        } else {
            depes[i] = malloc(strlen(elem.u.s) + 1);
            strcpy(depes[i], elem.u.s);
        }
    }

    // deps list

    for (int i = 0; i < deps.u.arr.size; i++) {
        char *temp = NULL;
        temp = malloc(strlen(depes[i]) + 1);
        strcpy(temp, depes[i]);
        depes[i] = realloc(depes[i],
                           strlen(depes[i]) + 2 + 1); // + "-l" null terminator
        sprintf(depes[i], "-l%s", temp);
        free(temp);
    }

    int args_count = deps.u.arr.size + flag_toml.u.arr.size + 1;

    char **args_list = malloc((args_count + 1) * sizeof(*args_list));
    for (int i = 0; i < deps.u.arr.size; i++)
        args_list[i] = depes[i];

    for (int i = deps.u.arr.size; i < deps.u.arr.size + flag_toml.u.arr.size;
         i++)
        args_list[i] = flags_list[i - deps.u.arr.size];
    args_list[deps.u.arr.size + flag_toml.u.arr.size] = "-c";
    args_list[args_count] = NULL;

    compile_all(src_files, args_list, compiler.u.s, src.u.arr.size, args_count);
    link_all(src_files, src.u.arr.size, compiler.u.s, output.u.s, depes,
             deps.u.arr.size);

    for (int i = 0; i < deps.u.arr.size; i++)
        free(depes[i]);
    for (int i = 0; i < flag_toml.u.arr.size; i++)
        free(flags_list[i]);
    free(args_list);
    free(output_query);
    free(flag_query);
    free(flags_list);
    free(depes);
    for (int i = 0; i < src.u.arr.size; i++)
        free(src_files[i]);
    free(src_files);
    toml_free(result);
    free(query);
}
