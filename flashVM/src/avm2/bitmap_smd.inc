/* Copyright (c) 2027 bhgv
 * EN: Decode the SMD triangle section directly into the retained skin, without
 * allocating guest objects per vertex. The owner thread publishes atomically.
 * RU: Разобрать секцию треугольников SMD прямо в сетку без объектов AS на
 * каждую вершину. Поток владельца публикует только полный снимок.
 */

namespace
{


/* EN: Decode one numeric vertex line into a private point. The bone count
 * bounds every index; accept explicit pairs and the implicit base weight.
 * RU: Разобрать строку вершины во временную точку. Проверить номера костей,
 * явные веса и неявный остаток базовой кости. */
bool smd_point(const std::string &line, size_t bones, FvmSkinPoint &point)
{
    std::istringstream input(line);
    input.imbue(std::locale::classic());
    double fields[18];
    size_t n = 0;
    while (true)
    {
        input >> std::ws;
        if (input.eof())
        {
            break;
        }
        if (n == 18 || !(input >> fields[n]) || !(std::fabs(fields[n]) <= 1e6))
        {
            return false;
        }
        ++n;
        if (!input.eof())
        {
            const int next = input.peek();
            if (next != ' ' && next != '\t' && next != '\r' && next != std::char_traits<char>::eof())
            {
                return false;
            }
        }
    }
    if (n < 9 || fields[0] < 0 || fields[0] >= bones || std::floor(fields[0]) != fields[0])
    {
        return false;
    }
    point.rest[0] = fields[1];
    point.rest[1] = fields[3];
    point.rest[2] = -fields[2];
    point.length = 0;
    double sum = 0;
    if (n != 9)
    {
        const double count = fields[9];
        if (count < 0 || count > 4 || std::floor(count) != count || n != 10+2*count)
        {
            return false;
        }
        for (size_t i = 10; i < n; i += 2)
        {
            const double id = fields[i], weight = fields[i+1];
            if (id < 0 || id >= bones || std::floor(id) != id || weight < 0 || weight > 1)
            {
                return false;
            }
            point.links[point.length++] = id;
            point.links[point.length++] = weight;
            sum += weight;
        }
    }
    if (sum > FVM_SKIN_MAX_SUM)
    {
        return false;
    }
    if (sum < 1)
    {
        point.links[point.length++] = fields[0];
        point.links[point.length++] = 1-sum;
    }
    return true;
}


/* EN: Match the script viewer's named and decimal RGB materials. Unknown
 * names retain the default color; no texture file is opened here.
 * RU: Цвета именованных и десятичных RGB-материалов как в AS. Неизвестное
 * имя получает общий цвет; файлы текстур здесь не открываются. */
unsigned long smd_color(const std::string &name)
{
    if (name.compare(0,4,"rgb_") == 0)
    {
        std::istringstream input(name.substr(4));
        input.imbue(std::locale::classic());
        double rgb;
        if (input >> rgb && input.eof() && rgb >= 0 && rgb <= 16777215 && std::floor(rgb) == rgb)
        {
            return static_cast<unsigned long>(rgb);
        }
    }
    static const char *names[] = {"ink","ocean","coral","gold","sand","skin","hair","cloth","pants","boot","eye","ivory"};
    static const unsigned long colors[] = {0x426184,0x28bfc4,0xff694e,0xffc857,0xffdcaa,0xe6ac8b,
        0x503044,0x347f89,0x293b59,0x394252,0x24304b,0xf3faff};
    for (size_t i = 0; i < sizeof(colors)/sizeof(colors[0]); ++i)
    {
        if (name == names[i])
        {
            return colors[i];
        }
    }
    return 0x55c6cb;
}


/* EN: Parse counted UTF-8 bytes after the triangles marker. Accept blank
 * lines, CRLF and hash comments. Reject incomplete triangles and trailing
 * records; charge the shared work budget, returning cancellation as an error.
 * RU: Разобрать байты после triangles, включая CRLF, пустые строки и
 * комментарии. Отвергнуть неполные треугольники и лишние записи; учитывать
 * общий бюджет работы и возвращать ошибку при отмене. */
FVM_Result smd_triangles(const char *text, size_t length, FVM_ExecutionWorkScope &work, FvmBitmapSkin &skin)
{
    unsigned int corner = 0;
    SmdPointIndex index(length);
    FvmSkinFace face = {};
    bool ended = false;
    for (size_t at = 0; at < length;)
    {
        size_t end = at;
        while (end < length && text[end] != '\n')
        {
            ++end;
            if ((end-at)%4096 == 0)
            {
                const FVM_Result status = work.step(256);
                if (status != FVM_OK)
                {
                    return status;
                }
            }
        }
        const FVM_Result status = work.step(1+(end-at)%4096/16);
        if (status != FVM_OK)
        {
            return status;
        }
        size_t last = at;
        while (last < end && text[last] != '#')
        {
            if (!text[last])
            {
                return FVM_INVALID_ARGUMENT;
            }
            ++last;
        }
        while (at < last && (text[at] == ' ' || text[at] == '\t' || text[at] == '\r'))
        {
            ++at;
        }
        while (last > at && (text[last-1] == ' ' || text[last-1] == '\t' || text[last-1] == '\r'))
        {
            --last;
        }
        if (last > at)
        {
            const std::string row(text+at,last-at);
            if (ended)
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (!corner)
            {
                if (row == "end")
                {
                    ended = true;
                }
                else
                {
                    if (row.find_first_of(" \t\r") != std::string::npos ||
                        skin.faces.size() >= FVM_PREVIEW_FACES ||
                        skin.points.size() > static_cast<size_t>(-1)/sizeof(FvmSkinPoint)-3)
                    {
                        return FVM_INVALID_ARGUMENT;
                    }
                    face.rgb = smd_color(row);
                    corner = 1;
                }
            }
            else
            {
                FvmSkinPoint p = {};
                if (!smd_point(row,skin.bones,p))
                {
                    return FVM_INVALID_ARGUMENT;
                }
                face.indices[corner-1] = index.add(skin,p);
                if (++corner == 4)
                {
                    skin.faces.push_back(face);
                    corner = 0;
                }
            }
        }
        at = end < length ? end+1 : end;
    }
    return ended && !skin.faces.empty() ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Compute the source AABB center and enclosing radius; normalize the
 * private rest points and generate the initial expanded render corners.
 * RU: Найти центр исходного AABB и радиус; нормировать частные вершины
 * и подготовить начальные углы для отрисовки. */
bool normalize_skin(FvmBitmapSkin &skin, double *fit, fvm_detail::vector<FvmPreviewVertex> &vertices)
{
    double low[3] = {1e6,1e6,1e6}, high[3] = {-1e6,-1e6,-1e6};
    for (size_t i = 0; i < skin.points.size(); ++i)
    {
        for (size_t j = 0; j < 3; ++j)
        {
            low[j] = std::min(low[j],skin.points[i].rest[j]);
            high[j] = std::max(high[j],skin.points[i].rest[j]);
        }
    }
    for (size_t j = 0; j < 3; ++j)
    {
        fit[j] = (low[j]+high[j])*0.5;
    }
    fit[3] = 0;
    for (size_t i = 0; i < skin.points.size(); ++i)
    {
        double *p = skin.points[i].rest;
        for (size_t j = 0; j < 3; ++j)
        {
            p[j] -= fit[j];
        }
        fit[3] = std::max(fit[3],std::sqrt(p[0]*p[0]+p[1]*p[1]+p[2]*p[2]));
    }
    if (!(fit[3] > 0) || skin.faces.size() > static_cast<size_t>(-1)/(3*sizeof(FvmPreviewVertex)))
    {
        return false;
    }
    for (size_t i = 0; i < skin.points.size(); ++i)
    {
        for (size_t j = 0; j < 3; ++j)
        {
            skin.points[i].rest[j] /= fit[3];
        }
    }
    vertices.resize(skin.faces.size()*3);
    const size_t ids[3] = {0,1,2};
    for (size_t i = 0; i < skin.faces.size(); ++i)
    {
        FvmPreviewPoint points[3];
        for (size_t j = 0; j < 3; ++j)
        {
            const FvmSkinPoint &p = skin.points[skin.faces[i].indices[j]];
            double sum = 0;
            for (size_t k = 1; k < p.length; k += 2)
            {
                sum += p.links[k];
            }
            for (size_t k = 0; k < 3; ++k)
            {
                points[j].values[k] = p.rest[k]*sum;
            }
        }
        fvm_preview_face(points,ids,skin.faces[i].rgb,vertices.begin()+i*3);
    }
    fit[4] = static_cast<double>(skin.faces.size());
    return true;
}
}


/* [GC:] EN/RU: Contract/Договор — bitmap.hpp. */
FVM_Result BitmapOperation::set_smd(FVM_Object &target, const FVM_Value *values, double offset, FVM_Value &out)
{
    fvm_value_boolean(&out,false);
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(&target);
    if (!bitmap || bitmap->disposed || bitmap->deferred || values[0].type != FVM_VALUE_STRING ||
        !(values[1].number >= 1 && values[1].number <= FVM_SKIN_BONES &&
          std::floor(values[1].number) == values[1].number))
    {
        return FVM_OK;
    }
    Script &script = frame_.script_;
    FvmBitmapSkin skin;
    skin.bones = static_cast<size_t>(values[1].number);
    const size_t size = fvm_value_string_size(values);
    if (!(offset >= 0 && offset < static_cast<double>(size) && offset == std::floor(offset)))
    {
        return FVM_OK;
    }
    /* EN: Skip only the header, rejecting a boundary inside a surrogate pair.
     * RU: Пропустить заголовок, отклонить границу внутри суррогатной пары. */
    const size_t units = static_cast<size_t>(offset);
    size_t start = 0;
    for (size_t i = 0; i < units; ++i)
    {
        unsigned long code = 0;
        if (start >= size || fvm_string_read(values[0].string, size, start, code) != FVM_OK)
        {
            return FVM_OK;
        }
        if (code >= FVM_UTF16_SUPPLEMENTARY_OFFSET && ++i == units)
        {
            return FVM_OK;
        }
    }
    FVM_Result status = script.work.step(start);
    if (status == FVM_OK)
    {
        status = smd_triangles(values[0].string + start, size - start, script.work, skin);
    }
    if (status != FVM_OK)
    {
        return status == FVM_INVALID_ARGUMENT ? FVM_OK : status;
    }
    FVM_Value row[FVM_SKIN_FIT];
    return publish_skin(*target.owner, *bitmap, skin, script.work, row, FVM_SKIN_FIT, out);
}


/* [GC:] EN/RU: Contract/Договор — bitmap_skin_import.hpp. */
FVM_Result publish_skin(FVM_Context &owner, FVM_BitmapState &bitmap, FvmBitmapSkin &skin,
    FVM_ExecutionWorkScope &work, FVM_Value *row, size_t count, FVM_Value &out)
{
    FVM_Result status = work.step(4*skin.points.size()+5*skin.faces.size());
    if (status != FVM_OK)
    {
        return status;
    }
    double fit[FVM_SKIN_FIT];
    fvm_detail::vector<FvmPreviewVertex> vertices;
    if (!normalize_skin(skin,fit,vertices))
    {
        return FVM_OK;
    }
    skin_batches(skin,skin.points.size());
    for (size_t i = 0; i < 5; ++i)
    {
        fvm_value_number(row+i,fit[i]);
    }
    status = packed_array(&owner,work,count,row,out);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_detail::vector<uint32_t> corners, first;
    /* EN: Point IDs are assigned on first use, in face order. Reuse the
     * existing projected-point map when at least a quarter of corners repeat.
     * RU: Номера точек следуют порядку обхода граней. Применить штатную
     * карту проекций при повторении не менее четверти углов. */
    if (skin.points.size()*4U <= vertices.size()*3U)
    {
        corners.resize(vertices.size());
        for (size_t i = 0; i < corners.size(); ++i)
        {
            const size_t id = skin.faces[i/3].indices[i%3];
            corners[i] = static_cast<uint32_t>(id);
            if (id == first.size())
            {
                first.push_back(static_cast<uint32_t>(i));
            }
        }
    }
    skin.revision = owner.stage3d_host.next_preview_revision();
    fvm_preview_commit_model(owner,bitmap,vertices,corners,first);
    bitmap.skin.swap(skin);
    return FVM_OK;
}
