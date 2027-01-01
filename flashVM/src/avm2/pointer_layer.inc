/* Copyright (c) 2027 bhgv
 * [GC:] EN: Index numeric pointer envelopes in the private child table.
 * Keep unknown or projected objects eligible for the ordinary exact test.
 * RU: Индексировать числовые границы в закрытой таблице потомков. Для
 * неизвестных и проецируемых объектов оставить обычную точную проверку.
 */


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
    if (!fvm_movieclip_numbers::translation(child, data, x, y))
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


/* [GC:] EN: Keep only scalar slot keys, integer identity checks and derived
 * geometry. A live child always comes from the current managed slot.
 * RU: Хранить только ключи, числовые метки идентичности и геометрию.
 * Живой потомок берётся только из текущего управляемого слота. */
struct PointerLayer
{
    fvm_scene_order::Order keys;               /* Back-to-front slot keys. */
    fvm_pointer::Ranks identities;              /* Equality only, never converted back to pointers. */
    fvm_detail::map<unsigned long, size_t> by_key; /* Placement key to Z. */
    fvm_pointer::Ranks unknown;                 /* Unbounded ranks in ascending order. */
    fvm_pointer::Ranks pending;                 /* Changed ranks, reserved before binding. */
    fvm_detail::vector<unsigned char> queued;   /* Coalesce repeated coordinate writes. */
    fvm_pointer::Tree tree;                     /* Numeric world-space covers. */
    PointerPath path;                           /* Shared translations at last partition. */
    size_t work;                                /* Charge the original order calculation. */
    size_t builds;                              /* Partitions published, for diagnostics. */
    size_t refits;                              /* Incremental updates, for diagnostics. */
    bool masks;                                 /* Timeline mask present. */
    bool valid;                                 /* Slot mapping is current. */
    bool flat;                                  /* Stored path is translation-only. */
    bool busy;                                  /* Outer pick owns the snapshot. */


    /* EN: Start unpublished. / RU: Начать без опубликованного снимка. */
    PointerLayer() : work(0), builds(0), refits(0), masks(false), valid(false), flat(false), busy(false) {}


    /* EN: Verify the current edge against the captured identity. Never follow
     * an address from the cache, even after reentrant replacement of a slot.
     * RU: Проверить живую связь по метке. Не разыменовывать адрес из кэша,
     * в том числе при замене слота во вложенном вызове. */
    FVM_Object *child(FVM_Object &table, size_t z) const
    {
        const FVM_Value *entry = table.indexed.get(keys[z]);
        return entry && entry->type == FVM_VALUE_OBJECT &&
            reinterpret_cast<size_t>(entry->object) == identities[z] ? entry->object : 0;
    }


    /* EN: Match only the common parent chain. No child is read here.
     * RU: Сверить только общих предков, не читая потомков. */
    bool same_path(FVM_Object &container, bool save)
    {
        size_t i = 0;
        if (save)
        {
            path.clear();
        }
        for (FVM_Object *clip = &container; clip; clip = parent(clip), ++i)
        {
            PointerShift shift = {0, 0};
            FVM_Object *data = 0;
            if (i + 1 >= FVM_MOVIECLIP_MATRIX_MAX_ANCESTORS || state(clip, data) != FVM_OK ||
                !fvm_movieclip_numbers::translation(*clip, *data, shift.x, shift.y))
            {
                return !save && !flat;
            }
            if (save)
            {
                path.push_back(shift);
            }
            else if (flat && (i >= path.size() || path[i].x != shift.x || path[i].y != shift.y))
            {
                return false;
            }
        }
        return i == path.size() && (save || flat);
    }


    /* EN: Read one current box or defer the rank to exact geometry.
     * RU: Прочитать одну рамку либо оставить ранг точной проверке. */
    bool box(FVM_Object &clip, FVM_Object &data, size_t z, fvm_pointer::Box &out) const
    {
        const FVM_Value *edge = data.properties.get_bytes(PointerBounds.data(), PointerBounds.size());
        return flat && edge && edge->type == FVM_VALUE_OBJECT && edge->object &&
            pointer_box(clip, data, path, *edge->object, z, out);
    }


    /* EN: Publish a new partition after order, mask or eligibility changes.
     * RU: Опубликовать разбиение после смены порядка, масок или состава рамок. */
    FVM_Result build(FVM_Object &container, FVM_Object &table, FVM_ExecutionWorkScope &budget)
    {
        valid = false;
        keys.clear();
        const unsigned long before = container.owner->avm1_steps;
        const FVM_Result status = fvm_scene_order::read(table, keys, budget);
        if (status != FVM_OK)
        {
            return status;
        }
        work = container.owner->avm1_steps - before;
        by_key.clear();
        identities.resize(keys.size());
        pending.clear();
        pending.reserve(keys.size());
        queued.resize(keys.size());
        unknown.clear();
        masks = false;
        flat = same_path(container, true);
        fvm_pointer::Boxes boxes;
        for (size_t z = 0; z < keys.size(); ++z)
        {
            const FVM_Value *entry = table.indexed.get(keys[z]);
            FVM_Object *data = 0;
            if (!entry || entry->type != FVM_VALUE_OBJECT || state(entry->object, data) != FVM_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_Object *clip = entry->object;
            identities[z] = reinterpret_cast<size_t>(clip);
            by_key[keys[z]] = z;
            queued[z] = 0;
            masks = masks || data->properties.get_bytes("clip_depth", sizeof("clip_depth") - 1);
            fvm_pointer::Box item;
            if (parent(clip) == &container && box(*clip, *data, z, item))
            {
                boxes.push_back(item);
            }
            else
            {
                unknown.push_back(z);
            }
        }
        tree.update(boxes);
        ++builds;
        valid = true;
        return FVM_OK;
    }


    /* EN: One update per changed rank. A change of eligibility requires
     * repartitioning. A clean layer only charges work and queries the tree.
     * RU: Одно обновление на изменённый ранг. При смене состава перестроить
     * дерево. Для чистого слоя только учесть шаги и выполнить запрос. */
    FVM_Result prepare(FVM_Object &container, FVM_Object &table, FVM_ExecutionWorkScope &budget)
    {
        if (!valid || keys.size() != table.indexed.size() || !same_path(container, false))
        {
            return build(container, table, budget);
        }
        while (!pending.empty())
        {
            const size_t z = pending.back();
            FVM_Object *clip = child(table, z);
            FVM_Object *data = 0;
            fvm_pointer::Box item;
            if (!clip || state(clip, data) != FVM_OK || parent(clip) != &container ||
                box(*clip, *data, z, item) != tree.indexed(z))
            {
                return build(container, table, budget);
            }
            if (tree.indexed(z) && tree.refit(item))
            {
                ++refits;
            }
            queued[z] = 0;
            pending.pop_back();
        }
        return budget.step(work);
    }
};


/* [GC:] EN: Retire independent numeric data on any release thread.
 * RU: Освободить независимые числовые данные в потоке освобождения. */
static void release_pointer_tree(void *resource)
{
    delete static_cast<PointerLayer *>(resource);
}


/* EN: Identify a layer by its private table and release function.
 * RU: Определить слой по закрытой таблице и функции освобождения. */
static PointerLayer *pointer_layer(FVM_Object &table)
{
    return table.release_resource == release_pointer_tree ?
        static_cast<PointerLayer *>(table.resource) : 0;
}


/* EN: A nested pick must not replace its caller's order. Use the ordinary
 * snapshot on reentry, for a foreign table or when the cache cannot be created.
 * RU: Вложенный поиск не должен заменить порядок внешнего. При повторном
 * входе, чужой таблице и отказе кэша использовать обычный снимок. */
struct LayerBorrow
{
    PointerLayer *layer; /* Owner-local borrow until all candidates have been visited. */


    /* EN: Try to acquire an idle table. / RU: Занять свободную таблицу. */
    explicit LayerBorrow(FVM_Object &table) : layer(pointer_layer(table))
    {
        if (!layer && !table.resource && !table.release_resource && table.resource_kind == FVM_RESOURCE_PLAIN_OBJECT)
        {
            layer = new (std::nothrow) PointerLayer;
            if (layer)
            {
                table.resource = layer;
                table.release_resource = release_pointer_tree;
            }
        }
        if (layer && layer->busy)
        {
            layer = 0;
        }
        if (layer)
        {
            layer->busy = true;
        }
    }


    /* EN: End the borrow on every exit. / RU: Снять заимствование при любом выходе. */
    ~LayerBorrow()
    {
        if (layer)
        {
            layer->busy = false;
        }
    }
};
