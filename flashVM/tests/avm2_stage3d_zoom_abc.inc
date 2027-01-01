/* Copyright (c) 2027 bhgv
 * EN: Assemble zoom, limit and memory accessors in each guest SWF domain.
 * RU: Собрать методы доступа к масштабу, пределам и памяти в каждом домене SWF.
 */


/* EN: Closure slots also index the matching multinames in the pool.
 * RU: Номера замыканий совпадают с индексами имён в пуле. */
enum Method
{
    Basic = 1, /* Four arguments / Четыре аргумента. */
    Density,   /* Five arguments / Пять аргументов. */
    Browser,   /* Six arguments / Шесть аргументов. */
    Width,     /* Physical width / Физическая ширина. */
    Height,    /* Physical height / Физическая высота. */
    Scale,     /* Stage pixel ratio / Плотность пикселей. */
    Zoom,      /* Browser scale / Масштаб браузера. */
    Write,     /* Read-only rejection / Отказ записи. */
    Listener,  /* Trace event target zoom / Вывод масштаба цели. */
    Constant,  /* Event spelling / Имя события. */
    Own,       /* hasOwnProperty / Проверка свойства. */
    In,        /* Membership / Наличие. */
    EventOwn,  /* Static flag / Статическое свойство. */
    EventIn,   /* Static in / Наличие константы. */
    StageWrite, /* Read-only zoom / Запрет записи. */
    Memory,    /* Software GPU counter / Счётчик GPU. */
    MemoryWrite, /* Read-only counter / Запрет записи. */
    MaxWidth,     /* Width cap / Предел ширины. */
    MaxHeight,    /* Height cap / Предел высоты. */
    SetMaxWidth,  /* Change width cap / Смена предела ширины. */
    SetMaxHeight, /* Change height cap / Смена предела высоты. */
    End        /* Closure count / Число замыканий. */
};
const unsigned char Counts[] = {0,5,6,7,1,1,1,1,1,1,0,2,2,0,0,1,1,1,1,1,2,2}; /* Formal counts / Число параметров. */


/* EN: Author each method in the declaring SWF. No source SDK is needed.
 * RU: Сформировать методы в объявляющем SWF без внешнего SDK. */
Bytes film(unsigned char version)
{
    using namespace avm2_test;
    const char *names[] = {"configureBackBuffer","configureBackBuffer","configureBackBuffer",
        "backBufferWidth","backBufferHeight","contentsScaleFactor","browserZoomFactor",
        "backBufferWidth","trace","BROWSER_ZOOM_CHANGE","hasOwnProperty","in","owns","contains","setter","totalGPUMemory","totalGPUMemory",
        "maxBackBufferWidth","maxBackBufferHeight","maxBackBufferWidth","maxBackBufferHeight","target",
        "basic","density","browser","widthOf","heightOf","scaleOf","zoomOf",
        "tryWrite","listener","constant","own","member","eventOwn","eventMember","stageWrite","memory","tryMemory",
        "capX","capY","setCapX","setCapY","flash.events","Event"};
    const unsigned char klass = sizeof(names)/sizeof(*names);
    const unsigned char prefix[] = {16,0,46,0,0,0,0,klass+1};
    Bytes abc(prefix,prefix+sizeof(prefix));
    for (unsigned int i = 0; i < klass; ++i)
    {
        string(abc,names[i]);
    }
    const unsigned char ns[] = {3,0x16,0,0x16,klass-1,0,klass+1};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    for (unsigned char i = 1; i <= klass; ++i)
    {
        abc.push_back(7);
        abc.push_back(i == klass ? 2 : 1);
        abc.push_back(i);
    }
    abc.push_back(End);
    for (unsigned int i = 0; i < End; ++i)
    {
        abc.push_back(Counts[i]);
        abc.insert(abc.end(),Counts[i]+3,0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    Bytes init;
    init.push_back(0xd0);
    init.push_back(0x30);
    for (unsigned char i = 1; i < End; ++i)
    {
        const unsigned char trait[] = {static_cast<unsigned char>(End+i),0,i,0,0};
        abc.insert(abc.end(),trait,trait+sizeof(trait));
        const unsigned char closure[] = {0xd0,0x40,i,0x6d,i};
        init.insert(init.end(),closure,closure+sizeof(closure));
    }
    init.push_back(0x47);
    abc.push_back(End);
    body(abc,0,2,1,0,1,&init[0],init.size());
    for (unsigned char i = Basic; i <= Browser; ++i)
    {
        Bytes code;
        for (unsigned char j = 1; j <= Counts[i]; ++j)
        {
            code.push_back(0x62);
            code.push_back(j);
        }
        code.push_back(0x4f);
        code.push_back(i);
        code.push_back(Counts[i]-1);
        code.push_back(0x47);
        body(abc,i,Counts[i],Counts[i]+1,1,1,&code[0],code.size());
    }
    for (unsigned char i = Width; i <= Zoom; ++i)
    {
        const unsigned char read[] = {0xd1,0x66,i,0x48};
        body(abc,i,1,2,1,1,read,sizeof(read));
    }
    const unsigned char write[] = {0xd1,0x24,1,0x61,Width,0x47};
    const unsigned char listener[] = {0x5d,Listener,0xd1,0x66,End,0x66,Zoom,0x4f,Listener,1,0x47};
    const unsigned char constant[] = {0x60,klass,0x66,Constant,0x48};
    body(abc,Write,2,2,1,1,write,sizeof(write));
    body(abc,Listener,2,2,1,1,listener,sizeof(listener));
    body(abc,Constant,1,1,1,1,constant,sizeof(constant));
    const unsigned char own[] = {0xd1,0xd2,0x46,Own,1,0x48};
    const unsigned char in[] = {0xd2,0xd1,0xb4,0x48};
    const unsigned char event_own[] = {0x60,klass,0x2c,Constant,0x46,Own,1,0x48};
    const unsigned char event_in[] = {0x2c,Constant,0x60,klass,0xb4,0x48};
    const unsigned char stage_write[] = {0xd1,0x24,1,0x61,Zoom,0x47};
    body(abc,Own,2,3,1,1,own,sizeof(own));
    body(abc,In,2,3,1,1,in,sizeof(in));
    body(abc,EventOwn,2,1,1,1,event_own,sizeof(event_own));
    body(abc,EventIn,2,1,1,1,event_in,sizeof(event_in));
    body(abc,StageWrite,2,2,1,1,stage_write,sizeof(stage_write));
    const unsigned char memory[] = {0xd1,0x66,Memory,0x48};
    const unsigned char overwrite[] = {0xd1,0x24,1,0x61,MemoryWrite,0x47};
    body(abc,Memory,1,2,1,1,memory,sizeof(memory));
    body(abc,MemoryWrite,2,2,1,1,overwrite,sizeof(overwrite));
    for (unsigned char i = MaxWidth; i <= MaxHeight; ++i)
    {
        const unsigned char read[] = {0xd1,0x66,i,0x48};
        body(abc,i,1,2,1,1,read,sizeof(read));
    }
    for (unsigned char i = SetMaxWidth; i <= SetMaxHeight; ++i)
    {
        const unsigned char set[] = {0xd1,0xd2,0x61,i,0x47};
        body(abc,i,2,3,1,1,set,sizeof(set));
    }
    return movie(abc,0,false,version);
}
