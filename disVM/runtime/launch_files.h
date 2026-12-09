/* Copyright (c) 2026 bhgv
 * EN: Launch-owned file and variable grants and native-only suffix of builtin Sys.FD.
 * RU: Выданные файлы и переменные запуска и нативное расширение builtin Sys.FD.
 */
#ifndef DVM_RUNTIME_LAUNCH_FILES_H
#define DVM_RUNTIME_LAUNCH_FILES_H
#include "file_slots.h"
#include "vfs/launch/ticket.h"

typedef struct DVM_LaunchFiles DVM_LaunchFiles; /* Native refcounted table, inherited by launch descendants. */


/* EN/RU: Public Sys.FD layout stays at offset zero. Only TFD objects have this suffix.
 * Публичный Sys.FD остаётся по смещению ноль. Суффикс есть только у объектов TFD. */
typedef struct DVM_SysFD
{
    Sys_FD public_fd; /* Limbo-visible descriptor number. */
    int launch_slot;  /* Owned internal shared slot; zero for ordinary objects. */
} DVM_SysFD;


/* EN/RU: Discover and open the launch's numbered files before dispatch; success returns
 * an owned table or NULL if empty. Retain the explicitly imported variable tree.
 * Explicit terminal modes override discovery.
 * On failure return zero and retire any obtained files. Handoff is borrowed.
 * Найти и открыть номерные файлы до dispatch; успех даёт свою таблицу или NULL.
 * Удержать явно выданное дерево переменных.
 * Явно заданные режимы терминала заменяют автоматическое обнаружение.
 * При отказе вернуть ноль и закрыть полученные файлы. Handoff заимствован. */
int dvm_launch_files_open(const DVM_LaunchHandoff *handoff, DVM_LaunchFiles **out);


/* EN/RU: Allocate an empty owned file group, or NULL on failure.
 * Выделить пустую группу файлов со своей ссылкой либо NULL при отказе. */
DVM_LaunchFiles *dvm_launch_files_create(void);


/* EN/RU: Exclude reserved guest numbers before the table becomes visible.
 * Исключить зарезервированные гостевые номера до публикации таблицы. */
void dvm_launch_files_reserve_numbers(DVM_LaunchFiles *files, uint32_t reserved);


/* EN/RU: Register a just-opened ordinary slot and its access in the current group.
 * Зарегистрировать только что открытый обычный слот и его права в текущей группе. */
void dvm_launch_mark_guest_file(int slot, unsigned access);


/* EN: Retain a slot from the borrowed group and copy its mode. Private slots require migration.
 * Returns 1 on success, 0 on absence, -1 on retention failure.
 * RU: Удержать слот заимствованной группы и записать режим. Закрытые слоты доступны при переносе.
 * Возвращает 1 при успехе, 0 при отсутствии, -1 при ошибке удержания. */
int dvm_launch_pin_guest_file(DVM_LaunchFiles *files, unsigned number, unsigned *access, int migration);


/* EN/RU: Retain a borrowed table (NULL allowed), return 1 or zero on overflow.
 * Удержать заимствованную таблицу (NULL допустим), вернуть 1 или ноль при переполнении. */
int dvm_launch_files_retain(DVM_LaunchFiles *files);


/* EN/RU: Drop one table pin; release file slots on the last pin; NULL allowed.
 * Освободить ссылку на таблицу; последняя освобождает слоты; NULL допустим. */
void dvm_launch_files_release(DVM_LaunchFiles *files);


/* EN: Borrow a live launch table. On success write an owned exact variable
 * directory or NULL if absent. On retain failure clear out and return zero.
 * RU: Заимствовать живую таблицу запуска. При успехе записать свою ссылку на
 * выданный каталог переменных либо NULL. При ошибке очистить out и вернуть ноль. */
int dvm_launch_vars_view(DVM_LaunchFiles *files, DVM_Provider **out);


/* EN/RU: Borrow the current process's imported slot, or -1 if the guest number is absent.
 * Найти заимствованный импортированный слот процесса, либо -1 при отсутствии номера. */
int dvm_launch_file_current(int number);


/* EN: Pin the current file at guest number. Return its native slot, -1 if
 * absent, -2 if a live file cannot be retained. Write access on success only.
 * RU: Удержать текущий файл с номером number. Вернуть слот, -1 если файла
 * нет, -2 при ошибке удержания. Записать access только при успехе. */
int dvm_launch_pin_current_file(int number, unsigned *access);


/* EN: Fork the current file view, retaining only numbers selected by keep.
 * A mask of all ones keeps all files. Return one on an atomic replacement.
 * RU: Отделить таблицу текущего процесса, сохраняя номера из keep.
 * Маска из единиц сохраняет всё. Один при успешной замене. */
int dvm_launch_fork_files(uint32_t keep);


/* EN: Map a current FD to a requested number, or choose one when number is -1.
 * Return the guest number or -1. Source and aliases share an open cursor.
 * RU: Сопоставить текущий FD номеру number, -1 выбирает свободный номер.
 * Вернуть номер либо -1. Исходник и копии разделяют открытый курсор. */
int dvm_launch_dup_file(int source, int number);


/* EN: Pin the three caller-visible live FDs and return an owned private view
 * with only these descriptors at 0, 1, 2. Inherit the variable tree. Return
 * NULL if any FD lacks its required access or a pin cannot be acquired.
 * RU: Удержать три видимых вызывающему FD и вернуть отдельную таблицу с ними
 * под номерами 0, 1, 2. Унаследовать дерево переменных. Вернуть NULL при
 * отсутствии нужного доступа или невозможности удержать ссылку. */
DVM_LaunchFiles *dvm_launch_files_stdio(const int streams[3]);


/* EN/RU: Return the occupied or intentionally hidden guest numbers in the current launch, or zero.
 * Вернуть маску переданных или явно скрытых номеров текущего запуска, иначе ноль. */
uint32_t dvm_launch_file_mask(void);


/* EN/RU: Return 1 if the current launch explicitly hides this number.
 * Вернуть 1, если текущий запуск явно скрывает этот номер. */
int dvm_launch_file_hidden(unsigned number);


/* EN/RU: Return the internal slot of a validated, live builtin FD, or -1 for an invalid public number.
 * Вернуть внутренний слот проверенного живого builtin FD, либо -1 при неверном номере. */
int dvm_sys_fd_slot(Sys_FD *fd);

/* EN: Lookup an imported number and copy its access or zero. Migration includes private slots.
 * RU: Найти импортированный номер и записать права либо ноль. Закрытые слоты доступны при переносе. */
int dvm_launch_file_lookup(DVM_LaunchFiles *files, unsigned number, unsigned *access, int migration);


/* EN: Hide one existing number in an exclusively prepared migration table from ordinary discovery.
 * RU: Скрыть выданный номер от обычного поиска в эксклюзивно подготовленной таблице переноса. */
void dvm_launch_file_migration_private(DVM_LaunchFiles *files, unsigned number);

/* EN: Inspect the hidden mask of a borrowed launch table, including NULL.
 * RU: Проверить маску скрытых номеров заимствованной таблицы, включая NULL. */
int dvm_launch_file_is_hidden(DVM_LaunchFiles *files, unsigned number);

/* EN/RU: Project the current file group and supported standard files; set success.
 * Вернуть выдачу файловой группы и поддерживаемых стандартных потоков, задать success. */
DVM_Provider *dvm_launch_fd_view(DVM_LaunchFiles *files, int *success);


/* EN: Return an owned virtual directory, or NULL when empty. Optional explicit_fds
 * is a borrowed base and takes precedence over ordinary opens with the same number.
 * private_files selects additional capability-opened descriptors held by a snapshot.
 * Writes 1 to success on a complete build including an empty table, otherwise 0.
 * RU: Построить виртуальный каталог либо вернуть NULL для пустого. Необязательный
 * explicit_fds заимствуется и имеет приоритет над обычным FD с тем же номером.
 * private_files выбирает дополнительные открытые через полномочие дескрипторы снимка.
 * Записать 1 при полной сборке, включая пустую таблицу, иначе 0. */
DVM_Provider *dvm_launch_fd_view_with_base(DVM_LaunchFiles *files, DVM_Provider *explicit_fds,
    int *success, uint32_t private_files);

/* EN: Project only adopted slots, preserving modes, omissions and cursors.
 * RU: Отобразить принятые слоты с их режимами, исключениями и курсорами. */
DVM_Provider *dvm_launch_imported_fd_view(DVM_LaunchFiles *files, int *success);
#endif
