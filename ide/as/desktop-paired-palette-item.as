// Copyright (c) 2026 bhgv
// EN: Stage and publish drawer and toolbar changes on a retained desktop scene.
// RU: Подготовить и показать изменения палитры на существующей сцене desktop.


// EN: Identify a palette body, tip, command or recent-file legend from its ID
// and record. A drawer with its own heading belongs to the ordinary overlay.
// RU: Различить фон палитры, указатель, команду и легенду по ID и записи.
// Диалог с собственным заголовком остаётся на обычном слое.
function isDesktopPaletteItem(id, wire) {
    return !(id - 55) * !wire.substr(125) + !(Math.max(71, id) - id) * !(Math.min(88, id) - id);
}
