/* Copyright (c) 2026 bhgv
 * EN: Check runtime qualified protected slot and method access in real SWF playback.
 * RU: Проверить динамический защищённый доступ к полям и методам при запуске SWF.
 */
#include "avm2_fixture.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace avm2_test;


/* EN: Select the caller and its namespace. / RU: Выбрать вызывающего и пространство имён. */
enum Variant
{
    Allowed, /* The subclass uses an inherited slot and virtual and base methods. */
    Forged,  /* A public Namespace has the same URI as the protected declaration. */
    Outside  /* The script gets an authentic Namespace from a subclass. */
};


/* EN: ABC name indices. / RU: Номера полных и динамических имён ABC. */
enum Name
{
    ObjectName = 1, /* Native base class. */
    Parent,         /* Public base class token. */
    Child,          /* Public subclass token. */
    TraceName,      /* Native trace function. */
    Run,            /* Public fixture method. */
    Secret,         /* Parent's protected slot. */
    ParentSpeak,    /* Parent's protected method. */
    ChildSpeak,     /* Protected override in Child. */
    QNameName,      /* Native QName constructor. */
    RuntimeSecret,  /* Static slot name with a runtime namespace. */
    RuntimeAny,     /* Runtime namespace and local name. */
    Computed        /* Runtime local name with a protected namespace set. */
};


/* EN: ABC string indices. / RU: Номера строк ABC. */
enum Text
{
    SecretText = 6, /* Local slot spelling. */
    SpeakText,      /* Shared method spelling. */
    QNameText,      /* Native constructor spelling. */
    ParentUri,      /* Base protected namespace URI. */
    ChildUri,       /* Subclass protected namespace URI. */
    BaseText,       /* Base dispatch result. */
    DerivedText     /* Virtual dispatch result. */
};


/* EN: Append a counted byte array to the verified ABC fixture.
 * RU: Добавить массив байтов заданной длины в проверяемый ABC. */
template <size_t Size>
void append(Bytes &bytes, const unsigned char (&part)[Size])
{
    bytes.insert(bytes.end(), part, part + Size);
}


/* EN: Assemble two linked classes with an exact protected slot and an override.
 * RU: Собрать два связанных класса с точным защищённым полем и переопределением. */
Bytes protected_movie(Variant variant)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"Object", "Parent", "Child", "trace", "run", "secret", "speak", "QName",
        "Parent:protected", "Child:protected", "base", "derived"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char pools[] = {
        5, 0x16, 0, 0x18, ParentUri, 0x18, ChildUri, 0x08, ParentUri,
        2, 2, 2, 3, /* Static set includes both exact protected namespaces. */
        Computed + 1, 0x07, 1, 1, 0x07, 1, 2, 0x07, 1, 3, 0x07, 1, 4, 0x07, 1, 5,
        0x07, 2, SecretText, 0x07, 2, SpeakText, 0x07, 3, SpeakText, 0x07, 1, QNameText,
        0x0f, SecretText, 0x11, 0x1b, 1,
        8 /* Script plus two initializers per class and three instance methods. */
    };
    append(abc, pools);
    for (unsigned int i = 0; i < 8; ++i)
    {
        const unsigned char signature[] = {0, 0, 0, 0};
        append(abc, signature);
    }
    const unsigned char traits[] = {
        0, /* No metadata. */
        2, /* Class count. */
        Parent, ObjectName, 0x09, 2, 0, 2, 2, Secret, 0, 1, 0, 0, ParentSpeak, 1, 0, 5,
        Child, Parent, 0x09, 3, 0, 4, 2, ChildSpeak, 0x21, 0, 6, Run, 1, 0, 7,
        1, 0, 3, 0, /* Static initializers of Parent and Child. */
        1, 0, 2, Parent, 4, 1, 0, Child, 4, 2, 1, /* Script traits hold both class tokens. */
        8 /* Method body count. */
    };
    append(abc, traits);
    const unsigned char create[] = {
        0xd0, 0x30, 0xd0, 0x60, ObjectName, 0x2a, 0x30, 0x58, 0, 0x1d, 0x68, Parent,
        0xd0, 0x60, ObjectName, 0x30, 0x60, Parent, 0x2a, 0x30, 0x58, 1, 0x1d, 0x1d, 0x68, Child,
        0x60, Child, 0x42, 0
    };
    Bytes start(create, create + sizeof(create));
    if (variant == Outside)
    {
        const unsigned char reject[] = {0x2a, 0x46, Run, 0, 0x66, RuntimeSecret, 0x29, 0x47};
        append(start, reject);
    }
    else
    {
        const unsigned char call[] = {0x4f, Run, 0, 0x47};
        append(start, call);
    }
    body(abc, 0, 3, 1, 0, 3, &start[0], start.size());
    const unsigned char empty[] = {0x47};
    const unsigned char initialize[] = {0xd0, 0x49, 0, 0x47};
    body(abc, 1, 0, 1, 2, 2, empty, sizeof(empty));
    body(abc, 2, 1, 1, 3, 3, initialize, sizeof(initialize));
    body(abc, 3, 0, 1, 3, 3, empty, sizeof(empty));
    body(abc, 4, 1, 1, 4, 4, initialize, sizeof(initialize));
    const unsigned char base[] = {0x2c, BaseText, 0x48};
    const unsigned char derived[] = {0x2c, DerivedText, 0x48};
    body(abc, 5, 1, 1, 3, 3, base, sizeof(base));
    body(abc, 6, 1, 1, 4, 4, derived, sizeof(derived));
    const unsigned char access[] = {
        0xd0, 0x31, 2, 0x24, 11, 0x61, RuntimeSecret,
        0x5d, TraceName,
        0xd0, 0x31, 3, 0x66, RuntimeSecret,
        0xd0, 0x2c, SecretText, 0x66, Computed,
        0xd0, 0x31, 2, 0x2c, SpeakText, 0x46, RuntimeAny, 0,
        0xd0, 0x31, 3, 0x2c, SpeakText, 0x45, RuntimeAny, 0,
        0xd0, 0x5d, QNameName, 0x31, 2, 0x2c, SecretText, 0x4a, QNameName, 2, 0x66, Computed,
        0xd0, 0x2c, SecretText, 0x6a, Computed,
        0x4f, TraceName, 6, 0x47
    };
    const unsigned char public_uri[] = {0xd0, 0x31, 4, 0x66, RuntimeSecret, 0x29, 0x47};
    const unsigned char give_namespace[] = {0x31, 2, 0x48};
    body(abc, 7, 9, 1, 4, 4, variant == Allowed ? access : variant == Forged ? public_uri : give_namespace,
         variant == Allowed ? sizeof(access) : variant == Forged ? sizeof(public_uri) : sizeof(give_namespace));
    return movie(abc, 0);
}


/* EN: Execute one fixture in the selected backend and compare its observable result.
 * RU: Выполнить один пример выбранным движком и сравнить наблюдаемый результат. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, Variant variant)
{
    const Bytes image = protected_movie(variant);
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace output;
    FVM_Result result = fvm_execution_set_mode(context, mode, 0);
    result = result == FVM_OK ? first_frame(image, output, context) : result;
    FVM_Value error;
    FVM_Value code;
    const bool passed = variant == Allowed ? result == FVM_OK && output.lines.size() == 1 &&
        output.lines[0] == "11 11 derived base 11 false" :
        result == FVM_EXCEPTION && output.lines.empty() && fvm_exception_get(context, &error) == FVM_OK &&
        error.type == FVM_VALUE_OBJECT && fvm_object_get(context, error.object, "errorID", &code) == FVM_OK &&
        code.type == FVM_VALUE_NUMBER && code.number == 1069;
    if (!passed)
    {
        std::fprintf(stderr, "Protected names variant %d mode %d returned %d\n", variant, mode, result);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Check authorized and rejected accesses in both modes.
 * RU: Проверить разрешённые и отклонённые обращения в обоих режимах. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_ExecutionMode second = fvm_jit_available() ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER;
    const bool passed = run(runtime, FVM_EXECUTION_INTERPRETER, Allowed) && run(runtime, second, Allowed) &&
        run(runtime, FVM_EXECUTION_INTERPRETER, Forged) && run(runtime, second, Forged) &&
        run(runtime, FVM_EXECUTION_INTERPRETER, Outside) && run(runtime, second, Outside);
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
