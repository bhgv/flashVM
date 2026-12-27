/* Copyright (c) 2026 bhgv
 * EN: Offline raw S16 voice-band experiment, no live capture or playback.
 * RU: Офлайн-эксперимент с полосами голоса S16, без захвата и воспроизведения.
 */
#include "../../../src/standard/microphone_spectral.hpp" /* Same FFT as capture / Тот же FFT. */
#include <cstdio> /* Binary files / Бинарные файлы. */
#include <cmath> /* Synthetic test tone / Тестовый тон. */
#include <cstdlib> /* Exit and rate conversion / Итог и частота. */
#include <cstring> /* Compare paths and flush zeros / Строки и нули. */
#include <new> /* Checked native allocation / Проверяемое выделение. */

namespace
{
/* EN: Write processed samples after removing initial algorithmic delay.
 * RU: Записать обработанный PCM после удаления начальной задержки. */
bool write_pcm(FILE *file, const short *pcm, size_t count, size_t &skip)
{
    const size_t dropped = count < skip ? count : skip; /* Drop only latency / Только задержку. */
    skip -= dropped; /* Preserve remaining delay across chunks / Перенос задержки. */
    return std::fwrite(pcm + dropped, sizeof(short), count - dropped, file) == count - dropped; /* Output / Запись. */
}


/* EN: With no arguments, verify one original tone and print usage.
 * RU: Без аргументов проверить исходный тон и показать справку. */
bool self_test()
{
    const unsigned int size = 512U; /* 11025 Hz FFT window / Окно. */
    const double pi = 3.14159265358979323846; /* Phase / Фаза. */
    FVM_MicrophoneSpectral filter; /* Isolated offline state / Состояние фильтра. */
    short samples[size * 4U]; /* Four windows / Четыре окна. */
    if (!filter.configure(FVM_AVM1_MICROPHONE_DEFAULT_HZ)) /* Supported rate / Частота. */
    {
        return false; /* Configuration failed / Отказ. */
    }
    for (unsigned int i = 0; i < size * 4U; ++i) /* Original tone in fifth band / Тон в пятой. */
    {
        samples[i] = static_cast<short>(6000.0 * std::cos(2.0 * pi * 13.0 * i / size)); /* S16 / Отсчёт. */
    }
    filter.process(samples, size * 4U); /* Apply FFT / Применить FFT. */
    double moved = 0, old = 0; /* Correlations on the steady-state window / Корреляции. */
    for (unsigned int i = 0; i < size; ++i) /* Compare bin 7 with bin 13 / Сравнить бины. */
    {
        const double phase = 2.0 * pi * i / size; /* Local phase / Фаза. */
        const short value = samples[3U * size + i]; /* Settled output / Установившийся выход. */
        moved += value * std::cos(7.0 * phase); /* Target / Цель. */
        old += value * std::cos(13.0 * phase); /* Original / Исходный. */
    }
    return 2.0 * std::fabs(moved) / size > 5900.0 && 2.0 * std::fabs(old) / size < 3.0; /* Verify / Сверить. */
}
}


/* EN: Convert a raw native-endian mono S16 file at a supported capture rate.
 * RU: Преобразовать сырой моно S16 в порядке байтов машины на допустимой частоте. */
int main(int argc, char **argv)
{
    if (argc == 1) /* Self-test, also usable by CTest / Самотест. */
    {
        const bool ok = self_test(); /* Verify transfer / Проверить перенос. */
        std::puts(ok ? "PASS FFT fifth-to-third" : "FAIL FFT fifth-to-third"); /* Report / Итог. */
        std::printf("usage: %s 5512|11025|22050|44100 input.raw output.raw\n", argv[0]); /* Help / Справка. */
        return ok ? EXIT_SUCCESS : EXIT_FAILURE; /* Status / Код. */
    }
    if (argc != 4 || !std::strcmp(argv[2], argv[3])) /* Input and output must differ / Пути различны. */
    {
        std::fprintf(stderr, "usage: %s 5512|11025|22050|44100 input.raw output.raw\n", argv[0]); /* Help / Справка. */
        return EXIT_FAILURE; /* No file opened / Файлы не открыты. */
    }
    char *end = 0; /* Check entire rate argument / Проверить аргумент целиком. */
    const unsigned long rate = std::strtoul(argv[1], &end, 10); /* Hz / Гц. */
    if (!end || end == argv[1] || *end || rate > FVM_AVM1_MICROPHONE_HIGH_HZ) /* Reject invalid rate / Отказ. */
    {
        return EXIT_FAILURE; /* Preserve input / Вход неизменен. */
    }
    FILE *existing = std::fopen(argv[3], "rb"); /* Avoid replacing an existing source/destination / Не заменять файл. */
    if (existing) /* Require a new output file / Требовать новый выход. */
    {
        std::fclose(existing); /* Preserve existing data / Сохранить данные. */
        std::fprintf(stderr, "output already exists\n"); /* Clear reason / Причина. */
        return EXIT_FAILURE; /* No file changed / Без изменений. */
    }
    FVM_MicrophoneSpectral *filter = new (std::nothrow) FVM_MicrophoneSpectral; /* Allocate bounded filter / Фильтр. */
    if (!filter || !filter->configure(static_cast<unsigned int>(rate))) /* Four supported rates / Четыре частоты. */
    {
        delete filter; /* Release on failure / Освободить при отказе. */
        return EXIT_FAILURE; /* No file opened / Не открыто. */
    }
    FILE *input = std::fopen(argv[2], "rb"); /* Borrow source bytes / Читать источник. */
    FILE *output = input ? std::fopen(argv[3], "wb") : 0; /* Create new PCM output / Создать выход. */
    bool ok = input && output; /* Stop on I/O failure / Остановиться при ошибке. */
    short samples[FVM_AVM1_MICROPHONE_MAX_SAMPLES]; /* Fixed block / Фиксированный блок. */
    size_t skip = filter->latency(); /* Remove initial delay offline / Убрать задержку офлайн. */
    while (ok) /* Convert successive blocks / Обработка блоков. */
    {
        const size_t bytes = std::fread(samples, 1, sizeof(samples), input); /* Read byte count / Число байтов. */
        if (bytes % sizeof(short) || std::ferror(input)) /* Reject truncated S16 / Неполный отсчёт. */
        {
            ok = false; /* Partial output is an error / Частичный выход — ошибка. */
            break; /* Stop / Остановиться. */
        }
        const size_t count = bytes / sizeof(short); /* Number of samples / Число отсчётов. */
        if (!count) /* EOF / Конец. */
        {
            break; /* Flush delayed tail below / Хвост ниже. */
        }
        filter->process(samples, count); /* The same FFT path as the microphone / Тот же FFT. */
        ok = write_pcm(output, samples, count, skip); /* Store translated bands / Записать полосы. */
    }
    if (ok) /* Recover the final delayed window / Получить последний задержанный участок. */
    {
        const size_t tail = filter->latency(); /* One window at most / Не более окна. */
        std::memset(samples, 0, tail * sizeof(short)); /* No additional sound / Только нули. */
        filter->process(samples, tail); /* Finish overlap / Завершить перекрытие. */
        ok = write_pcm(output, samples, tail, skip); /* Preserve original sample count / Длина исходника. */
    }
    if (input) /* Release input / Закрыть вход. */
    {
        std::fclose(input); /* Read-only source / Только чтение. */
    }
    if (output && std::fclose(output)) /* Detect final write error / Проверить запись. */
    {
        ok = false; /* Partial destination / Частичный выход. */
    }
    delete filter; /* Release isolated state / Освободить фильтр. */
    return ok ? EXIT_SUCCESS : EXIT_FAILURE; /* Report result / Итог. */
}
