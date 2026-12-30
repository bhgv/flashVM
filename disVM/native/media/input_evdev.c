/* Copyright (c) 2026 bhgv
 * EN: Explicit Linux evdev admission and cancellable DVI1 capture.
 * RU: Явный допуск Linux evdev и отменяемый захват DVI1.
 */
#define _POSIX_C_SOURCE 200809L
#include "input_evdev_internal.h"
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <unistd.h>


/* EN: Restrict path to exactly /dev/input/event followed by decimal digits.
 * Borrow string; no filesystem lookup.
 * RU: Разрешить только /dev/input/event с десятичными цифрами. Путь
 * заимствован; поиска в файловой системе нет. */
static int device_path(const char *path)
{
    static const char prefix[] = "/dev/input/event";
    if (!path || strncmp(path, prefix, sizeof(prefix) - 1U))
    {
        return 0;
    }
    const char *suffix = path + sizeof(prefix) - 1U;
    size_t length = strspn(suffix, "0123456789");
    return length && length <= 10 && !suffix[length];
}


/* EN/RU: Contract in input_evdev.h. / Контракт в input_evdev.h. */
int dvm_evdev_config_valid(const DvmEvdevConfig *config)
{
    if (!config || !config->count || config->count > DVM_EVDEV_MAX_DEVICES ||
        !config->width || config->width > DVM_EVDEV_MAX_EXTENT ||
        !config->height || config->height > DVM_EVDEV_MAX_EXTENT)
    {
        return 0;
    }
    for (unsigned i = 0; i < config->count; ++i)
    {
        if (!device_path(config->paths[i]))
        {
            return 0;
        }
        for (unsigned j = 0; j < i; ++j)
        {
            if (!strcmp(config->paths[i], config->paths[j]))
            {
                return 0;
            }
        }
    }
    return 1;
}


/* EN: Read one bit in a zero-initialized evdev capability byte array.
 * RU: Прочитать бит инициализированного нулями массива возможностей evdev. */
static int bit(const unsigned char *bits, unsigned index)
{
    return (bits[index / 8U] & (1U << (index % 8U))) != 0;
}


/* EN: Verify actual evdev identity and at least one supported key/button
 * or relative axis; query authoritative vertical wheel capability.
 * RU: Проверить настоящий evdev и хотя бы одну поддержанную клавишу,
 * кнопку или относительную ось; запросить тип вертикального колеса. */
static int capabilities(int fd, DvmEvdevSource *source)
{
    int version = 0;
    unsigned char types[(EV_MAX + 8U) / 8U] = {0};
    unsigned char keys[(KEY_MAX + 8U) / 8U] = {0};
    unsigned char rel[(REL_MAX + 8U) / 8U] = {0};
    int supported = 0;
    if (ioctl(fd, EVIOCGVERSION, &version) < 0 || version <= 0 ||
        ioctl(fd, EVIOCGBIT(0, sizeof(types)), types) < 0)
    {
        return 0;
    }
    if (bit(types, EV_KEY))
    {
        if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keys)), keys) < 0)
        {
            return 0;
        }
        for (unsigned code = 0; code <= KEY_MAX; ++code)
        {
            if (bit(keys, code) && dvm_evdev_key(code))
            {
                supported = 1;
                break;
            }
        }
    }
    if (bit(types, EV_REL))
    {
        if (ioctl(fd, EVIOCGBIT(EV_REL, sizeof(rel)), rel) < 0)
        {
            return 0;
        }
#ifdef REL_WHEEL_HI_RES
        source->highres = bit(rel, REL_WHEEL_HI_RES);
#endif
        supported = supported || bit(rel, REL_X) || bit(rel, REL_Y) ||
            bit(rel, REL_WHEEL) || source->highres;
    }
    return supported;
}


/* EN/RU: Contract in input_evdev_internal.h. / Контракт в input_evdev_internal.h. */
void dvm_evdev_capture_close(void *handle)
{
    DvmEvdevCapture *capture = handle;
    if (capture)
    {
        for (unsigned i = 0; i < capture->mapper.count; ++i)
        {
            if (capture->fd[i] >= 0)
            {
                close(capture->fd[i]);
            }
        }
        free(capture);
    }
}


/* EN: Open all explicit paths read-only, nonblocking, fresh kernel clients.
 * Reject inaccessible, duplicate physical or incompatible devices as a unit.
 * Assign handle only on success. Never grab the desktop's devices.
 * RU: Открыть явно заданные пути только для чтения, неблокирующие клиенты
 * ядра. При отказе, дубликате или несовместимости закрыть все. Не захватывать
 * устройства рабочего стола; handle выдать только при успехе. */
static int open_capture(void *state, void **handle)
{
    const DvmEvdevConfig *config = state;
    if (!dvm_evdev_config_valid(config) || !handle)
    {
        return 0;
    }
    DvmEvdevCapture *capture = calloc(1, sizeof(*capture));
    if (!capture)
    {
        return 0;
    }
    dvm_evdev_mapper_init(&capture->mapper, config->count, config->width, config->height);
    dev_t devices[DVM_EVDEV_MAX_DEVICES];
    for (unsigned i = 0; i < config->count; ++i)
    {
        capture->fd[i] = -1;
    }
    for (unsigned i = 0; i < config->count; ++i)
    {
        struct stat st;
        int fd = open(config->paths[i], O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        capture->fd[i] = fd;
        if (fd < 0 || fstat(fd, &st) || !S_ISCHR(st.st_mode) ||
            !capabilities(fd, &capture->mapper.sources[i]))
        {
            dvm_evdev_capture_close(capture);
            return 0;
        }
        devices[i] = st.st_rdev;
        for (unsigned j = 0; j < i; ++j)
        {
            if (devices[j] == devices[i])
            {
                dvm_evdev_capture_close(capture);
                return 0;
            }
        }
    }
    *handle = capture;
    return 1;
}


/* EN: Wait for an input record, returning selected device index or -1 on
 * cancellation/terminal failure. Round-robin across ready devices; a lost
 * member invalidates the entire aggregate hold state.
 * RU: Ждать запись, вернуть индекс устройства либо -1 при отмене/ошибке.
 * Циклический обход готовых устройств; потеря одного отзывает весь поток. */
static int ready(DvmEvdevCapture *capture, DvmInputCancel cancel, void *state)
{
    struct pollfd fds[DVM_EVDEV_MAX_DEVICES];
    unsigned count = capture->mapper.count;
    for (unsigned i = 0; i < count; ++i)
    {
        fds[i].fd = capture->fd[i];
        fds[i].events = POLLIN;
        fds[i].revents = 0;
    }
    while (!cancel(state))
    {
        int result = poll(fds, count, DVM_EVDEV_POLL_MS);
        if (result < 0 && errno != EINTR)
        {
            return -1;
        }
        if (result <= 0)
        {
            continue;
        }
        for (unsigned i = 0; i < count; ++i)
        {
            if (fds[i].revents & (POLLERR | POLLHUP | POLLNVAL))
            {
                return -1;
            }
        }
        for (unsigned i = 0; i < count; ++i)
        {
            unsigned index = (capture->next + i) % count;
            if (fds[index].revents & POLLIN)
            {
                capture->next = (index + 1U) % count;
                return (int)index;
            }
        }
    }
    return -1;
}


/* EN/RU: Contract in input_evdev_internal.h. / Контракт в input_evdev_internal.h. */
int dvm_evdev_capture_recv(void *handle, StyxRpcInputEvent *event, DvmInputCancel cancel, void *state)
{
    DvmEvdevCapture *capture = handle;
    while (!capture->failed && !cancel(state))
    {
        if (capture->head < capture->count)
        {
            *event = capture->batch[capture->head++];
            return 1;
        }
        int index = ready(capture, cancel, state);
        if (index < 0)
        {
            break;
        }
        struct input_event native;
        ssize_t used = read(capture->fd[index], &native, sizeof(native));
        if (used < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR))
        {
            continue;
        }
        if (used != (ssize_t)sizeof(native))
        {
            break;
        }
        int translated = dvm_evdev_translate(&capture->mapper, (unsigned)index, &native, capture->batch);
        if (translated < 0)
        {
            break;
        }
        capture->head = 0;
        capture->count = (unsigned)translated;
    }
    capture->failed = 1;
    return 0;
}


const DvmInputDriver dvm_input_evdev = {open_capture, dvm_evdev_capture_recv, dvm_evdev_capture_close}; /* Read-only source. */
