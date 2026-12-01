/* Copyright (c) 2026 bhgv
 * EN: Host driver for the Coco/R Limbo-to-NC64 compiler and symbol writer.
 * RU: Драйвер компиляции Coco/R Limbo в NC64 и записи отладочных символов. */
#define _POSIX_C_SOURCE 200809L
#include "internal.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


/* EN: Dispose of every source and literal retained by the compiler.
 * RU: Освободить исходники и литералы, сохранённые компилятором. */
static void destroy(Compiler *c)
{
    unsigned index;
    for (index = 0; index < c->source_count; index++)
    {
        limbo_tree_destroy(c->sources[index].tree);
        free(c->sources[index].path);
    }
    for (index = 0; index < c->data_count; index++)
    {
        free(c->data[index].text);
    }
    free(c);
}


/* EN: Report the first diagnostic at its original physical byte-to-source location.
 * RU: Вывести первую диагностику с исходной строкой и колонкой. */
static void report(const Compiler *c)
{
    const Site site = c->error_site;
    unsigned index;
    for (index = 0; index < c->source_count; index++)
    {
        const Source *source = &c->sources[index];
        LimboSourcePosition position;
        if (source->tree == site.tree && limbo_source_position(limbo_tree_source(source->tree),
            limbo_tree_size(source->tree), site.node.begin, &position))
        {
            fprintf(stderr, "%s:%zu:%zu: %s\n", source->path, position.line, position.column, c->error);
            return;
        }
    }
    fprintf(stderr, "limbo_dis: %s\n", c->error);
}


/* EN: Form and open a unique staging stream next to a requested output path.
 * RU: Открыть уникальный временный поток рядом с указанным выходным файлом. */
static FILE *stage(Compiler *c, const char *path, char **staged)
{
    const char suffix[] = ".tmp.XXXXXX";
    size_t size = strlen(path);
    char *name = malloc(size + sizeof(suffix));
    FILE *stream;
    int fd;
    if (!name)
    {
        compiler_error(c, (Site){0}, "output path allocation failed");
        return NULL;
    }
    memcpy(name, path, size);
    memcpy(name + size, suffix, sizeof(suffix));
    fd = mkstemp(name);
    if (fd < 0)
    {
        compiler_error(c, (Site){0}, "%s: %s", path, strerror(errno));
        free(name);
        return NULL;
    }
    *staged = name;
    stream = fdopen(fd, "wb");
    if (!stream)
    {
        compiler_error(c, (Site){0}, "%s: %s", path, strerror(errno));
        close(fd);
    }
    return stream;
}


/* EN: Write and close a staging stream. Both serialization and flush must succeed.
 * RU: Записать и закрыть временный поток с проверкой записи и сброса буфера. */
static void generate(Compiler *c, const char *path, char **staged, int symbols)
{
    FILE *out = stage(c, path, staged);
    if (out)
    {
        int ok = symbols ? write_symbols(c, out) : write_module(c, out, c->sources[0].path);
        int closed = fclose(out);
        if (!ok || closed)
        {
            compiler_error(c, (Site){0}, "%s: could not write output", path);
        }
    }
}


/* EN: Publish one completed file by same-directory rename.
 * RU: Опубликовать готовый результат переименованием в том же каталоге. */
static void publish(Compiler *c, const char *staged, const char *path)
{
    if (rename(staged, path))
    {
        compiler_error(c, (Site){0}, "%s: %s", path, strerror(errno));
    }
}


/* EN: Generate and publish .dis plus an optional sibling .sbl.
 * RU: Записать и опубликовать .dis и, по запросу, соседний .sbl. */
static void output(Compiler *c, const char *path, int symbols)
{
    char *dis_stage = NULL;
    char *sbl_stage = NULL;
    char *sbl = NULL;
    size_t length = strlen(path);
    if (length <= 4 || strcmp(path + length - 4, ".dis"))
    {
        compiler_error(c, (Site){0}, "output name must end in .dis");
        return;
    }
    if (symbols)
    {
        sbl = malloc(length + 1);
        if (!sbl)
        {
            compiler_error(c, (Site){0}, "symbol output path allocation failed");
            return;
        }
        memcpy(sbl, path, length - 3);
        memcpy(sbl + length - 3, "sbl", 4);
    }
    generate(c, path, &dis_stage, 0);
    if (!c->error[0] && sbl)
    {
        generate(c, sbl, &sbl_stage, 1);
        if (!c->error[0])
        {
            publish(c, sbl_stage, sbl);
        }
    }
    if (!c->error[0])
    {
        publish(c, dis_stage, path);
    }
    if (dis_stage)
    {
        remove(dis_stage);
    }
    if (sbl_stage)
    {
        remove(sbl_stage);
    }
    free(dis_stage);
    free(sbl_stage);
    free(sbl);
}


#ifdef LIMBO_RETAINED_COMPILER
/* The retained driver terminates the single host compiler process. */
extern void limbo_retained_main(int argc, char **argv);
#endif


/* EN: Compile one source file with explicit path, include options and symbol flag.
 * Exit 0 after publication, 1 on compile/provisioning failure or 2 on CLI misuse.
 * RU: Скомпилировать один файл с путём, каталогами include и флагом символов. */
int main(int argc, char **argv)
{
    const char *includes[SOURCE_LIMIT];
    const char *source = NULL;
    const char *path = NULL;
    unsigned count = 0;
    int symbols = 0;
    int index;
    int status;
    Compiler *compiler;
    if (argc > 1 && !strcmp(argv[1], "--subset"))
    {
        argv[1] = argv[0];
        argv++;
        argc--;
    }
#ifdef LIMBO_RETAINED_COMPILER
    else
    {
        limbo_retained_main(argc, argv);
        return 1;
    }
#endif
    for (index = 1; index < argc; index++)
    {
        const char *arg = argv[index];
        if (!strcmp(arg, "-g"))
        {
            symbols = 1;
        }
        else if (!strcmp(arg, "-o") && index + 1 < argc && !path)
        {
            path = argv[++index];
        }
        else if (!strncmp(arg, "-I", 2) && count < SOURCE_LIMIT && (arg[2] || index + 1 < argc))
        {
            includes[count++] = arg[2] ? arg + 2 : argv[++index];
        }
        else if (arg[0] != '-' && !source)
        {
            source = arg;
        }
        else
        {
            break;
        }
    }
    if (!path || !source || index < argc)
    {
        fprintf(stderr, "usage: limbo_dis [--subset] [-g] [-I directory]... -o output.dis source.b\n");
        return 2;
    }
    compiler = calloc(1, sizeof(*compiler));
    if (!compiler)
    {
        fprintf(stderr, "limbo_dis: compiler allocation failed\n");
        return 1;
    }
    compiler->includes = includes;
    compiler->include_count = count;
    if (read_source(compiler, source) < 0)
    {
        compiler_error(compiler, (Site){0}, "cannot read source %s", source);
    }
    else if (declare_module(compiler) && lower_module(compiler) && finish_imports(compiler))
    {
        output(compiler, path, symbols);
    }
    status = compiler->error[0] ? 1 : 0;
    if (status)
    {
        report(compiler);
    }
    destroy(compiler);
    return status;
}
