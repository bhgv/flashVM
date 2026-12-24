# Copyright (c) 2026 bhgv
# EN: Resolve stable scene source identities against one committed timeline.
# RU: Сопоставлять устойчивые привязки исходников с подтверждённым таймлайном.


# EN: An immutable map for one script dialect or one placement track.
# RU: Неизменяемая карта одного диалекта скриптов или дорожки экземпляров.
SourceKeys: adt {
    scope: string;      # Dialect number or layer prefixed with | / диалект или слой с префиксом |.
    tokens: array of int; # One token per frame, indexed from zero / идентификаторы кадров от нуля.
};


# EN: Borrow the mapped scope. An untouched scope uses frame numbers as tokens.
# RU: Взять карту области. В нетронутой области идентификатор равен номеру кадра.
sourcescope(scopes: list of ref SourceKeys, scope: string): array of int
{
    for (; scopes != nil; scopes = tl scopes) {
        mapping := hd scopes;
        if (mapping.scope == scope) {
            return mapping.tokens;
        }
    }
    return nil;
}


# EN: Resolve a checked frame to a stable token in the current snapshot.
# RU: Получить устойчивый идентификатор проверенного кадра в текущем снимке.
sourcetoken(cursor: ref SceneCursor, scope: string, frame: int): int
{
    tokens := sourcescope(cursor.sourcekeys, scope);
    if (tokens != nil) {
        return tokens[frame-1];
    }
    return frame;
}


# EN: Find a live token in the selected history snapshot; zero means absent.
# RU: Найти живую привязку в выбранном снимке истории; ноль означает отсутствие.
sourceposition(cursor: ref SceneCursor, scope: string, token: int): int
{
    tokens := sourcescope(cursor.sourcekeys, scope);
    if (tokens == nil) {
        if (token >= 1 && token <= cursor.extent) {
            return token;
        }
        return 0;
    }
    for (frame := 1; frame <= cursor.extent; frame++) {
        if (tokens[frame-1] == token) {
            return frame;
        }
    }
    return 0;
}


# EN: Move a token after the scene commits. The vacated frame gets a fresh
# token. History borrows the previous arrays until its snapshots retire.
# RU: Перенести идентификатор после записи сцены. Освободившийся кадр получает
# новый идентификатор. История сохраняет прежние массивы до удаления снимков.
movesourcekey(cursor: ref SceneCursor, scope: string, source, target: int)
{
    previous := sourcescope(cursor.sourcekeys, scope);
    tokens := array[Idevector->MaxSceneFrames] of int;
    if (previous != nil) {
        tokens[:] = previous;
    } else {
        for (i := 0; i < len tokens; i++) {
            tokens[i] = i+1;
        }
    }
    tokens[target-1] = tokens[source-1];
    tokens[source-1] = cursor.nextsource;
    others: list of ref SourceKeys;
    for (items := cursor.sourcekeys; items != nil; items = tl items) {
        mapping := hd items;
        if (mapping.scope != scope) {
            others = mapping :: others;
        }
    }
    cursor.sourcekeys = ref SourceKeys(scope, tokens) :: others;
}


# EN: Read the root placement's layer and key field in a captured chain.
# Keep the rest of the chain byte-exact to distinguish sibling instances.
# RU: Прочитать слой и ключ корневого размещения в записанной цепочке.
# Остальную цепочку сохранить побайтно, чтобы различать экземпляры.
sourceroute(location: string): (string, int, int, int)
{
    first := 0;
    while (first < len location && location[first] != '|' && location[first] != '\n') {
        first++;
    }
    if (first == 0 || first >= len location || location[first] != '|') {
        return ("", 0, 0, 0);
    }
    start := first+1;
    end := keynumberend(location, start);
    if (end == start || end >= len location || location[end] != '|') {
        return ("", 0, 0, 0);
    }
    return ("|" + location[:first], int location[start:end], start, end);
}
