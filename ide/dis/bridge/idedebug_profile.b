# Copyright (c) 2026 bhgv
# EN: Read copied process statistics without changing a debugger stop.
# RU: Читать скопированную статистику процесса без изменения состояния отладки.

ProfileRows: con 6; # Maximum rows returned by either native profiler.


# EN: Convert one hex digit in an escaped profiler label, or return -1.
# RU: Преобразовать шестнадцатеричную цифру имени или вернуть -1.
profhex(ch: int): int
{
    if (ch >= '0' && ch <= '9') {
        return ch - '0';
    }
    if (ch >= 'A' && ch <= 'F') {
        return ch - 'A' + 10;
    }
    return -1;
}


# EN: Decode the native percent-escaped byte label for display.
# RU: Декодировать экранированные байты имени для отображения.
proflabel(label: string): string
{
    bytes := array[len label] of byte;
    used := 0;
    for (at := 0; at < len label; ++at) {
        ch := label[at];
        if (ch == '%' && at + 2 < len label) {
            high := profhex(label[at+1]);
            low := profhex(label[at+2]);
            if (high >= 0 && low >= 0) {
                ch = high * 16 + low;
                at += 2;
            }
        }
        # Escape sequences can denote control bytes in a guest-supplied name.
        # Управляющие байты имени не должны менять разметку панели.
        if (ch < 32 || ch == 127) {
            ch = '?';
        }
        bytes[used++] = byte ch;
    }
    return string bytes[:used];
}


# EN: Print counted decimal nanoseconds in milliseconds with two fraction digits.
# RU: Показать десятичные наносекунды в миллисекундах с двумя дробными цифрами.
profms(value: string): string
{
    padded := "0000000" + value;
    first := len padded - 6;
    at := 0;
    while (at + 1 < first && padded[at] == '0') {
        ++at;
    }
    return padded[at:first] + "." + padded[first:first+2];
}


# EN: Add a display unit only to a measured value.
# RU: Добавить единицу измерения только к полученному значению.
metric(value, unit: string): string
{
    if (len value == 0 || value == "unavailable") {
        return "—";
    }
    return value + unit;
}


# EN: Format local copies of the profile metadata and bounded ranked rows.
# RU: Оформить локальные копии метаданных профиля и ограниченного списка функций.
profilesummary(rows: list of string): string
{
    enabled := flashfield(rows, "profile.enabled=");
    if (enabled == "0") {
        return "\nTiming off. Start the target with VM_FUNCTION_PROFILE=1.";
    }
    if (enabled != "1") {
        return "\nFunction timings unavailable.";
    }
    output := "\nCompleted sites " + flashfield(rows, "profile.sites=") +
        "  Dropped " + flashfield(rows, "profile.dropped=") + "\n";
    for (index := 0; index < ProfileRows; ++index) {
        row := flashfield(rows, "profile.row." + string index + "=");
        (count, parts) := sys->tokenize(row, " ");
        if (count != 6) {
            break;
        }
        unitname := proflabel(hd parts);
        parts = tl parts;
        name := proflabel(hd parts);
        parts = tl parts;
        site := hd parts;
        parts = tl parts;
        calls := hd parts;
        parts = tl parts;
        total := hd parts;
        longest := hd tl parts;
        if (!(decimal(calls) && decimal(total) && decimal(longest) && decimal(site))) {
            break;
        }
        if (name == "-") {
            name = "entry " + site;
        }
        output += "\n" + unitname + " / " + name + "\n" + calls +
            " calls  " + profms(total) + " ms total  " + profms(longest) + " ms max\n";
    }
    return output;
}


# EN: Normalize flat native Dis debugger fields into the same copied row format.
# RU: Преобразовать плоские поля ответа Dis к общему формату скопированных строк.
disprofilerows(response: string): list of string
{
    rows: list of string;
    keys := array[] of {"profile.enabled", "profile.sites", "profile.dropped",
        "process.threads", "process.rss_bytes", "process.busy_tid", "process.busy_cpu_percent"};
    for (at := 0; at < len keys; ++at) {
        key := keys[at];
        rows = (key + "=" + disfield(response, key)) :: rows;
    }
    for (index := 0; index < ProfileRows; ++index) {
        key := "profile.row." + string index;
        row := disfield(response, key);
        if (row == nil) {
            break;
        }
        rows = (key + "=" + row) :: rows;
    }
    return rows;
}


# EN: Read the attached target, or the explicitly supplied Flash file in read
# mode. Neither path acquires a debug target or changes its stopped state.
# RU: Прочитать состояние подключённой VM или явно выданный файл Flash.
# Команда не подключает отладчик и не меняет состояние остановки.
profile(endpoint: ref Endpoint, fallback: ref Target, result: ref Reply)
{
    target := fallback;
    if (endpoint != nil) {
        target = endpoint.target;
        result.attached = 1;
        result.capabilities = CanPause | CanRun | CanStep | CanBreak;
    }
    result.profile = "Open Debug and attach to FlashVM or DisVM.";
    result.status = Unsupported;
    if (target == nil) {
        return;
    }
    rows: list of string;
    header: string;
    pick route := target {
    Flash =>
        rows = flashrows(route.state);
        header = "FlashVM " + flashfield(rows, "state=") + "\nOwner CPU " +
            metric(flashfield(rows, "thread.owner.cpu_percent="), "%") +
            "  GC workers " + metric(flashfield(rows, "gc.workers="), "") +
            "\nGC capture / commit max " + metric(flashfield(rows, "gc.capture_owner_max_ms="), " ms") +
            " / " + metric(flashfield(rows, "gc.commit_owner_max_ms="), " ms");
    Dis =>
        if (endpoint == nil) {
            return; # Use only the admitted Dis supervisor incarnation.
        }
        response := disrpc(endpoint, route.commands, route.results, "profile 0");
        if (disfield(response, "ok") == "true") {
            rows = disprofilerows(response);
        }
        header = "DisVM process\nBusiest sampled thread " + metric(flashfield(rows, "process.busy_tid="), "") +
            "  CPU " + metric(flashfield(rows, "process.busy_cpu_percent="), "%");
    }
    if (rows == nil) {
        result.status = Refused;
        result.profile = "The target did not return a statistics snapshot.";
        return;
    }
    resident := flashfield(rows, "process.rss_bytes=");
    if (decimal(resident) && len resident < 19) {
        resident = string (big resident / big 1048576);
    } else {
        resident = nil;
    }
    result.profile = header + "\nThreads " + metric(flashfield(rows, "process.threads="), "") +
        "  RSS " + metric(resident, " MiB") + "\n" + profilesummary(rows);
    result.status = Ok;
}
