/* Copyright (c) 2027 bhgv
 * EN: Shared transfer and continuation contract for native AVM2 leaves.
 * RU: Общий договор обмена и продолжений для машинных участков AVM2.
 */
#ifndef FVM_AVM2_REGISTER_LEAF_ABI_HPP
#define FVM_AVM2_REGISTER_LEAF_ABI_HPP
#include <stddef.h>
#include <stdint.h>

namespace fvm_avm2
{


/* EN: Cell zero begins with the result word. Its upper word in a binary64
 * buffer distinguishes an index miss or suspended call from an ordinary poll.
 * RU: Нулевая ячейка начинается со слова результата. Старшее слово binary64
 * отличает отказ индекса или остановку вызова от обычного опроса. */
enum RegisterLeafOutcome
{
    RegisterLeafSuspend = 0, /* Incomplete passage at the original entry. */
    RegisterLeafComplete = 1, /* Normal exit at the region's recorded end. */
    RegisterLeafResumeBase = 2, /* Add the verified method-relative ABC instruction number. */
    RegisterLeafDetailOffset = sizeof(uint32_t), /* Offset of exit details in an eight-byte cell. */
    RegisterLeafIndexMiss = 1, /* Nonzero index miss, cleared before each native entry. */
    RegisterLeafNestedBase = 2 /* Add the ordinal of an active nested exit in the upper word. */
};


/* EN: Immutable views borrowed only for the current machine passage.
 * RU: Неизменяемые представления, заимствованные на один машинный проход. */
struct RegisterTextView
{
    const char *data; /* ASCII data, rooted in the current activation. */
    size_t bytes;     /* Bounds in bytes, equal to UTF-16 units for admitted views. */
};


/* [GC:] EN: An exit publication names a transfer cell and its optional
 * execution flag. The verified home describes where to publish the cell.
 * RU: Запись карты выхода задаёт ячейку переноса и необязательный флаг
 * исполнения. Проверенное описание слота задаёт место публикации. */
struct RegisterPublication
{
    uint32_t cell;  /* One-based transfer cell, with its home at cell - 1. */
    uint32_t guard; /* One-based write flag, or zero for an unconditional publication. */
};


/* EN: C calling convention at the dispatcher boundary. cells[0] carries
 * the outcome, the remaining cells carry checked scalars and scratch data.
 * work is a guest budget or an iteration count. auxiliary holds either the
 * admitted work for an unsliced loop or the encoded continuation of a passage.
 * A dependent passage reads its admitted work from the tail of cells, just
 * before the optional callee debit. A copied receiver cell contains a
 * one-based ordinal of a rooted activation local, with a separate write flag.
 * The leaf returns the unused part of work.
 * RU: Соглашение C на границе диспетчера. cells[0] содержит результат,
 * остальные ячейки содержат проверенные скаляры и временные данные.
 * work хранит бюджет гостя или число итераций. auxiliary хранит резерв
 * цикла без порций либо код продолжения порции. Порция с переменной границей
 * читает резерв в конце cells перед необязательным счётчиком работы вызовов.
 * Копия получателя хранит номер удерживаемого слота кадра от единицы
 * и отдельный флаг записи. Возвращается остаток work. */
template <class Cell>
struct RegisterLeaf
{
    typedef unsigned long (*Entry)(Cell *cells, unsigned long work, const RegisterTextView *views,
                                   size_t auxiliary);
};


/* EN: Encode a verified instruction position as a native continuation.
 * RU: Закодировать проверенную позицию команды как машинное продолжение. */
inline uint32_t register_leaf_resume(size_t pc)
{
    return static_cast<uint32_t>(pc + RegisterLeafResumeBase);
}


}
#endif
