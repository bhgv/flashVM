# Copyright (c) 2026 bhgv
# EN: Check scene persistence and reject malformed metadata or external images.
# RU: Проверить сохранение сцены и отказ от испорченных метаданных или внешних ссылок.


# EN: Exercise the real parser with a named symbol and two held exposures.
# RU: Проверить настоящий разборщик с именованным символом и двумя экспозициями.
scenefile()
{
    header := "<svg>\n  <metadata id=\"flashvm-scene-v1\">\n";
    define := "V|1|Badge|2382532|0|1|~|M 10 10 L 90 10 L 90 50 L 10 50 Z \n";
    layer := "L|Main|1\nK|1\n";
    object := "P|badge|1|2581959|1|0|~|M 10 10 L 90 10 L 90 50 L 10 50 Z \n";
    frame := "K|2\n";
    close := "</metadata>\n";
    view := "<path id='badge' fill='#245ac4' d='M 10 10 L 90 10 L 90 50 L 10 50 Z '/></svg>";
    file := header + define + layer + object + frame + close + view;
    (status, document) := vector->parse(file);
    require(status == vector->Ok && document.project == file && vector->svg(document) == file &&
        vector->findshape(document, "badge") != nil, "scene snapshot and vector preview persist");
    require(vector->pointer(document, 1, 25, 30) == vector->Conflict &&
        vector->paste(document, "<svg/>") == vector->Conflict && vector->svg(document) == file,
        "portable path API cannot partially edit a scene");
    failed := array[] of {
        header + layer + object + close + view,
        header + define + layer + object + object + close + view,
        header + define + layer + object + "L|Other|1\nK|1\n" + object + close + view,
        header + define + layer + object + frame + "K|2\n" + close + view,
        header + define + layer + object + close +
            "<image width='80' height='40' transform='matrix(1 0 0 1 0 0)' href='outside.png'/></svg>"};
    for (i := 0; i < len failed; i++) {
        (status, document) = vector->parse(failed[i]);
        require(status == vector->Invalid && document == nil, "refuse an invalid scene atomically");
    }
}
