# Copyright (c) 2026 bhgv
# EN: Launch the uploaded desktop and keep the scoped upload session open until the test finishes.
# RU: Запустить загруженный рабочий стол и держать его сессию до завершения проверки.
implement PairedMigrationCaller;
include "sys.m";
include "vfsnative.m";

PairedMigrationCaller: module {
    init: fn(); # Run in the upload process after the RAM slot is published.
};


# EN: Wait for the accepted launch to retire, then keep the caller's grant alive behind a local file gate.
# RU: Дождаться выхода запущенной задачи, затем держать выдачу до появления местного файла.
init()
{
    sys := load Sys Sys->PATH;
    vfs := load Vfsnative Vfsnative->PATH;
    result := vfs->run("/peer/programs/desktop.dis");
    if (result != 1) {
        raise sys->sprint("uploaded desktop launch failed: %d %r", result);
    }
    while (sys->open("/release", Sys->OREAD) == nil) {
        sys->sleep(20);
    }
}
