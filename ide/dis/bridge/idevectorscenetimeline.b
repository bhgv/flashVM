# Copyright (c) 2026 bhgv
# EN: Validate a root or symbol timeline against already checked definitions.
# RU: Проверять таймлайн сцены или символа по уже проверенным определениям.


# EN: One scope owns its name maps, current key and expanded paint counters.
# RU: Область владеет таблицами имён, текущим ключом и счётчиками отрисовки.
SceneTimeline: adt {
    layers: array of string;       # Layer names / имена слоёв.
    masks: array of string;        # Named stencil per target / имена масок для слоёв.
    unsupported: array of int;    # Per-layer mask limitations / ограничения масок по слоям.
    names: array of string;        # Names from all keys / имена всех ключей.
    owners: array of int;          # One-based owner layer / номер слоя.
    keynames: array of string;     # Names from the current key / имена текущего ключа.
    labels: array of string;       # Frame labels indexed by frame / метки по номеру кадра.
    known: int;                    # Number of recorded names / число имён.
    layer: int;                    # Current layer, one-based / текущий слой.
    key: int;                      # Latest one-based key in this layer / последний ключ слоя.
    actions: array of int;        # Latest frame per dialect / последний кадр каждого диалекта.
    label: int;                    # Latest frame with a label / последний кадр с меткой.
    timing: int;                   # Timing record seen / запись темпа получена.
    artwork: int;                  # Artwork section started / начались записи фигур.
    keys: int;                     # Total keys in this scope / число ключей области.
    objects: int;                  # Current key's placed objects / фигуры ключа.
    leaves: int;                   # Current key's expanded objects / развёрнутые фигуры ключа.
    nodes: int;                    # Current key's expanded nodes / развёрнутые узлы ключа.
    maxobjects: int;               # Layer's maximum leaf count / максимум фигур слоя.
    maxnodes: int;                 # Layer's maximum node count / максимум узлов слоя.
    totalobjects: int;             # Sum of completed layers' maxima / сумма максимумов фигур.
    totalnodes: int;               # Sum of completed layers' maxima / сумма максимумов узлов.
};


# EN: Create independent validation state bounded by the timeline format.
# RU: Создать отдельное состояние проверки в пределах формата таймлайна.
newscenetimeline(): ref SceneTimeline
{
    state := ref SceneTimeline;
    state.layers = array[SceneLayers] of string;
    state.masks = array[SceneLayers] of string;
    state.unsupported = array[SceneLayers] of {* => 0};
    state.names = array[SceneKeys*MaxShapes] of string;
    state.owners = array[len state.names] of int;
    state.keynames = array[MaxShapes] of string;
    state.labels = array[SceneFrames+1] of string;
    state.known = state.layer = state.key = 0;
    state.actions = array[3] of {* => 0};
    state.label = state.timing = state.artwork = 0;
    state.keys = state.objects = state.leaves = state.nodes = 0;
    state.maxobjects = state.maxnodes = state.totalobjects = state.totalnodes = 0;
    return state;
}


# EN: Admit one name within a key and reserve it to the same track throughout the scope.
# RU: Проверить имя ключа и закрепить его за одним слоем на всю область.
scenetimelinename(state: ref SceneTimeline, name: string): int
{
    if (name != "~") {
        if (!validobjectid(name)) {
            return 0;
        }
        for (i := 0; i < state.objects; i++) {
            if (state.keynames[i] == name) {
                return 0;
            }
        }
        for (i = 0; i < state.known && state.names[i] != name; i++) {
        }
        if (i < state.known && state.owners[i] != state.layer) {
            return 0;
        }
        if (i == state.known) {
            state.names[i] = name;
            state.owners[state.known++] = state.layer;
        }
    }
    state.keynames[state.objects++] = name;
    return 1;
}


# EN: Admit one placement, including the optional target frame and parent scope.
# RU: Проверить одно размещение с необязательным кадром и областью перехода.
scenetimelinepath(sys: Sys, line: string, r: ref Reader, state: ref SceneTimeline,
    painted, rendered, unsupported: array of int, cache: ref ScenePathCache): int
{
    words := sceneitems(sys, line, "|", 8);
    if (words == nil) {
        words = sceneitems(sys, line, "|", 9);
        if (words == nil) {
            words = sceneitems(sys, line, "|", 10);
            if (words == nil) {
                return 0;
            }
            if (words[9] != "R") {
                parents := integer(words[9], r);
                if (parents <= 0 || parents > SceneSlots) {
                    return 0;
                }
            }
        }
        target := integer(words[8], r);
        if (target <= 0 || target > SceneFrames) {
            return 0;
        }
    }
    if (!state.key || state.objects >= MaxShapes || !scenetimelinename(state, words[1])) {
        return 0;
    }
    geometry := scenepath(words, 3, r, cache);
    slot := integer(words[2], r);
    if (len geometry == 0 || slot < 0 || slot > SceneSlots) {
        return 0;
    }
    size := len geometry;
    parts := 1;
    if (slot) {
        if (!rendered[slot-1] || !scenequad(geometry)) {
            return 0;
        }
        size = rendered[slot-1];
        parts = painted[slot-1];
        state.unsupported[state.layer-1] |= unsupported[slot-1];
    } else {
        state.unsupported[state.layer-1] |= masklimitations(sys, words, 3);
    }
    state.nodes += size;
    state.leaves += parts;
    if (state.leaves > state.maxobjects) {
        state.maxobjects = state.leaves;
    }
    if (state.nodes > state.maxnodes) {
        state.maxnodes = state.nodes;
    }
    return !r.bad;
}


# EN: Open a unique layer and close the previous layer's budget.
# RU: Открыть уникальный слой и учесть бюджет предыдущего.
scenetimelinelayer(sys: Sys, line: string, state: ref SceneTimeline): int
{
    words := sceneitems(sys, line, "|", 3);
    if (words == nil) {
        words = sceneitems(sys, line, "|", 4);
        if (words == nil) {
            words = sceneitems(sys, line, "|", 5);
            if (words == nil || (words[3] != "0" && words[3] != "1") || !validobjectid(words[4])) {
                return 0;
            }
        } else if (words[3] != "1") {
            return 0;
        }
    }
    if (state.layer >= len state.layers || (state.layer && !state.key) ||
        !validobjectid(words[1]) || (words[2] != "0" && words[2] != "1")) {
        return 0;
    }
    for (i := 0; i < state.layer; i++) {
        if (state.layers[i] == words[1]) {
            return 0;
        }
    }
    state.artwork = 1;
    if (len words == 5) {
        state.masks[state.layer] = words[4];
    }
    state.layers[state.layer++] = words[1];
    state.totalobjects += state.maxobjects;
    state.totalnodes += state.maxnodes;
    state.maxobjects = state.maxnodes = state.key = 0;
    return 1;
}


# EN: Accept only ascending keys, starting each layer at frame one.
# RU: Допускать только возрастающие ключи с первым кадром в начале слоя.
scenetimelinekey(sys: Sys, line: string, r: ref Reader, state: ref SceneTimeline): int
{
    words := sceneitems(sys, line, "|", 2);
    if (words == nil) {
        words = sceneitems(sys, line, "|", 3);
        if (words == nil || len words[2] != 1 || words[2][0] < '1' || words[2][0] > '7') {
            return 0;
        }
    }
    if (!state.layer || ++state.keys > SceneKeys) {
        return 0;
    }
    frame := integer(words[1], r);
    if (frame <= state.key || frame > SceneFrames || (!state.key && frame != 1)) {
        return 0;
    }
    state.key = frame;
    state.objects = state.nodes = state.leaves = 0;
    return !r.bad;
}


# EN: Check movie timing, code envelope or label before accepting artwork rows.
# RU: Проверить темп, упаковку исходника или метку до строк рисунка.
scenetimelinemetadata(sys: Sys, line: string, r: ref Reader, state: ref SceneTimeline, clip: int): int
{
    if (state.artwork || state.layer) {
        return 0;
    }
    words := sceneitems(sys, line, "|", 3);
    if (words == nil) {
        return 0;
    }
    number := integer(words[1], r);
    case line[0] {
    'M' =>
        frames := integer(words[2], r);
        if (state.timing || state.actions[0] || state.actions[1] || state.actions[2] ||
            state.label || number < 1 || number > SceneMaxFps ||
            (clip && number != SceneDefaultFps) || frames < 0 || frames > SceneFrames) {
            return 0;
        }
        state.timing = 1;
    'I' or 'S' or 'J' =>
        profile := 1;
        if (line[0] == 'I') {
            profile = 0;
        } else if (line[0] == 'J') {
            profile = 2;
        }
        if (number <= state.actions[profile] || number > SceneFrames || !sceneaction(words[2])) {
            return 0;
        }
        state.actions[profile] = number;
    'N' =>
        name := words[2];
        if (number <= state.label || number > SceneFrames || !validobjectid(name)) {
            return 0;
        }
        for (i := 1; i <= state.label; i++) {
            if (state.labels[i] == name) {
                return 0;
            }
        }
        state.labels[number] = name;
        state.label = number;
    * =>
        return 0;
    }
    return !r.bad;
}


# EN: Route a row within one timeline, using only definitions already closed.
# RU: Проверить строку таймлайна по ранее завершённым определениям.
scenetimelinerow(sys: Sys, line: string, r: ref Reader, state: ref SceneTimeline,
    painted, rendered, unsupported: array of int, clip: int, cache: ref ScenePathCache): int
{
    case line[0] {
    'L' =>
        return scenetimelinelayer(sys, line, state);
    'K' =>
        return scenetimelinekey(sys, line, r, state);
    'P' =>
        return scenetimelinepath(sys, line, r, state, painted, rendered, unsupported, cache);
    'M' or 'S' or 'I' or 'J' or 'N' =>
        return scenetimelinemetadata(sys, line, r, state, clip);
    }
    return 0;
}


# EN: Compute the expanded paint budget or reject an incomplete scope.
# RU: Подсчитать бюджет отрисовки или отклонить незавершённую область.
scenetimelineextent(state: ref SceneTimeline): (int, int, int, int)
{
    leaves := state.totalobjects + state.maxobjects;
    nodes := state.totalnodes + state.maxnodes;
    valid := state.layer != 0 && state.key != 0 && leaves <= MaxShapes && nodes <= MaxTotal;
    (linked, stencils, sources) := masklinks(state.layers[:state.layer], state.masks[:state.layer]);
    unsupported := 0;
    for (i := 0; i < state.layer && linked; i++) {
        if (stencils & (1 << i)) {
            valid &= !(state.unsupported[i] & NoVectorStencil);
        } else {
            if (sources[i] >= 0) {
                valid &= !(state.unsupported[i] & NoMaskedPaint);
            }
            unsupported |= state.unsupported[i];
        }
    }
    if (!leaves) {
        leaves = 1;
    }
    if (!nodes) {
        nodes = 1;
    }
    return (valid && linked, leaves, nodes, unsupported);
}
