/* Copyright (c) 2026 bhgv
 * EN: Guest-side ATF data, negative cases and indexed AGAL draw sequence.
 * RU: Данные ATF, отрицательные проверки и индексированная отрисовка AGAL в госте.
 */


enum Local
{
    Event = 1,      /* context3DCreate event / Событие context3DCreate. */
    Context,        /* Live Context3D / Действующий Context3D. */
    Texture,        /* 2D texture / Плоская текстура. */
    Cube,           /* Cube texture / Кубическая текстура. */
    Dxt2d,          /* Legacy BC1 / Старый формат BC1. */
    DxtCube,        /* Six BC1 faces / Шесть граней BC1. */
    Later,          /* ATF v2 / ATF версии 2. */
    Rejected,       /* Caught ArgumentErrors / Перехваченные ошибки. */
    Vertices,       /* Vertex buffer / Буфер вершин. */
    Indices,        /* Index buffer / Буфер индексов. */
    Elements,       /* Typed vector / Типизированный вектор. */
    Program,        /* AGAL program / Программа AGAL. */
    Vertex,         /* Vertex stage / Вершинная стадия. */
    Fragment,       /* Texture sampler / Выборка текстуры. */
    Etc,            /* ETC1 sample / Образец ETC1. */
    Pv2d,           /* PVRTC texture / Текстура PVRTC. */
    PvCube          /* Six PVRTC faces / Шесть граней PVRTC. */
};


/* EN: Emit a guest ByteArray in slot, writing every octet of source
 * before setting an independent cursor. No host texture API is involved.
 * RU: В госте записать в ByteArray в slot каждый байт source, затем
 * установить независимую позицию. API текстур хоста здесь не участвует. */
void bytes(Code &c, Local slot, const Bytes &source)
{
    c.op(GetLex, c.key("ByteArray")).op(Construct, 0).save(slot);
    c.load(slot).text("littleEndian").op(SetProperty, c.key("endian"));
    for (size_t i = 0; i < source.size(); ++i)
    {
        c.load(slot).number(source[i]).call("writeByte", 1);
    }
    if (slot != Vertex && slot != Fragment)
    {
        c.load(slot).number(1).op(SetProperty, c.key("position"));
    }
}


/* EN: Construct one prefixed 1x1 mip per face, putting a raw block in
 * exactly one of the three counted ATF ranges at absolute offset 2.
 * RU: Сформировать один уровень 1x1 на грань и заполнить ровно одну
 * из трёх областей ATF. Начало данных ATF находится по смещению 2. */
void image(Code &c, Local slot)
{
    const bool pv = slot == Pv2d || slot == PvCube;
    const unsigned int faces = slot == DxtCube || slot == PvCube ? 6 : 1;
    const unsigned int block = pv ? 32 : 8;
    const unsigned int channel = pv ? 1 : slot == Etc ? 2 : 0;
    const unsigned char prefix[] = {99, 98, 'A', 'T', 'F', 0, 0};
    Bytes payload(prefix, prefix + sizeof(prefix));
    if (slot == Later)
    {
        payload.push_back(0);
        payload.push_back(255);
        payload.push_back(2);
        payload.insert(payload.end(), 3, 0);
    }
    const unsigned int width = slot == Later ? 4 : 3;
    payload.push_back(static_cast<unsigned char>(4 + faces * (block + 3 * width)));
    payload.push_back(faces == 6 ? 131 : 3);
    payload.insert(payload.end(), 2, 0);
    payload.push_back(1);
    for (unsigned int face = 0; face < faces; ++face)
    {
        for (unsigned int range = 0; range < 3; ++range)
        {
            payload.insert(payload.end(), width - 1, 0);
            payload.push_back(static_cast<unsigned char>(range == channel ? block : 0));
            if (range == channel)
            {
                if (pv)
                {
                    /* Blue endpoints and zero modulation / Синие концы и нулевая модуляция. */
                    for (int word = 0; word < 4; ++word)
                    {
                        payload.insert(payload.end(), 4, 0);
                        payload.push_back(30);
                        payload.push_back(128);
                        payload.push_back(31);
                        payload.push_back(128);
                    }
                }
                else
                {
                    payload.push_back(slot == Etc || slot == Later ? 0 : 224);
                    payload.push_back(slot == Etc ? 255 : slot == Later ? 248 : 7);
                    payload.insert(payload.end(), 6, 0);
                }
            }
        }
    }
    bytes(c, slot, payload);
}


/* EN: Call the texture upload at offset. Omit the optional async argument
 * for two-argument calls, otherwise supply the requested boolean.
 * RU: Вызвать загрузку по offset. Опустить третий аргумент при отрицательном
 * async, иначе передать требуемое логическое значение. */
void upload(Code &c, Local texture, Local data, int offset = 2, int async = -1)
{
    c.load(texture).load(data).number(offset);
    if (async >= 0)
    {
        c.op(async ? PushTrue : PushFalse);
    }
    c.call("uploadCompressedTextureFromByteArray", async < 0 ? 2 : 3);
}


/* EN: Reject the same five invalid operations and one later container as
 * Stage3DAtfMovie.as. A failure to throw changes the observed count.
 * RU: Проверить те же пять недопустимых действий и более поздний контейнер,
 * что в Stage3DAtfMovie.as. Пропущенная ошибка изменяет итоговый счётчик. */
void invalid_images(Code &c)
{
    c.number(0).save(Rejected);
    size_t start = c.ops.size();
    upload(c, Texture, Dxt2d, 0, 1);
    c.reject(start, Rejected);
    start = c.ops.size();
    upload(c, Texture, Dxt2d, 0);
    c.reject(start, Rejected);
    start = c.ops.size();
    upload(c, Texture, DxtCube);
    c.reject(start, Rejected);
    start = c.ops.size();
    c.load(Texture).load(Dxt2d).number(2).call("uploadFromByteArray", 2);
    c.reject(start, Rejected);
    start = c.ops.size();
    c.load(Context).load(Texture).call("setRenderToTexture", 1);
    c.reject(start, Rejected);
    image(c, Later);
    start = c.ops.size();
    upload(c, Texture, Later);
    c.reject(start, Rejected);
}


/* EN: Build a full-screen quad and two triangles using typed guest vectors.
 * RU: Сформировать прямоугольник и два треугольника через векторы гостя. */
void geometry(Code &c)
{
    c.load(Context).number(4).number(6).call("createVertexBuffer", 2, true).save(Vertices);
    c.op(GetLex, c.key("Vector")).op(GetLex, c.key("Number")).op(ApplyType, 1).op(Construct, 0).save(Elements);
    const int xy[4][2] = {{-1, 1}, {1, 1}, {1, -1}, {-1, -1}};
    c.load(Elements);
    for (size_t i = 0; i < 4; ++i)
    {
        c.number(xy[i][0]).number(xy[i][1]).number(1).number(2).op(Divide).number(1);
        c.number(xy[i][0] > 0 ? 1 : 0).number(xy[i][1] < 0 ? 1 : 0);
    }
    c.call("push", 24);
    c.load(Vertices).load(Elements).number(0).number(4).call("uploadFromVector", 3);
    c.load(Context).number(0).load(Vertices).number(0).text("float4").call("setVertexBufferAt", 4);
    c.load(Context).number(1).load(Vertices).number(4).text("float2").call("setVertexBufferAt", 4);
    c.load(Context).number(6).call("createIndexBuffer", 1, true).save(Indices);
    c.op(GetLex, c.key("Vector")).op(GetLex, c.key("uint")).op(ApplyType, 1).op(Construct, 0).save(Elements);
    c.load(Elements).number(0).number(1).number(2).number(0).number(2).number(3).call("push", 6);
    c.load(Indices).load(Elements).number(0).number(6).call("uploadFromVector", 3);
}


/* EN: Emit an AGAL v1 shader. Move va0 to op and va1.xy to v0.xy in the
 * vertex stage. In the fragment stage sample fs0 with the supplied encoding.
 * RU: Собрать AGAL v1. В вершинах перенести va0 в op и va1.xy в v0.xy.
 * Во фрагменте выбрать текстуру fs0 с указанной кодировкой. */
void shader(Code &c, Local slot, unsigned char encoding)
{
    const bool fragment = slot == Fragment;
    Bytes agal;
    agal.push_back(160);
    agal.push_back(1);
    agal.insert(agal.end(), 3, 0);
    agal.push_back(161);
    agal.push_back(fragment ? 1 : 0);
    for (unsigned int i = 0; i < (fragment ? 1U : 2U); ++i)
    {
        const size_t start = agal.size();
        agal.insert(agal.end(), 24, 0);
        agal[start] = fragment ? 40 : 0;             /* TEX or MOV / TEX или MOV. */
        agal[start + 6] = i ? 3 : 15;               /* xy or xyzw / Маска xy или xyzw. */
        agal[start + 7] = i ? 4 : 3;                /* Varying or output / Интерполянт или выход. */
        agal[start + 8] = static_cast<unsigned char>(i);
        agal[start + 11] = 228;                     /* xyzw source order / Порядок xyzw. */
        if (fragment)
        {
            agal[start + 12] = 4;
            agal[start + 20] = 5;
            agal[start + 21] = encoding;
        }
    }
    bytes(c, slot, agal);
}


/* EN: Submit one indexed frame to the guest Context3D.
 * RU: Передать один индексированный кадр гостевому Context3D. */
void present(Code &c)
{
    c.load(Context).load(Indices).call("drawTriangles", 1);
    c.load(Context).call("present", 0);
}


/* EN: Count the bad sampler separately before drawing with the correct DXT1 mode.
 * RU: Учесть неверный режим выборки отдельно до рисования с правильным режимом DXT1. */
void first_draw(Code &c)
{
    geometry(c);
    c.load(Context).call("createProgram", 0, true).save(Program);
    shader(c, Vertex, 0);
    shader(c, Fragment, 0);
    c.load(Program).load(Vertex).load(Fragment).call("upload", 2);
    c.load(Context).load(Program).call("setProgram", 1);
    c.load(Context).number(0).load(Texture).call("setTextureAt", 2);
    c.load(Context).number(0).number(0).number(1).number(1).call("clear", 4);
    const size_t start = c.ops.size();
    c.load(Context).load(Indices).call("drawTriangles", 1);
    c.reject(start, Rejected);
    shader(c, Fragment, 1);
    c.load(Program).load(Vertex).load(Fragment).call("upload", 2);
    present(c);
}


/* EN: On context creation perform all uploads and report actual cursor
 * positions, byte order and rejection count from the guest.
 * RU: По событию создания контекста выполнить загрузки и вывести реальные
 * позиции, порядок байтов и число отказов из гостевого кода. */
void ready(Code &c)
{
    c.load(Event).get("currentTarget").get("context3D").save(Context);
    c.load(Context).number(2).number(2).number(0).op(PushFalse).call("configureBackBuffer", 4);
    c.load(Context).number(1).number(1).text("compressed").op(PushFalse);
    c.call("createTexture", 4, true).save(Texture);
    c.load(Context).number(1).text("compressed").op(PushFalse);
    c.call("createCubeTexture", 3, true).save(Cube);
    image(c, Dxt2d);
    image(c, DxtCube);
    upload(c, Texture, Dxt2d);
    upload(c, Cube, DxtCube, 2, 0);
    invalid_images(c);
    first_draw(c);
    image(c, Etc);
    upload(c, Texture, Etc);
    present(c);
    c.trace_line("atf").load(Rejected).load(Dxt2d).get("position").load(DxtCube).get("position");
    c.load(Dxt2d).get("endian").text("littleEndian").op(Equals).call("trace", 5);
    c.trace_line("etc").load(Etc).get("position");
    c.load(Etc).get("endian").text("littleEndian").op(Equals).call("trace", 3);
    image(c, Pv2d);
    image(c, PvCube);
    upload(c, Texture, Pv2d);
    upload(c, Cube, PvCube);
    present(c);
    c.trace_line("pvrtc").load(Pv2d).get("position").load(PvCube).get("position");
    c.load(Pv2d).get("endian").text("littleEndian").op(Equals).call("trace", 4);
    c.load(Cube).call("dispose", 0);
    c.load(Texture).call("dispose", 0);
    c.op(ReturnVoid);
}
