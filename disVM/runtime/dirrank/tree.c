/* Copyright (c) 2027 bhgv
 * EN: Insert visible VFS records into an AVL tree with subtree ranks.
 * RU: Вставка видимых записей VFS в AVL с рангами поддеревьев.
 */
#include "tree.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* EN: One admitted entry owns both variable-length UTF-8 sort/display keys.
 * RU: Запись владеет обоими UTF-8 ключами порядка и отображения. */
struct DvmRankNode
{
    DvmRankNode *left; /* Earlier rows. */
    DvmRankNode *right; /* Later rows. */
    int64_t size; /* Byte count, ignored when comparing two folders. */
    int32_t stamp; /* Signed Unix seconds as in Sys->Dir. */
    int count; /* Size of this subtree, including this node. */
    int height; /* AVL height; a leaf has height one. */
    int folder; /* Folders precede files regardless of direction. */
    int kind; /* Offset of the copied extension within text. */
    char text[]; /* NUL-terminated display name then NUL-terminated extension. */
};

/* EN: Exclude only the IDE's own root endpoints, including numbered ports.
 * RU: Исключить служебные узлы только в корне, включая нумерованные порты. */
static int service_entry(const char *name)
{
    static const char *const exact[] = {
        ".channels", ".execctl", ".varref", "rpc/", "ide-assets/", "fonts/",
        "ide-dir-sub-0", "ide-dir-sub-1", "ide-dir-event-0", "ide-dir-event-1",
        "ide-source", "ide-debug-state", "ide-link-scene", "ide-compile-frame",
        "ide-files-0", "ide-files-1", "ide-files-2", "ide-files-3"
    };
    for (size_t i = 0; i < sizeof(exact) / sizeof(*exact); ++i)
    {
        if (strcmp(name, exact[i]) == 0)
        {
            return 1;
        }
    }
    const char *numbered = "ide-analysis-";
    size_t length = strlen(numbered);
    return strncmp(name, numbered, length) == 0 && name[length] &&
        name[length + strspn(name + length, "0123456789")] == '\0';
}

/* EN: Read AVL metadata for a possibly empty subtree.
 * RU: Получить метаданные AVL для в том числе пустого поддерева. */
static int height(const DvmRankNode *node)
{
    return node ? node->height : 0;
}

/* EN: Read the number of records in a possibly empty subtree.
 * RU: Получить число записей в том числе пустого поддерева. */
static int count(const DvmRankNode *node)
{
    return node ? node->count : 0;
}

/* EN: Recompute both aggregates after a structural change.
 * RU: Обновить агрегаты после изменения структуры. */
static void update(DvmRankNode *node)
{
    int left = height(node->left);
    int right = height(node->right);
    node->height = 1 + (left > right ? left : right);
    node->count = 1 + count(node->left) + count(node->right);
}

/* EN: Rotate one edge, updating the former root before the new root.
 * RU: Повернуть одно ребро. Обновить прежний корень перед новым. */
static DvmRankNode *rotate_left(DvmRankNode *node)
{
    DvmRankNode *right = node->right;
    node->right = right->left;
    right->left = node;
    update(node);
    update(right);
    return right;
}

/* EN: Mirror of the left rotation using the earlier subtree.
 * RU: Зеркальный поворот в сторону более раннего поддерева. */
static DvmRankNode *rotate_right(DvmRankNode *node)
{
    DvmRankNode *left = node->left;
    node->left = left->right;
    left->right = node;
    update(node);
    update(left);
    return left;
}

/* EN: Use the selected typed key. Reverse only the primary comparison.
 * UTF-8 byte order preserves scalar order for valid names.
 * RU: Использовать выбранный типизированный ключ. Обращать только основной
 * порядок. Порядок байтов корректного UTF-8 совпадает с порядком символов. */
static int compare(const DvmRankNode *a, const DvmRankNode *b, int order)
{
    if (a->folder != b->folder)
    {
        return b->folder - a->folder;
    }
    int primary = 0;
    switch (order >> 1)
    {
    case 0:
        primary = strcmp(a->text, b->text);
        break;
    case 1:
        primary = strcmp(a->text + a->kind, b->text + b->kind);
        break;
    case 2:
        if (!a->folder)
        {
            primary = (a->size > b->size) - (a->size < b->size);
        }
        break;
    case 3:
        primary = (a->stamp > b->stamp) - (a->stamp < b->stamp);
        break;
    }
    if (primary)
    {
        return order & 1 ? -(primary > 0) + (primary < 0) : primary;
    }
    return strcmp(a->text, b->text);
}

/* EN: Insert even equal keys; providers may present multiple entries with
 * identical sort fields. Maintain logarithmic height for presorted input.
 * RU: Вставить и равные ключи. VFS может дать одинаковые поля порядка.
 * Высота остаётся логарифмической и на заранее упорядоченном входе. */
static DvmRankNode *insert(DvmRankNode *node, DvmRankNode *item, int order)
{
    if (!node)
    {
        return item;
    }
    if (compare(item, node, order) < 0)
    {
        node->left = insert(node->left, item, order);
    }
    else
    {
        node->right = insert(node->right, item, order);
    }
    update(node);
    int balance = height(node->left) - height(node->right);
    if (balance > 1)
    {
        if (height(node->left->right) > height(node->left->left))
        {
            node->left = rotate_left(node->left);
        }
        return rotate_right(node);
    }
    if (balance < -1)
    {
        if (height(node->right->left) > height(node->right->right))
        {
            node->right = rotate_right(node->right);
        }
        return rotate_left(node);
    }
    return node;
}

/* EN: Encode one validated folded scalar without consulting the locale.
 * RU: Записать один корректный символ в нижнем регистре без локали. */
static int utf8(char *text, uint32_t c)
{
    if (c < 0x80)
    {
        text[0] = (char)c;
        return 1;
    }
    int size = c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
    for (int i = size - 1; i > 0; --i)
    {
        text[i] = (char)(0x80 | (c & 63));
        c >>= 6;
    }
    static const unsigned char lead[] = {0, 0, 0xc0, 0xe0, 0xf0};
    text[0] = (char)(lead[size] | c);
    return size;
}

int dvm_rank_collect(DvmRankTree *tree, const DvmPattern *pattern, const char *name,
    int folder, int root, int prefix, int64_t size, int32_t stamp)
{
    if (size < 0)
    {
        return 0;
    }
    size_t bytes = strlen(name);
    if (!bytes || bytes > DVM_RANK_NAME || strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
    {
        return 1;
    }
    uint32_t runes[DVM_RANK_NAME];
    int scalars = 0;
    int extension = -1;
    for (int i = 0; i < (int)bytes;)
    {
        int c = dvm_pattern_scalar((const unsigned char *)name, (int)bytes, &i);
        if (c < ' ' || c == '/')
        {
            return 1;
        }
        if (c == '.' && scalars)
        {
            extension = scalars + 1;
        }
        runes[scalars++] = (uint32_t)c;
    }
    if (prefix + scalars + folder > DVM_RANK_PATH || (!folder && !dvm_pattern_match(pattern, runes, scalars)))
    {
        return 1;
    }
    char display[DVM_RANK_NAME + 2];
    memcpy(display, name, bytes);
    if (folder)
    {
        display[bytes++] = '/';
    }
    display[bytes] = '\0';
    if (root && service_entry(display))
    {
        return 1;
    }
    char kind[DVM_RANK_NAME + 1];
    int used = 0;
    if (!folder && extension >= 0)
    {
        for (int i = extension; i < scalars; ++i)
        {
            used += utf8(kind + used, dvm_pattern_fold(runes[i]));
        }
    }
    if (tree->count == DVM_RANK_ROWS)
    {
        return 0;
    }
    DvmRankNode *item = malloc(sizeof(*item) + bytes + 1 + (size_t)used + 1);
    if (!item)
    {
        return 0;
    }
    *item = (DvmRankNode){.size = size, .stamp = stamp, .count = 1, .height = 1,
        .folder = folder, .kind = (int)bytes + 1};
    memcpy(item->text, display, bytes + 1);
    memcpy(item->text + item->kind, kind, (size_t)used);
    item->text[item->kind + used] = '\0';
    tree->root = insert(tree->root, item, tree->order);
    ++tree->count;
    return 1;
}

/* EN: Grow the owned byte output geometrically and append exactly one record.
 * RU: Геометрически нарастить буфер и добавить ровно одну запись. */
static int append(DvmRankTree *tree, const char *text, size_t length)
{
    size_t needed = tree->used + length;
    if (needed > tree->capacity)
    {
        size_t capacity = tree->capacity ? 2 * tree->capacity : 4096;
        if (capacity < needed)
        {
            capacity = needed;
        }
        char *larger = realloc(tree->reply, capacity);
        if (!larger)
        {
            return 0;
        }
        tree->reply = larger;
        tree->capacity = capacity;
    }
    memcpy(tree->reply + tree->used, text, length);
    tree->used = needed;
    return 1;
}

/* EN: Format one row from its existing keys and numeric metadata.
 * RU: Сформировать строку из готовых ключей и числовых метаданных. */
static int encode_row(DvmRankTree *tree, const DvmRankNode *node)
{
    char stamp[24] = "-";
    if (node->stamp > 0)
    {
        time_t instant = node->stamp;
        struct tm utc;
        if (!gmtime_r(&instant, &utc) || !strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M", &utc))
        {
            return 0;
        }
    }
    char row[2 * DVM_RANK_NAME + 64];
    int length;
    if (node->folder)
    {
        length = snprintf(row, sizeof(row), "%s\t/\t-\t%s\n", node->text, stamp);
    }
    else
    {
        length = snprintf(row, sizeof(row), "%s\t%s\t%" PRId64 "\t%s\n",
            node->text, node->text + node->kind, node->size, stamp);
    }
    return length > 0 && (size_t)length < sizeof(row) && append(tree, row, (size_t)length);
}

/* EN: Emit the rank range in order, skipping disjoint subtrees in constant time.
 * RU: Вывести диапазон рангов по порядку, пропуская отдельные поддеревья за O(1). */
static int encode_range(DvmRankTree *tree, const DvmRankNode *node, int first, int end)
{
    if (!node || end <= 0 || first >= node->count || first >= end)
    {
        return 1;
    }
    int rank = count(node->left);
    return encode_range(tree, node->left, first, end) &&
        ((first > rank || rank >= end) || encode_row(tree, node)) &&
        encode_range(tree, node->right, first - rank - 1, end - rank - 1);
}

int dvm_rank_encode(DvmRankTree *tree, int offset, int limit)
{
    char header[24];
    int length = snprintf(header, sizeof(header), "%d\n", tree->count);
    return length > 0 && (size_t)length < sizeof(header) && append(tree, header, (size_t)length) &&
        encode_range(tree, tree->root, offset, limit ? offset + limit : tree->count);
}

/* EN: Release native nodes after all admitted ranks have been consumed.
 * RU: Освободить нативные узлы после формирования результата. */
static void free_nodes(DvmRankNode *node)
{
    if (node)
    {
        free_nodes(node->left);
        free_nodes(node->right);
        free(node);
    }
}

void dvm_rank_dispose(DvmRankTree *tree)
{
    free_nodes(tree->root);
    free(tree->reply);
}
