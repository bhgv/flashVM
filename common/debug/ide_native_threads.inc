/* Copyright (c) 2026 bhgv
 * EN: Ask the OS threads of this process for a bounded, on-demand stack snapshot.
 * RU: Снимать ограниченные стеки потоков данного процесса по запросу.
 */

enum
{
    IDE_NATIVE_THREADS = 96,  /* Bound thread enumeration and signal fan-out. */
    IDE_NATIVE_TIMEOUT = 600, /* Milliseconds to wait for blocked/uninterruptible threads. */
    IDE_NATIVE_PARKED_FRAMES = 8, /* Frames per thread in a snapshot. */
    IDE_NATIVE_SLOT_BITS = 7,   /* Enough request slots for the enumeration bound. */
    IDE_NATIVE_PHASE_BITS = 2,  /* Lock-free handoff phases carried with the request. */
    IDE_NATIVE_ARMED = 1,      /* One handler may own the slot. */
    IDE_NATIVE_WRITING = 2,    /* The sampled thread is filling the slot. */
    IDE_NATIVE_DONE = 3       /* The sampler can now read the stack. */
};

static int requests[2] = {-1, -1}; /* User requests delivered to the independent sampler. */
static int samples[2] = {-1, -1}; /* Bounded wake notifications, independent of sample lifetime. */
static int sample_signal;         /* Dedicated real-time signal chosen at startup. */
static char thread_path[IDE_REPORT_PATH]; /* Final snapshot path, set before sampler startup. */
static char thread_draft[IDE_REPORT_PATH]; /* Snapshot staging path unique to this process. */


/* EN: One request slot shared only through its atomic generation and phase.
 * RU: Слот запроса с нативным обменом через атомарные поколение и фазу. */
typedef struct
{
    unsigned state;    /* Packed generation, index and ownership phase. */
    NativeSample data; /* Written by the sampled thread before publishing DONE. */
} PendingSample;
static PendingSample pending[IDE_NATIVE_THREADS]; /* Reused by the sole sampler. */


/* EN: Return the packed generation and index without a phase.
 * RU: Упаковать поколение и индекс без фазы. */
static unsigned request_token(unsigned generation, unsigned index)
{
    return ((generation << IDE_NATIVE_SLOT_BITS) | index) << IDE_NATIVE_PHASE_BITS;
}



/* EN: Wake the sampler on a process-directed SIGUSR2. A full pipe already has a request.
 * RU: Разбудить сборщик по SIGUSR2 процесса. Полный канал уже содержит запрос. */
static void request_threads(int number)
{
    const int saved = errno;
    const char request = 1;
    (void)number;
    (void)write(requests[1], &request, 1);
    errno = saved;
}


/* EN: Reply to our same-process queued signal using the interrupted registers.
 * RU: Ответить на собственный сигнал процесса с регистрами прерванного потока. */
static void receive_thread(int number, siginfo_t *info, void *context)
{
    const int saved = errno;
    const char ready = 1;
    (void)number;
    if (info && info->si_code == SI_QUEUE && info->si_pid == getpid())
    {
        const unsigned token = (unsigned)info->si_value.sival_int;
        const unsigned index = (token >> IDE_NATIVE_PHASE_BITS) & ((1U << IDE_NATIVE_SLOT_BITS) - 1);
        unsigned armed = token | IDE_NATIVE_ARMED;
        if (index < IDE_NATIVE_THREADS &&
            __atomic_compare_exchange_n(&pending[index].state, &armed, token | IDE_NATIVE_WRITING,
                0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED))
        {
            sample_thread(&pending[index].data, context);
            __atomic_store_n(&pending[index].state, token | IDE_NATIVE_DONE, __ATOMIC_RELEASE);
            (void)write(samples[1], &ready, 1);
        }
    }
    errno = saved;
}


/* EN: Linux getdents64 entry. Read names from a fixed stack buffer on the sampler.
 * RU: Запись Linux getdents64. Имена читаются из фиксированного буфера сборщика. */
typedef struct
{
    uint64_t inode;          /* Directory inode. */
    int64_t next;            /* Kernel directory cookie. */
    unsigned short length;   /* Size including terminator and padding. */
    unsigned char type;      /* Directory entry type. */
    char name[1];             /* NUL-terminated thread ID or dot entry. */
} NativeDirectoryEntry;


/* EN: Interrupt up to the configured count of current threads in this process only.
 * RU: Прервать ограниченное число текущих потоков только данного процесса. */
static unsigned request_samples(unsigned generation, pid_t *threads)
{
    union
    {
        uint64_t alignment; /* Align Linux's directory entry structures. */
        char bytes[4096];   /* One bounded directory page. */
    } directory;
    const int fd = open("/proc/self/task", O_RDONLY | O_CLOEXEC | O_DIRECTORY);
    siginfo_t signal = {0};
    unsigned count = 0;
    long size;
    if (fd < 0)
    {
        return 0;
    }
    signal.si_signo = sample_signal;
    signal.si_code = SI_QUEUE;
    signal.si_pid = getpid();
    signal.si_uid = getuid();
    while (count < IDE_NATIVE_THREADS &&
           (size = syscall(SYS_getdents64, fd, directory.bytes, sizeof(directory.bytes))) > 0)
    {
        size_t at;
        for (at = 0; at < (size_t)size && count < IDE_NATIVE_THREADS;)
        {
            const NativeDirectoryEntry *entry = (const NativeDirectoryEntry *)(directory.bytes + at);
            const char *digit = directory.bytes + at + offsetof(NativeDirectoryEntry, name);
            unsigned tid = 0;
            while (*digit >= '0' && *digit <= '9' && tid <= (unsigned)INT_MAX / 10)
            {
                tid = tid * 10 + (unsigned)(*digit++ - '0');
            }
            if (!*digit && tid && tid <= INT_MAX)
            {
                const unsigned token = request_token(generation, count);
                unsigned last = __atomic_load_n(&pending[count].state, __ATOMIC_ACQUIRE);
                threads[count] = (pid_t)tid;
                if ((last & 3U) != IDE_NATIVE_WRITING &&
                    __atomic_compare_exchange_n(&pending[count].state, &last, token | IDE_NATIVE_ARMED,
                        0, __ATOMIC_RELEASE, __ATOMIC_RELAXED))
                {
                    signal.si_value.sival_int = (int)token;
                    (void)syscall(SYS_rt_tgsigqueueinfo, signal.si_pid, (pid_t)tid, sample_signal, &signal);
                }
                ++count;
            }
            at += entry->length;
        }
    }
    close(fd);
    return count;
}


/* EN: Read monotonic time for the single wall-clock budget of a snapshot.
 * RU: Прочитать монотонное время для общего срока сбора снимка. */
static int64_t monotonic_millis(void)
{
    struct timespec time = {0};
    clock_gettime(CLOCK_MONOTONIC, &time);
    return (int64_t)time.tv_sec * 1000 + time.tv_nsec / 1000000;
}


/* EN: Gather one generation without waiting for any VM or allocator owned by another thread.
 * RU: Собрать одно поколение без ожидания VM или аллокатора другого потока. */
static void record_threads(unsigned generation)
{
    pid_t threads[IDE_NATIVE_THREADS];
    NativeText report;
    unsigned received, expected, i;
    const int64_t deadline = monotonic_millis() + IDE_NATIVE_TIMEOUT;
    expected = request_samples(generation, threads);
    for (;;)
    {
        struct pollfd ready = {0, POLLIN, 0};
        const int remaining = (int)(deadline - monotonic_millis());
        received = 0;
        for (i = 0; i < expected; ++i)
        {
            const unsigned done = request_token(generation, i) | IDE_NATIVE_DONE;
            if (__atomic_load_n(&pending[i].state, __ATOMIC_ACQUIRE) == done)
            {
                ++received;
            }
        }
        if (received == expected || remaining <= 0)
        {
            break;
        }
        ready.fd = samples[0];
        if (poll(&ready, 1, remaining) > 0)
        {
            char notifications[IDE_NATIVE_THREADS];
            (void)read(samples[0], notifications, sizeof(notifications));
        }
    }
    report.size = 0;
    append_text(&report, host_name);
    append_text(&report, ": native thread snapshot (");
    append_number(&report, received, 10);
    append_text(&report, " of ");
    append_number(&report, expected, 10);
    append_text(&report, " requested threads replied)\n");
    {
        struct timespec now = {0};
        clock_gettime(CLOCK_REALTIME, &now);
        append_text(&report, "Report time (Unix) ");
        append_number(&report, (uintptr_t)now.tv_sec, 10);
        append_text(&report, ".");
        append_number(&report, (uintptr_t)now.tv_nsec, 10);
        append_text(&report, "\n");
    }
    for (i = 0; i < expected && report.size < sizeof(report.bytes) - 80; ++i)
    {
        const unsigned done = request_token(generation, i) | IDE_NATIVE_DONE;
        if (__atomic_load_n(&pending[i].state, __ATOMIC_ACQUIRE) == done)
        {
            const unsigned depth = expected > 32 ? 3 : IDE_NATIVE_PARKED_FRAMES;
            append_sample(&report, &pending[i].data, depth);
        }
        else
        {
            append_text(&report, "Thread ");
            append_number(&report, (uintptr_t)threads[i], 10);
            append_text(&report, ": no reply before deadline\n");
        }
    }
    if (i < expected || report.size == sizeof(report.bytes))
    {
        if (report.size > sizeof(report.bytes) - 40)
        {
            report.size = sizeof(report.bytes) - 40;
            while (report.size && report.bytes[report.size - 1] != '\n')
            {
                --report.size;
            }
        }
        append_text(&report, "  ... output limit reached\n");
    }
    {
        const int fd = open(thread_draft, O_WRONLY | O_CLOEXEC | O_CREAT | O_EXCL, 0600);
        if (fd >= 0)
        {
            const ssize_t count = write(fd, report.bytes, report.size);
            if (close(fd) || count != (ssize_t)report.size || rename(thread_draft, thread_path))
            {
                unlink(thread_draft);
            }
        }
    }
}


/* EN: Poll independently from the VM until process exit.
 * RU: Ожидать запросы независимо от VM до выхода процесса. */
static void *snapshot_worker(void *arg)
{
    struct pollfd ready = {0, POLLIN, 0};
    unsigned generation = 0;
    (void)arg;
    ready.fd = requests[0];
    for (;;)
    {
        char batch[128];
        if (poll(&ready, 1, -1) > 0 && read(requests[0], batch, sizeof(batch)) > 0)
        {
            ++generation;
            record_threads(generation);
        }
    }
    return NULL;
}


/* EN: Start a detached process-lifetime sampler. Roll back dispositions on failure.
 * RU: Запустить сборщик на время жизни процесса. При ошибке вернуть прежние обработчики. */
static void start_threads(const char *slot)
{
    struct sigaction action = {0}, original_sample, original_request;
    pthread_t thread;
    char suffix[72];
    int written = snprintf(suffix, sizeof(suffix), ".threads.%ld", (long)getpid());
    if (written <= 0 || (size_t)written >= sizeof(suffix) ||
        !ide_report_path(thread_path, slot) || !ide_report_path(thread_draft, suffix))
    {
        return;
    }
    sample_signal = SIGRTMAX;
    if (sigaction(sample_signal, NULL, &original_sample) || original_sample.sa_handler != SIG_DFL ||
        sigaction(SIGUSR2, NULL, &original_request) || original_request.sa_handler != SIG_DFL)
    {
        return;
    }
    if (!pipe2(requests, O_CLOEXEC | O_NONBLOCK) && !pipe2(samples, O_CLOEXEC | O_NONBLOCK))
    {
        sigemptyset(&action.sa_mask);
        action.sa_sigaction = receive_thread;
        action.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESTART;
        if (!sigaction(sample_signal, &action, NULL))
        {
            action.sa_handler = request_threads;
            action.sa_flags = SA_RESTART;
            if (!sigaction(SIGUSR2, &action, NULL))
            {
                if (!pthread_create(&thread, NULL, snapshot_worker, NULL))
                {
                    const char *session = getenv("FVM_IDE_SNAPSHOT_SESSION");
                    pthread_detach(thread);
                    if (session && session[0] == '/')
                    {
                        char path[IDE_REPORT_PATH];
                        written = snprintf(path, sizeof(path), "%s/snapshot.%ld", session, (long)getpid());
                        if (written > 0 && (size_t)written < sizeof(path))
                        {
                            const int marker = open(path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
                            if (marker >= 0)
                            {
                                close(marker);
                            }
                        }
                    }
                    return;
                }
                sigaction(SIGUSR2, &original_request, NULL);
            }
            sigaction(sample_signal, &original_sample, NULL);
        }
    }
    close(requests[0]);
    close(requests[1]);
    close(samples[0]);
    close(samples[1]);
}
