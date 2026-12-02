// Copyright (c) 2026 bhgv
// EN: Run copied brush primitives on detached workers for the portable view.
// RU: Выполнять скопированные операции кисти в потоках переносимого вида.


// EN: Run the copied geometry function on a detached task.
// RU: Выполнить скопированную функцию геометрии в отдельной задаче.
prepareDesktopBrush = function(samples) {
    var fit = asinc function(compute, samples) {
        return compute(samples);
    };
    return fit(_root.smoothDesktopBrush, samples);
};


// EN: Run the copied geometry function on a detached task.
// RU: Выполнить скопированную функцию геометрии в отдельной задаче.
outlineDesktopBrush = function(points, diameter) {
    var fit = asinc function(compute, points, diameter) {
        return compute(points, diameter);
    };
    return fit(_root.straightDesktopBrush, points, diameter);
};


// EN: Run the copied geometry function on a detached task.
// RU: Выполнить скопированную функцию геометрии в отдельной задаче.
simplifyDesktopBrush = function(points) {
    var fit = asinc function(compute, points) {
        return compute(points);
    };
    return fit(_root.reduceDesktopBrush, points);
};


// EN: Run the copied geometry function on a detached task.
// RU: Выполнить скопированную функцию геометрии в отдельной задаче.
checkDesktopBrush = function(points, width) {
    var fit = asinc function(compute, points, width) {
        return compute(points, width);
    };
    return fit(_root.safeDesktopBrush, points, width);
};


// EN: Run the copied geometry function on a detached task.
// RU: Выполнить скопированную функцию геометрии в отдельной задаче.
traceDesktopBrush = function(points, width, step, closed) {
    var fit = asinc function(compute, points, width, step, closed) {
        return compute(points, width, step, closed);
    };
    return fit(_root.wallDesktopBrush, points, width, step, closed);
};


// EN: Run the copied geometry function on a detached task.
// RU: Выполнить скопированную функцию геометрии в отдельной задаче.
joinDesktopBrushWalls = function(points, width, forward, reverse) {
    var fit = asinc function(compute, points, width, forward, reverse) {
        return compute(points, width, forward, reverse);
    };
    return fit(_root.capDesktopBrush, points, width, forward, reverse);
};
