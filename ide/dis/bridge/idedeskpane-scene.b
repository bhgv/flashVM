# Copyright (c) 2026 bhgv
# EN: Retain the displayed exposure independently of the scene's saved bytes.
# RU: Удерживать показанную экспозицию независимо от сохранённых байтов сцены.


# EN: Track a pane owner's checked scene and its private preview cursor.
# RU: Хранить проверенную сцену окна и его собственный курсор предпросмотра.
SceneCursor: adt {
    document: ref Idevector->Document; # Published pane document / опубликованный документ окна.
    frame: int;     # One-based exposure / номер экспозиции.
    extent: int;    # Zero while using the cover / ноль при показе обложки.
    label: string;  # Label of the current frame / метка текущего кадра.
};


# EN: Rebind the cursor to frame one when the borrowed owner changes source.
# RU: Привязать курсор к первому кадру при смене исходника владельца.
updatescene(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document)
{
    if (doc != cursor.document) {
        cursor.document = doc;
        cursor.frame = 1;
        paths: array of ref Idevector->Shape;
        (cursor.extent, cursor.label, paths) = vector->sceneexposure(doc, 1);
        if (cursor.extent != 0) {
            doc.shapes = paths;
            doc.presentation = nil;
        }
    }
}


# EN: Move one exposure at the committed revision without changing scene history or SVG.
# RU: Сменить экспозицию на подтверждённой ревизии без правки истории или байтов SVG.
scrubscene(cursor: ref SceneCursor, vector: Idevector, doc: ref Idevector->Document,
    event: ref Uibridge->Message): int
{
    target := cursor.frame - 1;
    if (event.code == SceneNext) {
        target = cursor.frame + 1;
    } else if (event.code == SceneFirst) {
        target = 1;
    } else if (event.code == SceneLast) {
        target = cursor.extent;
    }
    if (event.kind != Uibridge->Request || event.flags != doc.revision ||
        event.first != 0 || event.second != 0 || event.text != "" ||
        target < 1 || target > cursor.extent || cursor.document != doc) {
        return Idecore->Conflict;
    }
    (extent, label, paths) := vector->sceneexposure(doc, target);
    if (extent == 0) {
        return Idecore->Invalid;
    }
    cursor.frame = target;
    cursor.label = label;
    doc.shapes = paths;
    doc.presentation = nil;
    return Idecore->Ok;
}


# EN: Encode one scene cursor for a paired presentation, or omit it for a cover.
# RU: Закодировать курсор сцены для парного представления либо опустить его для обложки.
scenedeclaration(codec: Uibridge, cursor: ref SceneCursor): string
{
    if (cursor.extent == 0) {
        return "";
    }
    return "t" + codec->hexword(cursor.frame) + codec->hexword(cursor.extent) +
        codec->hexword(len cursor.label) + cursor.label;
}
