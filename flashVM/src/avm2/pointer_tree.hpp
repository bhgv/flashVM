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


/* [GC:] EN: Cache only numeric geometry. The caller retains the actual
 * objects and must present current input boxes before each query.
 * RU: Кэшировать только числа. Вызывающая сторона удерживает объекты
 * и перед каждым запросом предъявляет актуальные границы. */
class Tree
{
    Boxes source_;                   /* Previous bounds in painter order. */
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

public:

    /* EN: Rebuild only on changed inputs. Both allocations precede mutation.
     * RU: Перестраивать лишь при изменении данных. Обе аллокации до записи. */
    void update(Boxes &boxes)
    {
        if (boxes.size() == source_.size())
        {
            size_t i = 0;
            while (i < boxes.size() && boxes[i].same(source_[i]))
            {
                ++i;
            }
            if (i == boxes.size())
            {
                return;
            }
        }
        Boxes scratch(boxes);
        nodes_.resize(boxes.size());
        if (!boxes.empty())
        {
            build(scratch, 0, boxes.size(), false);
        }
        source_.swap(boxes);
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
