# Copyright (c) 2026 bhgv
# EN: Reuse checked coordinate commands inside a single scene document.
# RU: Повторно использовать проверенные команды координат внутри одного документа сцены.


# EN: Allocate on first metadata use. The owner can retain it across Undo and
# edits because each entry is keyed by exact path text.
# RU: Создать при первом обращении к метаданным. Кэш можно сохранить при правках
# и отмене, так как ключ каждой записи задаёт точный исходный текст контура.
scenepaths(doc: ref Document): ref ScenePathCache
{
    if (doc.scenePaths == nil) {
        doc.scenePaths = ref ScenePathCache(array[128] of (string, array of Node), 0, 0, 0);
    }
    return doc.scenePaths;
}


# EN: Borrow private read-only nodes for text, using r for parse failures. A miss
# parses normally. A full cache still admits uncached paths without extra retention.
# RU: Вернуть закрытые узлы text только для чтения. Ошибка разбора отмечается в r.
# При промахе разобрать строку. Заполненный кэш позволяет разбирать новые строки.
scenepathnodes(text: string, r: ref Reader, cache: ref ScenePathCache): array of Node
{
    if (cache == nil) {
        return pathdata(text, r);
    }
    for (i := 0; i < cache.used; i++) {
        (key, saved) := cache.entries[i];
        if (key == text) {
            return saved;
        }
    }
    nodes := pathdata(text, r);
    if (!r.bad && len nodes != 0 && cache.used < len cache.entries &&
        cache.nodes + len nodes <= 2*MaxTotal && cache.characters + len text <= MaxSVG) {
        cache.entries[cache.used++] = (text, nodes);
        cache.nodes += len nodes;
        cache.characters += len text;
    }
    return nodes;
}
