/* Copyright (c) 2026 bhgv
 * EN: Build bounded capture metadata and child FIR byte strings.
 * RU: Хранить ограниченные метаданные захватов и строки дочерних FIR.
 */

/* EN: Consume a worker header token. Return zero for unrelated token roles.
 * RU: Обработать токен заголовка рабочего тела. Для других ролей вернуть ноль. */
static int worker_metadata(int role, const char *text, int line)
{
    FirModule *m = active->module;
    if (role == B_AVM1_CAPTURE)
    {
        if (m->avm1_capture_count == FIR_AVM1_CAPTURES)
        {
            fir_build_error("too many captured AVM1 variables", line);
            return 1;
        }
        strcpy(m->avm1_captures[m->avm1_capture_count++], text);
        return 1;
    }
    if (role == B_WORKER_NAME)
    {
        if (m->avm1_worker_count == FIR_AVM1_WORKERS)
        {
            fir_build_error("too many inline AVM1 worker entries", line);
            return 1;
        }
        FirAvm1Worker *worker = &m->avm1_workers[m->avm1_worker_count++];
        strcpy(worker->name, text);
        worker->start = m->avm1_worker_bytes;
        return 1;
    }
    if (role == B_WORKER_CHUNK)
    {
        char decoded[FIR_TEXT];
        size_t size = fir_unquote(text, decoded);
        if (active->failed || !m->avm1_worker_count ||
            size > sizeof(m->avm1_worker_text) - m->avm1_worker_bytes)
        {
            fir_build_error("inline AVM1 worker text exceeds its limit", line);
            return 1;
        }
        memcpy(m->avm1_worker_text + m->avm1_worker_bytes, decoded, size);
        m->avm1_worker_bytes += size;
        m->avm1_workers[m->avm1_worker_count - 1].size += size;
        return 1;
    }
    return 0;
}
