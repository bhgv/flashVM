/* Copyright (c) 2026 bhgv
 * EN: Rectangle instance operations and their stable graph callback order.
 * RU: Методы Rectangle и порядок их обработчиков в записях графа.
 */


/* EN: Convert a public method result to Boolean.
 * RU: Преобразовать результат публичного метода в Boolean. */
bool truth(const FVM_Value &v)
{
    if (v.type == FVM_VALUE_BOOLEAN)
    {
        return v.boolean != 0;
    }
    if (v.type == FVM_VALUE_NUMBER)
    {
        return v.number != 0 && v.number == v.number;
    }
    if (v.type == FVM_VALUE_STRING)
    {
        return fvm_value_string_size(&v) != 0;
    }
    return v.type == FVM_VALUE_OBJECT && v.object;
}

#include "rectangle_avm1.inc"


/* EN: Invoke isEmpty on o and convert its return value to a Boolean.
 * RU: Вызвать isEmpty у o и преобразовать результат в Boolean. */
FVM_Result empty(FVM_Context *c, FVM_Object *o, bool &result)
{
    FVM_Value value;
    FVM_Result r = fvm_object_call(c, o, "isEmpty", 0, 0, &value);
    if (r == FVM_OK)
    {
        result = truth(value);
    }
    return r;
}


/* EN: Format the fields of o and return an owned string in out.
 * RU: Собрать поля o в строку, которой владеет контекст, и вернуть её через out. */
FVM_Result formatted(FVM_Context *c, FVM_Object *o, FVM_Value *out)
{
    const char *labels[] = {"(x=", ", y=", ", w=", ", h="};
    fvm_detail::vector<char> bytes;
    for (unsigned int i = 0; i < 4; ++i)
    {
        FVM_Value field, string;
        FVM_Result r = fvm_object_get(c, o, names[i], &field);
        if (r == FVM_OK)
        {
            r = fvm_value_to_string(c, &field, &string);
        }
        if (r != FVM_OK)
        {
            return r;
        }
        for (size_t j = 0; labels[i][j]; ++j)
        {
            bytes.push_back(labels[i][j]);
        }
        for (size_t j = 0; j < fvm_value_string_size(&string); ++j)
        {
            bytes.push_back(string.string[j]);
        }
    }
    bytes.push_back(')');
    FVM_Value temporary;
    fvm_value_string_bytes(&temporary, bytes.begin(), bytes.size());
    /* [GC:] Retain formatted text in context storage before the temporary vector is destroyed. */
    return fvm_value_to_string(c, &temporary, out);
}


/* EN: Call one Rectangle method on self with args and retained factories.
 * RU: Выполнить один метод Rectangle у self с аргументами args и сохранёнными фабриками. */
template <unsigned int Operation>
FVM_Result
method(FVM_Context *c, FVM_Object *self, unsigned int argc, const FVM_Value *args, FVM_Value *out, void *bindings)
{
    fvm_value_undefined(out);
    if (Operation == 0)
    {
        FVM_Value values[4];
        FVM_Result r = fields(c, self, names, 4, values);
        return r == FVM_OK ? rectangle(c, bindings, values, out) : r;
    }
    if (Operation == 1)
    {
        const double zero[] = {0, 0, 0, 0};
        const unsigned int order[] = {3, 2, 1, 0};
        return write(c, self, names, 4, zero, order);
    }
    if (Operation == 2)
    {
        double width = 0, height = 0;
        FVM_Result r = number(c, self, "width", width);
        if (r == FVM_OK && width > 0)
        {
            r = number(c, self, "height", height);
        }
        if (r == FVM_OK)
        {
            fvm_value_boolean(out, !(width > 0 && height > 0));
        }
        return r;
    }
    if (Operation >= 3 && Operation <= 6)
    {
        const bool point_operand = Operation == 4 || Operation == 6;
        if (c->swf_loaded)
        {
            return loaded_rectangle_move(c, self, argc, args, point_operand, Operation >= 5);
        }
        const FVM_Value point = argument(argc, args, 0);
        FVM_Result r = FVM_OK;
        for (unsigned int axis = 0; axis < 2 && r == FVM_OK; ++axis)
        {
            FVM_Value increment = argument(argc, args, axis);
            if (point_operand)
            {
                r = coordinate_at(c, point, axis, increment);
            }
            if (r != FVM_OK)
            {
                break;
            }
            if (Operation >= 5)
            {
                r = offset(c, self, names[axis], increment);
            }
            else
            {
                double origin = 0, delta = 0;
                r = number(c, self, names[axis], origin);
                if (r == FVM_OK)
                {
                    r = fvm_value_to_number(c, &increment, &delta);
                }
                if (r == FVM_OK)
                {
                    r = set_number(c, self, names[axis], origin - delta);
                }
                if (r == FVM_OK && point_operand)
                {
                    r = coordinate_at(c, point, axis, increment);
                    if (r == FVM_OK)
                    {
                        r = fvm_value_to_number(c, &increment, &delta);
                    }
                }
                if (r == FVM_OK)
                {
                    r = offset(c, self, names[axis + 2], scalar(2 * delta));
                }
            }
        }
        return r;
    }
    if (Operation == 14)
    {
        return formatted(c, self, out);
    }
    if (c->swf_loaded)
    {
        if (Operation >= 7 && Operation <= 9)
        {
            return loaded_contains(c, self, argc, args, Operation != 7, Operation == 9, out);
        }
        if (Operation == 10 || Operation == 12)
        {
            return loaded_rectangle_pair(c, self, argument(argc, args, 0), Operation == 12, bindings, out);
        }
        if (Operation == 11)
        {
            const FVM_Value other = argument(argc, args, 0);
            FVM_Value intersection;
            FVM_Result r = rectangle_call(c, managed(self), "intersection", 1, &other, &intersection);
            if (r == FVM_OK)
            {
                r = rectangle_call(c, intersection, "isEmpty", 0, 0, out);
            }
            return r == FVM_OK ? fvm_exec_logical(c, FVM_EXEC_LOGICAL_NOT, out, 0, out) : r;
        }
        if (Operation == 13)
        {
            return loaded_rectangle_equals(c, self, argument(argc, args, 0), bindings, out);
        }
    }
    if (Operation == 7 || Operation == 8)
    {
        const FVM_Value operand = argument(argc, args, 0);
        for (unsigned int axis = 0; axis < 2; ++axis)
        {
            FVM_Value coordinate = argument(argc, args, axis), limit;
            FVM_Result r = FVM_OK;
            if (Operation == 8)
            {
                r = coordinate_at(c, operand, axis, coordinate);
            }
            double point = 0, start = 0, end = 0;
            if (r == FVM_OK)
            {
                r = fvm_value_to_number(c, &coordinate, &point);
            }
            if (r == FVM_OK)
            {
                r = number(c, self, names[axis], start);
            }
            if (r != FVM_OK)
            {
                return r;
            }
            if (!(point >= start))
            {
                if (point == point && start == start)
                {
                    fvm_value_boolean(out, 0);
                }
                return FVM_OK;
            }
            r = edge(c, self, axis, &limit);
            if (r == FVM_OK)
            {
                r = fvm_value_to_number(c, &limit, &end);
            }
            if (r != FVM_OK)
            {
                return r;
            }
            if (!(point < end))
            {
                if (point == point && end == end)
                {
                    fvm_value_boolean(out, 0);
                }
                return FVM_OK;
            }
        }
        fvm_value_boolean(out, 1);
        return FVM_OK;
    }
    FVM_Object *other = 0;
    FVM_Result r = object_argument(c, argc, args, 0, other);
    if (r != FVM_OK)
    {
        if (Operation == 13)
        {
            fvm_value_boolean(out, 0);
            return FVM_OK;
        }
        return r;
    }
    if (Operation == 11)
    {
        FVM_Value intersection;
        r = fvm_object_call(c, self, "intersection", 1, args, &intersection);
        if (r != FVM_OK || intersection.type != FVM_VALUE_OBJECT)
        {
            return r != FVM_OK ? r : FVM_INVALID_ARGUMENT;
        }
        bool result = false;
        r = empty(c, intersection.object, result);
        if (r == FVM_OK)
        {
            fvm_value_boolean(out, !result);
        }
        return r;
    }
    if (Operation == 13)
    {
        FVM_Object *klass = 0;
        int matches = 0;
        r = captured_class(c, bindings, "Rectangle", klass);
        if (r == FVM_OK)
        {
            r = fvm_class_instance_of(c, args, klass, &matches);
        }
        if (r != FVM_OK || !matches)
        {
            fvm_value_boolean(out, 0);
            return r;
        }
    }
    if (Operation == 10 || Operation == 12)
    {
        bool first_empty = false, second_empty = false;
        r = empty(c, self, first_empty);
        if (r == FVM_OK && Operation == 12 && first_empty)
        {
            return fvm_object_call(c, other, "clone", 0, 0, out);
        }
        if (r == FVM_OK && !first_empty)
        {
            r = empty(c, other, second_empty);
        }
        if (r != FVM_OK)
        {
            return r;
        }
        if (Operation == 12 && (first_empty || second_empty))
        {
            return fvm_object_call(c, first_empty ? other : self, "clone", 0, 0, out);
        }
        if (Operation == 10 && (first_empty || second_empty))
        {
            return rectangle(c, bindings, 0, out);
        }
    }
    double a[4], b[4];
    r = numbers(c, self, names, 4, a);
    if (r == FVM_OK)
    {
        r = numbers(c, other, names, 4, b);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    if (Operation == 9)
    {
        bool contained = b[0] >= a[0] && b[0] < a[0] + a[2] && b[1] >= a[1] && b[1] < a[1] + a[3] &&
                         b[0] + b[2] > a[0] && b[0] + b[2] <= a[0] + a[2] && b[1] + b[3] > a[1] &&
                         b[1] + b[3] <= a[1] + a[3];
        fvm_value_boolean(out, contained);
        return FVM_OK;
    }
    if (Operation == 13)
    {
        fvm_value_boolean(out, a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3]);
        return FVM_OK;
    }
    double values[4];
    for (unsigned int axis = 0; axis < 2; ++axis)
    {
        values[axis] =
            Operation == 12 ? (a[axis] < b[axis] ? a[axis] : b[axis]) : (a[axis] > b[axis] ? a[axis] : b[axis]);
        double first_end = a[axis] + a[axis + 2], second_end = b[axis] + b[axis + 2];
        double end = Operation == 12 ? (first_end > second_end ? first_end : second_end)
                                     : (first_end < second_end ? first_end : second_end);
        values[axis + 2] = end - values[axis];
    }
    r = rectangle(c, bindings, 0, out);
    if (r != FVM_OK)
    {
        return r;
    }
    if (Operation == 10 && !(values[2] > 0 && values[3] > 0))
    {
        FVM_Value ignored;
        return fvm_object_call(c, out->object, "setEmpty", 0, 0, &ignored);
    }
    return write(c, out->object, names, 4, values);
}


/* EN: Pair public names and native entries in their stable graph order.
 * RU: Связать публичные имена с обработчиками в заданном порядке графа. */
struct Method
{
    const char *name;            /* Public instance method name. */
    FVM_NativeFunction callback; /* Stable implementation specialization. */
};

const Method methods[] = {{"clone", method<0>},
                          {"setEmpty", method<1>},
                          {"isEmpty", method<2>},
                          {"inflate", method<3>},
                          {"inflatePoint", method<4>},
                          {"offset", method<5>},
                          {"offsetPoint", method<6>},
                          {"contains", method<7>},
                          {"containsPoint", method<8>},
                          {"containsRectangle", method<9>},
                          {"intersection", method<10>},
                          {"intersects", method<11>},
                          {"union", method<12>},
                          {"equals", method<13>},
                          {"toString", method<14>}};
