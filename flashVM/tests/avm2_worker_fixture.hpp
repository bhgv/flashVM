/* Copyright (c) 2026 bhgv
 * EN: Assemble SWF 9 worker fixtures with typed arguments, captures and results.
 * RU: Собирать тестовые SWF 9 с типизированными аргументами, захватами и результатами потоков.
 */
#ifndef FVM_TEST_AVM2_WORKER_FIXTURE_HPP
#define FVM_TEST_AVM2_WORKER_FIXTURE_HPP
#include "avm2_fixture.hpp"

namespace avm2_test
{
namespace worker_values
{


enum Variant
{
    Graph,      /* Return a modified copy with aliases, a cycle and a local queue. */
    Shared,     /* Preserve Ref and Class identities in arguments and activation captures. */
    Caught,     /* Capture the same Ref in a catch scope which the owner has left. */
    Created,    /* Return a live reference created entirely in the worker. */
    Queued,     /* Pass a Ref through a native queue and exercise a shared mutex. */
    Dynamic,    /* Pass two live references as arguments and through a with scope. */
    Paired      /* Exchange cell leases directly with a real DisVM program. */
};

enum Name
{
    TraceName = 1, Async, Task, TaskResult, Ref, Table, Channel, Mutex,
    Run, OnDone, Poll, Post, Value, Done, Status, Work, Arrived, Recheck,
    Source, Handle, Amount, Link, Alias, Queue, Send, Recv, Open, Close,
    Gate, Set, Touch, Array, NativeBytes, Binary, BinaryAlias, Position, Endian, Codec,
    WriteShort, ReadShort, Sample, NativeRegex, Regex, RegexAlias, LastIndex, Test,
    PatternSource, IgnoreCase, Global, RegexOffset, RegexMatched, NativeMatrix, MatrixValue, MatrixAlias,
    Translate, Tx, Ty, MatrixA, ClassType, ClassCapture, Late, Count
};

enum Text
{
    Flashvm = Count, LocalMode, WorkerMessage, Payload, PairPath, FlashUtils, LittleEndian, RegexPattern, RegexFlags, RegexSubject, FlashGeom
};


/* EN: Append one sequence of instructions or pool entries to bytes.
 * RU: Добавить последовательность инструкций или элементов пула к bytes. */
template <size_t N>
void append(Bytes &bytes, const unsigned char (&data)[N])
{
    bytes.insert(bytes.end(), data, data + N);
}


/* EN: Start the worker from live frame code and keep the task on the script global.
 * RU: Запустить поток из кода кадра и сохранить задачу в глобале скрипта. */
inline Bytes initializer(Variant variant, Bytes &exceptions)
{
    Bytes code;
    const unsigned char source[] = {
        0xd0, 0x30, 0x5d, Table, 0x4a, Table, 0, 0xd5,
        0xd1, 0x24, 3, 0x61, Amount,
        0xd0, 0xd1, 0x6d, 1
    };
    append(code, source);
    const unsigned char reference[] = {
        0x5d, Ref, 0xd1, 0x2c, Amount, 0x4a, Ref, 2, 0x80, Ref, 0xd6,
        0xd2, 0x24, 4, 0x61, Value
    };
    append(code, reference);
    if (variant == Paired)
    {
        const unsigned char exchange[] = {
            0x60, Channel, 0x2c, PairPath, 0x46, Open, 1, 0x80, Channel, 0xd7,
            0xd3, 0xd2, 0x4f, Send, 1, 0xd3, 0x4f, Recv, 0,
            0xd2, 0xd2, 0x66, Value, 0x73, 0xc0, 0x61, Value,
            0xd3, 0xd2, 0x4f, Send, 1,
            0xd3, 0x46, Recv, 0, 0x80, Ref, 0xd6,
            0xd2, 0x25, 0xab, 1, 0x24, 3, 0xa3, 0x61, Value, /* Publish 171 / 3 through the imported cell. */
            0xd3, 0xd2, 0x4f, Send, 1, 0xd3, 0x4f, Close, 0, 0x47
        };
        append(code, exchange);
        return code;
    }
    if (variant == Shared || variant == Caught || variant == Dynamic)
    {
        if (variant == Caught)
        {
            u30(exceptions, static_cast<unsigned long>(code.size()));
            const unsigned char raise[] = {0xd2, 0x03};
            append(code, raise);
            u30(exceptions, static_cast<unsigned long>(code.size()));
            u30(exceptions, static_cast<unsigned long>(code.size()));
            const unsigned char catch_ref[] = {Ref, Alias};
            append(exceptions, catch_ref);
            const unsigned char scope[] = {0xd0, 0x30, 0x5a, 0, 0x2a, 0x30, 0x2b, 0x6d, 1};
            append(code, scope);
        }
        else if (variant == Dynamic)
        {
            const unsigned char scope[] = {
                0xd1, 0x24, 17, 0x61, Link,
                0x5d, Ref, 0xd1, 0x2c, Link, 0x4a, Ref, 2, 0x80, Ref, 0x63, 5,
                0x2c, Alias, 0xd2, 0x2c, Link, 0x62, 5, 0x55, 2, 0x1c
            }; /* with ({alias: original, link: second}) */
            append(code, scope);
        }
        else
        {
            const unsigned char scope[] = {
                0x57, 0x2a, 0x30, 0xd2, 0x61, Alias,
                0x65, 1, 0x60, Array, 0x61, ClassCapture,
                0x60, Array, 0x1c
            }; /* Capture the same Array class in the activation and the with scope. */
            append(code, scope);
        }
        const unsigned char capture[] = {
            0x5d, Channel, 0x2c, LocalMode, 0x24, 1, 0x4a, Channel, 2, 0xd7,
            0x60, Async, 0x40, 1
        };
        append(code, capture);
        code.push_back(0x1d); /* Only the closure now owns the captured scope. */
        const unsigned char arguments[] = {0xd2, 0xd3};
        append(code, arguments);
        if (variant == Dynamic)
        {
            const unsigned char second[] = {0x62, 5};
            append(code, second);
        }
        else if (variant == Shared)
        {
            const unsigned char klass[] = {0x60, Array};
            append(code, klass);
        }
        const unsigned char count = variant == Caught ? 3 : 4;
        const unsigned char start[] = {
            0x46, Run, count, 0x80, Task, 0x63, 4,
            0xd1, 0x24, 41, 0x61, Amount,
            0xd3, 0x26, 0x4f, Send, 1
        };
        append(code, start);
    }
    else if (variant == Queued)
    {
        const unsigned char start[] = {
            0xd1, 0x2c, Link, 0x24, 41, 0x56, 1, 0x80, Array, 0x55, 1, 0x61, Amount,
            0x5d, Channel, 0x2c, LocalMode, 0x24, 1, 0x4a, Channel, 2, 0xd7,
            0xd3, 0xd2, 0x4f, Send, 1,
            0x5d, Mutex, 0x4a, Mutex, 0, 0xd6,
            0xd0, 0xd2, 0x6d, 3,
            0x60, Async, 0x60, Work, 0xd3, 0xd2, 0x46, Run, 3, 0x80, Task, 0x63, 4
        };
        append(code, start);
    }
    else if (variant == Graph)
    {
        const unsigned char start[] = {
            0x60, NativeBytes, 0x42, 0, 0xd7,
            0xd3, 0x2c, LittleEndian, 0x61, Endian, 0xd3, 0x24, 0, 0x61, Codec,
            0xd3, 0x25, 0x80, 0xfe, 3, 0x4f, WriteShort, 1, 0xd3, 0x24, 0, 0x61, Position,
            0xd1, 0xd3, 0x61, Binary, 0xd1, 0xd3, 0x61, BinaryAlias,
            0x60, NativeRegex, 0x2c, RegexPattern, 0x2c, RegexFlags, 0x42, 2, 0xd7,
            0xd3, 0x24, 0xff, 0x61, LastIndex,
            0xd1, 0xd3, 0x61, Regex, 0xd1, 0xd3, 0x61, RegexAlias,
            0x60, NativeMatrix, 0x24, 2, 0x24, 3, 0x24, 4, 0x24, 5, 0x24, 7, 0x24, 8, 0x42, 6, 0xd7,
            0xd1, 0xd3, 0x61, MatrixValue, 0xd1, 0xd3, 0x61, MatrixAlias,
            /* Keep two names for one live cell inside the otherwise copied graph. */
            0x5d, Ref, 0x24, 17, 0x4a, Ref, 1, 0xd7,
            0xd1, 0x2c, Link, 0xd3, 0x2c, Alias, 0xd3, 0x55, 2, 0x61, Handle,
            0x60, Async, 0x60, Work, 0xd1, 0x46, Run, 2, 0x80, Task, 0x63, 4
        };
        append(code, start);
    }
    else
    {
        const unsigned char start[] = {0x60, Async, 0x60, Work, 0x46, Run, 1, 0x80, Task, 0x63, 4};
        append(code, start);
    }
    const unsigned char subscribe[] = {
        0xd0, 0x62, 4, 0x6d, 2, 0x62, 4, 0x60, Arrived, 0x4f, OnDone, 1, 0x47
    };
    append(code, subscribe);
    return code;
}


/* EN: Return a graph or a reference and report the active backend to the test host.
 * RU: Вернуть граф или ссылку и сообщить хосту теста текущий режим исполнения. */
inline Bytes worker_body(Variant variant)
{
    const unsigned char announce[] = {0x5d, TraceName, 0x2c, WorkerMessage, 0x4f, TraceName, 1};
    Bytes code(announce, announce + sizeof(announce));
    if (variant == Graph)
    {
        const unsigned char graph[] = {
            0xd1, 0x24, 30, 0x61, Amount,
            0x5d, Table, 0x4a, Table, 0, 0xd6,
            0xd1, 0xd2, 0x61, Link, 0xd1, 0xd2, 0x61, Alias, 0xd2, 0xd1, 0x61, Link,
            0x5d, Channel, 0x2c, LocalMode, 0x24, 1, 0x4a, Channel, 2, 0xd6,
            0xd2, 0x2c, Payload, 0x4f, Send, 1, 0xd1, 0xd2, 0x61, Queue,
            0xd1, 0x66, Binary, 0x80, NativeBytes, 0xd7,
            0xd3, 0x60, Source, 0x66, Binary, 0xac, 0x11, 3, 0, 0, 0x24, 23, 0x03,
            0xd1, 0xd3, 0x46, ReadShort, 0, 0x61, Sample,
            0xd3, 0x24, 9, 0x4f, WriteShort, 1,
            0xd1, 0x66, Regex, 0xd7, 0xd1, 0xd3, 0x66, LastIndex, 0x61, RegexOffset,
            0xd3, 0x24, 1, 0x61, LastIndex,
            0xd1, 0xd3, 0x2c, RegexSubject, 0x46, Test, 1, 0x61, RegexMatched,
            0xd1, 0x66, MatrixValue, 0x24, 3, 0x24, 0xfe, 0x4f, Translate, 2,
            0xd1, 0x66, Handle, 0x66, Link, 0x24, 99, 0x61, Value,
            0xd1, 0x48
        };
        append(code, graph);
    }
    else if (variant == Shared || variant == Caught || variant == Dynamic)
    {
        if (variant == Shared)
        {
            const unsigned char verify[] = {
                0xd3, 0x60, ClassCapture, 0xac, 0x11, 3, 0, 0, 0x24, 13, 0x03,
                0xd3, 0x60, Array, 0xac, 0x11, 3, 0, 0, 0x24, 14, 0x03,
                0xd3, 0x67, 2, 0xac, 0x11, 3, 0, 0, 0x24, 16, 0x03,
                0xd3, 0x42, 0, 0xb2, Array, 0x11, 3, 0, 0, 0x24, 15, 0x03
            }; /* Every captured reference is the receiving Array class and can construct its instances. */
            append(code, verify);
        }
        else if (variant == Dynamic)
        {
            const unsigned char verify[] = {
                0xd3, 0x60, Link, 0xac, 0x11, 3, 0, 0, 0x24, 12, 0x03,
                0x60, Link, 0x24, 95, 0x61, Value
            }; /* Check argument identity and publish through the captured second lease. */
            append(code, verify);
        }
        const unsigned char shared[] = {
            0xd2, 0x4f, Recv, 0,
            0xd1, 0x60, Alias, 0xac, 0x11, 3, 0, 0, 0x24, 9, 0x03,
            0xd1, 0xd1, 0x66, Value, 0x73, 0xc0, 0x61, Value, 0xd1, 0x48
        };
        append(code, shared);
    }
    else if (variant == Queued)
    {
        const unsigned char queued[] = {
            0xd1, 0x46, Recv, 0, 0xd7,
            0xd3, 0xb2, Ref, 0x11, 3, 0, 0, 0x24, 10, 0x03, /* istype Ref after native queue transfer. */
            0xd3, 0x86, Ref, 0xd7,                           /* astype Ref keeps the same live lease. */
            0x24, 9, 0x86, Ref, 0x20, 0xac, 0x11, 3, 0, 0, 0x24, 11, 0x03,
            0xd2, 0x46, Set, 0, 0x11, 3, 0, 0, 0x24, 8, 0x03,
            0xd3, 0x66, Value, 0x63, 4,
            0x62, 4, 0x66, Link, 0x24, 0, 0x24, 42, 0x61, Late,
            /* A read before replacement still returns the published snapshot. */
            0xd3, 0x66, Value, 0x66, Link, 0x24, 0, 0x66, Late, 0x24, 41, 0xac,
            0x11, 3, 0, 0, 0x24, 9, 0x03,
            0xd3, 0x62, 4, 0x61, Value, 0xd3, 0x48
        };
        append(code, queued);
    }
    else
    {
        const unsigned char created[] = {0x5d, Ref, 0x24, 77, 0x4a, Ref, 1, 0x48};
        append(code, created);
    }
    return code;
}


/* EN: Inspect and mutate the delivered value before another owner turn calls poll.
 * RU: Проверить и изменить полученное значение до следующего вызова poll у владельца. */
inline Bytes arrived_body(Variant variant)
{
    const unsigned char prefix[] = {
        0xd1, 0x66, Value, 0xd6,
        0x5d, TraceName, 0xd1, 0x66, Done, 0xd1, 0x66, Status
    };
    Bytes code(prefix, prefix + sizeof(prefix));
    if (variant == Graph)
    {
        const unsigned char inspect[] = {
            /* Both copies see the update, with both returned paths sharing one Ref. */
            0xd2, 0x66, Handle, 0x66, Link, 0xd2, 0x66, Handle, 0x66, Alias,
            0xac, 0x11, 3, 0, 0, 0x24, 24, 0x03,
            0x60, Source, 0x66, Handle, 0x66, Link, 0x66, Value, 0x24, 99,
            0xac, 0x11, 3, 0, 0, 0x24, 25, 0x03,
            0xd2, 0x66, Amount,
            0xd2, 0x66, Link, 0xd2, 0x66, Alias, 0xac,
            0xd2, 0x66, Link, 0x66, Link, 0xd2, 0xac,
            0x60, Source, 0x66, Amount, 0xd2, 0x66, Queue, 0x46, Recv, 0,
            0xd2, 0x66, Sample, 0xd2, 0x66, Binary, 0x66, Position,
            0xd2, 0x66, Binary, 0x66, Codec, 0xd2, 0x66, Binary, 0x66, Endian,
            0xd2, 0x66, Binary, 0xd2, 0x66, BinaryAlias, 0xac,
            0xd2, 0x66, Binary, 0x60, Source, 0x66, Binary, 0xac, 0x96,
            0x60, Source, 0x66, Binary, 0x66, Position, 0x60, Source, 0x66, Binary, 0x46, ReadShort, 0,
            0xd2, 0x66, Regex, 0x66, PatternSource, 0xd2, 0x66, Regex, 0x66, IgnoreCase,
            0xd2, 0x66, Regex, 0x66, Global, 0xd2, 0x66, Regex, 0x66, LastIndex,
            0xd2, 0x66, RegexOffset, 0xd2, 0x66, RegexMatched,
            0xd2, 0x66, Regex, 0xd2, 0x66, RegexAlias, 0xac,
            0xd2, 0x66, Regex, 0x60, Source, 0x66, Regex, 0xac, 0x96,
            0x60, Source, 0x66, Regex, 0x66, LastIndex,
            0xd2, 0x66, MatrixValue, 0xb2, NativeMatrix,
            0xd2, 0x66, MatrixValue, 0xd2, 0x66, MatrixAlias, 0xac,
            0xd2, 0x66, MatrixValue, 0x66, MatrixA,
            0xd2, 0x66, MatrixValue, 0x66, Tx, 0xd2, 0x66, MatrixValue, 0x66, Ty,
            0x60, Source, 0x66, MatrixValue, 0x66, Tx,
            0x4f, TraceName, 30, 0xd2, 0x24, 50, 0x61, Amount
        };
        append(code, inspect);
    }
    else
    {
        const unsigned char inspect[] = {0xd2, 0x80, Ref, 0x66, Value};
        append(code, inspect);
        const unsigned char element[] = {0x66, Link, 0x24, 0, 0x66, Late};
        if (variant == Queued)
        {
            append(code, element);
        }
        const unsigned char source[] = {0x60, Source, 0x66, Amount};
        append(code, source);
        if (variant == Queued)
        {
            append(code, element);
            const unsigned char lock[] = {0x60, Gate, 0x46, Touch, 0};
            append(code, lock);
        }
        if (variant == Dynamic)
        {
            const unsigned char second[] = {0x60, Source, 0x66, Link};
            append(code, second);
        }
        const unsigned char fields = variant == Queued || variant == Dynamic ? 5 : 4;
        const unsigned char update[] = {0x4f, TraceName, fields, 0xd2, 0x24, 48, 0x61, Value};
        append(code, update);
    }
    const unsigned char next[] = {0x60, Async, 0x60, Recheck, 0x4f, Post, 1, 0x47};
    append(code, next);
    return code;
}


/* EN: Assemble a checked ABC block with a worker, completion and poll continuation.
 * RU: Собрать проверяемый ABC с потоком, обработчиком и следующим чтением poll. */
inline Bytes script(Variant variant)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Async", "Task", "TaskResult", "Ref", "Table", "Channel", "Mutex",
        "run", "onDone", "poll", "post", "value", "done", "status", "work", "arrived", "recheck",
        "source", "handle", "amount", "link", "alias", "queue", "send", "recv", "open", "close",
        "gate", "set", "touch", "Array", "ByteArray", "binary", "binaryAlias", "position", "endian",
        "objectEncoding", "writeShort", "readUnsignedShort", "sample", "RegExp", "pattern", "patternAlias",
        "lastIndex", "test", "source", "ignoreCase", "global", "regexOffset", "regexMatched",
        "Matrix", "matrix", "matrixAlias", "translate", "tx", "ty", "a", "Class", "capturedClass", "late", "flashvm",
        "local", "worker", "payload", "/avm2-cells", "flash.utils", "littleEndian", "a", "gi", "xxA", "flash.geom"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {5, 0x16, 0, 0x16, Flashvm, 0x16, FlashUtils, 0x16, FlashGeom, 2, 1, 1, Count};
    append(abc, spaces);
    for (unsigned char i = TraceName; i < Late; ++i)
    {
        const unsigned char space = i == NativeMatrix ? 4 : i == NativeBytes ? 3 : (i >= Async && i <= Mutex ? 2 : 1);
        const unsigned char name[] = {0x07, space, i};
        append(abc, name);
    }
    const unsigned char key[] = {0x1b, 1}; /* MultinameL with the public namespace set. */
    append(abc, key);
    const bool closure = variant == Shared || variant == Caught || variant == Dynamic;
    const unsigned char flags = variant == Shared ? 0x02 : 0; /* NEED_ACTIVATION. */
    const unsigned char signatures[] = {4, 0, 0, 0, flags};
    append(abc, signatures);
    if (variant == Graph)
    {
        const unsigned char graph[] = {1, Table, Table, 0, 0};
        append(abc, graph);
    }
    else if (variant == Dynamic)
    {
        const unsigned char dynamic[] = {3, Ref, Ref, Channel, Ref, 0, 0};
        append(abc, dynamic);
    }
    else if (variant == Shared)
    {
        const unsigned char shared[] = {3, Ref, Ref, Channel, ClassType, 0, 0};
        append(abc, shared);
    }
    else if (closure)
    {
        const unsigned char shared[] = {2, Ref, Ref, Channel, 0, 0};
        append(abc, shared);
    }
    else if (variant == Queued)
    {
        const unsigned char queued[] = {2, Ref, Channel, Mutex, 0, 0};
        append(abc, queued);
    }
    else
    {
        const unsigned char created[] = {0, Ref, 0, 0};
        append(abc, created);
    }
    const unsigned char script_traits = closure ? 4 : (variant == Queued ? 6 : 5);
    const unsigned char declarations[] = {
        1, 0, TaskResult, 0, 0, 0, 0, 0, 0, 0, 0,
        1, 0, script_traits, Source, 0, 1, Table, 0, Handle, 0, 2, Task, 0,
        Arrived, 1, 0, 2, Recheck, 1, 0, 3
    };
    append(abc, declarations);
    if (!closure)
    {
        const unsigned char package_method[] = {Work, 1, 0, 1};
        append(abc, package_method);
    }
    if (variant == Queued)
    {
        const unsigned char gate[] = {Gate, 0, 3, Mutex, 0};
        append(abc, gate);
    }
    abc.push_back(4);
    const unsigned char scope_depth = variant == Shared ? 3 : closure ? 2 : 1;
    Bytes exceptions;
    const Bytes entry = initializer(variant, exceptions);
    body(abc, 0, variant == Graph ? 7 : 6, variant == Dynamic ? 6 : 5, 0, scope_depth, &entry[0], entry.size());
    if (!exceptions.empty())
    {
        abc[abc.size() - 2] = 1;
        abc.insert(abc.end() - 1, exceptions.begin(), exceptions.end());
    }
    if (variant == Shared)
    {
        abc.back() = 2;
        const unsigned char captured[] = {Alias, 0, 1, Ref, 0, ClassCapture, 0, 2, ClassType, 0};
        append(abc, captured);
    }
    const Bytes worker = worker_body(variant);
    body(abc, 1, 3, 5, scope_depth, scope_depth, &worker[0], worker.size());
    const Bytes arrived = arrived_body(variant);
    body(abc, 2, variant == Graph ? 32 : 9, 3, 1, 1, &arrived[0], arrived.size());
    const unsigned char member = variant == Graph ? Amount : Value;
    const unsigned char recheck[] = {0x5d, TraceName, 0x60, Handle, 0x46, Poll, 0, 0x66, Value, 0x66, member,
        0x60, Source, 0x66, Amount, 0x4f, TraceName, 2, 0x47};
    body(abc, 3, 3, 1, 1, 1, recheck, sizeof(recheck));
    return abc;
}
}
}
#endif
