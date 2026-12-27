/* Copyright (c) 2026 bhgv
 * EN: Bounded streaming FFT filter, isolated per granted microphone.
 * RU: Ограниченный потоковый FFT-фильтр отдельно для каждого микрофона.
 */
#ifndef FVM_MICROPHONE_SPECTRAL_HPP
#define FVM_MICROPHONE_SPECTRAL_HPP
#include "flashvm/microphone_spectral.h"


/* EN: Windowed band transposition with fixed storage and no per-block allocation.
 * RU: Оконный перенос частотных полос с фиксированной памятью без выделений на блок. */
class FVM_MicrophoneSpectral
{
  public:
    /* EN: Prepare inactive empty filter. / RU: Подготовить пустой фильтр. */
    FVM_MicrophoneSpectral();

    /* EN: Select one of four supported capture rates; reset all history on success.
     * RU: Выбрать одну из четырёх частот; сбросить историю при успехе. */
    bool configure(unsigned int rate);

    /* EN: Clear overlap/input while retaining configured tables.
     * RU: Очистить перекрытие и вход, сохранив таблицы. */
    void reset();

    /* EN: Process in-place, exactly count samples, return output peak.
     * RU: Обработать на месте ровно count отсчётов, вернуть пик выхода. */
    int process(short *samples, size_t count);

    /* EN: Nominal window delay in samples. / RU: Задержка окна в отсчётах. */
    unsigned int latency() const { return size_; }

  private:
    unsigned int size_; /* FFT length, power of two / Длина FFT. */
    unsigned int cursor_; /* Next circular input/output index / Индекс колец. */
    unsigned int hop_; /* Samples since last transform / Отсчёты после FFT. */
    unsigned int warmup_; /* Remaining initial silent output / Начальная тишина. */
    bool negative_; /* Phase of integer-bin translation at current hop / Фаза сдвига. */
    double input_[FVM_MICROPHONE_SPECTRAL_MAX_FFT]; /* Capture ring / Кольцо входа. */
    double output_[FVM_MICROPHONE_SPECTRAL_MAX_FFT]; /* Overlap-add ring / Кольцо выхода. */
    double real_[FVM_MICROPHONE_SPECTRAL_MAX_FFT]; /* Spectrum real / Действительная часть. */
    double imag_[FVM_MICROPHONE_SPECTRAL_MAX_FFT]; /* Spectrum imaginary / Мнимая часть. */
    double window_[FVM_MICROPHONE_SPECTRAL_MAX_FFT]; /* Periodic Hann / Окно Ханна. */
    double cosine_[FVM_MICROPHONE_SPECTRAL_MAX_FFT / 2U]; /* FFT twiddle real / Косинус. */
    double sine_[FVM_MICROPHONE_SPECTRAL_MAX_FFT / 2U]; /* FFT twiddle imaginary / Синус. */

    /* EN: Iterative radix-two FFT with inverse normalization.
     * RU: Итеративный radix-2 FFT с нормализацией обратного преобразования. */
    void transform(bool inverse);

    /* EN: Transform one overlapped window, translate allowed bins, synthesize.
     * RU: FFT окна, перенос разрешённых бинов, обратное преобразование. */
    void window_step();

    FVM_MicrophoneSpectral(const FVM_MicrophoneSpectral &); /* Noncopyable / Не копировать. */
    FVM_MicrophoneSpectral &operator=(const FVM_MicrophoneSpectral &);
};
#endif
