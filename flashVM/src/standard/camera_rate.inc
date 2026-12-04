/* Copyright (c) 2026 bhgv
 * EN: Measure delivery cadence for the explicitly granted camera.
 * RU: Измерение частоты кадров явно разрешённой камеры.
 */

#define FVM_CAMERA_MS_PER_SECOND 1000.0 /* Convert capture timestamps and the resulting rate. */


/* EN: Clear the history at a capture discontinuity without touching the picture.
 * RU: Сбросить историю при разрыве захвата, сохранив изображение. */
void reset_rate(State &source)
{
    source.capture_count = 0;
    source.capture_next = 0;
    source.capture_receipt = 0;
}


/* EN: Add a validated frame to the camera's native cadence history. Prefer
 * timestamps in frame, falling back to owner receipt time for untimed frames.
 * RU: Добавить проверенный кадр к истории захвата. При наличии использовать
 * timestamp кадра, иначе время получения в потоке владельца. */
void record_rate(State &source, const FVM_MediaFrame &frame)
{
    const double receipt = fvm_net::clock();
    const double limit = DBL_MAX / FVM_CAMERA_MS_PER_SECOND;
    const bool timestamped = frame.has_timestamp && frame.seconds >= -limit && frame.seconds <= limit;
    const double captured = timestamped ? frame.seconds * FVM_CAMERA_MS_PER_SECOND : receipt;
    if (source.capture_count)
    {
        const unsigned int last = (source.capture_next + FVM_CAMERA_RATE_HISTORY - 1U) % FVM_CAMERA_RATE_HISTORY;
        const double elapsed = captured - source.capture_ms[last];
        if (source.capture_timestamped != timestamped || source.width != frame.width || source.height != frame.height ||
            !(elapsed > 0 && elapsed <= FVM_CAMERA_RATE_IDLE_MS))
        {
            reset_rate(source);
        }
    }
    if (timestamped || receipt > 0)
    {
        source.capture_ms[source.capture_next] = captured;
        source.capture_next = (source.capture_next + 1U) % FVM_CAMERA_RATE_HISTORY;
        if (source.capture_count < FVM_CAMERA_RATE_HISTORY)
        {
            ++source.capture_count;
        }
        source.capture_receipt = receipt;
        source.capture_timestamped = timestamped;
    }
}


/* [GC:] EN: Read a recent capture rate from the camera receiver, or zero when
 * there are too few samples, capture stopped, or the picture is muted.
 * RU: Вернуть недавнюю частоту кадров, либо ноль при недостатке отсчётов,
 * остановке захвата или выключенном выводе. */
FVM_Result measured_fps(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *,
    FVM_Value *out, void *)
{
    if (State *camera = state(context, self))
    {
        double fps = 0;
        const double now = fvm_net::clock();
        if (camera->capture_count > 1 && !camera->pixels.empty() &&
            (!now || now - camera->capture_receipt <= FVM_CAMERA_RATE_IDLE_MS))
        {
            const unsigned int first = (camera->capture_next + FVM_CAMERA_RATE_HISTORY - camera->capture_count) %
                FVM_CAMERA_RATE_HISTORY;
            const unsigned int last = (camera->capture_next + FVM_CAMERA_RATE_HISTORY - 1U) % FVM_CAMERA_RATE_HISTORY;
            const double elapsed = camera->capture_ms[last] - camera->capture_ms[first];
            if (elapsed >= FVM_CAMERA_RATE_MIN_MS)
            {
                fps = (camera->capture_count - 1U) * FVM_CAMERA_MS_PER_SECOND / elapsed;
            }
        }
        fvm_value_number(out, fps);
    }
    return FVM_OK;
}
