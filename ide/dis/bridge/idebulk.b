# Copyright (c) 2026 bhgv
# EN: Publish ordered geometry parts to desktop consumers.
# RU: Передать части геометрии потребителям по порядку.
implement Idebulk;
include "uibridge.m";
include "unibus.m";
include "idebulk.m";
include "idedesktop.m";


# EN: Fill each transport frame across immutable part boundaries. Only the current
# payload is copied. Skip identifies a retained segment or -1. Receiver offsets
# count transmitted bytes, independent of model parts.
# RU: Заполнять кадр транспорта из нескольких неизменяемых частей. Копируется
# только текущая порция. Skip обозначает сохранённую часть или -1. Смещения
# получателя считают переданные байты независимо от частей модели.
fragments(codec: Uibridge, output: chan of array of byte, ticket, slot: int, parts: array of string, skip: int)
{
    offset := 0;
    payload := "";
    for (part := 0; part < len parts; part++) {
        if (part == skip) {
            continue;
        }
        segment := parts[part];
        for (start := 0; start < len segment;) {
            end := start + Uibridge->MaxText - len payload;
            if (end > len segment) {
                end = len segment;
            }
            payload += segment[start:end];
            start = end;
            if (len payload == Uibridge->MaxText) {
                sendfragment(codec, output, ticket, slot, offset, payload);
                offset += len payload;
                payload = "";
            }
        }
    }
    if (payload != "") {
        sendfragment(codec, output, ticket, slot, offset, payload);
    }
}


# EN: Send one bounded ASCII payload at the exact byte offset under ticket and slot.
# Encoding errors raise before enqueueing. Wait only for output acceptance.
# RU: Передать ограниченную ASCII-порцию по смещению для билета и слота.
# Ошибка кодирования возникает до отправки. Ожидать приёма только в канале output.
sendfragment(codec: Uibridge, output: chan of array of byte, ticket, slot, offset: int, payload: string)
{
    body := array of byte payload;
    (valid, header) := codec->encode(ref Uibridge->Message(codec->View, 0,
        Idedesktop->VectorData, ticket, slot, offset, ""));
    if (!valid || len body != len payload || len body > Uibridge->MaxText) {
        raise "fail: bulk geometry encoding";
    }
    wire := array[len header + len body] of byte;
    wire[0:] = header;
    wire[len header:] = body;
    output <-= wire;
}


# EN: Announce the exact ASCII extent for slot/revision, then send its parts on
# the same ordered output. Ticket comes from the view owner. Raises on bad encoding.
# RU: Объявить точный размер ASCII для slot/revision, затем передать части в тот же упорядоченный
# output. Билет выдаёт владелец сцены. Ошибка кодирования вызывает исключение.
publish(codec: Uibridge, output: chan of array of byte, ticket, slot, revision: int,
        parts: array of string)
{
    publishview(codec, output, ticket, slot, revision, 0, 0, parts, nil);
}


# EN: Find the largest identical segment, its old and new ASCII offsets, and
# the total new extent. Save at least one full credited payload. Compare the
# original strings without flattening either array or walking individual bytes.
# RU: Найти крупнейшую совпадающую часть, её прежнее и новое смещения ASCII
# и общий размер. Экономить минимум одну полную порцию. Сравнивать исходные
# строки без сборки обоих массивов и обхода отдельных байтов.
retainedsegment(parts, previous: array of string): (int, int, int, int)
{
    extent := 0;
    skip := -1;
    from := 0;
    into := 0;
    saved := Uibridge->MaxText - 1;
    for (index := 0; index < len parts; index++) {
        segment := parts[index];
        size := len segment;
        if (size > saved) {
            offset := 0;
            for (prior := 0; prior < len previous; prior++) {
                if (size == len previous[prior] && segment == previous[prior]) {
                    skip = index;
                    from = offset;
                    into = extent;
                    saved = size;
                    break;
                }
                offset += len previous[prior];
            }
        }
        extent += size;
    }
    return (skip, from, into, extent);
}


# EN: Declare the reconstructed extent. Serial identifies these exact bytes
# independent of layout ticket or document revision. The optional block names
# its old offset, new offset and size; fragments count only transmitted bytes.
# RU: Объявить размер после сборки. Serial определяет точные байты независимо
# от билета раскладки и ревизии. Необязательный блок содержит прежнее и новое
# смещения и размер. Смещения фрагментов учитывают только отправленные байты.
publishview(codec: Uibridge, output: chan of array of byte, ticket, slot, revision, serial, base: int,
            parts, previous: array of string)
{
    if (serial == 0 || base == 0) {
        previous = nil;
    }
    (skip, from, into, extent) := retainedsegment(parts, previous);
    version := Idedesktop->VectorVersion;
    if (len parts && len parts[0] && parts[0][0] == 'r') {
        version = Idedesktop->RasterVectorVersion;
    }
    if (len parts && len parts[0] && parts[0][0] == 'o') {
        version = Idedesktop->OnionVectorVersion;
    }
    if (len parts && len parts[0] && parts[0][0] == 's') {
        version = Idedesktop->ScopeVectorVersion;
    }
    header := codec->hexword(revision) + codec->hexword(version);
    if (serial != 0) {
        header += codec->hexword(serial);
    }
    if (skip >= 0) {
        header += codec->hexword(base) + codec->hexword(from) + codec->hexword(into) + codec->hexword(len parts[skip]);
    }
    (valid, wire) := codec->encode(ref Uibridge->Message(codec->View, 0,
        Idedesktop->VectorBegin, ticket, slot, extent, header));
    if (!valid) {
        raise "fail: paired vector declaration encoding";
    }
    output <-= wire;
    fragments(codec, output, ticket, slot, parts, skip);
}


# Own one rooted native output and one bounded job queue. Immutable job strings
# are shared by reference inside Dis; encoding allocates only <=1024-byte pieces.
# Output backpressure blocks this sender alone. Native routing consumes each
# piece before the scheduler resumes; completed therefore follows last delivery.
# Nil job releases the native borrow, acknowledges once, and terminates.
serve(codec: Uibridge, host: Unibus, slot: int, output: chan of array of byte,
      jobs: chan of ref Job, completed: chan of int)
{
    for (;;) {
        job := <-jobs;
        if (job == nil) {
            if (host->attachbulk(slot, nil) != 0) {
                raise "fail: bulk detach";
            }
            completed <-= slot;
            return;
        }
        if (job.token != 0) {
            # Only this sender assembles the legacy native preview-fence value.
            # The UI owner neither copies the large body nor hashes it.
            drawing := "";
            for (part := 0; part < len job.parts; part++) {
                drawing += job.parts[part];
            }
            host->inkdone(job.token, drawing);
        }
        fragments(codec, output, job.ticket, slot, job.parts, -1);
        completed <-= slot;
        job = nil;
    }
}


# Borrow loaded immutable codec/host modules and a live completion channel.
# Each output is rooted by its spawned owner's stack until acknowledged detach.
# The single waiting job is a bound, not an unbounded snapshot backlog.
start(codec: Uibridge, host: Unibus, slot: int,
      completed: chan of int): chan of ref Job
{
    if (codec == nil || host == nil || slot < 1 || slot > 8 || completed == nil) {
        return nil;
    }
    output := chan of array of byte;
    if (host->attachbulk(slot, output) != 0) {
        return nil;
    }
    jobs := chan[1] of ref Job;
    spawn serve(codec, host, slot, output, jobs, completed);
    return jobs;
}
