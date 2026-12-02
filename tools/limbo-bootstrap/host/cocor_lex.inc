/* Copyright (c) 2026 bhgv
 * EN: Decode the tokens selected by Coco/R with the retained Limbo literal decoders.
 * RU: Декодирование выбранных Coco/R токенов штатными декодерами литералов Limbo. */


/* EN: Keep the real file and physical line from a retained diagnostic.
 * line and text are borrowed. A generated position has no workspace target.
 * RU: Сохранить настоящий файл и физическую строку диагностики.
 * line и text заимствуются. У синтетической позиции нет файла для перехода. */
static void save_workspace_error(Line line, const char *text)
{
    if (limbo_workspace_enabled() && nfiles && line.line >= 0)
    {
        Fline source = fline(line.line);
        File *file = source.file;
        const char *authored = limbo_script_path(file->name);
        if (authored != file->name)
        {
            limbo_workspace_error(authored, source.line, -1, text);
        }
        else if (file->act && strcmp(file->name, LIMBO_SCRIPT_GENERATED))
        {
            limbo_workspace_error(file->act, sourceline((Long)source.line + file->actoff), -1, text);
        }
        else
        {
            limbo_workspace_error(file->name, source.line, -1, text);
        }
    }
}


/* EN: Consume scanner trivia, retaining the existing #line and inclusion coordinates.
 * RU: Прочитать пропуски сканера, сохраняя координаты #line и включений. */
static void cocor_trivia(vlong end)
{
    while (Boffset(bin) < end)
    {
        int ch = Getc();
        if (ch == '#')
        {
            if (lexcom() < 0)
            {
                return;
            }
        }
        else if (ch == '\n')
        {
            lineno++;
            linepos = Linestart;
        }
        else if (ch == Beof)
        {
            fatal("unexpected end of checked Limbo source");
        }
    }
}


/* EN: Map a bounded punctuation span to the retained semantic parser's token numbers.
 * RU: Преобразовать разделитель в номер токена семантического парсера. */
static int cocor_symbol(int first, size_t length)
{
    char spelling[5];
    size_t index;
    Keywd *keyword;
    if (cmap(first) & Malpha)
    {
        return lexid(first);
    }
    if (length == 1)
    {
        return first;
    }
    if (length >= sizeof(spelling))
    {
        fatal("unexpected Coco/R operator width");
        return Leof;
    }
    spelling[0] = first;
    for (index = 1; index < length; index++)
    {
        spelling[index] = Getc();
    }
    spelling[length] = 0;
    for (keyword = tokwords; keyword->name; keyword++)
    {
        if (!strcmp(keyword->name, spelling))
        {
            return keyword->token;
        }
    }
    fatal("unrecognized Coco/R operator %s", spelling);
    return Leof;
}


/* EN: Decode one already scanned token and update the legacy source location.
 * RU: Декодировать один токен сканера и обновить координату исходника. */
static int cocor_lex(void)
{
    /* A Coco/R <-= span is represented by two semantic tokens. The parser
     * cannot switch include files until both tokens have been read. */
    LimboTokenSpan span;
    int first, result;
    if (!bin)
    {
        return Leof;
    }
    if (cocor_pending_assign)
    {
        cocor_pending_assign = 0;
        interface_offset = Boffset(bin);
        yylval.tok.src.start = curline();
        return Getc();
    }
    while (!limbo_cocor_next(bin, &span))
    {
        cocor_trivia((vlong)span.offset);
        limbo_cocor_close(bin);
        if (!bstack)
        {
            bin = nil;
            return Leof;
        }
        popinclude();
    }
    cocor_trivia((vlong)span.offset);
    if (Boffset(bin) != (vlong)span.offset)
    {
        fatal("Coco/R token reader moved past a source boundary");
    }
    interface_offset = Boffset(bin);
    yylval.tok.src.start = curline();
    switch (span.kind)
    {
        case LIMBO_TOKEN_NUMBER:
            result = lexnum(Getc());
            break;
        case LIMBO_TOKEN_TEXT:
            lexstring(Getc() == '`');
            result = Lsconst;
            break;
        case LIMBO_TOKEN_CHARACTER:
            /* The shared UTF-8/escape reader supplies the character value. */
            result = lex();
            break;
        default:
            first = getrune();
            if (first == '<' && span.length == 3)
            {
                if (Getc() == '-')
                {
                    result = Lcomm;
                    cocor_pending_assign = 1;
                    break;
                }
                unGetc();
            }
            result = cocor_symbol(first, span.length);
            break;
    }
    if (Boffset(bin) != (vlong)(span.offset + span.length - cocor_pending_assign))
    {
        fatal("Coco/R and Limbo literal decoder disagree at %L", curline());
    }
    return result;
}
