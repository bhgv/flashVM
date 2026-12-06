/* Copyright (c) 2026 bhgv
 * EN: Look ahead through View references without evaluating or consuming them.
 * RU: Просматривать ссылки View без вычисления или чтения токенов. */


/* EN: Match one operator at an already identified byte offset.
 * RU: Сопоставить оператор по уже найденному смещению. */
static int target_operator(long at, const char *text)
{
    while (*text)
    {
        if (S_CurrentCh(at++) != (unsigned char)*text++)
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Skip one complete computed key, including nested brackets and quoted strings.
 * RU: Пропустить вычисляемый ключ с вложенными скобками и строками. */
static long after_target_index(long at)
{
    unsigned depth = 1;
    int quote = 0;
    while (depth)
    {
        if (!quote)
        {
            at = next_word_offset(at);
        }
        const int c = S_CurrentCh(at++);
        if (c <= 0)
        {
            return -1;
        }
        if (quote)
        {
            if (c == '\\' && S_CurrentCh(at) > 0)
            {
                ++at;
            }
            else if (c == quote)
            {
                quote = 0;
            }
        }
        else if (c == '"' || c == '\'')
        {
            quote = c;
        }
        else if (c == '[')
        {
            ++depth;
        }
        else if (c == ']')
        {
            --depth;
        }
    }
    return at;
}


/* EN: Recognize the ASCII identifier profile of the executable View grammar.
 * RU: Распознать ASCII-идентификатор исполняемого профиля View. */
static int target_ident(int c)
{
    return c == '_' || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}


/* EN: Recognize an assignment or suffix change after an ordinary member chain.
 * RU: Найти присваивание или суффиксное изменение после цепочки членов. */
int emit_target_ahead(int postfix)
{
    if (!target_ident(S_CurrentCh(S_NextPos)))
    {
        return 0;
    }
    long at = next_word_offset(S_NextPos + S_NextLen);
    for (;; at = next_word_offset(at))
    {
        const int c = S_CurrentCh(at);
        if (c == '.')
        {
            at = next_word_offset(at + 1);
            if (!target_ident(S_CurrentCh(at)))
            {
                return 0;
            }
            while (target_ident(S_CurrentCh(at)) || (S_CurrentCh(at) >= '0' && S_CurrentCh(at) <= '9'))
            {
                ++at;
            }
        }
        else if (c == '[')
        {
            at = after_target_index(at + 1);
            if (at < 0)
            {
                return 0;
            }
        }
        else
        {
            break;
        }
    }
    if (postfix)
    {
        return target_operator(at, "++") || target_operator(at, "--");
    }
    if (S_CurrentCh(at) == '=')
    {
        const int next = S_CurrentCh(at + 1);
        return next != '=' && next != '>';
    }
    static const char *const operations[] = {"+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=", ">>>="};
    for (unsigned index = 0; index < sizeof(operations) / sizeof(*operations); ++index)
    {
        if (target_operator(at, operations[index]))
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Recognize ++ or -- at the expression's initial token.
 * RU: Распознать ++ или -- в первом токене выражения. */
int emit_update_prefix_ahead(void)
{
    return target_operator(S_NextPos, "++") || target_operator(S_NextPos, "--");
}
