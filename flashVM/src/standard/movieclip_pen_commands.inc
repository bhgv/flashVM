/* Copyright (c) 2027 bhgv
 * EN: Append retained pen commands and reset the drawing state.
 * RU: Добавлять команды пера и сбрасывать состояние рисования.
 */


/* [GC:] EN: Publish one validated verb from values into the retained paths of
 * data. The owner c holds the native barrier across allocation and linking.
 * RU: Записать проверенную команду verb из values в сохраняемые пути paths
 * объекта data. Владелец c удерживает барьер при выделении и связывании. */
FVM_Result append_coordinates(FVM_Context *c, FVM_Object *data, FVM_Object *paths,
                              int verb, const double *values)
{
    const unsigned int count = verb == FVM_PATH_CUBIC ? 6 : verb == FVM_PATH_QUADRATIC ? 4 : 2;
    FVM_Result r;
    /* [GC:] Find the publication slots after coercion. Their addresses stay
     * stable, so publishing a new path and advancing the pen cannot allocate.
     * Найти ячейки после приведения аргументов. Запись пути и пера не выделяет память. */
    Properties::iterator active = data->properties.find("active");
    Properties::iterator cursor_x = data->properties.find("cx");
    Properties::iterator cursor_y = data->properties.find("cy");
    if (active == data->properties.end() || cursor_x == data->properties.end() || cursor_y == data->properties.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const bool continuing = active->second.type == FVM_VALUE_OBJECT;
    FVM_Object *part = continuing ? active->second.object : 0;
    FVM_Object *commands = 0;
    if (!part)
    {
        r = fvm_object_create(c, &part);
        if (r != FVM_OK)
        {
            return r;
        }
        r = fvm_object_create(c, &commands);
        if (r != FVM_OK)
        {
            return r;
        }
        part->properties["commands"] = object(commands);
        if (data->properties.find("gradient") != data->properties.end())
        { /* [GC:] A completed path retains the immutable ramp chosen when it begins. */
            part->properties["gradient"] = data->properties["gradient"];
        }
        if (data->properties.find("bitmap") != data->properties.end())
        { /* [GC:] This path retains the live bitmap and copied matrix chosen when it begins. */
            part->properties["bitmap"] = data->properties["bitmap"];
        }
        if (data->properties.find("lineGradient") != data->properties.end())
        { /* [GC:] Keep this path's stroke ramp independent of later style changes. */
            part->properties["lineGradient"] = data->properties["lineGradient"];
        }
        /* [GC:] EN: Preserve the live bitmap stroke selected for this path.
         * RU: Сохранить живую bitmap-обводку, выбранную для пути. */
        if (data->properties.find("lineBitmap") != data->properties.end())
        {
            part->properties["lineBitmap"] = data->properties["lineBitmap"];
        }
        /* Optional selectors preserve legacy round graphs while retaining each new path's style. */
        const char *selectors[] = {"lineCap", "lineJoin", "lineMiterLimit", "lineScaleMode", "linePixelHinting"};
        for (unsigned i = 0; i < sizeof(selectors) / sizeof(selectors[0]); ++i)
        {
            Properties::iterator selected = data->properties.find(selectors[i]);
            if (selected != data->properties.end())
            {
                part->properties[selectors[i]] = selected->second;
            }
        }
        const char *style[] = {"fill", "rgb", "alpha", "stroke", "width", "lineRgb", "lineAlpha"};
        for (unsigned int i = 0; i < 7; ++i)
        {
            FVM_Value v;
            if (field(data, style[i], v) != FVM_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
            part->properties[style[i]] = v;
        }
        if (verb != FVM_PATH_MOVE)
        {
            FVM_Object *start = 0;
            r = fvm_object_create(c, &start);
            if (r != FVM_OK)
            {
                return r;
            }
            start->properties["verb"] = number(FVM_PATH_MOVE);
            start->properties["x0"] = cursor_x->second;
            start->properties["y0"] = cursor_y->second;
            commands->indexed[0] = object(start);
        }
    }
    else
    {
        r = private_object(part, "commands", commands);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (commands->indexed.size() >= FVM_MOVIECLIP_MAX_DRAW_COMMANDS ||
        paths->indexed.size() >= FVM_MOVIECLIP_MAX_DRAW_PATHS)
    {
        return FVM_OUT_OF_MEMORY;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *command = 0;
    r = fvm_object_create(c, &command);
    if (r != FVM_OK)
    {
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    command->properties.set("verb", number(verb));
    command->properties.set("x0", number(values[0]));
    command->properties.set("y0", number(values[1]));
    if (count >= 4)
    {
        command->properties.set("x1", number(values[2]));
        command->properties.set("y1", number(values[3]));
    }
    if (count == 6)
    {
        command->properties.set("x2", number(values[4]));
        command->properties.set("y2", number(values[5]));
    }
    // EN: Insert one slot after validation. The map leaves its old state on allocation failure.
    // RU: Вставить одну позицию после проверки. При ошибке выделения таблица сохраняет состояние.
    commands->indexed[(unsigned long)commands->indexed.size()] = object(command);
    FVM_PathCommand geometry = {};
    geometry.verb = static_cast<FVM_PathVerb>(verb);
    for (unsigned i = 0; i < count / 2; ++i)
    {
        geometry.x[i] = values[2 * i];
        geometry.y[i] = values[2 * i + 1];
    }
    if (!continuing)
    {
        paths->indexed[(unsigned long)paths->indexed.size()] = object(part);
        active->second = object(part);
        fvm_movieclip_path::Hull hull;
        if (verb != FVM_PATH_MOVE && cursor_x->second.type == FVM_VALUE_NUMBER && cursor_y->second.type == FVM_VALUE_NUMBER)
        {
            const FVM_PathCommand start = {FVM_PATH_MOVE, {cursor_x->second.number}, {cursor_y->second.number}};
            hull.add(start);
        }
        hull.add(geometry);
        fvm_movieclip_path::keep_hull(*commands, hull);
    }
    else
    {
        fvm_movieclip_path::extend_hull(*commands, geometry);
    }

    /* Computation / Вычисление и обновление состояния. */
    cursor_x->second = number(values[count - 2]);
    cursor_y->second = number(values[count - 1]);
    return FVM_OK;
}


/* EN: Coerce n boxed arguments a for clip o before appending verb. Publish
 * undefined in out only on success. Preserve lookup order across callbacks.
 * RU: Привести n аргументов a для клипа o до записи команды verb. При
 * успехе вернуть undefined в out. Сохранить порядок поиска при вызовах. */
FVM_Result drawing(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, int verb)
{
    unsigned int count = verb == FVM_PATH_CUBIC ? 6 : verb == FVM_PATH_QUADRATIC ? 4 : 2;
    if (n < count)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0, *paths = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(data, "paths", paths);
    if (r != FVM_OK)
    {
        return r;
    }
    double values[6] = {0, 0, 0, 0, 0, 0};
    for (unsigned int i = 0; i < count; ++i)
    {
        r = args(c, n, a, i, 0, values[i]);
        if (r != FVM_OK || std::fabs(values[i]) > FVM_MOVIECLIP_MAX_DRAW_COORDINATE)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    r = append_coordinates(c, data, paths, verb, values);
    if (r == FVM_OK)
    {
        fvm_value_undefined(out);
    }
    return r;
}


/* EN: Adapt n values a to move to on clip o and return the status and void result v.
 * RU: Передать n значений a на перемещение клипа o, вернуть статус и пустой результат v. */
FVM_Result move_to(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *v, void *)
{
    return drawing(c, o, n, a, v, FVM_PATH_MOVE);
}


/* EN: Adapt n values a to line to on clip o and return the status and void result v.
 * RU: Передать n значений a на прямую клипа o, вернуть статус и пустой результат v. */
FVM_Result line_to(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *v, void *)
{
    return drawing(c, o, n, a, v, FVM_PATH_LINE);
}


/* EN: Adapt n values a to curve to on clip o and return the status and void result v.
 * RU: Передать n значений a на квадратичную кривую клипа o, вернуть статус и пустой результат v. */
FVM_Result curve_to(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *v, void *)
{
    return drawing(c, o, n, a, v, FVM_PATH_QUADRATIC);
}


/* EN: Append two cubic controls and an endpoint to this clip's retained path.
 * RU: Добавить две кубические управляющие точки и конец в контур клипа. */
FVM_Result cubic_curve_to(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *v, void *)
{
    return drawing(c, o, n, a, v, FVM_PATH_CUBIC);
}


/* [GC:] EN: Clear paths and reset the current style and cursor in data.
 * RU: Очистить пути paths и сбросить стиль и курсор в data. */
void clear_drawing(FVM_Object *data, FVM_Object *paths)
{
    /* Computation / Вычисление и обновление состояния. */
    fvm_gc_clear_owned_table(paths->owner, paths->indexed);
    data->properties.set("active", object(0));
    data->properties.set("cx", number(0));
    data->properties.set("cy", number(0));
    data->properties.set("fill", number(0));
    data->properties.set("stroke", number(0));
    data->properties.set("width", number(0));
    data->properties["rgb"] = data->properties["lineRgb"] = number(0);
    data->properties["alpha"] = data->properties["lineAlpha"] = number(100);
    /* [GC:] Clearing graphics releases the active/current ramp after dropping all path edges. */
    data->properties.erase("gradient");
    /* [GC:] Clearing disables strokes and releases their current descriptor as well. */
    data->properties.erase("lineGradient");
    data->properties.erase("lineBitmap");
    data->properties.erase("lineCap");
    data->properties.erase("lineJoin");
    data->properties.erase("lineMiterLimit");
    data->properties.erase("lineScaleMode");
    data->properties.erase("linePixelHinting");
    /* [GC:] Release only the current bitmap style; completed paths retain their own source. */
    data->properties.erase("bitmap");
}


/* EN: Validate clip o and its paths before resetting. Ignore arguments and
 * publish undefined in out on success.
 * RU: Проверить клип o и пути до сброса. Игнорировать аргументы, при
 * успехе вернуть undefined в out. */
FVM_Result clear(FVM_Context *, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0, *paths = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(data, "paths", paths);
    if (r != FVM_OK)
    {
        return r;
    }

    clear_drawing(data, paths);
    fvm_value_undefined(out);
    return FVM_OK;
}
