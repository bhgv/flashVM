/* Copyright (c) 2027 bhgv
 * EN: VFS ranking and row encoding on private native records.
 * RU: Упорядочивание и запись строк по частным данным VFS.
 */
#ifndef DVM_DIRECTORY_RANK_TREE_H
#define DVM_DIRECTORY_RANK_TREE_H
#include "pattern.h"
#include <stddef.h>

enum
{
    DVM_RANK_ROWS = 65536, /* Existing ranked answer and offset bound. */
    DVM_RANK_BATCHES = 1024, /* Existing cursor read bound, including EOF. */
    DVM_RANK_NAME = 255, /* UTF-8 bytes per visible component. */
    DVM_RANK_PATH = 256 /* Unicode scalars per visible path, including any final slash. */
};

/* EN: Native tree nodes own display names and folded extensions.
 * RU: Нативные узлы владеют именами и расширениями в нижнем регистре. */
typedef struct DvmRankNode DvmRankNode;

/* EN: All ranking state and output belong to the current request.
 * RU: Дерево и буфер ответа принадлежат текущему запросу. */
typedef struct DvmRankTree
{
    DvmRankNode *root; /* AVL root, released after reply construction. */
    char *reply; /* Owned UTF-8 output, released even after a VM error. */
    size_t used; /* Exact prepared reply length in bytes. */
    size_t capacity; /* Allocated extent of reply. */
    int count; /* Accepted entries. */
    int order; /* Column index and primary direction. */
} DvmRankTree;

/* EN: Check a name's transport/path and mask, then insert it directly in the tree.
 * Return zero only on allocation or entry count failure.
 * RU: Проверить имя и маску, затем сразу вставить в дерево.
 * Вернуть ноль при ошибке выделения либо превышении числа записей. */
int dvm_rank_collect(DvmRankTree *tree, const DvmPattern *pattern, const char *name,
    int folder, int root, int prefix, int64_t size, int32_t stamp);

/* EN: Serialize sorted rows starting at offset. Zero limit emits all rows.
 * RU: Записать упорядоченные строки от offset. Нулевой limit выводит все. */
int dvm_rank_encode(DvmRankTree *tree, int offset, int limit);

/* EN: Release the native tree and reply. No VM objects live in the tree.
 * RU: Освободить нативное дерево и ответ. В дереве нет объектов ВМ. */
void dvm_rank_dispose(DvmRankTree *tree);
#endif
