/* Copyright (c) 2026 bhgv
 * EN: Serve sequential local Styx sessions on a private Unix socket.
 * RU: Последовательные локальные сессии Styx через закрытый сокет Unix.
 */
typedef struct PlayerDaemon
{
    pthread_mutex_t lock;       /* Protects the current session's shutdown descriptor. */
    sigset_t signals;          /* Blocked in every thread, consumed only by sigwait. */
    int quit[2];               /* Writes once to interrupt the listener's blocking select. */
    int session;               /* Private duplicate, valid until the run returns. */
    volatile sig_atomic_t stop; /* Atomic shutdown request shared with the player owner. */
} PlayerDaemon;

/* EN: Wake either the listener or the active session upon a shutdown signal.
 * RU: Разбудить слушатель или активную сессию при сигнале завершения. */
static void *stop_daemon(void *state)
{
    PlayerDaemon *daemon = state;
    int signal_number;
    char byte = 0;
    do
    {
        signal_number = 0;
    }
    while (sigwait(&daemon->signals, &signal_number) == EINTR);
    pthread_mutex_lock(&daemon->lock);
    __atomic_store_n(&daemon->stop, 1, __ATOMIC_RELEASE);
    if (daemon->session >= 0)
    {
        shutdown(daemon->session, SHUT_RDWR);
    }
    pthread_mutex_unlock(&daemon->lock);
    while (write(daemon->quit[1], &byte, 1) < 0 && errno == EINTR)
    {
    }
    return NULL;
}


/* EN: Verify the absolute socket path has a private parent owned by this user.
 * RU: Проверить, что абсолютный путь находится в закрытом каталоге пользователя. */
static int daemon_address(const char *path, struct sockaddr_un *address)
{
    struct stat directory;
    char parent[sizeof(address->sun_path)];
    char *last;
    size_t length = strlen(path);
    if (!length || path[0] != '/' || length >= sizeof(address->sun_path) || path[length - 1] == '/')
    {
        return 0;
    }
    memcpy(parent, path, length + 1);
    last = strrchr(parent, '/');
    if (last == parent)
    {
        return 0;
    }
    *last = '\0';
    if (stat(parent, &directory) || !S_ISDIR(directory.st_mode) ||
        directory.st_uid != geteuid() || (directory.st_mode & 077))
    {
        return 0;
    }
    memset(address, 0, sizeof(*address));
    address->sun_family = AF_UNIX;
    memcpy(address->sun_path, path, length + 1);
    return 1;
}


/* EN: Bind without replacing a pre-existing endpoint. Return an owned listener.
 * RU: Открыть слушателя, сохраняя существующий адрес при конфликте. */
static int daemon_listener(const char *path, struct stat *identity)
{
    struct sockaddr_un address;
    mode_t mask;
    int fd, bound;
    if (!daemon_address(path, &address))
    {
        errno = EINVAL;
        return -1;
    }
    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0)
    {
        return -1;
    }
    if (fcntl(fd, F_SETFD, FD_CLOEXEC) < 0)
    {
        close(fd);
        return -1;
    }
    mask = umask(077);
    bound = bind(fd, (const struct sockaddr *)&address, sizeof(address));
    umask(mask);
    if (bound || lstat(path, identity))
    {
        int saved = errno;
        close(fd);
        errno = saved;
        return -1;
    }
    return fd;
}


/* EN: Run a fresh playback context and window for each connected client.
 * RU: Запускать отдельный контекст и окно для каждого подключения. */
static int run_daemon(const char *path, FVM_ExecutionMode mode, int renderer, int windowed, const char *capture,
    const PlayerSymbolFiles *symbols, const FVM_PairedMicSource *microphone, const FVM_PairedAudioSource *audio,
    const FVM_PairedCameraSource *camera, const FVM_PairedInputSource *input)
{
    PlayerDaemon daemon;
    struct stat identity, current;
    pthread_t watcher;
    sigset_t previous_signals;
    int masked = 0, watching = 0;
    int status = 0;
    int listener;
    memset(&daemon, 0, sizeof(daemon));
    daemon.session = -1;
    if (pthread_mutex_init(&daemon.lock, NULL))
    {
        return 1;
    }
    listener = daemon_listener(path, &identity);
    if (listener < 0)
    {
        perror("flashvm_styx_player: Unix listener");
        pthread_mutex_destroy(&daemon.lock);
        return 1;
    }
    daemon.quit[0] = daemon.quit[1] = -1;
    sigemptyset(&daemon.signals);
    sigaddset(&daemon.signals, SIGINT);
    sigaddset(&daemon.signals, SIGTERM);
    masked = !pthread_sigmask(SIG_BLOCK, &daemon.signals, &previous_signals);
    if (masked && !pipe(daemon.quit) && !fcntl(daemon.quit[0], F_SETFD, FD_CLOEXEC) &&
        !fcntl(daemon.quit[1], F_SETFD, FD_CLOEXEC) && listener < FD_SETSIZE && daemon.quit[0] < FD_SETSIZE)
    {
        watching = !pthread_create(&watcher, NULL, stop_daemon, &daemon);
    }
    if (!watching || listen(listener, 4) || printf("styx listening %s\n", path) < 0 || fflush(stdout))
    {
        status = 1;
    }
    while (!status && !__atomic_load_n(&daemon.stop, __ATOMIC_ACQUIRE))
    {
        fd_set readable;
        int ready;
        FD_ZERO(&readable);
        FD_SET(listener, &readable);
        FD_SET(daemon.quit[0], &readable);
        ready = select(1 + (listener > daemon.quit[0] ? listener : daemon.quit[0]),
            &readable, NULL, NULL, NULL);
        if (ready < 0 && errno == EINTR)
        {
            continue;
        }
        if (ready < 0)
        {
            status = 1;
        }
        else if (FD_ISSET(daemon.quit[0], &readable))
        {
            break;
        }
        else if (FD_ISSET(listener, &readable))
        {
            int fd = accept(listener, NULL, NULL);
            if (fd < 0)
            {
                if (errno != EINTR)
                {
                    status = 1;
                }
            }
            else
            {
                int session = fcntl(fd, F_SETFD, FD_CLOEXEC) < 0 ? -1 : fcntl(fd, F_DUPFD_CLOEXEC, PLAYER_MIN_FD);
                pthread_mutex_lock(&daemon.lock);
                daemon.session = session;
                pthread_mutex_unlock(&daemon.lock);
                if (session >= 0 && !__atomic_load_n(&daemon.stop, __ATOMIC_ACQUIRE))
                {
                    FVM_PairedView *view = fvm_paired_view_create(windowed, capture);
                    if (view)
                    {
                        if (run(fd, mode, renderer, view, PLAYER_SERVE_FORWARD, 0, NULL, symbols, microphone, audio, camera, input, &daemon.stop))
                        {
                            fputs("flashvm_styx_player: local Styx session failed\n", stderr);
                        }
                        fvm_paired_view_destroy(view);
                    }
                    else
                    {
                        close(fd);
                        status = 1;
                    }
                }
                else
                {
                    close(fd);
                    status = session < 0;
                }
                pthread_mutex_lock(&daemon.lock);
                daemon.session = -1;
                pthread_mutex_unlock(&daemon.lock);
                if (session >= 0)
                {
                    close(session);
                }
            }
        }
    }
    if (watching)
    {
        if (!__atomic_load_n(&daemon.stop, __ATOMIC_ACQUIRE))
        {
            pthread_kill(watcher, SIGTERM);
        }
        pthread_join(watcher, NULL);
    }
    if (daemon.quit[0] >= 0)
    {
        close(daemon.quit[0]);
        close(daemon.quit[1]);
    }
    if (masked)
    {
        pthread_sigmask(SIG_SETMASK, &previous_signals, NULL);
    }
    pthread_mutex_destroy(&daemon.lock);
    close(listener);
    if (!lstat(path, &current) && current.st_ino == identity.st_ino && current.st_dev == identity.st_dev)
    {
        unlink(path);
    }
    return status;
}
