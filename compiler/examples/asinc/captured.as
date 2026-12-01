// Copyright (c) 2026 bhgv
// EN: Exercise parser syntax and the numeric FIR profile's first-prefix diagnostic.
// RU: Проверить синтаксис и диагностику первого префикса в числовом профиле FIR.
var captured = 41;

// EN: Define the task body and use a variable from the surrounding scope.
// RU: Определить тело задачи с переменной из внешней области видимости.
asinc function drawValue(value) {
    captured = value;
    trace(captured);
}

// EN: Exercise block syntax with an invocation in the body.
// RU: Проверить синтаксис блока с вызовом в теле.
asinc {
    drawValue(captured + 1);
}

// EN: Use the block in an expression that binds its task handle.
// RU: Использовать блок в выражении с привязкой задачи.
var task = asinc {
    trace(captured);
};
