/* Copyright (c) 2027 bhgv
 * EN: Check the broad phase and its integration with the live scene.
 * RU: Проверить отбор по рамкам и связь с живой сценой.
 */


/* EN: Query every cell in a 100 × 100 grid shuffled in painter order. Include
 * a higher overlapping box and an unknown rank. Check edges and relocation.
 * RU: Проверить каждую ячейку сетки 100 × 100 с перемешанным порядком отрисовки,
 * верхнюю перекрывающую рамку, объект без рамки, границы и перемещение. */
bool verify_pointer_tree()
{
    using namespace fvm_pointer;
    Boxes boxes;
    Tree tree;
    const size_t count = 10000;
    for (size_t z = 0; z < count; ++z)
    {
        const size_t cell = z * 7919 % count;
        const double x = 12 * (cell % 100);
        const double y = 12 * (cell / 100);
        const Box box = {x, y, x + 10, y + 10, z};
        boxes.push_back(box);
    }
    Boxes current(boxes);
    tree.update(current);
    current = boxes;
    tree.update(current);
    size_t visited = 0, maximum = 0;
    Ranks hits;
    for (size_t i = 0; i < count; ++i)
    {
        hits.clear();
        const size_t n = tree.query(boxes[i].left + 5, boxes[i].top + 5, hits);
        if (hits.size() != 1 || hits.back() != i || n >= count)
        {
            return false;
        }
        visited += n;
        maximum = std::max(maximum, n);
    }
    std::printf("pointer grid 10000 queries, %lu node visits, maximum %lu\n",
        static_cast<unsigned long>(visited), static_cast<unsigned long>(maximum));
    const Box overlay = {0, 0, 10, 10, count + 1};
    boxes.push_back(overlay);
    current = boxes;
    tree.update(current);
    hits.clear();
    hits.push_back(count);
    tree.query(10, 10, hits);
    if (hits.size() != 3 || hits[0] != 0 || hits[1] != count || hits.back() != count + 1)
    {
        return false;
    }
    boxes.back().left = 12;
    boxes.back().right = 22;
    tree.update(boxes);
    hits.clear();
    tree.query(10, 10, hits);
    return hits.size() == 1 && hits[0] == 0;
}


/* EN: Attach a native interactive test clip beneath an already rooted parent.
 * RU: Прикрепить интерактивный тестовый клип к удерживаемому родителю. */
FVM_Object *pointer_child(FVM_Context *context, FVM_Object *parent, const char *name, int depth)
{
    FVM_Value args[2], child;
    fvm_value_string(args, name);
    fvm_value_number(args + 1, depth);
    if (fvm_object_call(context, parent, "createEmptyMovieClip", 2, args, &child) != FVM_OK ||
        child.type != FVM_VALUE_OBJECT)
    {
        return 0;
    }
    fvm_avm2::mark_display(child.object, fvm_avm2::NativeSprite);
    return child.object;
}


/* EN: Draw one filled test rectangle through the native Graphics entries.
 * RU: Нарисовать тестовый прямоугольник нативными операциями Graphics. */
bool pointer_paint(FVM_Object &clip, double width)
{
    FVM_Value color, method, rect[4], out;
    fvm_value_number(&color, 0xff4040);
    fvm_value_string(&method, "drawRect");
    fvm_value_number(rect, 0);
    fvm_value_number(rect + 1, 0);
    fvm_value_number(rect + 2, width);
    fvm_value_number(rect + 3, 20);
    return fvm_avm2::call_native_pen(clip, "beginFill", 1, &color, out) == FVM_OK &&
        fvm_avm2::draw_graphics_shape(clip, method, rect, out) == FVM_OK &&
        fvm_avm2::call_native_pen(clip, "endFill", 0, 0, out) == FVM_OK;
}


/* EN: Inspect the native target without delivering guest events.
 * RU: Проверить нативную цель без доставки событий гостю. */
bool pointer_at(FVM_Context *context, FVM_Object &stage, double x, FVM_Object *expected)
{
    FVM_Object *target = 0;
    FVM_ExecutionWorkScope work(context);
    return fvm_avm2::pointer_target(stage, x, 10, work, target) == FVM_OK && target == expected;
}


/* EN: Reject a front subtree before looking at its overflowing child, then
 * verify moving the group and clearing its envelope keep painter order.
 * RU: Отсечь переднее поддерево до проверки выступающего потомка. Проверить
 * порядок попадания после переноса группы и снятия ограничения. */
bool pointer_bounds(FVM_Runtime *runtime)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    FVM_Object *root = 0, *stage = 0;
    const bool ready = fvm_load_memory(context, BlankSwf, sizeof(BlankSwf)) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK && fvm_swf_root(context, &root) == FVM_OK &&
        fvm_avm2::main_stage(context, true, stage) == FVM_OK && stage;
    FVM_Object *back = ready ? pointer_child(context, root, "back", 0) : 0;
    FVM_Object *group = back ? pointer_child(context, root, "group", 1) : 0;
    FVM_Object *front = group ? pointer_child(context, group, "front", 0) : 0;
    FVM_Value local[4], shift;
    fvm_value_number(local, 0);
    fvm_value_number(local + 1, 0);
    fvm_value_number(local + 2, 20);
    fvm_value_number(local + 3, 20);
    fvm_value_number(&shift, 40);
    FVM_Object *data = 0, *children = 0;
    fvm_value_number(local + 2, 130);
    bool passed = front && fvm_avm2_set_pointer_bounds(context, back, local) == FVM_OK;
    fvm_value_number(local + 2, 20);
    passed = passed && pointer_paint(*back, 130) && pointer_paint(*front, 30) &&
        fvm_object_set(context, group, "_x", &shift) == FVM_OK &&
        pointer_at(context, *stage, 65, front) &&
        fvm_avm2_set_pointer_bounds(context, group, local) == FVM_OK &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        pointer_at(context, *stage, 60, front) && pointer_at(context, *stage, 65, back);
    passed = passed && fvm_movieclip_storage::state(root, data) == FVM_OK &&
        fvm_movieclip_storage::private_object(data, "children", children) == FVM_OK &&
        children && children->resource && children->release_resource;
    fvm_value_number(&shift, 70);
    passed = passed && fvm_object_set(context, group, "_x", &shift) == FVM_OK &&
        pointer_at(context, *stage, 60, back) && pointer_at(context, *stage, 85, front) &&
        pointer_at(context, *stage, 95, back) &&
        fvm_avm2_set_pointer_bounds(context, group, 0) == FVM_OK && pointer_at(context, *stage, 95, front);
    fvm_context_destroy(context);
    return passed;
}


/* EN: Check import flags, stable identity and invalid flags even with a cached root.
 * RU: Проверить флаги импорта, идентичность корня и проверку флагов при готовом корне. */
bool canonical(FVM_Runtime *runtime)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    FVM_Object *first = 0, *second = 0;
    const bool passed = fvm_load_memory(context, BlankSwf, sizeof(BlankSwf)) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK &&
        fvm_swf_root_ex(context, FVM_SWF_IMPORT_MUTE_ROOT_STREAMS, &first) == FVM_OK &&
        fvm_swf_root(context, &second) == FVM_OK && first && first == second &&
        fvm_swf_root_ex(context, ~FVM_SWF_IMPORT_MUTE_ROOT_STREAMS, &second) == FVM_INVALID_ARGUMENT && !second;
    fvm_context_destroy(context);
    return passed;
}
