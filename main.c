#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tomlc17.h>
#include <unistd.h>

static void error(const char *msg, const char *msg1) {
    fprintf(stderr, "ERROR: %s%s\n", msg, msg1 ? msg1 : "");
    exit(1);
}

int main(int argc, char *argv[]) {
    toml_result_t result = toml_parse_file_ex("sbs.toml");
    char **src_files = NULL;
    char **depes = NULL;
    char **flags_list = NULL;
    char *flag_query = NULL;
    char *flags = NULL;
    char *output_query = NULL;

    if (!result.ok) {
        error(result.errmsg, 0);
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
    size_t len = 1;
    for (int i = 0; i < deps.u.arr.size; i++)
        len += strlen(depes[i]) + 3; // "-l"/" " + dep

    char *deps_list = malloc(len);
    deps_list[0] = '\0';
    for (int i = 0; i < deps.u.arr.size; i++) {
        strcat(deps_list, "-l");
        strcat(deps_list, depes[i]);
        if (i < deps.u.arr.size - 1)
            strcat(deps_list, " ");
        free(depes[i]);
    }

    // src list
    len = 1;
    for (int i = 0; i < src.u.arr.size; i++)
        len += strlen(src_files[i]) + 1;

    char *src_list = malloc(len);
    src_list[0] = '\0';
    for (int i = 0; i < src.u.arr.size; i++) {
        strcat(src_list, src_files[i]);
        if (i < src.u.arr.size - 1)
            strcat(src_list, " ");
    }

    // src list
    len = 1;
    for (int i = 0; i < flag_toml.u.arr.size; i++)
        len += strlen(flags_list[i]) + 1;

    flags = malloc(len);
    flags[0] = '\0';
    for (int i = 0; i < flag_toml.u.arr.size; i++) {
        strcat(flags, flags_list[i]);
        if (i < flag_toml.u.arr.size - 1)
            strcat(flags, " ");
    }

    size_t cmd_len = strlen(compiler.u.s) + strlen(output.u.s) +
                     strlen(src_list) + strlen(deps_list) + 5 * strlen(" ") +
                     strlen("-o ") + 1 + strlen(flags);
    char cmd[cmd_len];
    sprintf(cmd, "%s -o %s %s %s %s", compiler.u.s, output.u.s, src_list,
            deps_list, flags);
    printf("\n%s\n", cmd);
    system(cmd);

    free(flag_query);
    free(flags);
    free(flags_list);
    free(src_list);
    free(deps_list);
    free(depes);
    for (int i = 0; i < src.u.arr.size; i++)
        free(src_files[i]);
    free(src_files);
    toml_free(result);
    free(query);
}
