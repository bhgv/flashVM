# Copyright (c) 2027 bhgv
# EN: Nonrecursive matching of bounded wildcard alternatives in a VFS basename.
# RU: Сопоставление имени VFS с ограниченным набором масок без рекурсии.

ViewerMaskLimit: con 128; # Unicode scalars per pattern / Символов в маске.
ViewerMaskChoices: con 32; # Maximum expanded alternatives / Вариантов после раскрытия.


# EN: Fold ASCII and Russian letters for masks and file extensions. Keep the
# original spelling of directory records for display and subsequent access.
# RU: Свести регистр латиницы ASCII и русских букв в масках и расширениях.
# При показе и открытии использовать исходное имя из каталога.
viewerfold(s: string): string
{
    for (i := 0; i < len s; i++) {
        c := s[i];
        if ((c >= 'A' && c <= 'Z') || (c >= 'А' && c <= 'Я')) {
            s[i] = c+32;
        } else if (c == 'Ё') {
            s[i] = 'ё';
        }
    }
    return s;
}


# EN: Expand comma-separated brace lists iteratively. Reject nested lists,
# controls, separators and excessive expansion. Empty input shows all files.
# RU: Раскрыть списки через запятую в фигурных скобках. Отклонить вложенные
# списки, управляющие знаки, разделители и избыток вариантов. Пустая маска — все.
viewermasks(input: string): list of string
{
    if (len input > ViewerMaskLimit) {
        return nil;
    }
    if (input == "") {
        return "*" :: nil;
    }
    pending := viewerfold(input) :: nil;
    result: list of string;
    count := 1;
    while (pending != nil) {
        s := hd pending;
        pending = tl pending;
        open := -1;
        for (i := 0; i < len s; i++) {
            if (s[i] < ' ' || s[i] == '/') {
                return nil;
            }
            if (s[i] == '{') {
                if (open >= 0) {
                    return nil;
                }
                open = i;
            } else if (s[i] == '}') {
                if (open < 0) {
                    return nil;
                }
                first := open+1;
                count--;
                for (j := first; j <= i; j++) {
                    if (s[j] == ',' || j == i) {
                        count++;
                        if (count > ViewerMaskChoices || j == first) {
                            return nil;
                        }
                        pending = (s[:open] + s[first:j] + s[i+1:]) :: pending;
                        first = j+1;
                    }
                }
                open = -2;
                break;
            }
        }
        if (open >= 0) {
            return nil;
        }
        if (open == -1) {
            result = s :: result;
        }
    }
    return result;
}


# EN: Match one scalar c at pattern index i. Return the next index or -1.
# An unclosed class matches a literal opening bracket while typing.
# RU: Сопоставить символ c в позиции i. Вернуть следующий индекс либо -1.
# При наборе незакрытый класс обозначает саму открывающую скобку.
vieweratom(pattern: string, i, c: int): int
{
    if (i >= len pattern) {
        return -1;
    }
    if (pattern[i] == '[') {
        k := i+1;
        negative := k < len pattern && (pattern[k] == '!' || pattern[k] == '^');
        if (negative) {
            k++;
        }
        match := 0;
        while (k < len pattern && pattern[k] != ']') {
            low := pattern[k++];
            high := low;
            if (k+1 < len pattern && pattern[k] == '-' && pattern[k+1] != ']') {
                high = pattern[k+1];
                k += 2;
            }
            if (low <= c && c <= high) {
                match = 1;
            }
        }
        if (k < len pattern) {
            if (match != negative) {
                return k+1;
            }
            return -1;
        }
    }
    if (pattern[i] == '?' || pattern[i] == c) {
        return i+1;
    }
    return -1;
}


# EN: Test the whole name against each expanded mask. A single remembered
# star advances monotonically through the name, without recursive branching.
# RU: Проверить всё имя по каждой маске. Запоминать последнюю звёздочку
# и продвигать её по имени без рекурсивного перебора.
viewermatch(masks: list of string, name: string): int
{
    name = viewerfold(name);
    for (; masks != nil; masks = tl masks) {
        pattern := hd masks;
        i := 0;
        j := 0;
        star := -1;
        saved := 0;
        while (j < len name) {
            if (i < len pattern && pattern[i] == '*') {
                i++;
                star = i;
                saved = j;
                continue;
            }
            next := vieweratom(pattern, i, name[j]);
            if (next >= 0) {
                i = next;
                j++;
            } else if (star >= 0) {
                i = star;
                saved++;
                j = saved;
            } else {
                break;
            }
        }
        while (i < len pattern && pattern[i] == '*') {
            i++;
        }
        if (j == len name && i == len pattern) {
            return 1;
        }
    }
    return 0;
}


# EN: Compile slash-separated masks once. Each intermediate component
# consumes exactly one directory. A leading **/ is handled by the caller.
# RU: Один раз разобрать маски пути. Каждый промежуточный компонент
# соответствует одному каталогу. Начальное **/ разбирает вызывающая функция.
filecomponents(mask: string): array of list of string
{
    if (len mask > ViewerMaskLimit) {
        return nil;
    }
    count := 1;
    for (i := 0; i < len mask; i++) {
        if (mask[i] == '/') {
            count++;
        }
    }
    patterns := array[count] of list of string;
    start := 0;
    part := 0;
    for (i = 0; i <= len mask; i++) {
        if (i == len mask || mask[i] == '/') {
            name := mask[start:i];
            if (name == "." || name == ".." || (name == "" && i < len mask)) {
                return nil;
            }
            patterns[part] = viewermasks(name);
            if (patterns[part] == nil) {
                return nil;
            }
            start = i+1;
            part++;
        }
    }
    return patterns;
}


# EN: Try the native scalar matcher for each expanded alternative. The fallback
# retains exact behavior with old hosts, long names and unsupported snapshots.
# RU: Сопоставить раскрытые варианты нативно. Старый хост, длинные имена
# и недоступные снимки обрабатывает прежний разбор Limbo.
viewermatchfast(blocks: Filebytes, masks: list of string, name: string): int
{
    if (blocks != nil) {
        bytes := array of byte name;
        for (prior := masks; prior != nil; prior = tl prior) {
            result := blocks->matchName(array of byte (hd prior), bytes);
            if (result == 1) {
                return 1;
            }
            if (result < 0) {
                return viewermatch(masks, name);
            }
        }
        return 0;
    }
    return viewermatch(masks, name);
}
