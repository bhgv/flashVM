/* Copyright (c) 2027 bhgv
 * EN: Balanced two-axis subdivision of inclusive display bounds. Leaves
 * retain painter ranks, independent of placement keys or object addresses.
 * RU: Сбалансированное дерево включительных границ по двум осям. Листья
 * хранят порядок рисования независимо от глубин и адресов объектов.
 */
#ifndef FVM_AVM2_POINTER_TREE_HPP
#define FVM_AVM2_POINTER_TREE_HPP
#include "../core/runtime.hpp"
#include <algorithm>

namespace fvm_pointer
{


/* EN: One conservative rectangle from a single sibling snapshot.
 * RU: Внешний прямоугольник объекта в снимке одного контейнера. */
struct Box
{
    double left;   /* Inclusive minimum X. */
    double top;    /* Inclusive minimum Y. */
    double right;  /* Inclusive maximum X. */
    double bottom; /* Inclusive maximum Y. */
    size_t z;      /* Index in the current back-to-front painter order. */


    /* EN: Test a point in the same space, including boundary contacts.
     * RU: Проверить точку в той же системе координат, включая границу. */
    bool contains(double x, double y) const
    {
        return x >= left && x <= right && y >= top && y <= bottom;
    }


    /* EN: Test reuse with the current geometry and rank in other.
     * RU: Сверить с актуальными границами и порядком в other. */
    bool same(const Box &other) const
    {
        return z == other.z && left == other.left && top == other.top &&
            right == other.right && bottom == other.bottom;
    }
};


/* EN: Split at the median start coordinate, alternating axes at each level.
 * RU: Делить по медиане начальных координат, чередуя оси по уровням. */
struct Start
{
    bool vertical; /* Compare top edges instead of left edges. */


    /* EN: Order a and b deterministically even for coincident edges.
     * RU: Однозначно упорядочить a и b даже при совпадении границ. */
    bool operator()(const Box &a, const Box &b) const
    {
        const double x = vertical ? a.top : a.left;
        const double y = vertical ? b.top : b.left;
        return x != y ? x < y : a.z < b.z;
    }
};


/* EN: One node occupies the midpoint of its subrange. The covering box
 * prunes both children at once. No tree pointers survive vector relocation.
 * RU: Узел занимает середину своего диапазона. Общая рамка позволяет
 * отсечь оба поддерева. После перемещения вектора нет висячих указателей. */
struct Node
{
    Box item;  /* Object bounds and painter rank. */
    Box cover; /* Subtree bounds and maximum rank. */
};


typedef fvm_detail::vector<Box> Boxes;      /* Bounds in increasing Z order. */
typedef fvm_detail::vector<size_t> Ranks;   /* Candidate ranks in one layer. */


/* EN: Index numeric geometry. The layer publishes each changed box explicitly.
 * RU: Хранить числовую геометрию. Слой явно передаёт каждую изменённую рамку. */
class Tree
{
    Ranks positions_;                /* Node index by painter rank, or nodes_.size(). */
    fvm_detail::vector<Node> nodes_; /* Median order with implicit links. */


    /* EN: Extend cover by the bounds and top rank of the child.
     * RU: Расширить cover границами и верхним рангом потомка. */
    static void include(Box &cover, const Box &child)
    {
        cover.left = std::min(cover.left, child.left);
        cover.top = std::min(cover.top, child.top);
        cover.right = std::max(cover.right, child.right);
        cover.bottom = std::max(cover.bottom, child.bottom);
        cover.z = std::max(cover.z, child.z);
    }


    /* EN: Partition nonempty [begin,end) in scratch, writing final nodes
     * directly into their storage. Return the resulting subtree envelope.
     * RU: Разделить непустой диапазон [begin,end) в scratch и записать
     * узлы на свои места. Вернуть границы поддерева. */
    const Box &build(Boxes &scratch, size_t begin, size_t end, bool vertical)
    {
        const size_t mid = begin + (end - begin) / 2;
        const Start order = {vertical};
        std::nth_element(scratch.begin() + begin, scratch.begin() + mid, scratch.begin() + end, order);
        Node &node = nodes_[mid];
        node.item = scratch[mid];
        positions_[node.item.z] = mid;
        node.cover = node.item;
        if (begin < mid)
        {
            include(node.cover, build(scratch, begin, mid, !vertical));
        }
        if (mid + 1 < end)
        {
            include(node.cover, build(scratch, mid + 1, end, !vertical));
        }
        return node.cover;
    }


    /* EN: Collect candidate ranks for (x,y) in [begin,end). Return the number
     * of visited nodes for deterministic tests independent of clock speed.
     * RU: Собрать ранги кандидатов для (x,y) в [begin,end). Вернуть число
     * посещённых узлов для тестов, независимых от быстродействия машины. */
    size_t collect(size_t begin, size_t end, double x, double y, Ranks &out) const
    {
        if (begin == end)
        {
            return 0;
        }
        const size_t mid = begin + (end - begin) / 2;
        const Node &node = nodes_[mid];
        if (!node.cover.contains(x, y))
        {
            return 1;
        }
        if (node.item.contains(x, y))
        {
            out.push_back(node.item.z);
        }
        const size_t left = collect(begin, mid, x, y, out);
        return 1 + left + collect(mid + 1, end, x, y, out);
    }

    /* EN: Recompute the implicit path to index, including shrinking bounds.
     * RU: Пересчитать неявный путь к index, включая сужение рамок. */
    void repair(size_t begin, size_t end, size_t index)
    {
        const size_t mid = begin + (end - begin) / 2;
        if (index < mid)
        {
            repair(begin, mid, index);
        }
        else if (index > mid)
        {
            repair(mid + 1, end, index);
        }
        Node &node = nodes_[mid];
        node.cover = node.item;
        if (begin < mid)
        {
            include(node.cover, nodes_[begin + (mid - begin) / 2].cover);
        }
        if (mid + 1 < end)
        {
            include(node.cover, nodes_[mid + 1 + (end - mid - 1) / 2].cover);
        }
    }

public:

    /* EN: Partition boxes in place on membership changes. Build both arrays
     * before publishing so the old tree survives an allocation failure.
     * RU: Разделить boxes на месте при изменении состава. Подготовить обе
     * таблицы до публикации, сохранив дерево при нехватке памяти. */
    void update(Boxes &boxes)
    {
        size_t count = 0;
        for (size_t i = 0; i < boxes.size(); ++i)
        {
            count = std::max(count, boxes[i].z + 1);
        }
        Ranks positions(count);
        for (size_t i = 0; i < count; ++i)
        {
            positions[i] = boxes.size();
        }
        nodes_.resize(boxes.size());
        positions_.swap(positions);
        if (!boxes.empty())
        {
            build(boxes, 0, boxes.size(), false);
        }
    }


    /* EN: Test whether this rank already has a leaf in the current partition.
     * RU: Есть ли у данного ранга узел в текущем разбиении. */
    bool indexed(size_t z) const
    {
        return z < positions_.size() && positions_[z] < nodes_.size();
    }


    /* EN: Return true when one box changed. Tighten ancestors bottom up.
     * Partitions remain balanced. Queries prune only by the refreshed covers.
     * RU: При изменении рамки обновить границы предков и вернуть true.
     * Баланс сохранён, отбор использует только обновлённые границы. */
    bool refit(const Box &box)
    {
        const size_t index = positions_[box.z];
        if (!nodes_[index].item.same(box))
        {
            nodes_[index].item = box;
            repair(0, nodes_.size(), index);
            return true;
        }
        return false;
    }


    /* EN: Merge hits with unbounded ranks already in out. The caller pops
     * the highest rank first. Return the number of visited tree nodes.
     * RU: Объединить попадания с объектами без рамки в out. Вызывающая сторона
     * снимает наибольший ранг первым. Вернуть число посещённых узлов. */
    size_t query(double x, double y, Ranks &out) const
    {
        const size_t visits = collect(0, nodes_.size(), x, y, out);
        if (out.size() > 1)
        {
            std::sort(out.begin(), out.end());
        }
        return visits;
    }
};
}
#endif
