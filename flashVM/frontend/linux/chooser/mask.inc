/* Copyright (c) 2026 bhgv
 * EN: Bounded glob matching, including comma alternatives in braces.
 * RU: Ограниченная проверка шаблонов, включая варианты через запятую в скобках.
 */


/* EN: Expand one brace group at a time; limit all recursive calls, not just
 * successful leaves. Match slash literally when path_mode is set.
 * RU: Раскрывать одну группу за раз; ограничить все вызовы, а не только
 * успешные ветви. В режиме пути косая черта совпадает только буквально. */
static int glob_branch(const char *pattern, const char *name, int path_mode, unsigned int *budget)
{
    const char *open = 0, *close = 0, *p, *start;
    unsigned int nested = 0;
    int bracket = 0;
    if (!*budget)
    {
        return 0;
    }
    --*budget;
    for (p = pattern; *p; ++p)
    {
        if (*p == '[')
        {
            bracket = 1;
        }
        else if (*p == ']')
        {
            bracket = 0;
        }
        else if (!bracket && *p == '{')
        {
            if (!nested++)
            {
                open = p;
            }
        }
        else if (!bracket && *p == '}' && nested && !--nested)
        {
            close = p;
            break;
        }
    }
    if (!open || !close)
    {
        return fnmatch(pattern, name, path_mode ? FNM_PATHNAME : 0) == 0;
    }
    /* EN/RU: Split only at the current brace level / Разделить только на этом уровне. */
    nested = 0;
    bracket = 0;
    start = open + 1;
    for (p = start; p <= close && *budget; ++p)
    {
        if (*p == '[')
        {
            bracket = 1;
        }
        else if (*p == ']')
        {
            bracket = 0;
        }
        else if (!bracket && *p == '{')
        {
            ++nested;
        }
        else if (!bracket && *p == '}' && nested)
        {
            --nested;
        }
        if (p == close || (!bracket && !nested && *p == ','))
        {
            char branch[PATH_CAP];
            size_t prefix = (size_t)(open - pattern);
            size_t part = (size_t)(p - start);
            size_t suffix = strlen(close + 1);
            if (prefix + part + suffix < sizeof(branch))
            {
                memcpy(branch, pattern, prefix);
                memcpy(branch + prefix, start, part);
                memcpy(branch + prefix + part, close + 1, suffix + 1);
                if (glob_branch(branch, name, path_mode, budget))
                {
                    return 1;
                }
            }
            start = p + 1;
        }
    }
    return 0;
}


/* EN: Match a filename or relative path; report exhausted expansion work.
 * RU: Сопоставить имя или путь, сообщая об исчерпании бюджета вариантов. */
static int glob_matches_checked(const char *pattern, const char *name, int path_mode, int *partial)
{
    unsigned int budget = MAX_MASK_BRANCHES;
    int match = glob_branch(pattern, name, path_mode, &budget);
    if (!match && !budget)
    {
        *partial = 1;
    }
    return match;
}
