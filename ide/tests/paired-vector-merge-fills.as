// Copyright (c) 2026 bhgv
// EN: Drive same-color rectangle and brush edits in the production SVG worker.
// RU: Проверить одноцветные прямоугольник и мазок в штатном потоке SVG.

// EN: Choose Rect and Fill. Add an overlapping rectangle, add a 16-unit
// brush across its right side and undo and redo the brush's union.
// RU: Выбрать Rect и Fill. Добавить перекрывающийся прямоугольник и мазок
// шириной 16 через правый край. Отменить и повторить слияние мазка.
vectorAuthoringSteps = [
    ["tool", 2],
    ["tool", 15],
    ["point", 1, 150, 150, 1, false],
    ["point", 3, 250, 230, 1, false],
    ["ink", 2382532, 16, 1, [(180 + 2400) * 9001 + 228 + 4000, (180 + 2400) * 9001 + 290 + 4000]],
    ["tool", 5],
    ["tool", 6]
];
