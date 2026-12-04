/* Copyright (c) 2026 bhgv
 * EN: Rectangle geometry with the observable reads, coercions and calls of loaded SWFs.
 * RU: Геометрия Rectangle с порядком чтений, преобразований и вызовов загруженного SWF.
 */


/* EN: Read both fields of an edge from value before dynamic addition in c.
 * RU: Прочитать оба поля края из value до динамического сложения в c. */
FVM_Result value_edge(FVM_Context *c, const FVM_Value &value, unsigned int axis, FVM_Value &out)
{
    FVM_Value start, extent;
    FVM_Result r = coordinate_at(c, value, axis, start);
    if (r == FVM_OK)
    {
        r = coordinate_at(c, value, axis + 2, extent);
    }
    return r == FVM_OK ? add(c, start, extent, &out) : r;
}


/* EN: Invoke a public method on an arbitrary AVM1 receiver, propagating callback errors.
 * RU: Вызвать публичный метод на произвольном получателе AVM1 с передачей ошибок вызова. */
FVM_Result rectangle_call(FVM_Context *c, const FVM_Value &owner, const char *name,
                          unsigned int argc, const FVM_Value *args, FVM_Value *out)
{
    FVM_Value key;
    fvm_value_string(&key, name);
    return fvm_exec_call_method(c, 0, &owner, &key, 0, argc, args, out);
}


/* EN: Test whether a comparison result should evaluate another short-circuited operand.
 * RU: Проверить, нужно ли вычислять следующий операнд после сравнения. */
bool continues(const FVM_Value &result)
{
    return result.type == FVM_VALUE_BOOLEAN && result.boolean;
}


/* EN: Move or expand self. Each field read precedes the corresponding argument read and coercion.
 * RU: Сдвинуть или расширить self. Чтение поля предшествует чтению и преобразованию аргумента. */
FVM_Result loaded_rectangle_move(FVM_Context *c, FVM_Object *self, unsigned int argc, const FVM_Value *args,
                                 bool member, bool move_only)
{
    const FVM_Value point = argument(argc, args, 0), two = scalar(2);
    for (unsigned int axis = 0; axis < 2; ++axis)
    {
        FVM_Value amount = argument(argc, args, axis), start, result;
        FVM_Result r = fvm_object_get(c, self, names[axis], &start);
        if (r == FVM_OK && member)
        {
            r = coordinate_at(c, point, axis, amount);
        }
        if (r == FVM_OK)
        {
            r = move_only ? add(c, start, amount, &result)
                          : fvm_exec_numeric(c, FVM_EXEC_SUBTRACT, &start, &amount, &result);
        }
        if (r == FVM_OK)
        {
            r = fvm_object_set(c, self, names[axis], &result);
        }
        if (r != FVM_OK)
        {
            return r;
        }
        if (move_only)
        {
            continue;
        }
        FVM_Value extent, delta;
        r = fvm_object_get(c, self, names[axis + 2], &extent);
        if (r == FVM_OK && member)
        {
            r = coordinate_at(c, point, axis, amount);
        }
        if (r == FVM_OK)
        {
            r = fvm_exec_numeric(c, FVM_EXEC_MULTIPLY, &amount, &two, &delta);
        }
        if (r == FVM_OK)
        {
            r = add(c, extent, delta, &result);
        }
        if (r == FVM_OK)
        {
            r = fvm_object_set(c, self, names[axis + 2], &result);
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    return FVM_OK;
}


/* EN: Compare a point coordinate against an interval, reading a live point once per comparison.
 * RU: Сравнить координату с интервалом, читая живую точку один раз для каждого сравнения. */
FVM_Result point_within(FVM_Context *c, FVM_Object *self, const FVM_Value &point, bool member,
                        const FVM_Value &scalar_point, unsigned int axis, const FVM_Value *right, FVM_Value *out)
{
    FVM_Value coordinate = scalar_point, left, end;
    FVM_Result r = member ? coordinate_at(c, point, axis, coordinate) : FVM_OK;
    if (r == FVM_OK)
    {
        r = fvm_object_get(c, self, names[axis], &left);
    }
    if (r == FVM_OK)
    {
        r = fvm_exec_compare(c, FVM_EXEC_LESS, &coordinate, &left, out);
    }
    if (r == FVM_OK)
    {
        r = fvm_exec_logical(c, FVM_EXEC_LOGICAL_NOT, out, 0, out);
    }
    if (r != FVM_OK || !continues(*out))
    {
        return r;
    }
    if (member)
    {
        r = coordinate_at(c, point, axis, coordinate);
    }
    if (r == FVM_OK)
    {
        if (right)
        {
            end = *right;
        }
        else
        {
            r = edge(c, self, axis, &end);
        }
    }
    return r == FVM_OK ? fvm_exec_compare(c, FVM_EXEC_LESS, &coordinate, &end, out) : r;
}


/* EN: Run contains, containsPoint or containsRectangle with AVM1 short-circuit results.
 * RU: Выполнить contains, containsPoint или containsRectangle с коротким замыканием AVM1. */
FVM_Result loaded_contains(FVM_Context *c, FVM_Object *self, unsigned int argc, const FVM_Value *args,
                           bool member, bool rectangle_operand, FVM_Value *out)
{
    const FVM_Value other = argument(argc, args, 0);
    FVM_Value other_end[2], self_end[2];
    if (rectangle_operand)
    {
        for (unsigned int axis = 0; axis < 2; ++axis)
        {
            const FVM_Result r = value_edge(c, other, axis, other_end[axis]);
            if (r != FVM_OK)
            {
                return r;
            }
        }
        for (unsigned int axis = 0; axis < 2; ++axis)
        {
            const FVM_Result r = edge(c, self, axis, &self_end[axis]);
            if (r != FVM_OK)
            {
                return r;
            }
        }
    }
    for (unsigned int axis = 0; axis < 2; ++axis)
    {
        const FVM_Result r = point_within(c, self, other, member, argument(argc, args, axis), axis,
                                         rectangle_operand ? self_end + axis : 0, out);
        if (r != FVM_OK || !continues(*out))
        {
            return r;
        }
    }
    if (rectangle_operand)
    {
        for (unsigned int axis = 0; axis < 2; ++axis)
        {
            FVM_Value start;
            FVM_Result r = fvm_object_get(c, self, names[axis], &start);
            if (r == FVM_OK)
            {
                r = fvm_exec_compare(c, FVM_EXEC_GREATER, &other_end[axis], &start, out);
            }
            if (r != FVM_OK || !continues(*out))
            {
                return r;
            }
            r = fvm_exec_compare(c, FVM_EXEC_GREATER, &other_end[axis], self_end + axis, out);
            if (r == FVM_OK)
            {
                r = fvm_exec_logical(c, FVM_EXEC_LOGICAL_NOT, out, 0, out);
            }
            if (r != FVM_OK || !continues(*out))
            {
                return r;
            }
        }
    }
    return FVM_OK;
}


/* EN: Dispatch the current Math min or max with two evaluated arguments.
 * RU: Вызвать текущий Math.min или Math.max с двумя вычисленными аргументами. */
FVM_Result rectangle_extreme(FVM_Context *c, bool maximum, const FVM_Value *args, FVM_Value &out)
{
    FVM_Value math;
    FVM_Result r = fvm_get_global(c, "Math", &math);
    return r == FVM_OK ? rectangle_call(c, math, maximum ? "max" : "min", 2, args, &out) : r;
}


/* EN: Set the origins and then dimensions of result, observing operand reads in AVM1 order.
 * RU: Записать начало, затем размеры result с порядком чтения операндов AVM1. */
FVM_Result loaded_rectangle_extents(FVM_Context *c, FVM_Object *self, const FVM_Value &other, bool unite,
                                    FVM_Object *result)
{
    for (unsigned int axis = 0; axis < 2; ++axis)
    {
        FVM_Value origins[2], origin;
        FVM_Result r = coordinate_at(c, other, axis, origins[1]);
        if (r == FVM_OK)
        {
            r = fvm_object_get(c, self, names[axis], origins);
        }
        if (r == FVM_OK)
        {
            r = rectangle_extreme(c, !unite, origins, origin);
        }
        if (r == FVM_OK)
        {
            r = fvm_object_set(c, result, names[axis], &origin);
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    for (unsigned int axis = 0; axis < 2; ++axis)
    {
        FVM_Value ends[2], end, start, extent;
        FVM_Result r = value_edge(c, other, axis, ends[1]);
        if (r == FVM_OK)
        {
            r = edge(c, self, axis, ends);
        }
        if (r == FVM_OK)
        {
            r = fvm_object_get(c, result, names[axis], &start);
        }
        if (r == FVM_OK)
        {
            r = rectangle_extreme(c, unite, ends, end);
        }
        if (r == FVM_OK)
        {
            r = fvm_exec_numeric(c, FVM_EXEC_SUBTRACT, &end, &start, &extent);
        }
        if (r == FVM_OK)
        {
            r = fvm_object_set(c, result, names[axis + 2], &extent);
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Build a loaded union/intersection using public isEmpty, clone and setEmpty dispatch.
 * RU: Построить объединение или пересечение с публичными вызовами isEmpty, clone и setEmpty. */
FVM_Result loaded_rectangle_pair(FVM_Context *c, FVM_Object *self, const FVM_Value &other, bool unite,
                                 void *bindings, FVM_Value *out)
{
    FVM_Value result, empty_value;
    FVM_Result r = unite ? FVM_OK : rectangle(c, bindings, 0, &result);
    const FVM_Value self_value = managed(self);
    if (r == FVM_OK)
    {
        r = rectangle_call(c, self_value, "isEmpty", 0, 0, &empty_value);
    }
    bool empty_self = r == FVM_OK && truth(empty_value);
    if (r == FVM_OK && !empty_self)
    {
        r = rectangle_call(c, other, "isEmpty", 0, 0, &empty_value);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    const bool either_empty = empty_self || truth(empty_value);
    if (unite && either_empty)
    {
        return rectangle_call(c, empty_self ? other : self_value, "clone", 0, 0, out);
    }
    if (unite)
    {
        r = rectangle(c, bindings, 0, &result);
    }
    if (r == FVM_OK && !either_empty)
    {
        r = loaded_rectangle_extents(c, self, other, unite, result.object);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    bool empty_result = either_empty;
    if (!unite && !empty_result)
    {
        double width = 0, height = 0;
        r = number(c, result.object, "width", width);
        if (r == FVM_OK && width > 0)
        {
            r = number(c, result.object, "height", height);
        }
        empty_result = !(width > 0 && height > 0);
    }
    if (r == FVM_OK && !unite && empty_result)
    {
        FVM_Value ignored;
        r = rectangle_call(c, result, "setEmpty", 0, 0, &ignored);
    }
    if (r == FVM_OK)
    {
        *out = result;
    }
    return r;
}


/* EN: Test the actual retained Rectangle class and compare its fields with AVM1 equality.
 * RU: Проверить принадлежность к сохранённому классу Rectangle и сравнить поля правилами AVM1. */
FVM_Result loaded_rectangle_equals(FVM_Context *c, FVM_Object *self, const FVM_Value &other,
                                   void *bindings, FVM_Value *out)
{
    FVM_Object *klass = 0;
    int matches = 0;
    FVM_Result r = captured_class(c, bindings, "Rectangle", klass);
    if (r == FVM_OK)
    {
        r = fvm_class_instance_of(c, &other, klass, &matches);
    }
    if (r == FVM_OK)
    {
        fvm_value_boolean(out, matches != 0);
    }
    for (unsigned int i = 0; r == FVM_OK && continues(*out) && i < 4; ++i)
    {
        FVM_Value a, b;
        r = coordinate_at(c, other, i, a);
        if (r == FVM_OK)
        {
            r = fvm_object_get(c, self, names[i], &b);
        }
        if (r == FVM_OK)
        {
            r = fvm_exec_compare(c, FVM_EXEC_EQUAL, &a, &b, out);
        }
    }
    return r;
}
