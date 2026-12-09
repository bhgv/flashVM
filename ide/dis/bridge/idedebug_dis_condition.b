# Copyright (c) 2026 bhgv
# EN: Compile read-only Limbo breakpoint expressions into exact native operands.
# RU: Компилировать условия точек Limbo в точные нативные операнды для чтения.


# EN: Own the bounded expression cursor and declared slots for one instruction.
# RU: Хранить курсор ограниченного выражения и объявленные поля для одной инструкции.
DisPredicate: adt
{
    text: string;           # Original condition in the IDE.
    at: int;                # Next Limbo character index.
    slots: list of string;  # Copied offset, type and name records from the source map.
    nodes: int;             # Number of emitted comparison and Boolean nodes.
    comparisons: int;       # Number of emitted comparison nodes.
    error: string;          # Diagnostic for the first unresolved operand.
};


# EN: Compile the entire input using the supplied frame declarations. Nothing is sent on failure.
# RU: Скомпилировать всё выражение по объявлениям кадра. При ошибке команда не отправляется.
discondition(text, slots: string): (string, string)
{
    (nil, entries) := sys->tokenize(slots, ";");
    if (len array of byte text > 256) {
        return (nil, "A conditional Dis point can contain up to 256 UTF-8 bytes.");
    }
    parser := ref DisPredicate(text, 0, entries, 0, 0, nil);
    plan := disconditionor(parser, 0);
    disconditionspace(parser);
    if (plan != nil && parser.at == len text && parser.nodes <= 24 && parser.comparisons <= 8) {
        return (plan, nil);
    }
    if (parser.error != nil) {
        return (nil, parser.error);
    }
    return (nil, "Use up to eight comparisons of locals, fields or array elements, joined by &&, || and !.");
}


# EN: Advance past horizontal whitespace within a single source condition.
# RU: Пропустить горизонтальные пробелы в однострочном условии.
disconditionspace(parser: ref DisPredicate)
{
    while (parser.at < len parser.text && (parser.text[parser.at] == ' ' || parser.text[parser.at] == '\t')) {
        parser.at++;
    }
}


# EN: Consume the fixed token at the cursor when present.
# RU: Прочитать фиксированный токен в позиции курсора при наличии.
disconditiontake(parser: ref DisPredicate, token: string): int
{
    disconditionspace(parser);
    end := parser.at + len token;
    if (end > len parser.text || parser.text[parser.at:end] != token) {
        return 0;
    }
    parser.at = end;
    return 1;
}


# EN: Consume an identifier, permitting UTF-8 source names checked against the map.
# RU: Прочитать идентификатор с поддержкой имён UTF-8, сверяемых по карте.
disconditionname(parser: ref DisPredicate): string
{
    disconditionspace(parser);
    start := parser.at;
    while (parser.at < len parser.text) {
        ch := parser.text[parser.at];
        if (ch == '_' || ch >= 128 || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
            (parser.at > start && ch >= '0' && ch <= '9')) {
            parser.at++;
        } else {
            break;
        }
    }
    return parser.text[start:parser.at];
}


# EN: Resolve an exact declared name and reject shared or ambiguous frame offsets.
# RU: Найти точное объявление по имени и отклонить неоднозначные смещения кадра.
disconditionslot(parser: ref DisPredicate, name: string): (string, string)
{
    offset, kind: string;
    for (slots := parser.slots; slots != nil; slots = tl slots) {
        (n, fields) := sys->tokenize(hd slots, ":");
        if (n == 3 && symbolunhex(hd tl tl fields) == name) {
            if (offset != nil) {
                return (nil, nil);
            }
            offset = hd fields;
            kind = hd tl fields;
        }
    }
    uses := 0;
    for (entries := parser.slots; entries != nil; entries = tl entries) {
        (n, parts) := sys->tokenize(hd entries, ":");
        if (n == 3 && hd parts == offset) {
            ++uses;
        }
    }
    if (uses != 1) {
        return (nil, nil);
    }
    return (offset, kind);
}


# EN: Read decimal digits and return their count.
# RU: Прочитать десятичные цифры и вернуть их количество.
disconditiondigits(parser: ref DisPredicate): int
{
    start := parser.at;
    while (parser.at < len parser.text && parser.text[parser.at] >= '0' && parser.text[parser.at] <= '9') {
        parser.at++;
    }
    return parser.at - start;
}


# EN: Copy one signed decimal literal, optionally with a real fraction and exponent.
# RU: Скопировать знаковый десятичный литерал с необязательной дробью и экспонентой.
disconditionnumber(parser: ref DisPredicate, floating: int): string
{
    disconditionspace(parser);
    start := parser.at;
    if (parser.at < len parser.text && parser.text[parser.at] == '+') {
        parser.at++;
        start = parser.at;
    } else if (parser.at < len parser.text && parser.text[parser.at] == '-') {
        parser.at++;
    }
    if (disconditiondigits(parser) == 0) {
        return nil;
    }
    if (floating && parser.at < len parser.text && parser.text[parser.at] == '.') {
        parser.at++;
        if (disconditiondigits(parser) == 0) {
            return nil;
        }
    }
    if (floating && parser.at < len parser.text && (parser.text[parser.at] == 'e' || parser.text[parser.at] == 'E')) {
        parser.at++;
        if (parser.at < len parser.text && (parser.text[parser.at] == '-' || parser.text[parser.at] == '+')) {
            parser.at++;
        }
        if (disconditiondigits(parser) == 0) {
            return nil;
        }
    }
    if (parser.at - start > 32) {
        return nil;
    }
    return parser.text[start:parser.at];
}


# EN: Translate a source comparison token into the one-byte native operation.
# RU: Перевести оператор сравнения исходника в однобайтовую команду.
disconditionop(parser: ref DisPredicate): string
{
    if (disconditiontake(parser, "==")) {
        return "e";
    }
    if (disconditiontake(parser, "!=")) {
        return "n";
    }
    if (disconditiontake(parser, "<=")) {
        return "L";
    }
    if (disconditiontake(parser, ">=")) {
        return "G";
    }
    if (disconditiontake(parser, "<")) {
        return "l";
    }
    if (disconditiontake(parser, ">")) {
        return "g";
    }
    return nil;
}


# EN: Read guarded record fields and constant subscripts into an exact hex Watch path.
# RU: Преобразовать поля записей и постоянные индексы в точный путь Watch в hex.
disconditionpath(parser: ref DisPredicate, name: string): string
{
    path := symbolhex(name);
    for (depth := 0; depth < 8; ++depth) {
        part: string;
        if (disconditiontake(parser, ".")) {
            part = disconditionname(parser);
            if (part == nil) {
                return nil;
            }
        } else if (disconditiontake(parser, "[")) {
            disconditionspace(parser);
            begin := parser.at;
            length := disconditiondigits(parser);
            index := parser.text[begin:parser.at];
            if (length == 0 || length > 10 || big index > big 2147483647 || !disconditiontake(parser, "]")) {
                return nil;
            }
            part = "[" + string int index + "]";
        } else {
            break;
        }
        path += "/" + symbolhex(part);
    }
    return path;
}


# EN: Compile a comparison; member types are confirmed through the runtime's exact symbol map.
# RU: Скомпилировать сравнение; типы полей сверяются по точной карте символов рантайма.
disconditionleaf(parser: ref DisPredicate): string
{
    returned := disconditiontake(parser, "$return");
    name := "$return";
    if (!returned) {
        name = disconditionname(parser);
    }
    if (name == nil) {
        return nil;
    }
    (offset, kind) := disconditionslot(parser, name);
    if (offset == nil && !returned) {
        parser.error = "Unknown or ambiguous local at this breakpoint: " + name;
        return nil;
    }
    path := disconditionpath(parser, name);
    if (path == nil) {
        parser.error = "Use a field name or a constant nonnegative index: " + name;
        return nil;
    }
    named := returned || path != symbolhex(name);
    if (returned && path != symbolhex(name)) {
        return nil;
    }
    if (!named && kind == "-") {
        return nil;
    }
    if (!named && len kind == 2 && kind[0] == 'a') {
        kind = "p";
    }
    op := disconditionop(parser);
    value: string;
    if (named && (op == "e" || op == "n") && disconditiontake(parser, "nil")) {
        kind = "P";
        value = "0";
    } else if (!named && kind == "p") {
        if ((op == "e" || op == "n") && disconditionname(parser) == "nil") {
            value = "0";
        } else {
            parser.error = "Use == nil or != nil with a reference: " + name;
        }
    } else if (op != nil) {
        value = disconditionnumber(parser, named || kind == "r");
        if (named) {
            kind = "W";
            for (at := 0; at < len value; ++at) {
                if (value[at] == '.' || value[at] == 'e' || value[at] == 'E') {
                    kind = "R";
                }
            }
        }
    }
    if (value == nil || op == nil) {
        return nil;
    }
    parser.nodes++;
    parser.comparisons++;
    if (named) {
        return kind + ":" + op + ":" + path + ":" + value + ";";
    }
    return kind + ":" + op + ":" + offset + ":-1:" + value + ";";
}


# EN: Parse a comparison, a parenthesized condition, or its negation.
# RU: Разобрать сравнение, условие в скобках или отрицание.
disconditionatom(parser: ref DisPredicate, depth: int): string
{
    if (depth >= 12) {
        return nil;
    }
    if (disconditiontake(parser, "!")) {
        expr := disconditionatom(parser, depth + 1);
        if (expr == nil) {
            return nil;
        }
        parser.nodes++;
        return "!;" + expr;
    }
    if (disconditiontake(parser, "(")) {
        expr := disconditionor(parser, depth + 1);
        if (expr == nil || !disconditiontake(parser, ")")) {
            return nil;
        }
        return expr;
    }
    return disconditionleaf(parser);
}


# EN: Parse conjunctions before disjunctions and preserve operand order for short-circuit evaluation.
# RU: Разбирать конъюнкции раньше дизъюнкций с сохранением порядка короткого вычисления.
disconditionand(parser: ref DisPredicate, depth: int): string
{
    left := disconditionatom(parser, depth);
    while (left != nil && disconditiontake(parser, "&&")) {
        right := disconditionatom(parser, depth);
        if (right == nil) {
            return nil;
        }
        parser.nodes++;
        left = "&;" + left + right;
    }
    return left;
}


# EN: Parse the lowest-precedence Boolean operator in source evaluation order.
# RU: Разбирать логический оператор низшего приоритета в порядке вычисления исходника.
disconditionor(parser: ref DisPredicate, depth: int): string
{
    left := disconditionand(parser, depth);
    while (left != nil && disconditiontake(parser, "||")) {
        right := disconditionand(parser, depth);
        if (right == nil) {
            return nil;
        }
        parser.nodes++;
        left = "|;" + left + right;
    }
    return left;
}
