/* Copyright (c) 2026 bhgv
 * EN: Schedule detached paint samples between authored guest turns.
 * RU: Планировать независимые отсчёты отрисовки между тактами гостя.
 */
#ifndef FVM_PREVIEW_MOTION_CLOCK_HPP
#define FVM_PREVIEW_MOTION_CLOCK_HPP


/* EN: Track a single presentation transition in monotonic milliseconds.
 * RU: Хранить один переход отображения в монотонных миллисекундах. */
class FVM_PreviewMotionClock
{
    double start_; /* Time when the target authored pose was captured. */
    double end_;   /* Target deadline, or zero when no transition is pending. */
    double next_;  /* Next paint opportunity before or at the target. */

public:

    /* EN/RU: Begin idle / начать без перехода. */
    FVM_PreviewMotionClock() : start_(0), end_(0), next_(0) {}


    /* EN: Schedule at most sixty samples per second until the next authored turn.
     * RU: Запланировать до шестидесяти отсчётов в секунду до следующего такта таймлайна. */
    bool begin(double now, double deadline)
    {
        start_ = now;
        next_ = now + 1000.0 / 60;
        end_ = next_ < deadline ? deadline : 0;
        return active();
    }


    /* EN/RU: Whether the target is pending / ожидает ли показа конечная поза. */
    bool active() const { return end_ > 0; }


    /* EN/RU: Cancel intermediate presentation / отменить промежуточный показ. */
    void clear() { end_ = 0; }


    /* EN: Return the first deadline to wait for, including any logical frame.
     * RU: Вернуть ближайший срок, включая такт таймлайна. */
    double wake(double authored) const { return active() && next_ < authored ? next_ : authored; }


    /* EN: Consume the due opportunity; a late wake skips obsolete samples.
     * RU: Использовать текущую возможность, пропустив устаревшие отсчёты при задержке. */
    double fraction(double now)
    {
        if (now >= end_)
        {
            clear();
            return 1;
        }
        next_ = now + 1000.0 / 60;
        if (next_ > end_)
        {
            next_ = end_;
        }
        return (now - start_) / (end_ - start_);
    }
};
#endif
