/* Copyright (c) 2027 bhgv
 * EN: Parse the ABC command and choose a Player or AIR output.
 * RU: Разобрать команду ABC и выбрать вывод для Player или AIR.
 */


/* EN: Select an explicit target and wire encoding after the two paths.
 * RU: Выбрать явную версию и представление после двух путей. */
static int link_abc(int argc, char **argv)
{
    unsigned version = 9;
    SwlAbcEncoding encoding = SWL_ABC_CWS;
    SwlOptions stage = {550, 400, 12, 0};
    const char *document = NULL;
    const char *scene = NULL;
    int air = 0;
    int seen_version = 0, seen_encoding = 0, seen_size = 0, seen_fps = 0;
    if (argc < 4)
    {
        return 2;
    }
    for (int i = 4; i < argc; ++i)
    {
        if ((!strcmp(argv[i], "--swf-version") || !strcmp(argv[i], "--air-swf-version")) &&
            !seen_version && i + 1 < argc)
        {
            air = !strcmp(argv[i], "--air-swf-version");
            const char *value = argv[++i];
            /* EN: Only exact supported decimal versions; no overflow or promotion.
             * RU: Только точные поддерживаемые версии; без переполнения и повышения. */
            if (*value == '0' || !decimal(value, air ? 51U : SWL_ABC_MAX_VERSION, &version) ||
                (air ? !swl_is_air_target(version) : version < SWL_ABC_MIN_VERSION))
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
    if (air)
    {
        if (encoding == SWL_ABC_ZWS)
        {
            return 2;
        }
        encoding = encoding == SWL_ABC_FWS ? SWL_ABC_AIR_FWS : SWL_ABC_AIR_CWS;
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
