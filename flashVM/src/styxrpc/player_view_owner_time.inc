/* Copyright (c) 2027 bhgv
 * EN: Split input-to-capture time on the SDL owner. Take no clock samples
 * outside a frame timing run. All samples belong to the same owner turn.
 * RU: Разделить время от ввода до захвата на потоке окна SDL. Без замера
 * кадров часы не читаются. Все отметки относятся к одному проходу владельца.
 */


/* EN: One process-wide monotonic stamp and CPU time of the calling thread.
 * RU: Показания общих монотонных часов и процессорное время текущего потока. */
typedef struct OwnerStamp
{
    double wall; /* Milliseconds since monotonic origin. */
    double cpu;  /* Thread milliseconds or negative when unavailable. */
} OwnerStamp;


/* EN: Sample only when tracing owner work for view. The caller owns the stamp.
 * RU: Получить отметку для view только при трассировке работы владельца. */
static OwnerStamp owner_stamp(const FVM_PairedView *view)
{
    OwnerStamp stamp;
    stamp.wall = paired_frame_start(view);
    stamp.cpu = stamp.wall > 0 ? paired_thread_cpu() : -1;
    return stamp;
}


/* EN: Return CPU milliseconds between a and b, or -1 without both samples.
 * RU: Вернуть время ЦП между a и b в мс или -1 при отсутствии одного из замеров. */
static double owner_cpu(OwnerStamp a, OwnerStamp b)
{
    return a.cpu >= 0 && b.cpu >= a.cpu ? b.cpu - a.cpu : -1;
}


/* EN: Record the window input pump and the subsequent dispatch separately.
 * Emit the start so the replay can distinguish time before and after this turn.
 * RU: Отдельно записать доставку ввода окна и последующий вызов обработчика.
 * Начало прохода позволяет выделить интервалы до него и после. */
static void owner_time(OwnerStamp begin, OwnerStamp pumped, OwnerStamp dispatched, OwnerStamp end)
{
    if (begin.wall > 0 && pumped.wall >= begin.wall && dispatched.wall >= pumped.wall &&
        end.wall >= dispatched.wall)
    {
        fprintf(stderr, "FVM_PAIRED_OWNER start=%.3f input=%.3f input_cpu=%.3f dispatch=%.3f "
            "dispatch_cpu=%.3f publish=%.3f publish_cpu=%.3f\n", begin.wall, pumped.wall - begin.wall,
            owner_cpu(begin, pumped), dispatched.wall - pumped.wall, owner_cpu(pumped, dispatched),
            end.wall - dispatched.wall, owner_cpu(dispatched, end));
    }
}

/* EN: Time the phases of an owner turn that admits window input. Each stamp
 * marks the end of one phase. Mouse dispatch includes callbacks and picking.
 * RU: Замерить этапы прохода владельца с вводом окна. Каждая отметка задаёт
 * конец этапа. Доставка мыши включает обработчики и поиск цели. */
static void owner_window_time(OwnerStamp begin, OwnerStamp geometry, OwnerStamp window,
                              OwnerStamp stage, OwnerStamp events, OwnerStamp end)
{
    if (begin.wall > 0 && geometry.wall >= begin.wall && window.wall >= geometry.wall &&
        stage.wall >= window.wall && events.wall >= stage.wall && end.wall >= events.wall)
    {
        fprintf(stderr, "FVM_PAIRED_WINDOW_INPUT start=%.3f geometry=%.3f window=%.3f stage=%.3f "
            "events=%.3f events_cpu=%.3f terminal=%.3f\n", begin.wall, geometry.wall - begin.wall,
            window.wall - geometry.wall, stage.wall - window.wall, events.wall - stage.wall,
            owner_cpu(stage, events), end.wall - events.wall);
    }
}
