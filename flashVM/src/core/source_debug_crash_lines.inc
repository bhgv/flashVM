/* Copyright (c) 2026 bhgv
 * EN: Exclude nested function bodies from postmortem source lookup.
 * RU: Исключать тела вложенных функций из поиска строки для бэктрейса.
 */


/* EN: On a fault, resolve offset against marked lines in the current body.
 * data owns the matched SWD. frame supplies validated AVM1 and its image offset.
 * Return the nearest mark in this body, or NULL if this body has no prior mark.
 * RU: После ошибки найти ближайшую метку offset в текущем теле. data хранит
 * SWD, frame передаёт проверенный AVM1 и начало тела в образе. Вернуть NULL,
 * если перед offset в этом теле нет меток. */
const Line *crash_line(const FVM_DebugSourceData &data, const FVM_CrashActivation &frame, unsigned long offset)
{
    const unsigned char *body = frame.source;
    const size_t size = frame.source_size;
    const size_t origin = frame.source_origin;
    const Line *previous = 0;
    size_t segment = 0;
    size_t at = 0;
    while (at <= offset)
    {
        const unsigned int action = body[at++];
        if (action < FVM_AVM1_LONG_ACTION_BASE)
        {
            continue;
        }
        if (size - at < 2)
        {
            break;
        }
        const size_t length = body[at] | (static_cast<size_t>(body[at + 1]) << 8);
        at += 2;
        if (length > size - at)
        {
            break;
        }
        if (action == FVM_AVM1_ACTION_DEFINE_FUNCTION || action == FVM_AVM1_ACTION_DEFINE_FUNCTION2)
        {
            FVM_FunctionRecord child;
            if (!fvm_function_record(body, size, at, length, child, action == FVM_AVM1_ACTION_DEFINE_FUNCTION2, true) ||
                child.body > offset)
            {
                break;
            }
            const Line *line = nearest(data, origin + segment, child.body - segment - 1);
            if (line)
            {
                previous = line;
            }
            if (offset < child.next)
            {
                return previous;
            }
            at = segment = child.next;
        }
        else
        {
            at += length;
        }
    }
    const Line *line = nearest(data, origin + segment, offset - segment);
    return line ? line : previous;
}
