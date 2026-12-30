/* Copyright (c) 2026 bhgv
 * EN: Assemble an original SWF13 document and its context3DCreate listener
 * from named operations when no external ASC artifact was supplied.
 * RU: Собрать собственный SWF13 и слушатель context3DCreate из именованных
 * операций при запуске без внешнего файла ASC.
 */
namespace atf_guest
{
using namespace fvm_avm2;


/* EN: Assemble one method in a shared string/QName pool. The exception ranges
 * below count only actual ArgumentError catches in guest execution.
 * RU: Собрать один метод в общем пуле строк и QName. Диапазоны исключений
 * ниже учитывают только настоящие перехваты ArgumentError в гостевом коде. */
struct Code
{
    std::vector<std::string> &pool; /* Shared UTF-8 literals / Общие литералы UTF-8. */
    Bytes ops;                     /* Current method body / Тело текущего метода. */
    Bytes exceptions;              /* Typed handlers / Типизированные обработчики. */
    unsigned int catches;          /* Protected ranges / Защищённые диапазоны. */


    /* EN: Share names with other methods in this file. RU: Разделить имена между методами. */
    explicit Code(std::vector<std::string> &names) : pool(names), catches(0)
    {
    }


    /* EN: Return a nonzero index for text, adding it once. RU: Получить или добавить индекс строки. */
    unsigned int key(const char *text)
    {
        for (size_t i = 0; i < pool.size(); ++i)
        {
            if (pool[i] == text)
            {
                return static_cast<unsigned int>(i + 1);
            }
        }
        pool.push_back(text);
        return static_cast<unsigned int>(pool.size());
    }


    /* EN: Emit an opcode with optional unsigned operand. RU: Записать код с необязательным операндом. */
    Code &op(Opcode id, int operand = -1)
    {
        ops.push_back(static_cast<unsigned char>(id));
        if (operand >= 0)
        {
            u30(ops, operand);
        }
        return *this;
    }


    /* EN: Push a named local slot. RU: Положить локальную переменную на стек. */
    Code &load(int slot)
    {
        return op(GetLocal, slot);
    }


    /* EN: Store the result in slot. RU: Поместить результат в переменную slot. */
    Code &save(int slot)
    {
        return op(SetLocal, slot);
    }


    /* EN: Push a signed 16-bit guest constant. RU: Поместить на стек 16-битное число. */
    Code &number(int n)
    {
        return op(PushShort, n & 65535);
    }


    /* EN: Push text as a guest string. RU: Положить строку text на стек гостя. */
    Code &text(const char *s)
    {
        return op(PushString, key(s));
    }


    /* EN: Read the named property from the receiver. RU: Прочитать свойство объекта по имени. */
    Code &get(const char *name)
    {
        return op(GetProperty, key(name));
    }


    /* EN: Invoke name with count arguments and optionally keep its result.
     * RU: Вызвать name с count аргументами и при необходимости сохранить результат. */
    Code &call(const char *name, int count, bool keep = false)
    {
        op(keep ? CallProperty : CallPropVoid, key(name));
        u30(ops, count);
        return *this;
    }


    /* EN: Resolve trace and its first literal. RU: Найти trace и задать начальный литерал. */
    Code &trace_line(const char *title)
    {
        return op(FindPropStrict, key("trace")).text(title);
    }


    /* EN: Catch ArgumentError from start to here. Increment the counter only on the exception path.
     * RU: Перехватить ArgumentError от start до текущей позиции. Увеличить счётчик лишь при исключении. */
    void reject(size_t start, int counter)
    {
        const size_t end = ops.size();
        op(Jump);
        ops.insert(ops.end(), 3, 0);
        const size_t handler = ops.size();
        op(Pop).op(IncLocalInt, counter);
        ops[end + 1] = static_cast<unsigned char>(ops.size() - handler);
        u30(exceptions, start);
        u30(exceptions, end);
        u30(exceptions, handler);
        u30(exceptions, key("ArgumentError"));
        u30(exceptions, 0);
        ++catches;
    }
};


#include "avm2_stage3d_atf_draw.inc"


/* EN: Build a MovieClip subclass, request the first Stage3D and leave an
 * event closure pending across the host GC. Return the complete SWF.
 * RU: Собрать подкласс MovieClip, запросить первый Stage3D и оставить
 * замыкание до события после GC хоста. Вернуть весь SWF. */
Bytes build()
{
    std::vector<std::string> pool;
    Code init(pool), statics(pool), script(pool), listener(pool);
    const unsigned int base = init.key("MovieClip");
    const unsigned int document = init.key("AtfDocument");
    const unsigned int display = init.key("flash.display");
    const unsigned int utils = init.key("flash.utils");
    const unsigned int vectors = init.key("__AS3__.vec");

    script.op(GetLocal0).op(PushScope).op(GetLocal0).op(GetLex, base).op(PushScope);
    script.op(GetLex, base).op(NewClass, 0).op(PopScope).op(InitProperty, document).op(ReturnVoid);
    statics.op(ReturnVoid);
    init.op(GetLocal0).op(PushScope).op(GetLocal0).op(ConstructSuper, 0);
    init.load(0).call("stop", 0);
    init.load(0).get("stage").get("stage3Ds").get("0").save(1);
    init.load(1).text("context3DCreate").op(NewFunction, 3).call("addEventListener", 2);
    init.load(1).call("requestContext3D", 0);
    init.trace_line("pending").load(1).get("context3D").op(PushNull).op(Equals).call("trace", 2).op(ReturnVoid);
    ready(listener);

    /* Each literal doubles as its QName. Only three native classes need package namespaces.
     * Каждая строка имеет одноимённый QName. Только трём нативным классам нужны пакеты. */
    const unsigned char prefix[] = {16, 0, 46, 0, 1, 1, 1};
    Bytes abc(prefix, prefix + sizeof(prefix));
    u30(abc, pool.size() + 1);
    for (size_t i = 0; i < pool.size(); ++i)
    {
        string(abc, pool[i].c_str());
    }
    const unsigned int packages[] = {0, display, utils, vectors};
    u30(abc, 5);
    for (size_t i = 0; i < 4; ++i)
    {
        abc.push_back(0x16);
        u30(abc, packages[i]);
    }
    u30(abc, 1);
    u30(abc, pool.size() + 1);
    for (size_t i = 0; i < pool.size(); ++i)
    {
        abc.push_back(7);
        abc.push_back(pool[i] == "MovieClip" ? 2 : pool[i] == "ByteArray" ? 3 : pool[i] == "Vector" ? 4 : 1);
        u30(abc, i + 1);
    }

    /* EN: The first two class names, assigned before any method emission,
     * are the only fixed QName indices used by these declarations.
     * RU: Первые два имени, добавленные до создания тел методов, задают
     * единственные фиксированные индексы QName в этих объявлениях. */
    const unsigned char declarations[] = {
        4, 0,0,0,0, 0,0,0,0, 0,0,0,0, 1,0,0,0,0, /* Four method signatures / Четыре сигнатуры. */
        0, 1, 2,1,1,0,0,0, 1,0,                   /* One sealed subclass / Один закрытый класс. */
        1,2,1,2,4,1,0, 4                           /* Script class slot and body count / Слот класса и число тел. */
    };
    abc.insert(abc.end(), declarations, declarations + sizeof(declarations));
    body(abc, 0, 4, 2, 2, 3, &init.ops[0], init.ops.size());
    body(abc, 1, 0, 1, 2, 2, &statics.ops[0], statics.ops.size());
    body(abc, 2, 2, 1, 0, 2, &script.ops[0], script.ops.size());
    body(abc, 3, 32, 24, 3, 3, &listener.ops[0], listener.ops.size());
    /* EN: Replace body()'s empty exception/trait counts with typed handlers.
     * RU: Заменить пустые счётчики исключений и членов из body() на типизированные обработчики. */
    abc.resize(abc.size() - 2);
    u30(abc, listener.catches);
    abc.insert(abc.end(), listener.exceptions.begin(), listener.exceptions.end());
    u30(abc, 0);

    Bytes film = movie(abc, 0, false, 13);
    /* EN: Insert SymbolClass for the root before ShowFrame and End. Recompute the file length.
     * RU: Вставить SymbolClass корня перед ShowFrame и End. Обновить длину файла. */
    film.resize(film.size() - 4);
    Bytes symbol(4, 0);
    symbol[0] = 1;
    symbol.insert(symbol.end(), pool[document - 1].begin(), pool[document - 1].end());
    symbol.push_back(0);
    tag(film, 76, &symbol[0], symbol.size());
    tag(film, 1);
    tag(film, 0);
    for (size_t i = 0; i < 4; ++i)
    {
        film[4 + i] = static_cast<unsigned char>(film.size() >> (8 * i));
    }
    return film;
}
}
