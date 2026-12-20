/* Copyright (c) 2026 bhgv
 * EN: Batch copied desktop stroke segments. The VM heap stays with its owner.
 * RU: Группировать копии отрезков. Куча VM остаётся у своего владельца.
 */
#ifdef FVM_STYXRPC_ASYNC_RASTER


/* EN: Drop native coverage and queued samples when their backing tile changes.
 * RU: Снять покрытие и очередь отсчётов при замене нижележащей плитки. */
static void reset_ink(FVM_PairedView *view)
{
    fvm_movie_raster_ink_destroy(view->ink.raster);
    memset(&view->ink, 0, sizeof(view->ink));
}


/* EN: Copy stroke ID, style and endpoints from the optional bounds payload.
 * Return false for absent or unsupported values so the vector path can recover.
 * RU: Скопировать ID, стиль и концы из необязательных данных области.
 * При отсутствии или неподдерживаемых значениях вернуть false для общего пути. */
static int ink_values(FVM_Context *context, FVM_Object *rect, FVM_Object *sweep, double values[7])
{
    static const double minimum[] = {1, 0, 0.25, -65536, -65536, -65536, -65536};
    static const double maximum[] = {4294967295.0, 16777215, 128, 65536, 65536, 65536, 65536};
    FVM_Value list;
    unsigned i;
    char name[2] = {'0', '\0'};
    if (!sweep)
    {
        if (!rect || fvm_object_get(context, rect, "sweep", &list) != FVM_OK || list.type != FVM_VALUE_OBJECT)
        {
            return 0;
        }
        sweep = list.object;
    }
    for (i = 0; i < 7; ++i)
    {
        FVM_Value value;
        if (fvm_object_get(context, sweep, name, &value) != FVM_OK || value.type != FVM_VALUE_NUMBER ||
            !(value.number >= minimum[i] && value.number <= maximum[i]))
        {
            return 0;
        }
        values[i] = value.number;
        ++name[0];
    }
    return values[0] == (unsigned long)values[0] && values[1] == (unsigned long)values[1];
}


/* EN: Append a bounded stamp only when every unpublished change to this
 * pane belongs to the same growing stroke. Preserve generic rectangle damage
 * for any fallback. x/y are surface pixels for the current gesture.
 * RU: Добавить ограниченный отрезок, если все непоказанные изменения панели
 * относятся к этому мазку. Сохранить общую область на случай перерисовки.
 * x/y в пикселях растра текущего жеста. */
static void queue_ink(FVM_PairedView *view, FVM_Context *context, unsigned key,
    unsigned long serial, FVM_Object *rect, FVM_Object *sweep)
{
    PairedInk *ink = &view->ink;
    double values[7];
    unsigned i;
    double width, height, area;
    unsigned long stroke;
    if (view->camera_revision || view->camera_failed || !ink_values(context, rect, sweep, values))
    {
        if (ink->key == key)
        {
            reset_ink(view);
        }
        return;
    }
    stroke = (unsigned long)values[0];
    for (i = 0; i < view->damage_count; ++i)
    {
        if (view->damage[i].key == key && !view->damage[i].bounded)
        {
            reset_ink(view);
            return;
        }
    }
    if (stroke == serial)
    {
        int pending = ink->count != 0;
        reset_ink(view);
        if (pending)
        {
            return;
        }
        ink->key = key;
        ink->stroke = stroke;
        ink->rgb = (unsigned long)values[1];
        ink->radius = values[2];
    }
    if (ink->key != key || ink->stroke != stroke)
    {
        return;
    }
    width = values[3] - values[5];
    height = values[4] - values[6];
    area = ((width < 0 ? -width : width) + 2 * ink->radius + 2) *
        ((height < 0 ? -height : height) + 2 * ink->radius + 2);
    if (ink->rgb != (unsigned long)values[1] || ink->radius != values[2] ||
        ink->count == PAIRED_INK_BATCH || ink->area + area > 24000)
    {
        reset_ink(view);
        return;
    }
    ink->segments[ink->count].x0 = values[3];
    ink->segments[ink->count].y0 = values[4];
    ink->segments[ink->count].x1 = values[5];
    ink->segments[ink->count].y1 = values[6];
    ++ink->count;
    ink->area += area;
    ink->serial = serial;
}
#endif
