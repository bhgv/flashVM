/* Copyright (c) 2027 bhgv
 * [GC:] EN: Index numeric pointer envelopes in the private child table.
 * Keep unknown or projected objects eligible for the ordinary exact test.
 * RU: Индексировать числовые границы в закрытой таблице потомков. Для
 * неизвестных и проецируемых объектов оставить обычную точную проверку.
 */


/* EN: Read plain translations without running a getter or converting a guest
 * value. A nontrivial transform or viewport needs the full coordinate path.
 * RU: Прочитать простой перенос без геттеров и преобразований значений VM.
 * Для сложной матрицы или области просмотра нужен полный расчёт координат. */
static bool pointer_translation(FVM_Object &clip, FVM_Object &data, double &x, double &y)
{
    if (clip.metatable || !clip.accessors.empty() ||
        data.properties.get_bytes("basis_x", sizeof("basis_x") - 1) ||
        data.properties.get_bytes(fvm_scene3d_detail::PoseKey, std::strlen(fvm_scene3d_detail::PoseKey)) ||
        fvm_movieclip_viewport::value(data, fvm_movieclip_viewport::Scroll).type == FVM_VALUE_OBJECT)
    {
        return false;
    }
    const char *const keys[] = {"_x", "_y", "_xscale", "_yscale", "_rotation"};
    double local[5];
    for (size_t i = 0; i < sizeof(keys) / sizeof(*keys); ++i)
    {
        const FVM_Value *field = clip.properties.get_bytes(keys[i], std::strlen(keys[i]));
        if (!field || field->type != FVM_VALUE_NUMBER || field->metatable ||
            !(std::fabs(field->number) <= std::numeric_limits<double>::max()))
        {
            return false;
        }
        local[i] = field->number;
    }
    x += local[0];
    y += local[1];
    return local[2] == 100 && local[3] == 100 && local[4] == 0;
}


/* EN: Shared parent translations in child-to-root evaluation order.
 * RU: Общие переносы предков в порядке вычисления от потомка к корню. */
struct PointerShift
{
    double x; /* Horizontal placement in the next parent. */
    double y; /* Vertical placement in the next parent. */
};
typedef fvm_detail::vector<PointerShift> PointerPath; /* One path per group. */


/* EN: Project a bounded sibling into the same flat space as pick(). Accumulate
 * translations child-first, like the world matrix. Widen the outer box by
 * rounding error. The original, inclusive local test still decides boundary hits.
 * RU: Перенести ограниченный объект в пространство pick(). Суммировать от
 * потомка к корню, как в мировой матрице. Учитывать погрешность округления.
 * На границах попадание по-прежнему решает локальная проверка. */
static bool pointer_box(FVM_Object &child, FVM_Object &data, const PointerPath &path,
                        const FVM_Object &record, size_t rank, fvm_pointer::Box &out)
{
    double x = 0;
    double y = 0;
    if (!pointer_translation(child, data, x, y))
    {
        return false;
    }
    for (size_t i = 0; i < path.size(); ++i)
    {
        x += path[i].x;
        y += path[i].y;
    }
    double edges[4];
    const Slots &stored = record.indexed;
    const double finite = std::numeric_limits<double>::max();
    for (size_t i = 0; i < 4; ++i)
    {
        const Slots::const_iterator field = stored.find(static_cast<unsigned long>(i));
        if (field == stored.end() || field->second.type != FVM_VALUE_NUMBER)
        {
            return false;
        }
        const double offset = i % 2 ? y : x;
        const double edge = field->second.number;
        const double pad = 4 * std::numeric_limits<double>::epsilon() * (1 + std::fabs(edge) + std::fabs(offset));
        edges[i] = offset + edge + (i < 2 ? -pad : pad);
        if (!(std::fabs(edges[i]) <= finite))
        {
            return false;
        }
    }
    const fvm_pointer::Box box = {edges[0], edges[1], edges[2], edges[3], rank};
    out = box;
    return true;
}


/* [GC:] EN: Delete only numeric data. No managed reference is followed.
 * RU: Удалить только числа, не разыменовывая управляемые ссылки. */
static void release_pointer_tree(void *resource)
{
    delete static_cast<fvm_pointer::Tree *>(resource);
}


/* [GC:] EN: Build a per-event rank list against the current painter snapshot.
 * Reuse the partition only for equal boxes. The private cache never stores
 * object pointers. Allocation failure falls back to visiting every sibling.
 * RU: Собрать ранги для события по актуальному порядку отрисовки. Повторно
 * использовать разбиение лишь для равных рамок. Кэш не хранит указателей
 * на объекты. При нехватке памяти оставить полный обход. */
static bool pointer_candidates(FVM_Object &container, FVM_Object &table,
                               const fvm_detail::vector<FVM_Object *> &entries, double x, double y, fvm_pointer::Ranks &ranks)
try
{
    if (table.resource_kind != FVM_RESOURCE_PLAIN_OBJECT ||
        (table.release_resource != release_pointer_tree && (table.resource || table.release_resource)))
    {
        return false;
    }
    PointerPath path;
    for (FVM_Object *clip = &container; clip; clip = parent(clip))
    {
        PointerShift shift = {0, 0};
        FVM_Object *data = 0;
        if (path.size() + 1 >= FVM_MOVIECLIP_MATRIX_MAX_ANCESTORS || state(clip, data) != FVM_OK ||
            !pointer_translation(*clip, *data, shift.x, shift.y))
        {
            return false;
        }
        path.push_back(shift);
    }
    fvm_pointer::Boxes boxes;
    for (size_t z = 0; z < entries.size(); ++z)
    {
        FVM_Object *data = 0;
        if (state(entries[z], data) != FVM_OK)
        {
            return false;
        }
        const FVM_Value *edge = data->properties.get_bytes(PointerBounds.data(), PointerBounds.size());
        fvm_pointer::Box box;
        if (edge && edge->type == FVM_VALUE_OBJECT && edge->object && parent(entries[z]) == &container &&
            pointer_box(*entries[z], *data, path, *edge->object, z, box))
        {
            boxes.push_back(box);
        }
        else
        {
            ranks.push_back(z);
        }
    }
    if (boxes.size() < 2)
    {
        return false;
    }
    if (!table.resource)
    {
        table.resource = new fvm_pointer::Tree;
        table.release_resource = release_pointer_tree;
    }
    fvm_pointer::Tree &tree = *static_cast<fvm_pointer::Tree *>(table.resource);
    tree.update(boxes);
    tree.query(x, y, ranks);
    return true;
}
catch (const std::bad_alloc &)
{
    return false;
}
