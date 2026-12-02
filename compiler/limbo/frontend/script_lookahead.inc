/* Copyright (c) 2026 bhgv
 * EN: Recognize declarations where script statements share the same prefix.
 * RU: Распознавание деклараций с общим префиксом инструкций скрипта.
 */


/* EN: Return the position after a name or pos if it is absent. Borrow scanner
 * bytes and advance over UTF-8 bytes only. The grammar validates the name.
 * RU: Вернуть позицию после имени либо pos при его отсутствии. Заимствовать
 * байты сканера. Допустимость имени проверяет грамматика. */
static long ScriptNameEnd(long pos)
{
    long start = pos;
    for (;; ++pos)
    {
        int ch = S_CurrentCh(pos);
        if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
              ch == '_' || ch >= 128 || (pos > start && ch >= '0' && ch <= '9')))
        {
            return pos;
        }
    }
}


/* EN: Skip one balanced parameter or type-argument sequence at pos. Ignore
 * trivia and quoted delimiters; return -1 for an unterminated sequence.
 * RU: Пропустить группу параметров или типов в позиции pos. Учитывать
 * пробелы, комментарии и кавычки. При обрыве вернуть -1. */
static long ScriptGroupEnd(long pos, int open, int close)
{
    unsigned depth = 1;
    int quote = 0;
    while (depth)
    {
        pos = quote ? pos + 1 : Trivia(pos + 1);
        int ch = S_CurrentCh(pos);
        if (!ch)
        {
            return -1;
        }
        if (quote)
        {
            if (ch == 92 && quote != 96 && S_CurrentCh(pos + 1))
            {
                ++pos;
            }
            else if (ch == quote)
            {
                quote = 0;
            }
        }
        else if (ch == 34 || ch == 39 || ch == 96)
        {
            quote = ch;
        }
        else if (ch == open)
        {
            ++depth;
        }
        else if (ch == close)
        {
            --depth;
        }
    }
    return Trivia(pos + 1);
}


/* EN: Resolve an identifier-started definition without changing lookahead.
 * The ordinary grammar consumes and validates the selected branch thereafter.
 * RU: Распознать определение с идентификатором в начале без чтения токена.
 * Выбранную ветвь затем читает и проверяет штатная грамматика. */
static int ScriptDefinitionAhead(int named)
{
    if (!named || LabelAhead())
    {
        return 0;
    }
    long pos = Trivia(S_NextPos + S_NextLen);
    int ch = S_CurrentCh(pos);
    while (ch == ',')
    {
        long start = Trivia(pos + 1);
        long end = ScriptNameEnd(start);
        if (end == start)
        {
            return 0;
        }
        pos = Trivia(end);
        ch = S_CurrentCh(pos);
    }
    if (ch == ':')
    {
        return S_CurrentCh(pos + 1) != '=';
    }
    for (;;)
    {
        if (S_CurrentCh(pos) == '[')
        {
            pos = ScriptGroupEnd(pos, '[', ']');
            if (pos < 0)
            {
                return 0;
            }
        }
        ch = S_CurrentCh(pos);
        if (ch != '.')
        {
            break;
        }
        long start = Trivia(pos + 1);
        long end = ScriptNameEnd(start);
        if (end == start)
        {
            return 0;
        }
        pos = Trivia(end);
    }
    if (ch != '(')
    {
        return 0;
    }
    pos = ScriptGroupEnd(pos, '(', ')');
    if (pos < 0)
    {
        return 0;
    }
    ch = S_CurrentCh(pos);
    return ch == '{' || ch == ':' || WordAt(pos, "for") || WordAt(pos, "raises");
}
