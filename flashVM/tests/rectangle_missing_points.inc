/* Copyright (c) 2026 bhgv
 * EN: Check loaded Rectangle operations with missing operands and dynamic fields.
 * RU: Проверить операции загруженного Rectangle с пропусками и динамическими полями.
 */


/* EN: Load an empty SWF8 in c and check the effects of undefined coordinates.
 * RU: Загрузить пустой SWF8 в c и проверить действия с неопределёнными координатами. */
static void missing_points(FVM_Context *c)
{
    const unsigned char movie[] = {'F', 'W', 'S', 8, 16, 0, 0, 0, 8, 0, 0, 12, 1, 0, 0, 0};
    if (fvm_load_memory(c, movie, sizeof(movie)) != FVM_OK)
    {
        fprintf(stderr, "%s:%d: load a SWF8 context for primitive point operands\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    const char *point_properties[] = {"topLeft", "bottomRight", "size"};
    const char *fields[] = {"x", "y", "width", "height"};
    const double origin[] = {1, 3};
    FVM_Value undef;
    fvm_value_undefined(&undef);
    for (unsigned operation = 0; operation < 3; ++operation)
    {
        FVM_Object *box = rect(c, origin[0], origin[1], 5, 7);
        if (fvm_object_set(c, box, point_properties[operation], &undef) != FVM_OK)
        {
            fprintf(stderr, "%s:%d: set %s from undefined\n", __FILE__, __LINE__, point_properties[operation]);
            exit(EXIT_FAILURE);
        }
        for (unsigned field = 0; field < 4; ++field)
        {
            FVM_Value actual;
            const bool missing = (operation == 0 && field < 2) || (operation == 2 && field >= 2);
            if (fvm_object_get(c, box, fields[field], &actual) != FVM_OK ||
                (missing ? actual.type != FVM_VALUE_UNDEFINED
                         : actual.type != FVM_VALUE_NUMBER ||
                           (field < 2 ? actual.number != origin[field] : actual.number == actual.number)))
            {
                fprintf(stderr, "%s:%d: %s effect on %s\n", __FILE__, __LINE__,
                        point_properties[operation], fields[field]);
                exit(EXIT_FAILURE);
            }
        }
    }

    FVM_Object *box = rect(c, origin[0], origin[1], 5, 7);
    if (call(c, box, "containsPoint").type != FVM_VALUE_UNDEFINED ||
        call(c, box, "offsetPoint").type != FVM_VALUE_UNDEFINED)
    {
        fprintf(stderr, "%s:%d: call Point methods without an argument\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    double x = get(c, box, "x"), y = get(c, box, "y");
    if (x == x || y == y || get(c, box, "width") != 5 || get(c, box, "height") != 7)
    {
        fprintf(stderr, "%s:%d: offsetPoint modifies only origin\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    box = rect(c, origin[0], origin[1], 5, 7);
    call(c, box, "inflatePoint");
    for (unsigned field = 0; field < 4; ++field)
    {
        const double value = get(c, box, fields[field]);
        if (value == value)
        {
            fprintf(stderr, "%s:%d: inflatePoint effect on %s\n", __FILE__, __LINE__, fields[field]);
            exit(EXIT_FAILURE);
        }
    }
}


/* EN: Check loaded coverage, set operations and loose equality in c.
 * RU: Проверить включение, операции с областями и нестрогое равенство в c. */
static void loaded_regions(FVM_Context *c)
{
    FVM_Object *box = rect(c, 1, 3, 5, 7);
    FVM_Object *operand = rect(c, 3, 5, 7, 9);
    if (call(c, box, "containsRectangle").type != FVM_VALUE_UNDEFINED)
    {
        fprintf(stderr, "%s:%d: containsRectangle without an argument\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    FVM_Object *indeterminate = rect(c, 2, 4, 1, 1);
    FVM_Value candidate = ref(indeterminate), unset;
    fvm_value_undefined(&unset);
    if (fvm_object_set(c, indeterminate, "y", &unset) != FVM_OK ||
        call(c, box, "containsRectangle", 1, &candidate).type != FVM_VALUE_UNDEFINED)
    {
        fprintf(stderr, "%s:%d: comparing a missing coordinate must yield undefined\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    bounds(c, call(c, box, "intersection").object, 0, 0, 0, 0);
    FVM_Object *missing_union = call(c, box, "union").object;
    const char *names[] = {"x", "y", "width", "height"};
    const char *digits[] = {"3", "5", "7", "9"};
    for (unsigned field = 0; field < 4; ++field)
    {
        const double value = get(c, missing_union, names[field]);
        FVM_Value string;
        if (value == value || fvm_value_string(&string, digits[field]) != FVM_OK ||
            fvm_object_set(c, operand, names[field], &string) != FVM_OK)
        {
            fprintf(stderr, "%s:%d: missing union operand or string rectangle field\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
    }
    const FVM_Value text_rect = ref(operand);
    bounds(c, call(c, box, "intersection", 1, &text_rect).object, 3, 5, 3, 5);
    bounds(c, call(c, box, "union", 1, &text_rect).object, 1, 3, 36, 56);
    if (!boolean(call(c, rect(c, 3, 5, 7, 9), "equals", 1, &text_rect)))
    {
        fprintf(stderr, "%s:%d: equals uses AVM1 coercion\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
}
