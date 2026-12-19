#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_INCLUDED 128
#define MAX_PATH_LEN 512

typedef struct {
    const char *slv;
    const char *c;
} Map;

static const Map KEYWORDS[] = {
    {"glavna",        "main"},
    {"cely",          "int"},
    {"tekst",         "const char*"},
    {"logiczny",      "int"},
    {"pravda",        "1"},
    {"nepravda",      "0"},
    {"jestli",        "if"},
    {"inace",         "else"},
    {"poki",          "while"},
    {"dla",           "for"},
    {"verni",         "return"},
    {"prazdny",       "void"},
    {"pisz",          "printf"},
    {"czytaj_cely",   "slov_czytaj_cely"},
    {"czytaj_linie",  "slov_czytaj_linie"},
    {"pisz_plik",     "slov_pisz_plik"},
    {"czytaj_plik",   "slov_czytaj_plik"},
    {NULL, NULL}
};

static char included_files[MAX_INCLUDED][MAX_PATH_LEN];
static int included_count = 0;

static int ends_with(const char *str, const char *suffix) {
    size_t slen = strlen(str);
    size_t suflen = strlen(suffix);
    if (slen < suflen) return 0;
    return strcmp(str + slen - suflen, suffix) == 0;
}

static int already_included(const char *path) {
    for (int i = 0; i < included_count; i++) {
        if (strcmp(included_files[i], path) == 0) {
            return 1;
        }
    }
    return 0;
}

static void mark_included(const char *path) {
    if (included_count < MAX_INCLUDED) {
        snprintf(included_files[included_count], MAX_PATH_LEN, "%s", path);
        included_count++;
    }
}

static const char *translate_word(const char *w) {
    for (int i = 0; KEYWORDS[i].slv != NULL; i++) {
        if (strcmp(w, KEYWORDS[i].slv) == 0) {
            return KEYWORDS[i].c;
        }
    }
    return w;
}

static void emit_runtime_helpers(FILE *out) {
    fprintf(out, "#include <stdio.h>\n");
    fprintf(out, "#include <stdlib.h>\n");
    fprintf(out, "#include <string.h>\n\n");
    fprintf(out, "#define piszln(fmt, ...) printf(fmt \"\\n\", ##__VA_ARGS__)\n\n");

    fprintf(out, "static int slov_czytaj_cely(void) {\n");
    fprintf(out, "    int x = 0;\n");
    fprintf(out, "    if (scanf(\"%%d\", &x) != 1) return 0;\n");
    fprintf(out, "    int ch;\n");
    fprintf(out, "    while ((ch = getchar()) != '\\n' && ch != EOF) {}\n");
    fprintf(out, "    return x;\n");
    fprintf(out, "}\n\n");

    fprintf(out, "static void slov_czytaj_linie(char *buf, int size) {\n");
    fprintf(out, "    if (!buf || size <= 0) return;\n");
    fprintf(out, "    if (fgets(buf, size, stdin) == NULL) {\n");
    fprintf(out, "        buf[0] = '\\0';\n");
    fprintf(out, "        return;\n");
    fprintf(out, "    }\n");
    fprintf(out, "    size_t len = strlen(buf);\n");
    fprintf(out, "    if (len > 0 && buf[len - 1] == '\\n') {\n");
    fprintf(out, "        buf[len - 1] = '\\0';\n");
    fprintf(out, "    }\n");
    fprintf(out, "}\n\n");

    fprintf(out, "static int slov_pisz_plik(const char *path, const char *text) {\n");
    fprintf(out, "    FILE *f = fopen(path, \"w\");\n");
    fprintf(out, "    if (!f) return -1;\n");
    fprintf(out, "    fputs(text ? text : \"\", f);\n");
    fprintf(out, "    fclose(f);\n");
    fprintf(out, "    return 0;\n");
    fprintf(out, "}\n\n");

    fprintf(out, "static int slov_czytaj_plik(const char *path, char *buf, int size) {\n");
    fprintf(out, "    if (!buf || size <= 0) return -1;\n");
    fprintf(out, "    FILE *f = fopen(path, \"r\");\n");
    fprintf(out, "    if (!f) { buf[0] = '\\0'; return -1; }\n");
    fprintf(out, "    size_t n = fread(buf, 1, (size_t)(size - 1), f);\n");
    fprintf(out, "    buf[n] = '\\0';\n");
    fprintf(out, "    fclose(f);\n");
    fprintf(out, "    return (int)n;\n");
    fprintf(out, "}\n\n");
}

static void flush_word(char *word, int *wlen, FILE *out) {
    if (*wlen > 0) {
        word[*wlen] = '\0';
        fputs(translate_word(word), out);
        *wlen = 0;
    }
}

static int transpile_file(const char *path, FILE *out, int is_root) {
    int is_svh = ends_with(path, ".svh");
    int is_slv = ends_with(path, ".slv");

    if (!is_root && !is_svh && !is_slv) {
        fprintf(stderr, "Blad: wlocz obsluguje tylko pliki .slv i .svh (%s)\n", path);
        return 1;
    }

    if (already_included(path)) {
        return 0;
    }
    mark_included(path);

    FILE *in = fopen(path, "r");
    if (!in) {
        perror(path);
        return 1;
    }

    if (is_root) {
        emit_runtime_helpers(out);
    }

    if (is_svh) {
        fprintf(out, "\n/* --- naglowek .svh: %s --- */\n", path);
    } else {
        fprintf(out, "\n/* --- modul .slv: %s --- */\n", path);
    }

    int ch;
    int in_str = 0;
    char word[256];
    int wlen = 0;

    while ((ch = fgetc(in)) != EOF) {
        if (in_str) {
            fputc(ch, out);
            if (ch == '\\') {
                int next = fgetc(in);
                if (next != EOF) fputc(next, out);
            } else if (ch == '"') {
                in_str = 0;
            }
            continue;
        }

        /* Komentarz liniowy // */
        if (ch == '/') {
            int next = fgetc(in);
            if (next == '/') {
                flush_word(word, &wlen, out);
                fputs("//", out);
                while ((ch = fgetc(in)) != EOF && ch != '\n') {
                    fputc(ch, out);
                }
                if (ch == '\n') fputc('\n', out);
                continue;
            }
            flush_word(word, &wlen, out);
            fputc('/', out);
            if (next != EOF) ungetc(next, in);
            continue;
        }

        /* Surowy blok C/C++: @{ ... }@ */
        if (ch == '@') {
            int next = fgetc(in);
            if (next == '{') {
                flush_word(word, &wlen, out);
                fprintf(out, "\n/* blok @{ ... }@ */\n");
                while ((ch = fgetc(in)) != EOF) {
                    if (ch == '}') {
                        int after = fgetc(in);
                        if (after == '@') {
                            fprintf(out, "\n/* koniec bloku }@ */\n");
                            break;
                        }
                        fputc(ch, out);
                        if (after != EOF) fputc(after, out);
                    } else {
                        fputc(ch, out);
                    }
                }
                continue;
            }
            flush_word(word, &wlen, out);
            fputc('@', out);
            if (next != EOF) ungetc(next, in);
            continue;
        }

        if (ch == '"') {
            flush_word(word, &wlen, out);
            in_str = 1;
            fputc(ch, out);
            continue;
        }

        if (isalpha(ch) || ch == '_' || (wlen > 0 && isdigit(ch))) {
            if (wlen < (int)sizeof(word) - 1) {
                word[wlen++] = (char)ch;
            }
        } else {
            if (wlen > 0) {
                word[wlen] = '\0';
                if (strcmp(word, "wlocz") == 0) {
                    int c;
                    while ((c = fgetc(in)) != EOF && isspace(c)) {}
                    if (c == '"') {
                        char inc_path[MAX_PATH_LEN];
                        int plen = 0;
                        while ((c = fgetc(in)) != EOF && c != '"') {
                            if (plen < MAX_PATH_LEN - 1) {
                                inc_path[plen++] = (char)c;
                            }
                        }
                        inc_path[plen] = '\0';
                        wlen = 0;
                        if (transpile_file(inc_path, out, 0) != 0) {
                            fclose(in);
                            return 1;
                        }
                    } else {
                        fprintf(stderr, "Blad skladni po 'wlocz' w pliku %s\n", path);
                        fclose(in);
                        return 1;
                    }
                } else {
                    fputs(translate_word(word), out);
                    wlen = 0;
                }
            }
            fputc(ch, out);
        }
    }

    flush_word(word, &wlen, out);
    fprintf(out, "\n/* --- koniec: %s --- */\n", path);
    fclose(in);
    return 0;
}

int main(int argc, char **argv) {
    const char *input = NULL;
    const char *output = "a.out";
    int use_cpp = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--cpp") == 0) {
            use_cpp = 1;
        } else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            output = argv[++i];
        } else if (argv[i][0] != '-') {
            input = argv[i];
        } else {
            fprintf(stderr, "Nieznana opcja: %s\n", argv[i]);
            return 1;
        }
    }

    if (!input) {
        fprintf(stderr, "Uzytie: %s <plik.slv> [-o <wyjscie>] [--cpp]\n", argv[0]);
        return 1;
    }

    const char *tmp_file = use_cpp ? "./.slov_out.cpp" : "./.slov_out.c";
    FILE *out = fopen(tmp_file, "w");
    if (!out) {
        perror("Nie mozna otworzyc pliku tymczasowego");
        return 1;
    }

    if (transpile_file(input, out, 1) != 0) {
        fclose(out);
        return 1;
    }
    fclose(out);

    const char *compiler = use_cpp ? "g++" : "gcc";
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "%s -O2 %s -o %s", compiler, tmp_file, output);
    int res = system(cmd);
    if (res != 0) {
        fprintf(stderr, "Blad kompilacji %s (kod %d)\n", compiler, res);
        return 1;
    }

    printf("Slov (%s): zbudowano -> %s\n", compiler, output);
    return 0;
}
