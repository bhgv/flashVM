/* Copyright (c) 2026 bhgv
 * EN: Select exact platform from original AIR extension descriptors, reject
 * malformed or ambiguous metadata and preserve the output on failures.
 * RU: Выбирать точную платформу из собственных дескрипторов AIR, отвергать
 * повреждённые или неоднозначные метаданные, сохранять выход при отказе.
 */
#include "flashvm/ane.h"
#include <stdio.h>
#include <string.h>

#define ROOT "<extension xmlns='http://ns.adobe.com/air/extension/51.0'>" /* Test root / Корень теста. */
#define ID "<id>org.flashvm.demo</id><versionNumber>1.2.3</versionNumber>" /* Required fields / Обязательные поля. */
#define TAIL "</platforms></extension>" /* Closing records / Закрывающие записи. */
#define DEFAULT "<platform name='default'><applicationDeployment/></platform>" /* AS-only record / Запись AS. */

static const char xml_first[] = "\xef\xbb\xbf<?xml version='1.0' encoding='UTF-8'?>"
    ROOT "<!--original fixture-->" ID
    "<name><text xml:lang='ru'>\xd0\xa2\xd0\xb5\xd1\x81\xd1\x82</text></name>"
    "<description>Sample descriptor</description><platforms>"; /* Common metadata / Общие поля. */
static const char xml_second[] =
    "<platform name='Linux-x86-64'><applicationDeployment>"
    "<nativeLibrary>demo.so</nativeLibrary><initializer>init_demo</initializer>"
    "<finalizer>fini_demo</finalizer></applicationDeployment></platform>"
    "<platform name='Android-ARM'><deviceDeployment/></platform>" DEFAULT TAIL; /* Multi-platform XML / XML платформ. */

static char xml[sizeof(xml_first) + sizeof(xml_second) - 1]; /* Joined fixture / Объединённый образец. */
static char many[32768]; /* Source-generated platform count test / Тест числа платформ. */


/* EN: Compare returned span to literal; no terminator is required.
 * RU: Сравнить возвращённый срез с литералом без терминатора. */
static int span(FVM_ANESpan value, const char *literal)
{
    size_t size = strlen(literal);
    return value.size == size && (!size || !memcmp(value.data, literal, size));
}


/* EN: Require expected status and unchanged output on errors. For success
 * return selected metadata in out (if provided).
 * RU: Проверить статус и неизменность выхода при отказе. При успехе вернуть
 * выбранные данные в out при наличии. */
static int check(const char *label, const char *data, size_t size,
    const char *platform, FVM_Result expected, FVM_ANEInfo *out)
{
    FVM_ANEInfo value;
    FVM_ANEInfo before;
    FVM_Result result;
    memset(&value, 0x5a, sizeof(value));
    value.struct_size = sizeof(value);
    memcpy(&before, &value, sizeof(value));
    result = fvm_ane_select_platform(data, size, platform, strlen(platform), &value);
    if (result != expected ||
        (result != FVM_OK && memcmp(&value, &before, sizeof(value))))
    {
        fprintf(stderr, "%s: result %d expected %d or modified output\n",
            label, (int)result, (int)expected);
        return 0;
    }
    if (result == FVM_OK && out)
    {
        *out = value;
    }
    return 1;
}


/* EN: Run original XML scenarios and boundary counts; nonzero means failure.
 * RU: Выполнить сценарии собственного XML и граничное число; неноль — ошибка. */
int main(void)
{
    static const char *const invalid[] = {
        ROOT ID "<copyright/><copyright>again</copyright><platforms>" DEFAULT TAIL,
        ROOT ID "<name><text xml:lang='en'>OK</text><text>bad</text></name><platforms>" DEFAULT TAIL,
        ROOT ID "<description>X</description><description/><platforms>" DEFAULT TAIL,
        ROOT ID "<platforms>" DEFAULT DEFAULT TAIL,
        ROOT "<id>x</id>" ID "<platforms>" DEFAULT TAIL,
        ROOT ID "<platforms>" DEFAULT "<platform name='bad'><applicationDeployment>"
            "<nativeLibrary>../evil.so</nativeLibrary></applicationDeployment></platform>" TAIL,
        ROOT ID "<platforms><platform name='default'><applicationDeployment>"
            "<nativeLibrary>demo.so</nativeLibrary></applicationDeployment></platform>" TAIL,
        ROOT ID "<platforms><platform name='default'><deviceDeployment/></platform>" TAIL,
        ROOT ID "<platforms><platform name='default'><applicationDeployment/>"
            "<deviceDeployment/></platform>" TAIL,
        ROOT ID "<platforms>" DEFAULT TAIL "<extra/>",
        ROOT "<id>org.&amp;test</id><versionNumber>1</versionNumber><platforms>" DEFAULT TAIL,
        "<!DOCTYPE extension SYSTEM 'external'>" ROOT ID "<platforms>" DEFAULT TAIL,
        "<extension xmlns='urn:unknown'>" ID "<platforms>" DEFAULT TAIL,
        ROOT ID "<platforms/>" "</extension>",
        ROOT ID "<platforms>" DEFAULT "<!--bad--inside-->" TAIL,
        ROOT ID "<platforms><platform name='Linux-x86-64' xmlns='urn:wrong'>"
            "<applicationDeployment/></platform>" TAIL,
        ROOT ID "<platforms><platform name='Linux-x86-64'><applicationDeployment>"
            "<initializer>a</initializer><initializer>b</initializer>"
            "</applicationDeployment></platform>" TAIL
    }; /* Rejected documents / Отвергнутые документы. */
    FVM_ANEInfo info;
    size_t i;
    size_t at;
    int ok = 1;
    memcpy(xml, xml_first, sizeof(xml_first) - 1);
    memcpy(xml + sizeof(xml_first) - 1, xml_second, sizeof(xml_second));
    if (!check("native", xml, sizeof(xml) - 1, "Linux-x86-64", FVM_OK, &info) ||
        !span(info.id, "org.flashvm.demo") || !span(info.version, "1.2.3") ||
        !span(info.namespace_version, "51.0") || !span(info.platform, "Linux-x86-64") ||
        info.deployment != FVM_ANE_APPLICATION || !span(info.native_library, "demo.so") ||
        !span(info.initializer, "init_demo") || !span(info.finalizer, "fini_demo"))
    {
        fputs("wrong native metadata\n", stderr);
        return 1;
    }
    if (!check("default", xml, sizeof(xml) - 1, "default", FVM_OK, &info) ||
        info.deployment != FVM_ANE_APPLICATION || info.native_library.data ||
        info.initializer.data || info.finalizer.data)
    {
        return 1;
    }
    if (!check("device", xml, sizeof(xml) - 1, "Android-ARM", FVM_OK, &info) ||
        info.deployment != FVM_ANE_DEVICE)
    {
        return 1;
    }
    ok = check("no implicit default", xml, sizeof(xml) - 1, "Windows-x86-64",
        FVM_NOT_FOUND, NULL) && ok;
    ok = check("case-sensitive", xml, sizeof(xml) - 1, "linux-x86-64",
        FVM_NOT_FOUND, NULL) && ok;
    ok = check("invalid platform", xml, sizeof(xml) - 1, "..",
        FVM_INVALID_ARGUMENT, NULL) && ok;
    ok = check("embedded NUL", xml, sizeof(xml), "default", FVM_ERROR, NULL) && ok;
    for (i = 0; i < sizeof(xml) - 1; ++i)
    {
        ok = check("partial XML", xml, i, "default", FVM_ERROR, NULL) && ok;
    }
    for (i = 0; i < sizeof(invalid) / sizeof(*invalid); ++i)
    {
        ok = check("invalid XML", invalid[i], strlen(invalid[i]), "default",
            FVM_ERROR, NULL) && ok;
    }
    strcpy(many, ROOT ID "<platforms>");
    at = strlen(many);
    for (i = 0; i < FVM_ANE_PLATFORM_LIMIT; ++i)
    {
        sprintf(many + at, "<platform name='p%lu'><applicationDeployment/></platform>",
            (unsigned long)i);
        at += strlen(many + at);
    }
    strcpy(many + at, TAIL);
    ok = check("platform limit", many, strlen(many), "p0", FVM_OK, NULL) && ok;
    strcpy(many + at, DEFAULT TAIL);
    ok = check("one past platform limit", many, strlen(many), "p0", FVM_ERROR, NULL) && ok;
    if (!ok)
    {
        return 1;
    }
    puts("ANE metadata: exact native/default/device, no fallback, malformed XML and caps OK");
    return 0;
}
