/* Copyright (c) 2027 bhgv
 * [GC:] EN: Maintain an intrusive balanced index of nonoverlapping allocations.
 * RU: Поддерживать встроенный сбалансированный индекс непересекающихся буферов.
 */
#include "string_ownership.hpp"
#include <new>

namespace
{
typedef FVM_StringOwnershipRecord Node;


/* EN/RU: Null has height zero / Высота пустого дерева равна нулю. */
int height(const Node *node)
{
    return node ? node->height : 0;
}


/* [GC:] EN: Refresh height after a child change.
 * RU: Обновить высоту после изменения дочерней ссылки. */
void update(Node *node)
{
    const int left = height(node->left);
    const int right = height(node->right);
    node->height = 1 + (left > right ? left : right);
}


/* [GC:] EN: Promote right child and update the two changed heights.
 * RU: Поднять правого потомка и обновить две изменившиеся высоты. */
Node *rotate_left(Node *node)
{
    Node *top = node->right;
    node->right = top->left;
    top->left = node;
    update(node);
    update(top);
    return top;
}


/* [GC:] EN: Promote left child and update the two changed heights.
 * RU: Поднять левого потомка и обновить две изменившиеся высоты. */
Node *rotate_right(Node *node)
{
    Node *top = node->left;
    node->left = top->right;
    top->right = node;
    update(node);
    update(top);
    return top;
}


/* [GC:] EN: Restore AVL balance after one insertion or deletion below root.
 * RU: Восстановить баланс АВЛ после одного добавления или удаления под root. */
Node *balance(Node *root)
{
    update(root);
    const int left = height(root->left);
    const int right = height(root->right);
    if (left > right + 1)
    {
        if (height(root->left->right) > height(root->left->left))
        {
            root->left = rotate_left(root->left);
        }
        return rotate_right(root);
    }
    if (right > left + 1)
    {
        if (height(root->right->left) > height(root->right->right))
        {
            root->right = rotate_right(root->right);
        }
        return rotate_left(root);
    }
    return root;
}


/* [GC:] EN: Insert one already allocated distinct node; only mutate links.
 * RU: Добавить уже выделенный уникальный узел, меняя лишь ссылки. */
Node *append(Node *root, Node *node)
{
    if (!root)
    {
        return node;
    }
    if (node->start < root->start)
    {
        root->left = append(root->left, node);
    }
    else
    {
        root->right = append(root->right, node);
    }
    return balance(root);
}


/* [GC:] EN: Detach the first node, preserving every index cell's address.
 * Return the balanced remainder and write the removed node to first.
 * RU: Снять первый узел, сохранив адреса индексных ячеек. Вернуть
 * сбалансированный остаток и записать снятый узел в first. */
Node *take_first(Node *root, Node *&first)
{
    if (!root->left)
    {
        first = root;
        return root->right;
    }
    root->left = take_first(root->left, first);
    return balance(root);
}


/* [GC:] EN: Remove a known address without copying node contents. The hash
 * entry and its descriptor cell stay at the same address during rotations.
 * RU: Снять известный адрес без копирования содержимого узлов. Запись хеша
 * и её индексная ячейка сохраняют адрес при вращениях. */
Node *remove(Node *root, size_t address)
{
    if (address < root->start)
    {
        root->left = remove(root->left, address);
        return balance(root);
    }
    if (address > root->start)
    {
        root->right = remove(root->right, address);
        return balance(root);
    }
    if (!root->right)
    {
        return root->left;
    }
    if (!root->left)
    {
        return root->right;
    }
    Node *successor = 0;
    Node *right = take_first(root->right, successor);
    successor->left = root->left;
    successor->right = right;
    return balance(successor);
}
}


/* [GC:] EN/RU: See string_ownership.hpp / См. string_ownership.hpp. */
size_t &FVM_StringOwnership::insert(size_t start, size_t length, size_t index)
{
    if (entries_.get_entry(start))
    {
        throw std::bad_alloc();
    }
    FVM_StringOwnershipRecord &node = entries_[start];
    node.start = start;
    node.length = length;
    node.index = index;
    root_ = append(root_, &node);
    return node.index;
}


/* [GC:] EN/RU: See string_ownership.hpp / См. string_ownership.hpp. */
FVM_StringIndexEntry *FVM_StringOwnership::extract(size_t address)
{
    FVM_StringIndexEntry *entry = entries_.extract(address);
    if (entry)
    {
        root_ = remove(root_, address);
        entry->second.left = entry->second.right = 0;
        entry->second.height = 1;
    }
    return entry;
}


/* [GC:] EN/RU: See string_ownership.hpp / См. string_ownership.hpp. */
void FVM_StringOwnership::swap(FVM_StringOwnership &other)
{
    entries_.swap(other.entries_);
    Node *root = root_;
    root_ = other.root_;
    other.root_ = root;
}


/* [GC:] EN/RU: See string_ownership.hpp / См. string_ownership.hpp. */
const char *FVM_StringOwnership::owner(const char *address) const
{
    if (!address)
    {
        return 0;
    }
    const size_t key = reinterpret_cast<size_t>(address);
    if (entries_.get_entry(key))
    {
        return address;
    }
    const Node *node = root_;
    const Node *previous = 0;
    while (node)
    {
        if (node->start <= key)
        {
            previous = node;
            node = node->right;
        }
        else
        {
            node = node->left;
        }
    }
    return previous && key - previous->start <= previous->length ?
        reinterpret_cast<const char *>(previous->start) : 0;
}
