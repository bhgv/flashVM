// Copyright (c) 2026 bhgv
// EN: Paint one scrollable page of the selected Watch view.
// RU: Рисовать прокручиваемую страницу выбранного вида Watch.


// EN: Select the data source and render its visible rows.
// RU: Выбрать источник данных и нарисовать видимые строки.
paintDesktopWatchViewport = function(watch, canvas, wide, height, tasks) {
    var list = canvas.createEmptyMovieClip("rows", 2);
    list.selectedTask = watch.taskId || desktopDebugTask;
    var taskTab = watch.mode == 3;
    var stackTab = watch.mode == 4;
    var rows = tasks;
    list._y = 23;
    var disTasks = desktopDisTasks && !watch.localEditor;
    if (taskTab && !disTasks) {
        var controls = canvas.createEmptyMovieClip("taskControls", 17);
        var buttons = _root.paintDesktopSVGSceneRow(controls, 23, wide, [1, 2], ["Pause all", "Continue all"]);
        list._y = 45;
    }
    if (!taskTab || stackTab) {
        if (stackTab) {
            rows = [];
            if (watch.ready) {
                rows = watch.stack;
            }
        } else {
            if (watch.mode == 2) {
                var displays = _root.paintDesktopWatchDisplays(watch, canvas, wide, height);
                rows = [];
            } else {
                rows = [];
                if (watch.ready) {
                    rows = _root.desktopWatchValueRows(canvas, list, watch, wide, height);
                }
            }
        }
    }
    var count = Math.max(0, Math.floor((height - list._y - 21) / 18));
    var positioned = _root.positionDesktopWatchReveal(watch, rows, count);
    watch.top = Math.max(0, Math.min(watch.top, rows.length - count));
    watch.rows = rows;
    var at = 0;
    while (at < count && watch.top + at < rows.length) {
        if (taskTab) {
            var painted = _root.paintDesktopDebugTask(list, rows[watch.top + at], at, wide - 2);
        } else {
            if (stackTab && watch.disStop) {
                var painted = _root.paintDesktopDisFrame(list, rows[watch.top + at], watch, at, wide - 2);
            } else {
                var painted = _root.desktopWatchRow(list, rows[watch.top + at], watch, at, wide - 2);
            }
        }
        at = at + 1;
    }
    var footer = _root.desktopCodeText(canvas, "footer", 3, 4, height - 19, wide - 8, 18, 4738905);
    if (watch.partial && !taskTab) {
        footer.text = "Partial snapshot";
    }
    if (watch.mode != 2 && !rows.length) {
        footer.text = "Pause the selected target to inspect it";
    }
    if (taskTab && disTasks && desktopDisTasksPartial) {
        footer.text = "Partial task list";
    }
    if (!watch.ready && watch.mode == 2 && watch.sampled) {
        footer.text = "Running · values from last stop";
    }
    var context = _root.paintDesktopWatchMenu(watch, canvas);
    if (watch.ready && watch.sourceNote && !taskTab) {
        footer.text = watch.sourceNote;
    }
    if (watch.ready && watch.pageNote && !taskTab) {
        footer.text = watch.pageNote;
    }
    if (watch.stateNote) {
        footer.text = watch.stateNote;
    }
};
