/* Copyright (c) 2026 bhgv
 * EN: Run the packaged Coco/R and NC64 tool in an isolated compiler process.
 * RU: Запуск поставляемого Coco/R и NC64 в отдельном процессе компиляции.
 */
#define _GNU_SOURCE
#include "compiler_limbo.h"
#include "vfs/cancel.h"
#include "../../fir/v1/include/fir.h"
#include "../../tools/limbo-bootstrap/host/workspace_io.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>


/* EN/RU: See compiler_limbo.h. / См. compiler_limbo.h. */
int dvm_limbo_script_path(const char *path)
{
    size_t size = strlen(path);
    return size >= 3 && !strcmp(path + size - 3, ".bs");
}

/* EN: Locate the package/build beside the actual running binary. Write the
 * trusted SDK directory and tool path into caller buffers of path capacity.
 * RU: Найти пакет/сборку рядом с исполняемым бинарником. Записать каталог SDK
 * и путь компилятора в буферы caller ёмкостью path. */
static int find_tool(char *sdk, char *tool)
{
    ssize_t size = readlink("/proc/self/exe", sdk, LIMBO_WORKSPACE_PATH);
    if (size <= 0 || size >= LIMBO_WORKSPACE_PATH)
    {
        return 0;
    }
    sdk[size] = 0;
    char *slash = strrchr(sdk, '/');
    if (!slash)
    {
        return 0;
    }
    *slash = 0;
    int count = snprintf(tool, LIMBO_WORKSPACE_PATH, "%s/limbo-native", sdk);
    if (count > 0 && (size_t)count < LIMBO_WORKSPACE_PATH && access(tool, X_OK) == 0)
    {
        return 1;
    }
    count = snprintf(tool, LIMBO_WORKSPACE_PATH, "%s/own-limbo/limbo_dis", sdk);
    return count > 0 && (size_t)count < LIMBO_WORKSPACE_PATH && access(tool, X_OK) == 0;
}


/* EN: Start exactly the trusted tool with a private input socket and log.
 * tool/source are borrowed stable paths. Return positive PID or -1 and errno.
 * RU: Запустить доверенный компилятор с сокетом входа и своим логом.
 * tool/source заимствованы. Вернуть положительный PID или -1 с errno. */
static pid_t start_tool(char *tool, const char *path, const char *directory, int optimize, int socket, int log)
{
    char target[LIMBO_WORKSPACE_PATH + 16];
    char temporary[LIMBO_WORKSPACE_PATH + 16];
    snprintf(target, sizeof(target), "%s/result.dis", directory);
    snprintf(temporary, sizeof(temporary), "TMPDIR=%s", directory);
    char *env[] = {temporary, "LC_ALL=C", NULL};
    char *args[12];
    size_t count = 0;
    args[count++] = tool;
    args[count++] = LIMBO_WORKSPACE_FLAG;
    args[count++] = "-g";
    if (optimize)
    {
        args[count++] = "-O";
    }
    if (dvm_limbo_script_path(path))
    {
        args[count++] = "-C";
        args[count++] = "-i"; /* Preserve authored calls in runtime traces. */
    }
    args[count++] = "-I";
    args[count++] = LIMBO_WORKSPACE_SDK;
    args[count++] = "-o";
    args[count++] = target;
    args[count++] = (char *)path;
    args[count] = NULL;

    posix_spawn_file_actions_t actions;
    int status = posix_spawn_file_actions_init(&actions);
    if (status)
    {
        errno = status;
        return -1;
    }
    pid_t child;
    if (!(status = posix_spawn_file_actions_adddup2(&actions, socket, STDIN_FILENO)) &&
        !(status = posix_spawn_file_actions_adddup2(&actions, log, STDOUT_FILENO)) &&
        !(status = posix_spawn_file_actions_adddup2(&actions, log, STDERR_FILENO)))
    {
        status = posix_spawn(&child, tool, &actions, NULL, args, env);
    }
    posix_spawn_file_actions_destroy(&actions);
    if (status)
    {
        errno = status;
        return -1;
    }
    return child;
}


/* EN: Interrupt the waiting source exchange using the tap-owned socket copy.
 * RU: Прервать ожидание обмена через копию сокета, принадлежащую подписке. */
static void cancel_exchange(void *state)
{
    shutdown(*(int *)state, SHUT_RDWR);
}


/* EN: Retire tap state after all cancellation callbacks. Consumes its socket.
 * RU: Освободить подписку после обработчиков отмены, закрыть её сокет. */
static void retire_exchange(void *state)
{
    close(*(int *)state);
    free(state);
}


/* EN: Register cancellation against an independently owned duplicate of fd.
 * RU: Зарегистрировать отмену на самостоятельной копии дескриптора fd. */
static DVM_CancelTap *watch_exchange(int fd)
{
    int *state = malloc(sizeof(*state));
    if (!state)
    {
        return NULL;
    }
    *state = fcntl(fd, F_DUPFD_CLOEXEC, 3);
    if (*state < 0)
    {
        free(state);
        return NULL;
    }
    DVM_CancelTap *tap = dvm_cancel_subscribe(dvm_cancel_current(), cancel_exchange, state, retire_exchange);
    if (!tap)
    {
        retire_exchange(state);
    }
    return tap;
}


/* EN: Read a complete bounded file from the private job directory. Give
 * ownership to output on success, otherwise leave it empty and return a stage.
 * RU: Прочитать ограниченный файл задания целиком. Передать во владение output
 * при успехе, иначе оставить пустым и вернуть стадию ошибки. */
static DvmCompileStage read_product(int directory, const char *name, unsigned char **output, size_t *size)
{
    int fd = openat(directory, name, O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0)
    {
        return DVM_COMPILE_RESOURCE;
    }
    struct stat info;
    DvmCompileStage stage = DVM_COMPILE_RESOURCE;
    if (!fstat(fd, &info) && S_ISREG(info.st_mode) && info.st_size > 0)
    {
        size_t length = (size_t)info.st_size;
        if (length > DVM_COMPILER_MAX_RESULT)
        {
            stage = DVM_COMPILE_LIMIT;
        }
        else
        {
            unsigned char *data = malloc(length);
            size_t used = 0;
            while (data && used < length)
            {
                ssize_t part = read(fd, data + used, length - used);
                if (part > 0)
                {
                    used += (size_t)part;
                }
                else if (part == 0 || errno != EINTR)
                {
                    break;
                }
            }
            if (used == length)
            {
                *output = data;
                *size = length;
                stage = DVM_COMPILE_OK;
            }
            else
            {
                free(data);
            }
        }
    }
    close(fd);
    return stage;
}


/* EN: Map a trusted physical line or an exact Coco/R byte position into the
 * borrowed primary snapshot. An error at EOF has an empty selectable span.
 * RU: Сопоставить физическую строку или позицию Coco/R с байтами основного
 * снимка. У ошибки в EOF допустимо пустое выделение. */
static void main_span(DvmCompileOutput *output, const unsigned char *source, size_t size)
{
    size_t first = 0;
    if (output->offset >= 0 && (size_t)output->offset <= size)
    {
        first = (size_t)output->offset;
        size_t end = first;
        if (end < size && source[end] != '\r' && source[end] != '\n')
        {
            do
            {
                end++;
            } while (end < size && (source[end] & 0xC0U) == 0x80U);
        }
        output->length = end - first;
        return;
    }
    output->offset = -1;
    for (int line = 1; line < output->line; ++line)
    {
        const unsigned char *newline = memchr(source + first, '\n', size - first);
        if (!newline)
        {
            return;
        }
        first = (size_t)(newline - source) + 1;
    }
    size_t end = first;
    while (end < size && source[end] != '\n' && source[end] != '\r')
    {
        end++;
    }
    output->offset = (long)first;
    output->length = end - first;
}

/* EN: Map the main-file log format to one physical UTF-8 byte line.
 * path/source/size belong to the job. Keep include errors as plain text.
 * RU: Сопоставить первую ошибку основного файла физической строке UTF-8.
 * path/source/size принадлежат заданию. Ошибки include сохраняются текстом. */
static void select_line(DvmCompileOutput *output, const char *path, const unsigned char *source, size_t size)
{
    const char *message = output->message;
    size_t length = strlen(path);
    const char *position = NULL;
    int kind = FIR_DIAG_SEMANTIC;
    if (!strncmp(message, path, length) && message[length] == ':')
    {
        position = message + length + 1;
        if (!strncmp(position, " Coco/R ", 8))
        {
            position += 8;
            kind = FIR_DIAG_SYNTAX;
        }
    }
    else if (!strncmp(message, "can't open ", 11) && !strncmp(message + 11, path, length) &&
             !strncmp(message + 11 + length, ": Coco/R ", 9))
    {
        position = message + 20 + length;
        kind = FIR_DIAG_SYNTAX;
    }
    if (!position || *position < '1' || *position > '9')
    {
        return;
    }
    char *end;
    long line = strtol(position, &end, 10);
    if (*end != ':' || line <= 0 || (unsigned long)line > size + 1U)
    {
        return;
    }
    output->kind = kind;
    output->line = (int)line;
    main_span(output, source, size);
}


/* EN: Read the trusted compiler's first located error from its private
 * staging directory. Canonicalize the path in the same Dis namespace.
 * RU: Прочитать первую ошибку с координатой из частного каталога компилятора.
 * Привести путь к каноническому виду в том же пространстве имён Dis. */
static int read_diagnostic(int directory, DVM_Namespace *group, const char *path,
    const unsigned char *source, size_t size, DvmCompileOutput *output)
{
    int fd = openat(directory, LIMBO_WORKSPACE_DIAGNOSTIC, O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0)
    {
        return 0;
    }
    FILE *report = fdopen(fd, "rb");
    if (!report)
    {
        close(fd);
        return 0;
    }
    char header[96], name[LIMBO_WORKSPACE_PATH];
    unsigned line, offset, path_size, note_size;
    int ok = fgets(header, sizeof(header), report) && strchr(header, '\n') &&
        sscanf(header, "%u %u %u %u", &line, &offset, &path_size, &note_size) == 4 &&
        line && line <= LIMBO_WORKSPACE_FILE + 1U && offset <= LIMBO_WORKSPACE_FILE + 1U &&
        path_size && path_size < sizeof(name) && note_size && note_size <= LIMBO_WORKSPACE_FILE &&
        fread(name, 1, path_size, report) == path_size && name[0] == '/' && !memchr(name, 0, path_size);
    size_t note = 0;
    if (ok)
    {
        note = note_size < sizeof(output->note) ? note_size : sizeof(output->note) - 1;
        ok = fread(output->note, 1, note, report) == note;
    }
    fclose(report);
    DVM_NamespacePlan plan;
    name[ok ? path_size : 0] = 0;
    if (!ok || !dvm_namespace_plan(group, name, &plan))
    {
        output->note[0] = 0;
        return 0;
    }
    output->note[note] = 0;
    output->line = (int)line;
    output->kind = offset ? FIR_DIAG_SYNTAX : FIR_DIAG_SEMANTIC;
    output->offset = (long)offset - 1;
    if (!strcmp(path, plan.path))
    {
        main_span(output, source, size);
    }
    else
    {
        memcpy(output->file, plan.path, strlen(plan.path) + 1);
    }
    return 1;
}


/* EN: Capture the build log and first located compiler error. Use the main
 * file's log location if it has no separate report in the staging directory.
 * RU: Сохранить журнал и первую ошибку с координатами. При отсутствии
 * структурированного отчёта проверить позицию основного файла в журнале. */
static void diagnose(int log, int directory, DVM_Namespace *group, const char *path,
                     const unsigned char *source, size_t size, DvmCompileOutput *output)
{
    ssize_t length = pread(log, output->message, sizeof(output->message) - 1, 0);
    if (length <= 0)
    {
        strcpy(output->message, "NC64 compiler failed without a diagnostic");
        return;
    }
    while (length > 0 && output->message[length - 1] == '\n')
    {
        length--;
    }
    output->message[length] = 0;
    if (!strncmp(output->message, "fatal limbo compiler error:", sizeof("fatal limbo compiler error:") - 1))
    {
        output->stage = DVM_COMPILE_BACKEND;
    }
    else if (!read_diagnostic(directory, group, path, source, size, output))
    {
        select_line(output, path, source, size);
    }
}


/* EN: Retire every staging file after the child has stopped; borrow path.
 * RU: Удалить все временные файлы после остановки компилятора; path borrowed. */
static void remove_job(const char *path)
{
    DIR *directory = opendir(path);
    if (directory)
    {
        struct dirent *entry;
        while ((entry = readdir(directory)) != NULL)
        {
            if (strcmp(entry->d_name, ".") && strcmp(entry->d_name, ".."))
            {
                unlinkat(dirfd(directory), entry->d_name, 0);
            }
        }
        closedir(directory);
    }
    rmdir(path);
}


/* EN: Serve and reap the child using the caller-owned socket and staging files.
 * Set the native stage and independent outputs or diagnostic.
 * RU: Обслужить и дождаться child через сокет и файлы caller.
 * Вернуть стадию и пару собственных результатов либо диагностику. */
static void run_job(pid_t child, int fd, int log, int directory, DVM_Namespace *group, const char *sdk,
                    const char *path, unsigned char *source, size_t size, const DvmCompilerSources *overrides, DvmCompileOutput *output)
{
    DVM_CancelTap *tap = watch_exchange(fd);
    int exchanged = tap && dvm_compile_limbo_inputs(fd, group, sdk, path, source, size, overrides);
    int cancelled = dvm_cancel_requested(dvm_cancel_current());
    dvm_cancel_unsubscribe(tap);
    if (!exchanged || cancelled)
    {
        kill(child, SIGKILL);
    }
    int status;
    pid_t reaped;
    do
    {
        reaped = waitpid(child, &status, 0);
    }
    while (reaped < 0 && errno == EINTR);
    if (reaped != child || !exchanged || cancelled)
    {
        strcpy(output->message, cancelled ? "NC64 compilation cancelled" : "NC64 compiler input exchange failed");
        return;
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status))
    {
        output->stage = WIFEXITED(status) ? DVM_COMPILE_SOURCE : DVM_COMPILE_BACKEND;
        diagnose(log, directory, group, path, source, size, output);
        return;
    }
    output->stage = read_product(directory, "result.dis", &output->artifact, &output->artifact_size);
    if (output->stage == DVM_COMPILE_OK)
    {
        output->stage = read_product(directory, "result.sbl", &output->debug, &output->debug_size);
    }
    if (output->stage != DVM_COMPILE_OK)
    {
        free(output->artifact);
        free(output->debug);
        output->artifact = NULL;
        output->debug = NULL;
        output->artifact_size = 0;
        output->debug_size = 0;
        strcpy(output->message, "could not capture complete NC64 Dis and symbol outputs");
    }
}


/* EN/RU: See compiler_limbo.h. / См. compiler_limbo.h. */
void dvm_compile_limbo(DVM_Namespace *group, const char *path, unsigned char *source,
                       size_t size, int optimize, const DvmCompilerSources *overrides, DvmCompileOutput *output)
{
    memset(output, 0, sizeof(*output));
    output->stage = DVM_COMPILE_RESOURCE;
    output->offset = -1;
    char sdk[LIMBO_WORKSPACE_PATH];
    char tool[LIMBO_WORKSPACE_PATH];
    if (!find_tool(sdk, tool))
    {
        strcpy(output->message, "packaged NC64 compiler is unavailable");
        return;
    }
    const char *base = getenv("TMPDIR");
    char temporary[LIMBO_WORKSPACE_PATH];
    int count = snprintf(temporary, sizeof(temporary), "%s/disvm-limbo.XXXXXX", base && *base ? base : "/tmp");
    if (count < 0 || (size_t)count >= sizeof(temporary) || !mkdtemp(temporary))
    {
        strcpy(output->message, "could not create private NC64 compiler directory");
        return;
    }
    int fd = open(temporary, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    int log = fd < 0 ? -1 : openat(fd, "log", O_RDWR | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    int sockets[2];
    if (log < 0 || socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, sockets))
    {
        strcpy(output->message, "could not create NC64 compiler input and diagnostic streams");
    }
    else
    {
        pid_t child = start_tool(tool, path, temporary, optimize, sockets[1], log);
        int startup_error = errno;
        close(sockets[1]);
        if (child > 0)
        {
            run_job(child, sockets[0], log, fd, group, sdk, path, source, size, overrides, output);
        }
        else
        {
            snprintf(output->message, sizeof(output->message), "could not start NC64 compiler (errno %d)",
                     startup_error);
        }
        close(sockets[0]);
    }
    if (log >= 0)
    {
        close(log);
    }
    if (fd >= 0)
    {
        close(fd);
    }
    remove_job(temporary);
}
