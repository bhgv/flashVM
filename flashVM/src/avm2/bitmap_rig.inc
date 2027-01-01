/* Copyright (c) 2027 bhgv
 * [GC:] EN: Read plain joint rows, solve on private numbers and publish the mesh
 * only after the script result and every influenced point have passed validation.
 * RU: Прочитать обычные массивы суставов, решить задачу на частных числах и
 * обновить модель только после подготовки результата и проверки всех вершин.
 */
namespace
{


/* [GC:] EN: Pack three coordinates or nine matrix components. No native pointers escape.
 * RU: Упаковать три координаты или девять элементов матрицы без нативных указателей. */
FVM_Result rig_numbers(Script &script, const double *values, unsigned int count, FVM_Value &out)
{
    FVM_Value row[FVM_RIG_MATRIX];
    for (unsigned int i = 0; i < count; ++i)
    {
        if (!(std::fabs(values[i]) <= FVM_RIG_COMPONENT))
        {
            return FVM_NOT_FOUND;
        }
        fvm_value_number(row+i, values[i]);
    }
    return packed_array(script.context, script.work, count, row, out);
}


/* [GC:] EN: Return world pivots and at most two pairs of edited joint ID and rotation.
 * Keep intermediate arrays rooted across allocations. Only a complete answer may commit.
 * RU: Вернуть мировые центры и до двух пар из номера и поворота изменённой кости.
 * Удерживать массивы до завершения всех выделений памяти и смены позы. */
FVM_Result rig_publish(Script &script, FVM_Object &target, const fvm_rig::Joint *joints,
    unsigned long count, FVM_Value &out)
{
    fvm_detail::vector<SkinTransform> palette(count);
    fvm_detail::vector<FVM_Value> rows(count + FVM_RIG_CHANGES + 1U);
    FVM_ValueVectorRootScope roots(script.context, rows);
    size_t used = count;
    for (unsigned long i = 0; i < count; ++i)
    {
        const fvm_rig::Joint &j = joints[i];
        const fvm_rig::Matrix skin = fvm_rig::product(j.world,j.inverse);
        double *v = palette[i].v;
        std::copy(skin.m,skin.m+9,v);
        std::copy(j.bind.v,j.bind.v+3,v+9);
        std::copy(j.origin.v,j.origin.v+3,v+12);
        FVM_Result status = rig_numbers(script,j.origin.v,3,rows[i]);
        if (status == FVM_OK && j.edited)
        {
            fvm_value_number(&rows[used++],i);
            status = rig_numbers(script,j.local.m,FVM_RIG_MATRIX,rows[used++]);
        }
        if (status != FVM_OK)
        {
            return status == FVM_NOT_FOUND ? FVM_OK : status;
        }
    }
    FVM_Value &answer = rows[used];
    FVM_Result status = packed_array(script.context,script.work,used,rows.begin(),answer);
    if (status == FVM_OK)
    {
        FVM_Value accepted;
        fvm_value_boolean(&accepted,false);
        status = apply_pose(target,palette,script.work,accepted);
        if (status == FVM_OK && accepted.boolean)
        {
            out = answer;
        }
    }
    return status;
}
}


/* [GC:] EN/RU: Contract/Договор — bitmap.hpp. */
FVM_Result BitmapOperation::solve_rig(FVM_Object &target, const FVM_Value *values, size_t argc, FVM_Value &out)
{
    fvm_value_boolean(&out,false);
    Script &script = frame_.script_;
    const FVM_BitmapState *bitmap = fvm_bitmap_pixels(&target);
    if (!bitmap || bitmap->deferred || !bitmap->skin.bones)
    {
        return FVM_OK;
    }
    const unsigned long count = static_cast<unsigned long>(bitmap->skin.bones);
    const bool blend = argc == FVM_RIG_INPUTS + 2;
    if (argc != FVM_RIG_INPUTS)
    {
        if (!blend || !plain_array(script.context,values[3]) ||
            !(values[4].number >= 0 && values[4].number <= 1))
        {
            return FVM_OK;
        }
        unsigned long upper;
        const FVM_Result read = frame_.array_scan_length(values[3],upper);
        if (read != FVM_OK || upper != count)
        {
            return read;
        }
    }
    unsigned long size = 0;
    for (unsigned int i = 0; i < FVM_RIG_INPUTS; ++i)
    {
        if (!plain_array(script.context,values[i]))
        {
            return FVM_OK;
        }
        FVM_Result status = frame_.array_scan_length(values[i],size);
        if (status != FVM_OK || (i < 2 && size != count))
        {
            return status;
        }
    }
    if (size && size != FVM_RIG_GOAL)
    {
        return FVM_OK;
    }
    double goal[FVM_RIG_GOAL];
    for (unsigned long i = 0; i < size; ++i)
    {
        FVM_Value item;
        const FVM_Result status = frame_.array_scan_element(values[2],i,item);
        if (status != FVM_OK || item.type != FVM_VALUE_NUMBER || !(std::fabs(item.number) <= FVM_RIG_REACH))
        {
            return status == FVM_NOT_FOUND ? FVM_OK : status;
        }
        goal[i] = item.number;
    }
    FVM_Result status = script.work.step(count*FVM_RIG_JOINT_WORK);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_detail::vector<fvm_rig::Joint> joints(count);
    for (unsigned long i = 0; i < count; ++i)
    {
        FVM_Value rows[2];
        for (unsigned int k = 0; k < 2; ++k)
        {
            status = frame_.array_scan_element(values[k],i,rows[k]);
            if (status != FVM_OK || !plain_array(script.context,rows[k]))
            {
                return status == FVM_NOT_FOUND ? FVM_OK : status;
            }
        }
        const unsigned int keys[] = {1,3,4,5};
        FVM_Value fields[4];
        for (unsigned int k = 0; k < 4; ++k)
        {
            status = frame_.array_scan_element(rows[0],keys[k],fields[k]);
            if (status != FVM_OK || (k < 3 && (fields[k].type != FVM_VALUE_NUMBER ||
                !(std::fabs(fields[k].number) <= FVM_RIG_COMPONENT))))
            {
                return status == FVM_NOT_FOUND ? FVM_OK : status;
            }
        }
        const double parent = fields[0].number;
        if (i ? parent < 0 || parent >= i || std::floor(parent) != parent : parent != -1)
        {
            return FVM_OK;
        }
        fvm_rig::Joint &joint = joints[i];
        joint.parent = static_cast<int>(parent);
        joint.edited = false;
        const bool edited = fields[3].type != FVM_VALUE_NULL;
        double *destinations[] = {joint.bind.v,joint.inverse.m,joint.offset.v,joint.local.m};
        const unsigned int slots[] = {2,6,0,edited ? 5U : 1U};
        for (unsigned int k = 0; k < 4; ++k)
        {
            const unsigned int n = k % 2 ? FVM_RIG_MATRIX : 3U;
            unsigned long length;
            status = model_row(rows[k < 2 || (edited && k == 3) ? 0 : 1],slots[k],destinations[k],n,length);
            if (status != FVM_OK || length != n)
            {
                return status;
            }
            for (unsigned int t = 0; t < n; ++t)
            {
                if (std::fabs(destinations[k][t]) > (n == 3 ? FVM_RIG_COMPONENT : FVM_RIG_ROTATION))
                {
                    return FVM_OK;
                }
            }
        }
        if (blend)
        {
            FVM_Value next;
            status = frame_.array_scan_element(values[3],i,next);
            if (status != FVM_OK || !plain_array(script.context,next))
            {
                return status == FVM_NOT_FOUND ? FVM_OK : status;
            }
            const double u = values[4].number;
            unsigned long length;
            double offset[3];
            status = model_row(next,0,offset,3,length);
            if (status != FVM_OK || length != 3)
            {
                return status;
            }
            for (unsigned int k = 0; k < 3; ++k)
            {
                if (std::fabs(offset[k]) > FVM_RIG_COMPONENT)
                {
                    return FVM_OK;
                }
                joint.offset.v[k] += u*(offset[k]-joint.offset.v[k]);
            }
            if (!edited)
            {
                double a[4];
                double b[4];
                status = model_row(rows[1],2,a,4,length);
                if (status != FVM_OK || length != 4)
                {
                    return status;
                }
                status = model_row(next,2,b,4,length);
                if (status != FVM_OK || length != 4 || !fvm_rig::interpolate(joint.local,a,b,u))
                {
                    return status;
                }
            }
        }
        fvm_rig::rotate(joint,fields[1].number,fields[2].number);
    }
    fvm_rig::forward(joints.begin(),count,0);
    if (size)
    {
        const fvm_rig::Point point = {{goal[2],goal[3],goal[4]}};
        if (goal[0] < 2 || goal[0] >= count || goal[0] != std::floor(goal[0]) ||
            (goal[1] != 1 && goal[1] != 2) || fvm_rig::dot(point,point) > FVM_RIG_REACH*FVM_RIG_REACH ||
            !fvm_rig::reach(joints.begin(),count,static_cast<size_t>(goal[0]),point,goal[1] == 2))
        {
            return FVM_OK;
        }
    }
    return rig_publish(script,target,joints.begin(),count,out);
}
