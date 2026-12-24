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
    scenemovie();
    scenelabels();
    scenetiming();
    scenenestedclips();
}


# EN: Round-trip movie timing and reject malformed, misplaced or repeated records.
# RU: Сохранить темп ролика и отклонить неверные, смещённые и повторные записи.
scenetiming()
{
    header := "<svg>\n  <metadata id=\"flashvm-scene-v1\">\n";
    layer := "L|Main|1\nK|1\n";
    closing := "</metadata>\n</svg>";
    timing := "M|60|120\n";
    file := header + timing + "N|120|ending\n" + layer + closing;
    (status, document) := vector->parse(file);
    require(status == vector->Ok && document.project == file && vector->svg(document) == file,
        "movie timing survives the exact SVG snapshot");
    file = header + "M|1|0\n" + layer + closing;
    (status, document) = vector->parse(file);
    require(status == vector->Ok && vector->svg(document) == file, "movie timing accepts automatic length");
    invalid := array[] of {
        header + "M|0|18\n" + layer + closing,
        header + "M|61|18\n" + layer + closing,
        header + "M|6|-1\n" + layer + closing,
        header + "M|6|121\n" + layer + closing,
        header + "M|6.5|18\n" + layer + closing,
        header + "M|6||18\n" + layer + closing,
        header + timing + timing + layer + closing,
        header + "N|1|opening\n" + timing + layer + closing,
        header + layer + timing + closing};
    for (i := 0; i < len invalid; i++) {
        (status, document) = vector->parse(invalid[i]);
        require(status == vector->Invalid && document == nil, "refuse invalid movie timing atomically");
    }
}


# EN: Check optional ordered labels at the document boundary, including the
# last available frame. Invalid metadata must leave no parsed document.
# RU: Проверить необязательные упорядоченные метки на границе документа,
# в том числе кадр 120. Неверные метаданные не должны оставлять документ.
scenelabels()
{
    header := "<svg>\n  <metadata id=\"flashvm-scene-v1\">\n";
    layer := "L|Main|1\nK|1\n";
    closing := "</metadata>\n</svg>";
    intro := "N|1|intro\n";
    ending := "N|120|Outro_End-2.0\n";
    file := header + intro + ending + layer + closing;
    (status, document) := vector->parse(file);
    require(status == vector->Ok && document.project == file && vector->svg(document) == file,
        "label records preserve exact names and frame positions");
    invalid := array[] of {
        header + "N|0|intro\n" + layer + closing,
        header + "N|121|tail\n" + layer + closing,
        header + intro + "N|1|cover\n" + layer + closing,
        header + intro + "N|2|intro\n" + layer + closing,
        header + ending + intro + layer + closing,
        header + "N|2|2nd\n" + layer + closing,
        header + "N|2|\n" + layer + closing,
        header + layer + intro + closing};
    for (i := 0; i < len invalid; i++) {
        (status, document) = vector->parse(invalid[i]);
        require(status == vector->Invalid && document == nil, "refuse invalid label records atomically");
    }
}


# EN: Validate dependency order, stop/tween flags, link targets and first-frame groups.
# RU: Проверить порядок зависимостей, флаги, цели кнопок и группы первого кадра.
scenemovie()
{
    prefix := "<svg>\n  <metadata id=\"flashvm-scene-v1\">\n";
    path := "2581959|1|0|~|M 10 10 L 90 10 L 90 50 L 10 50 Z \n";
    group := "G|2|Badge|1\n";
    leaf := "A|0|" + path;
    nested := "G|1|Stack|1\nA|2|" + path;
    scene := "L|Main|1\nK|1|3\n";
    object := "P|placed|1|" + path;
    end := "K|5\n</metadata>\n";
    cover := "<g id='placed'><path fill='#245ac4' d='M 10 10 L 90 10 L 90 50 L 10 50 Z '/></g></svg>";
    file := prefix + group + leaf + nested + scene + object + end + cover;
    (status, document) := vector->parse(file);
    require(status == vector->Ok && document.project == file && vector->svg(document) == file,
        "scene accepts dependency-first mixed-art records and a grouped cover");
    bad := array[] of {
        prefix + nested + group + leaf + scene + object + end + cover,
        prefix + group + "A|2|" + path + scene + object + end + cover,
        prefix + group + scene + object + end + cover,
        prefix + group + leaf + nested + "L|Main|1\nK|1|8\n" + object + end + cover,
        prefix + group + leaf + nested + scene + object[0:len object-1] + "|121\n" + end + cover,
        prefix + group + leaf + nested + scene + object + end + "<g id='placed'></g></svg>",
        prefix + group + leaf + nested + scene + object + end + "<g transform='translate(0)'/>" + cover};
    for (i := 0; i < len bad; i++) {
        (status, document) = vector->parse(bad[i]);
        require(status == vector->Invalid && document == nil, "invalid movie leaves no partial scene");
    }
    source := "S|4|5f726f6f742e73746f7028293b0a\n";
    file = prefix + source + group + leaf + nested + scene + object + end + cover;
    (status, document) = vector->parse(file);
    require(status == vector->Ok && vector->svg(document) == file,
        "scene keeps checked frame-source bytes without executing them");
    variants := "I|4|74726163652834293b\n" + source + "J|4|746869732e73746f7028293b\n";
    file = prefix + variants + group + leaf + nested + scene + object + end + cover;
    (status, document) = vector->parse(file);
    require(status == vector->Ok && vector->svg(document) == file,
        "scene keeps all three dialects on one frame");
    (nil, project, nil) := vector->moviefield(document, 4, vector->FrameScriptAS1, 1, "");
    (status, document) = vector->parse(project);
    require(status == vector->Ok, "cleared dialect is a valid scene");
    (one, nil, nil) := vector->moviefield(document, 4, vector->FrameScriptAS1, 0, "");
    (two, nil, nil) := vector->moviefield(document, 4, vector->FrameScript, 0, "");
    (three, nil, nil) := vector->moviefield(document, 4, vector->FrameScriptAS3, 0, "");
    require(one == "" && two == "5f726f6f742e73746f7028293b0a" && three == "746869732e73746f7028293b",
        "clearing AS1 keeps AS2 and AS3 on the same frame");
    bad = array[] of {
        prefix + source + source + group + leaf + nested + scene + object + end + cover,
        prefix + "J|4|61\nJ|4|62\n" + group + leaf + nested + scene + object + end + cover,
        prefix + "S|121|61\n" + group + leaf + nested + scene + object + end + cover,
        prefix + "S|4|6\n" + group + leaf + nested + scene + object + end + cover,
        prefix + "S|4|zz\n" + group + leaf + nested + scene + object + end + cover};
    for (i = 0; i < len bad; i++) {
        (status, document) = vector->parse(bad[i]);
        require(status == vector->Invalid && document == nil, "refuse an invalid frame-source record");
    }
}


# EN: Check isolated MovieClip timelines, including a blank first-frame cover.
# RU: Проверить отдельные таймлайны MovieClip, включая пустой вид первого кадра.
scenenestedclips()
{
    header := "<svg>\n  <metadata id=\"flashvm-scene-v1\">\n";
    clip := "T|1|Badge|1|BadgeLink|80|40\n";
    rect := "2581959|1|0|~|M 10 10 L 90 10 L 90 50 L 10 50 Z ";
    start := "L|Inside|1\nK|1\nK|3\n";
    button := "P|jump|0|" + rect + "|5|R\n";
    stage := "L|Stage|1\nK|1\nP|badge|1|" + rect + "\n</metadata>\n</svg>";
    source := header + clip + "M|12|5\nS|3|61\nN|3|arrival\n" + start + button + "E|1\n" + stage;
    (status, document) := vector->parse(source);
    require(status == vector->Ok && document.project == source && vector->svg(document) == source,
        "blank first MovieClip frame and private metadata persist");
    invalid := array[] of {
        header + clip + start + button + stage,
        header + clip + start + button + "E|2\n" + stage,
        header + clip + "M|24|5\n" + start + button + "E|1\n" + stage,
        header + clip + start + "P|self|1|" + rect + "\nE|1\n" + stage,
        header + clip + start + "P|bad|0|" + rect + "|5|0\nE|1\n" + stage,
        header + clip + start + button + "E|1\nT|2|Other|1|OtherLink|80|40\n" + start + "E|2\n" + stage,
        header + clip + start + button + "E|1\nT|2|Other|2|BadgeLink|80|40\n" + start + "E|2\n" + stage};
    for (i := 0; i < len invalid; i++) {
        (status, document) = vector->parse(invalid[i]);
        require(status == vector->Invalid && document == nil, "refuse invalid MovieClip timeline atomically");
    }
}
