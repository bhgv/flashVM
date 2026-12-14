/* Copyright (c) 2026 bhgv
 * EN: Recognize E4X markup in the XML lexical goal selected by Coco/R.
 * RU: Разбирать разметку E4X в лексическом режиме XML, выбранном Coco/R.
 */

typedef enum
{
    E4X_NAME,      /* Element or attribute name. / Имя элемента или атрибута. */
    E4X_ATTRIBUTE, /* Unquoted attribute interpolation. / Подстановка значения атрибута. */
    E4X_CONTENT    /* Markup content interpolation. / Подстановка содержимого. */
} E4XPart;



/* EN: Advance pos over raw XML whitespace. / RU: Пропустить пробельные байты XML от pos. */
static long XmlSpace(long pos)
{
    while (E4X_BYTE(pos) == ' ' || E4X_BYTE(pos) == 9 || E4X_BYTE(pos) == 10 ||
           E4X_BYTE(pos) == 13)
    {
        ++pos;
    }
    return pos;
}


/* EN: Compare text at pos without consuming bytes. / RU: Сравнить text в pos без чтения лексемы. */
static int XmlAt(long pos, const char *text)
{
    while (*text)
    {
        if (E4X_BYTE(pos++) != (unsigned char)*text++)
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Decode already validated UTF-8 and advance pos. / RU: Декодировать проверенный UTF-8 и изменить pos. */
static unsigned long XmlCode(long *pos)
{
    unsigned long value = (unsigned char)E4X_BYTE((*pos)++);
    int count = 0;
    if (value >= 240)
    {
        value &= 7;
        count = 3;
    }
    else if (value >= 224)
    {
        value &= 15;
        count = 2;
    }
    else if (value >= 192)
    {
        value &= 31;
        count = 1;
    }
    while (count--)
    {
        value = value * 64 + ((unsigned char)E4X_BYTE((*pos)++) & 63);
    }
    return value;
}


/* EN: Check XML 1.0 NameStartChar. / RU: Проверить начальный символ имени XML 1.0. */
static int XmlStart(unsigned long c)
{
    return c == ':' || c == '_' || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
           (c >= 0xc0 && c <= 0xd6) || (c >= 0xd8 && c <= 0xf6) ||
           (c >= 0xf8 && c <= 0x2ff) || (c >= 0x370 && c <= 0x37d) ||
           (c >= 0x37f && c <= 0x1fff) || (c >= 0x200c && c <= 0x200d) ||
           (c >= 0x2070 && c <= 0x218f) || (c >= 0x2c00 && c <= 0x2fef) ||
           (c >= 0x3001 && c <= 0xd7ff) || (c >= 0xf900 && c <= 0xfdcf) ||
           (c >= 0xfdf0 && c <= 0xfffd) || (c >= 0x10000 && c <= 0xeffff);
}


/* EN: Return the end of the lexical name at pos. / RU: Вернуть конец лексического имени от pos. */
static long XmlName(long pos)
{
    long next = pos;
    unsigned long c = XmlCode(&next);
    if (!XmlStart(c))
    {
        return pos;
    }
    do
    {
        pos = next;
        c = XmlCode(&next);
    } while (XmlStart(c) || c == '-' || c == '.' || (c >= '0' && c <= '9') ||
             c == 0xb7 || (c >= 0x300 && c <= 0x36f) || (c >= 0x203f && c <= 0x2040));
    return pos;
}


/* EN: Check XML 1.0 character range. / RU: Проверить допустимый символ XML 1.0. */
static int XmlChar(unsigned long c)
{
    return c == 9 || c == 10 || c == 13 || (c >= 32 && c <= 0xd7ff) ||
           (c >= 0xe000 && c <= 0xfffd) || (c >= 0x10000 && c <= 0x10ffff);
}


/* EN: Validate a reference at pos and return its end or -1.
 * RU: Проверить ссылку от pos и вернуть её конец либо -1. */
static long XmlReference(long pos)
{
    long end;
    if (E4X_BYTE(++pos) != '#')
    {
        end = XmlName(pos);
        return end != pos && E4X_BYTE(end) == ';' ? end + 1 : -1;
    }
    {
        unsigned long value = 0;
        int base = 10, digit, count = 0, ch;
        ++pos;
        if (E4X_BYTE(pos) == 'x')
        {
            base = 16;
            ++pos;
        }
        while ((ch = E4X_BYTE(pos)) != ';')
        {
            digit = ch >= '0' && ch <= '9'   ? ch - '0'
                    : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10
                    : ch >= 'A' && ch <= 'F' ? ch - 'A' + 10
                                             : -1;
            if (digit < 0 || digit >= base || value > (0x10ffffUL - digit) / base)
            {
                return -1;
            }
            value = value * base + digit;
            ++count;
            ++pos;
        }
        return count && XmlChar(value) ? pos + 1 : -1;
    }
}


/* EN: Scan comment text at pos to its legal closing delimiter or -1.
 * RU: Найти конец комментария от pos либо вернуть -1. */
static long XmlComment(long pos)
{
    while (E4X_BYTE(pos))
    {
        long next = pos;
        if (XmlAt(pos, "--"))
        {
            return XmlAt(pos, "-->") ? pos + 3 : -1;
        }
        if (!XmlChar(XmlCode(&next)))
        {
            return -1;
        }
        pos = next;
    }
    return -1;
}


/* EN: Recognize the end delimiter for markup starting at pos. Return -1 at an incomplete end.
 * RU: Найти разделитель end для разметки от pos, вернуть -1 при обрыве. */
static long XmlUntil(long pos, const char *end)
{
    while (E4X_BYTE(pos))
    {
        if (XmlAt(pos, end))
        {
            return pos + (long)strlen(end);
        }
        {
            long next = pos;
            if (!XmlChar(XmlCode(&next)))
            {
                return -1;
            }
            pos = next;
        }
    }
    return -1;
}


/* EN: Recognize one element, auxiliary node or list at pos, under the parser nesting guard.
 * Return its end or -1 on invalid syntax.
 * RU: Разобрать элемент, служебный узел или список от pos с пределом вложенности.
 * Вернуть конец разметки либо -1 при ошибке синтаксиса. */
static long XmlElement(long pos)
{
    long open, open_end, close, close_end, next;
    int dynamic = 0, list = 0, ch;
    if (!E4X_ENTER())
    {
        return -1;
    }
    if (XmlAt(pos, "<!--"))
    {
        next = XmlComment(pos + 4);
    }
    else if (XmlAt(pos, "<![CDATA["))
    {
        next = XmlUntil(pos + 9, "]]>");
    }
    else if (XmlAt(pos, "<?"))
    {
        next = XmlName(pos + 2);
        if (next == pos + 2 || (XmlSpace(next) == next && !XmlAt(next, "?>")))
        {
            next = -1;
        }
        else if (next - pos == 5 &&
                 (E4X_BYTE(pos + 2) == 'x' || E4X_BYTE(pos + 2) == 'X') &&
                 (E4X_BYTE(pos + 3) == 'm' || E4X_BYTE(pos + 3) == 'M') &&
                 (E4X_BYTE(pos + 4) == 'l' || E4X_BYTE(pos + 4) == 'L'))
        {
            next = -1;
        }
        else
        {
            next = XmlUntil(next, "?>");
        }
    }
    else
    {
        open = ++pos;
        if (E4X_BYTE(pos) == '>')
        {
            list = 1;
            open_end = pos;
        }
        else if (E4X_BYTE(pos) == '{')
        {
            dynamic = 1;
            open_end = pos = E4X_EXPRESSION(pos, E4X_NAME);
            if (pos < 0)
            {
                E4X_LEAVE();
                return -1;
            }
        }
        else
        {
            open_end = XmlName(pos);
            if (open_end == pos)
            {
                E4X_LEAVE();
                return -1;
            }
            pos = open_end;
        }
        for (;;)
        {
            next = XmlSpace(pos);
            if (XmlAt(next, "/>"))
            {
                E4X_LEAVE();
                return list ? -1 : next + 2;
            }
            if (E4X_BYTE(next) == '>')
            {
                pos = next + 1;
                break;
            }
            if (list || next == pos)
            {
                E4X_LEAVE();
                return -1;
            }
            pos = next;
            if (E4X_BYTE(pos) == '{')
            {
                pos = E4X_EXPRESSION(pos, E4X_NAME);
            }
            else
            {
                next = XmlName(pos);
                if (next == pos)
                {
                    E4X_LEAVE();
                    return -1;
                }
                pos = next;
            }
            if (pos < 0)
            {
                E4X_LEAVE();
                return -1;
            }
            pos = XmlSpace(pos);
            if (E4X_BYTE(pos++) != '=')
            {
                E4X_LEAVE();
                return -1;
            }
            pos = XmlSpace(pos);
            ch = E4X_BYTE(pos);
            if (ch == '{')
            {
                pos = E4X_EXPRESSION(pos, E4X_ATTRIBUTE);
            }
            else if (ch == 34 || ch == 39)
            {
                ++pos;
                while (E4X_BYTE(pos) && E4X_BYTE(pos) != ch &&
                       E4X_BYTE(pos) != '<')
                {
                    if (E4X_BYTE(pos) == '&')
                    {
                        pos = XmlReference(pos);
                        if (pos < 0)
                        {
                            break;
                        }
                    }
                    else
                    {
                        long end = pos;
                        if (!XmlChar(XmlCode(&end)))
                        {
                            pos = -1;
                            break;
                        }
                        pos = end;
                    }
                }
                if (pos < 0 || E4X_BYTE(pos++) != ch)
                {
                    E4X_LEAVE();
                    return -1;
                }
            }
            else
            {
                E4X_LEAVE();
                return -1;
            }
            if (pos < 0)
            {
                E4X_LEAVE();
                return -1;
            }
        }
        for (;;)
        {
            ch = E4X_BYTE(pos);
            if (!ch)
            {
                E4X_LEAVE();
                return -1;
            }
            if (XmlAt(pos, "</"))
            {
                close = pos + 2;
                if (E4X_BYTE(close) == '{')
                {
                    if (list)
                    {
                        E4X_LEAVE();
                        return -1;
                    }
                    close_end = E4X_EXPRESSION(close, E4X_NAME);
                    if (close_end < 0)
                    {
                        E4X_LEAVE();
                        return -1;
                    }
                }
                else
                {
                    close_end = XmlName(close);
                    if ((!list && close_end == close) ||
                        (list && E4X_BYTE(close) != '>'))
                    {
                        E4X_LEAVE();
                        return -1;
                    }
                    if (!dynamic && (open_end - open != close_end - close))
                    {
                        E4X_LEAVE();
                        return -1;
                    }
                    if (!dynamic)
                    {
                        long i;
                        for (i = 0; i < open_end - open; ++i)
                        {
                            if (E4X_BYTE(open + i) != E4X_BYTE(close + i))
                            {
                                E4X_LEAVE();
                                return -1;
                            }
                        }
                    }
                }
                next = XmlSpace(close_end);
                if (E4X_BYTE(next) != '>')
                {
                    E4X_LEAVE();
                    return -1;
                }
                E4X_LEAVE();
                return next + 1;
            }
            if (ch == '<')
            {
                pos = XmlElement(pos);
            }
            else if (ch == '{')
            {
                pos = E4X_EXPRESSION(pos, E4X_CONTENT);
            }
            else if (ch == '&')
            {
                pos = XmlReference(pos);
            }
            else if (XmlAt(pos, "]]>"))
            {
                pos = -1;
            }
            else
            {
                long end = pos;
                pos = XmlChar(XmlCode(&end)) ? end : -1;
            }
            if (pos < 0)
            {
                E4X_LEAVE();
                return -1;
            }
        }
    }
    E4X_LEAVE();
    return next;
}
