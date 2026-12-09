/* Copyright (c) 2026 bhgv
 * EN: Copy and remap process descriptor views without mutating inherited views.
 * RU: Копирование и переназначение дескрипторов без изменения наследуемых таблиц.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "isa.h"
#include "interp.h"
#include "runt.h"
#include "runqueue.h"
#include "launch_files_internal.h"


/* EN: Pin a resolved slot from a borrowed view; ordinary selects whether to
 * look up current opens as well as explicit mappings. Return slot or -1/-2.
 * RU: Удержать слот из таблицы. ordinary ищет открытые файлы помимо mappings.
 * Вернуть слот или -1/-2. */
static int pin(DVM_LaunchFiles *files, int number, int ordinary, unsigned *access)
{
    if (!files || number < 0 || number >= DVM_LAUNCH_FD_COUNT)
    {
        return -1;
    }
    int slot = dvm_launch_file_lookup(files, (unsigned)number, access, 0);
    if (slot >= 0)
    {
        return dvm_file_slots_retain_launch(slot) ? slot : -2;
    }
    if (!ordinary || dvm_launch_file_is_hidden(files, (unsigned)number))
    {
        return -1;
    }
    int result = dvm_launch_pin_guest_file(files, (unsigned)number, access, 0);
    return result > 0 ? number : result == 0 ? -1 : -2;
}


/* EN/RU: See launch_files.h. / См. launch_files.h. */
int dvm_launch_pin_current_file(int number, unsigned *access)
{
    DVM_RuntimeProcess *owner = (DVM_RuntimeProcess *)currun();
    return pin(owner ? owner->launch_files : NULL, number, 1, access);
}


/* EN: Return an owned new view or NULL. The same_group variant shares only
 * the ordinary open registry key. keep selects the visible numbers.
 * RU: Вернуть собственную копию либо NULL. same_group сохраняет только
 * ключ реестра обычных открытых файлов. keep выбирает видимые номера. */
static DVM_LaunchFiles *copy_view(DVM_LaunchFiles *source, uint32_t keep, int same_group)
{
    DVM_LaunchFiles *copy = dvm_launch_files_create();
    if (!copy)
    {
        return NULL;
    }
    if (!dvm_launch_vars_view(source, &copy->vars))
    {
        dvm_launch_files_release(copy);
        return NULL;
    }
    copy->hidden = (source ? source->hidden : 0) | (~keep & 7U);
    if (source)
    {
        copy->reserved = source->reserved & keep;
        if (same_group)
        {
            copy->file_group = source->file_group;
        }
    }
    for (unsigned number = 0; number < DVM_LAUNCH_FD_COUNT; number++)
    {
        uint32_t bit = UINT32_C(1) << number;
        if (keep & bit)
        {
            unsigned access;
            int slot = pin(source, (int)number, !same_group, &access);
            if (slot == -2)
            {
                dvm_launch_files_release(copy);
                return NULL;
            }
            if (slot >= 0)
            {
                copy->modes[number] = (unsigned char)access;
                copy->slots[number] = slot;
                copy->occupied |= bit;
            }
        }
    }
    return copy;
}


/* EN: Install an owned view for this owner and retire its previous view.
 * RU: Принять новую таблицу владельца и освободить прежнюю. */
static void replace(DVM_RuntimeProcess *owner, DVM_LaunchFiles *next)
{
    DVM_LaunchFiles *old = owner->launch_files;
    owner->launch_files = next;
    dvm_launch_files_release(old);
}


/* EN/RU: See launch_files.h. / См. launch_files.h. */
int dvm_launch_fork_files(uint32_t keep)
{
    DVM_RuntimeProcess *owner = (DVM_RuntimeProcess *)currun();
    DVM_LaunchFiles *copy = owner ? copy_view(owner->launch_files, keep, 0) : NULL;
    if (!copy)
    {
        return 0;
    }
    replace(owner, copy);
    return 1;
}


/* EN: Find a free guest number in the current view, excluding the stdio trio.
 * RU: Найти свободный номер дескриптора за пределами тройки stdio. */
static int free_number(DVM_LaunchFiles *files)
{
    for (int number = 3; number < DVM_LAUNCH_FD_COUNT; number++)
    {
        uint32_t bit = UINT32_C(1) << number;
        if (!(files->reserved & bit) && !(files->hidden & bit))
        {
            unsigned access;
            int slot = pin(files, number, 1, &access);
            if (slot < 0)
            {
                return slot == -1 ? number : -1;
            }
            dvm_file_slots_drop_launch(slot);
        }
    }
    return -1;
}


/* EN/RU: See launch_files.h. / См. launch_files.h. */
int dvm_launch_dup_file(int source, int number)
{
    DVM_RuntimeProcess *owner = (DVM_RuntimeProcess *)currun();
    unsigned access;
    int slot = pin(owner->launch_files, source, 1, &access);
    if (slot < 0)
    {
        return -1;
    }
    if (number == -1)
    {
        number = free_number(owner->launch_files);
    }
    DVM_LaunchFiles *copy = number >= 0 && number < DVM_LAUNCH_FD_COUNT ?
        copy_view(owner->launch_files, UINT32_MAX, 1) : NULL;
    if (!copy)
    {
        dvm_file_slots_drop_launch(slot);
        return -1;
    }
    if (copy->slots[number])
    {
        dvm_file_slots_drop_launch(copy->slots[number]);
    }
    copy->slots[number] = slot;
    copy->modes[number] = (unsigned char)access;
    copy->occupied |= UINT32_C(1) << number;
    copy->hidden &= ~(UINT32_C(1) << number);
    replace(owner, copy);
    return number;
}


/* EN/RU: See launch_files.h. / См. launch_files.h. */
DVM_LaunchFiles *dvm_launch_files_stdio(const int streams[3])
{
    DVM_RuntimeProcess *owner = (DVM_RuntimeProcess *)currun();
    DVM_LaunchFiles *view = owner ? copy_view(owner->launch_files, 0, 0) : NULL;
    if (!view)
    {
        return NULL;
    }
    for (unsigned number = 0; number < 3; number++)
    {
        unsigned access;
        int slot = pin(owner->launch_files, streams[number], 1, &access);
        unsigned required = number == 0 ? FVM_ACCESS_READ : FVM_ACCESS_WRITE;
        if (slot < 0 || !(access & required))
        {
            if (slot >= 0)
            {
                dvm_file_slots_drop_launch(slot);
            }
            dvm_launch_files_release(view);
            return NULL;
        }
        uint32_t bit = UINT32_C(1) << number;
        view->slots[number] = slot;
        view->modes[number] = (unsigned char)access;
        view->occupied |= bit;
        view->hidden &= ~bit;
    }
    return view;
}
