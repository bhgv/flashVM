/* Copyright (c) 2026 bhgv
 * EN: Pace private movie timelines by deadlines on their own workers.
 * RU: Продвигать частные таймлайны по срокам в их рабочих потоках.
 */
#ifndef FVM_PREVIEW_CLOCK_HPP
#define FVM_PREVIEW_CLOCK_HPP


/* EN: Owner-local clock in monotonic milliseconds. It never advances a burst to
 * repay missed frames after a long paint, a debugger stop or OS scheduling.
 * RU: Локальные монотонные часы в миллисекундах. После длинной отрисовки,
 * остановки отладчика или задержки планировщика пропускают догоняющие кадры. */
class FVM_PreviewClock
{
    double period_;   /* Authored interval in milliseconds. */
    double deadline_; /* Monotonic time of the next timeline turn. */

public:

    /* EN: Make the first frame eligible immediately at now. rate is positive FPS.
     * RU: Разрешить первый кадр сразу в now. rate задаёт положительную частоту кадров. */
    FVM_PreviewClock(double now, double rate) : period_(1000.0 / rate), deadline_(now) {}


    /* EN: Return whether the guest may start a timeline turn at now.
     * RU: Вернуть, может ли гость начать такт в now. */
    bool due(double now) const { return now >= deadline_; }


    /* EN: Consume the due deadline at now, keeping normal rendering inside its interval.
     * RU: Погасить срок в now, учитывая отрисовку внутри её обычного интервала. */
    void advance(double now)
    {
        deadline_ += period_;
        if (deadline_ <= now)
        {
            deadline_ = now + period_;
        }
    }


    /* EN: Return the rounded-up wait. Call only before the deadline.
     * RU: Вернуть округлённое вверх время ожидания. Вызывать только до срока. */
    unsigned long wait(double now) const { return static_cast<unsigned long>(deadline_ - now) + 1; }
};

#endif
