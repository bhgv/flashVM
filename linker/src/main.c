/* CLI policy only: files, options and diagnostics; all linking is in swl.h. */
#include "swl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUT_LIMIT (64u * 1024u * 1024u)


static int publish(void *user, const unsigned char *data, size_t size)
{
    FILE *out = fopen((const char *)user, "wb");
    int ok;
    if (!out)
    {
        return 0;
    }
    ok = fwrite(data, 1, size, out) == size;
    if (fclose(out))
    {
        ok = 0;
    }
    return ok;
}


static unsigned char *read_file(const char *path, size_t *size)
{
    FILE *in = fopen(path, "rb");
    unsigned char *data;
    if (!in)
    {
        return NULL;
    }
    data = (unsigned char *)malloc(INPUT_LIMIT + 1);
    if (!data)
    {
        fclose(in);
        return NULL;
    }
    *size = fread(data, 1, INPUT_LIMIT + 1, in);
    if (ferror(in) || *size > INPUT_LIMIT)
    {
        free(data);
        fclose(in);
        return NULL;
    }
    if (fclose(in))
    {
        free(data);
        return NULL;
    }
    return data;
}


/* EN/RU: Shared decimal parser, defined below. / Общий разбор чисел ниже. */
static int decimal(const char *text, unsigned maximum, unsigned *value);


/* EN: Select an explicit target and wire encoding after the two paths.
 * RU: Выбрать явную версию и представление после двух путей. */
static int link_abc(int argc, char **argv)
{
    unsigned version = 9;
    SwlAbcEncoding encoding = SWL_ABC_CWS;
    SwlOptions stage = {550, 400, 12, 0};
    const char *document = NULL;
    const char *scene = NULL;
    int seen_version = 0, seen_encoding = 0, seen_size = 0, seen_fps = 0;
    if (argc < 4)
    {
        return 2;
    }
    for (int i = 4; i < argc; ++i)
    {
        if (!strcmp(argv[i], "--swf-version") && !seen_version && i + 1 < argc)
        {
            const char *value = argv[++i];
            /* EN: Only exact supported decimal versions; no overflow or promotion.
             * RU: Только точные поддерживаемые версии; без переполнения и повышения. */
            if (!strcmp(value, "9"))
            {
                version = 9;
            }
            else if (strlen(value) == 2 && value[0] == '1' && value[1] >= '0' && value[1] <= '7')
            {
                version = 10U + (unsigned)(value[1] - '0');
            }
            else
            {
                return 2;
            }
            seen_version = 1;
        }
        else if (!strcmp(argv[i], "--size") && !seen_size && argc - i > 2)
        {
            if (!decimal(argv[i + 1], 3276, &stage.width) ||
                !decimal(argv[i + 2], 3276, &stage.height) || !stage.width || !stage.height)
            {
                return 2;
            }
            i += 2;
            seen_size = 1;
        }
        else if (!strcmp(argv[i], "--fps") && !seen_fps && argc - i > 1)
        {
            if (!decimal(argv[++i], 255, &stage.frames_per_second) || !stage.frames_per_second)
            {
                return 2;
            }
            seen_fps = 1;
        }
        else if (!strcmp(argv[i], "--scene") && !scene && argc - i > 1)
        {
            scene = argv[++i];
            if (!*scene || *scene == '-')
            {
                return 2;
            }
        }
        else if (!strcmp(argv[i], "--document-class") && !document && argc - i > 1)
        {
            document = argv[++i];
            if (!*document || *document == '-')
            {
                return 2;
            }
        }
        else if (!seen_encoding && (!strcmp(argv[i], "--uncompressed") || !strcmp(argv[i], "--zws")))
        {
            encoding = !strcmp(argv[i], "--zws") ? SWL_ABC_ZWS : SWL_ABC_FWS;
            seen_encoding = 1;
        }
        else
        {
            return 2;
        }
    }
    if ((encoding == SWL_ABC_ZWS && version < SWL_ZWS_MIN_VERSION) || (scene && (seen_size || seen_fps)))
    {
        return 2;
    }
    size_t size = 0;
    unsigned char *data = read_file(argv[3], &size);
    char error[256] = "could not read ABC";
    const SwlAbcBlock block = {data, size, NULL, document != NULL};
    int ok = 0;
    if (data && scene)
    {
        size_t plan_size = 0;
        unsigned char *plan = read_file(scene, &plan_size);
        if (plan)
        {
            ok = swl_link_abc_scene_ex(plan, plan_size, &block, 1, document, version, encoding,
                publish, argv[2], error, sizeof(error));
        }
        else
        {
            snprintf(error, sizeof(error), "could not read SWLP1 scene");
        }
        free(plan);
    }
    else if (data)
    {
        ok = swl_link_abc_movie_ex(&stage, &block, 1, document, version, encoding,
            publish, argv[2], error, sizeof(error));
    }
    free(data);
    if (!ok)
    {
        fprintf(stderr, "swl: %s\n", error);
    }
    return !ok;
}


/* EN: Compress a ready SWF13..17 without changing its tags or version.
 * RU: Сжать готовый SWF13..17 без изменения версии и тегов. */
static int encode_zws(const char *output, const char *input)
{
    size_t size = 0;
    unsigned char *data = read_file(input, &size);
    char error[256] = "could not read FWS";
    int ok = data && swl_encode_zws(data, size, publish, (void *)output,
        error, sizeof(error));
    free(data);
    if (!ok)
    {
        fprintf(stderr, "swl: %s\n", error);
    }
    return !ok;
}


/* EN: Store both matched outputs while the linker owns their bytes.
 * RU: Записать оба согласованных результата, пока линкер владеет их байтами. */
static int write_symbols(void *output, const unsigned char *fws, size_t fws_size,
    const unsigned char *swd, size_t swd_size)
{
    char *const *paths = output;
    return swd_size && publish(paths[0], fws, fws_size) && publish(paths[1], swd, swd_size);
}


/* EN: Read argv's linked FWS and source manifest, then publish the matched pair.
 * RU: Прочитать собранный FWS и список исходников из argv, затем записать пару. */
static int symbols(char **argv)
{
    size_t movie_size = 0, sources_size = 0;
    unsigned char *movie = read_file(argv[2], &movie_size);
    unsigned char *sources = read_file(argv[3], &sources_size);
    char error[256] = "could not read movie or source manifest";
    int ok = movie && sources && swl_build_swd(movie, movie_size, (const char *)sources,
        sources_size, write_symbols, argv + 4, error, sizeof(error));
    free(sources);
    free(movie);
    if (!ok)
    {
        fprintf(stderr, "swl: %s\n", error);
    }
    return !ok;
}


/* Console formatting is policy; validation and visitation stay in swl_core. */
static int describe_module(void *user, const SwlModuleInfo *module)
{
    FILE *out = (FILE *)user;
    return fprintf(
               out, "module %s code %zu requirements %u\n", module->name, module->code_size, module->requirements) >= 0;
}


/* Inspect one file without creating or overwriting any output artifact. */
static int inspect_file(const char *path)
{
    unsigned char *data;
    size_t size;
    char error[256];
    int ok;
    data = read_file(path, &size);
    if (!data)
    {
        fprintf(stderr, "swl: cannot read inspection input: %s\n", path);
        return 1;
    }
    ok = swl_inspect(data, size, describe_module, stdout, error, sizeof(error));
    free(data);
    if (!ok)
    {
        fprintf(stderr, "swl: %s\n", error);
        return 1;
    }
    if (fflush(stdout))
    {
        fprintf(stderr, "swl: inspection output failed\n");
        return 1;
    }
    return 0;
}


/* Parse an unsigned decimal without overflow or locale-dependent conversion. */
static int decimal(const char *text, unsigned maximum, unsigned *value)
{
    unsigned result = 0;
    if (!*text)
    {
        return 0;
    }
    for (; *text; ++text)
    {
        unsigned digit;
        if (*text < '0' || *text > '9')
        {
            return 0;
        }
        digit = (unsigned)(*text - '0');
        if (result > maximum / 10 || (result == maximum / 10 && digit > maximum % 10))
        {
            return 0;
        }
        result = result * 10 + digit;
    }
    *value = result;
    return 1;
}


/* Resolve output policy before opening inputs. Skip operand slots so a resource
 * name such as --extensions is never interpreted as an authorization flag. */
static int configure(int argc, char **argv, int archive, SwlOptions *options, int *uncompressed)
{
    int i;
    for (i = 3; i < argc; ++i)
    {
        int operands = 0;
        if (archive)
        {
            continue;
        }
        if (!strcmp(argv[i], "--size"))
        {
            if (argc - i <= 2 || !decimal(argv[i + 1], 3276, &options->width) ||
                !decimal(argv[i + 2], 3276, &options->height) || !options->width || !options->height)
            {
                return 0;
            }
            operands = 2;
        }
        else if (!strcmp(argv[i], "--fps"))
        {
            if (argc - i <= 1 || !decimal(argv[i + 1], 255, &options->frames_per_second) || !options->frames_per_second)
            {
                return 0;
            }
            operands = 1;
        }
        else if (!strcmp(argv[i], "--extensions"))
        {
            options->allow_flashvm_extensions = 1;
        }
        else if (!strcmp(argv[i], "--uncompressed"))
        {
            *uncompressed = 1;
        }
        else if (!strcmp(argv[i], "--svg") || !strcmp(argv[i], "--jpeg") || !strcmp(argv[i], "--wav"))
        {
            operands = 2;
        }
        else if (!strcmp(argv[i], "--place"))
        {
            operands = 4;
        }
        else if (!strcmp(argv[i], "--play"))
        {
            operands = 1;
        }
        if (argc - i <= operands)
        {
            return 0;
        }
        i += operands;
    }
    return 1;
}


int main(int argc, char **argv)
{
    SwlOptions options = {550, 400, 12, 0};
    SwlContext *c;
    SwlObject *objects = NULL;
    int i, archive, ok = 1, uncompressed = 0;
    size_t count = 0;
    char error[256] = "read/allocation failure";
    if (argc == 2 && !strcmp(argv[1], "--version"))
    {
        puts("swl 0.3.36 (SWO1/SWA1 to SWF 8, ABC to SWF 9..17, FWS13..17 to ZWS)");
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "--help"))
    {
        puts("usage: swl link OUTPUT.swf [--extensions] [--uncompressed] INPUT.swo|INPUT.swa ...\n"
             "       swl archive OUTPUT.swa INPUT.swo ...\n"
             "       swl abc OUTPUT.swf INPUT.abc [--swf-version 9|10|11|12|13|14|15|16|17] [--uncompressed|--zws]\n"
             "               [--document-class NAME] [--scene PLAN.swlp | [--size WIDTH HEIGHT] [--fps RATE]]\n"
             "       swl inspect INPUT.swo|INPUT.swa\n"
             "       swl zws OUTPUT.swf INPUT.fws\n"
             "       swl symbols INPUT.fws SOURCES OUTPUT.fws OUTPUT.swd\n"
             "Stage: --size WIDTH HEIGHT (1..3276 pixels) --fps RATE (1..255)\n"
             "Resources: --svg NAME FILE --jpeg NAME FILE --wav NAME FILE\n"
             "Events (after resources): --place NAME X Y DEPTH --play NAME\n"
             "Initializers run in input/member order. Duplicate modules fail.\n"
             "Libraries include all members. No implicit paths or lazy resolution.\n"
             "--extensions permits FlashVM channel requirements.\n"
             "--uncompressed writes FWS. The default is CWS with zlib compression.\n"
             "C embedding: include swl.h, link swl_core; callbacks own output policy.\n"
             "Exit: 0 success, 1 input/link/output failure, 2 usage error.");
        return 0;
    }
    if (argc >= 2 && !strcmp(argv[1], "inspect"))
    {
        return argc == 3 ? inspect_file(argv[2]) : 2;
    }
    if (argc >= 2 && !strcmp(argv[1], "symbols"))
    {
        return argc == 6 ? symbols(argv) : 2;
    }
    if (argc >= 2 && !strcmp(argv[1], "zws"))
    {
        return argc == 4 ? encode_zws(argv[2], argv[3]) : 2;
    }
    if (argc >= 2 && !strcmp(argv[1], "abc"))
    {
        return link_abc(argc, argv);
    }
    if (argc < 4 || (strcmp(argv[1], "link") && strcmp(argv[1], "archive")))
    {
        return 2;
    }
    archive = !strcmp(argv[1], "archive");
    if (!configure(argc, argv, archive, &options, &uncompressed))
    {
        fprintf(stderr, "swl: invalid or incomplete stage/resource options\n");
        return 2;
    }
    c = swl_create(&options);
    if (!c)
    {
        return 1;
    }
    if (archive)
    {
        objects = (SwlObject *)calloc((size_t)argc, sizeof(*objects));
        if (!objects)
        {
            ok = 0;
        }
    }
    for (i = 3; ok && i < argc; ++i)
    {
        unsigned char *data;
        size_t n;
        if (!archive && !strcmp(argv[i], "--size"))
        {
            i += 2;
            continue;
        }
        if (!archive && !strcmp(argv[i], "--fps"))
        {
            ++i;
            continue;
        }
        if (!archive && (!strcmp(argv[i], "--extensions") || !strcmp(argv[i], "--uncompressed")))
        {
            continue;
        }
        if (!archive && (!strcmp(argv[i], "--svg") || !strcmp(argv[i], "--jpeg") || !strcmp(argv[i], "--wav")))
        {
            const char *kind = argv[i], *name;
            if (i + 2 >= argc)
            {
                ok = 0;
                break;
            }
            name = argv[++i];
            data = read_file(argv[++i], &n);
            if (!data)
            {
                ok = 0;
                break;
            }
            ok = !strcmp(kind, "--svg")    ? swl_add_svg(c, name, data, n, error, sizeof(error))
                 : !strcmp(kind, "--jpeg") ? swl_add_jpeg(c, name, data, n, error, sizeof(error))
                                           : swl_add_wav(c, name, data, n, error, sizeof(error));
            free(data);
            continue;
        }
        if (!archive && !strcmp(argv[i], "--place"))
        {
            unsigned numbers[3] = {0, 0, 0};
            int j;
            const char *name;
            if (i + 4 >= argc)
            {
                ok = 0;
                break;
            }
            name = argv[++i];
            for (j = 0; j < 3; ++j)
            {
                const char *text = argv[++i];
                if (!*text)
                {
                    ok = 0;
                }
                for (; *text; ++text)
                {
                    if (*text < '0' || *text > '9' || numbers[j] > 65535 / 10 ||
                        numbers[j] * 10 + (unsigned)(*text - '0') > 65535)
                    {
                        ok = 0;
                        break;
                    }
                    numbers[j] = numbers[j] * 10 + (unsigned)(*text - '0');
                }
            }
            if (ok)
            {
                ok = swl_place(c, name, numbers[0], numbers[1], numbers[2], error, sizeof(error));
            }
            continue;
        }
        if (!archive && !strcmp(argv[i], "--play"))
        {
            if (i + 1 >= argc)
            {
                ok = 0;
                break;
            }
            ok = swl_play(c, argv[++i], error, sizeof(error));
            continue;
        }
        data = read_file(argv[i], &n);
        if (!data)
        {
            ok = 0;
            break;
        }
        if (archive)
        {
            objects[count].data = data;
            objects[count++].size = n;
        }
        else
        {
            ok = n >= 4 && !memcmp(data, "SWA1", 4) ? swl_add_archive(c, data, n, error, sizeof(error))
                                                    : swl_add_object(c, data, n, error, sizeof(error));
            free(data);
        }
    }
    if (ok)
    {
        if (archive)
        {
            ok = swl_archive(objects, count, publish, argv[2], error, sizeof(error));
        }
        else
        {
            ok = uncompressed ? swl_emit_uncompressed(c, publish, argv[2], error, sizeof(error))
                              : swl_emit(c, publish, argv[2], error, sizeof(error));
        }
    }
    while (count)
    {
        free((void *)objects[--count].data);
    }
    free(objects);
    swl_destroy(c);
    if (!ok)
    {
        fprintf(stderr, "swl: %s\n", error);
    }
    return ok ? 0 : 1;
}
