/* Copyright (c) 2026 bhgv
 * EN: Verify exact descriptor-to-library binding for generated AVM2 movies
 * and, when supplied, a real DSO compiled from the native module test source.
 * RU: Проверить связь дескриптора с библиотекой на собранных фильмах AVM2
 * и, при наличии, на настоящей DSO из исходника теста нативного модуля.
 */
#include "../src/avm2/fre_status.hpp"
#include "../src/avm2/library_values.hpp"
#include "../src/core/runtime.hpp"
#include "ane/zip_fixture.hpp"
#include "flashvm/ane.h"
#include "flashvm/fre.h"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include <cstdio>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "ANE line %d: %s\n", __LINE__, #test); return false; } } while (0)

namespace
{
using namespace ane_test;
const char path[] = "META-INF/ANE/extension.xml"; /* Canonical descriptor / Дескриптор. */
const char asPath[] = "META-INF/ANE/default/library.swf"; /* AS-only variant / Вариант AS. */
const char identity[] = "org.flashvm.library"; /* Exact application request / ID запроса. */


/* EN: Generate simple metadata with a default, device and native platform.
 * RU: Создать метаданные с платформами default, устройства и нативной. */
Bytes descriptor(const std::string &platform, const std::string &file)
{
    const std::string text = std::string("<extension xmlns='http://ns.adobe.com/air/extension/51.0'>") +
        "<id>" + identity + "</id><versionNumber>1</versionNumber><platforms>" +
        "<platform name='default'><applicationDeployment/></platform>" +
        "<platform name='Android-ARM'><deviceDeployment/></platform>" +
        "<platform name='" + platform + "'><applicationDeployment><nativeLibrary>" +
        file + "</nativeLibrary><initializer>init</initializer></applicationDeployment>" +
        "</platform></platforms></extension>";
    return Bytes(text.begin(), text.end());
}


/* EN: Build a minimal original ABC 46.16 script with a returnvoid body.
 * RU: Собрать собственный минимальный скрипт ABC 46.16 с телом returnvoid. */
Bytes movie(unsigned char version)
{
    Bytes abc;
    put16(abc, 16);
    put16(abc, 46);
    abc.insert(abc.end(), 7, 0);
    abc.push_back(1);
    abc.insert(abc.end(), 6, 0);
    abc.push_back(1);
    abc.push_back(0);
    abc.push_back(0);
    abc.push_back(1);
    const unsigned char code = 0x47;
    avm2_test::body(abc, 0, 1, 1, 0, 1, &code, 1);
    return avm2_test::movie(abc, 0, false, version);
}


/* EN: Borrow one exact selector, excluding its C terminator.
 * RU: Заимствовать точное имя без завершающего нуля. */
FVM_ANESpan span(const char *text)
{
    FVM_ANESpan result = {text, std::strlen(text)};
    return result;
}


/* EN: Verify status and all output bytes for one request. A successful read
 * must equal expected, including its last byte, with no trailing terminator.
 * RU: Проверить статус и весь выход запроса. Успешный результат совпадает
 * с expected до последнего байта без добавления нуля. */
bool read(const Bytes &zip, const char *target, FVM_ANELibraryKind kind,
    const Bytes &expected, FVM_Result status, const char *id = identity)
{
    Bytes out(expected.size() + 1, 0xa5);
    const Bytes before(out);
    size_t written = 999;
    const FVM_Result result = fvm_ane_read_library(&zip[0], zip.size(), span(id),
        span(target), kind, &out[0], expected.size(), &written);
    if (result != status)
    {
        std::fprintf(stderr, "%s: result %d, expected %d\n", target, result, status);
        return false;
    }
    if (result != FVM_OK)
    {
        return written == 999 && out == before;
    }
    return written == expected.size() && out[written] == 0xa5 &&
        !std::memcmp(&out[0], &expected[0], written);
}


/* EN: Exercise both ZIP methods, unsigned trailers, exact IDs, short output,
 * duplicate entries, payload corruption, automatic fallback and malformed ABC.
 * RU: Проверить два метода ZIP, хвосты без подписи, точный ID, короткий выход,
 * дубликаты, повреждения, запрет автовыбора и неверный ABC. */
bool scripts(unsigned char version, bool compressed)
{
    const Bytes swf = movie(version);
    const Bytes xml = descriptor("Linux-x86-64", "demo.so");
    Archive archive;
    CHECK(archive.add("META-INF/ANE/Linux-x86-64/library.swf", movie(9), false));
    CHECK(archive.add(path, xml, compressed));
    const size_t local = archive.local.size();
    CHECK(archive.add(asPath, swf, compressed));
    const Bytes zip = archive.finish();
    CHECK(read(zip, "default", FVM_ANE_ACTIONSCRIPT, swf, FVM_OK));
    CHECK(read(zip, "default", FVM_ANE_NATIVE, swf, FVM_UNSUPPORTED));
    CHECK(read(zip, "Linux-x86-64", FVM_ANE_ACTIONSCRIPT, movie(9), FVM_OK));
    CHECK(read(zip, "Linux-x86-64", FVM_ANE_NATIVE, swf, FVM_NOT_FOUND));
    CHECK(read(zip, "Android-ARM", FVM_ANE_NATIVE, swf, FVM_UNSUPPORTED));
    CHECK(read(zip, "Windows-x86", FVM_ANE_ACTIONSCRIPT, swf, FVM_NOT_FOUND));
    CHECK(read(zip, "default", FVM_ANE_ACTIONSCRIPT, swf, FVM_NOT_FOUND, "org.flashvm.other"));
    CHECK(read(zip, "default", FVM_ANE_ACTIONSCRIPT, Bytes(swf.size() - 1), FVM_INVALID_ARGUMENT));
    CHECK(read(zip, "../default", FVM_ANE_ACTIONSCRIPT, swf, FVM_INVALID_ARGUMENT));
    Bytes bad(zip);
    bad[local + 30] ^= 1;
    CHECK(read(bad, "default", FVM_ANE_ACTIONSCRIPT, swf, FVM_ERROR));
    bad = zip;
    bad[archive.local.size() - 1] ^= 1;
    CHECK(read(bad, "default", FVM_ANE_ACTIONSCRIPT, swf, FVM_ERROR));
    size_t written = 0;
    bad = zip;
    CHECK(fvm_ane_read_library(&bad[0], bad.size(), span(identity), span("default"),
        FVM_ANE_ACTIONSCRIPT, &bad[0], bad.size(), &written) == FVM_OK);
    CHECK(written == swf.size() && !std::memcmp(&bad[0], &swf[0], written));
    Archive duplicate(archive);
    CHECK(duplicate.add(asPath, swf, !compressed));
    CHECK(read(duplicate.finish(), "default", FVM_ANE_ACTIONSCRIPT, swf, FVM_ERROR));
    CHECK(archive.add(path, xml, !compressed));
    CHECK(read(archive.finish(), "default", FVM_ANE_ACTIONSCRIPT, swf, FVM_ERROR));
    Archive invalid;
    bad = swf;
    bad.pop_back();
    CHECK(invalid.add(path, xml, false));
    CHECK(invalid.add(asPath, bad, true));
    CHECK(read(invalid.finish(), "default", FVM_ANE_ACTIONSCRIPT, swf, FVM_ERROR));
    return true;
}


#include "ane/fre_binding.inc"


/* EN: Read the test-built DSO, pack it twice with different metadata and
 * require the machine type to agree with the exact selected target.
 * RU: Прочитать собранную тестовую DSO, упаковать с разными метаданными
 * и проверить соответствие процессора выбранной платформе. */
bool native(const char *source, const char *target)
{
    std::FILE *input = std::fopen(source, "rb");
    CHECK(input);
    Bytes image;
    int byte;
    while ((byte = std::fgetc(input)) != EOF)
    {
        image.push_back(static_cast<unsigned char>(byte));
    }
    const int error = std::ferror(input);
    std::fclose(input);
    CHECK(!error && !image.empty());
    const char *other = !std::strcmp(target, "Linux-x86-64") ? "Linux-ARM64" : "Linux-x86-64";
    for (int i = 0; i < 2; ++i)
    {
        const char *platform = i ? other : target;
        Archive archive;
        CHECK(archive.add(path, descriptor(platform, "demo.so"), true));
        CHECK(archive.add(std::string("META-INF/ANE/") + platform + "/demo.so", image, true));
        CHECK(read(archive.finish(), platform, FVM_ANE_NATIVE, image, i ? FVM_UNSUPPORTED : FVM_OK));
    }
    return binding_cases(image,target);
}


/* EN: Insert one complete stored descriptor inside the SWF record's extra
 * field. Both individual CRCs remain valid, but the local records overlap.
 * RU: Вставить запись дескриптора в дополнительное поле записи SWF.
 * Обе CRC верны, однако диапазоны локальных записей пересекаются. */
bool overlap()
{
    const Bytes swf = movie(9);
    Archive both;
    Archive nested;
    CHECK(both.add(asPath, swf, false));
    CHECK(nested.add(path, descriptor("Linux-x86-64", "demo.so"), false));
    const size_t start = both.local.size() - swf.size();
    CHECK(start < 256 && nested.local.size() < 65536);
    nested.central[42] = static_cast<unsigned char>(start);
    both.local[28] = static_cast<unsigned char>(nested.local.size());
    both.local[29] = static_cast<unsigned char>(nested.local.size() >> 8);
    both.local.insert(both.local.begin() + start, nested.local.begin(), nested.local.end());
    both.central.insert(both.central.end(), nested.central.begin(), nested.central.end());
    ++both.count;
    const Bytes zip = both.finish();
    Bytes xml(1024);
    size_t written = 0;
    CHECK(fvm_ane_read_descriptor(&zip[0], zip.size(), &xml[0], xml.size(), &written) == FVM_OK);
    CHECK(written != 0);
    CHECK(read(zip, "default", FVM_ANE_ACTIONSCRIPT, swf, FVM_ERROR));
    return true;
}


/* EN: Reject oversized declared sizes before attempting to decode the member.
 * RU: Отказать при завышенных длинах до попытки распаковки записи. */
bool budgets()
{
    Archive archive;
    const Bytes swf = movie(51);
    CHECK(archive.add(asPath, swf, true));
    CHECK(archive.add(path, descriptor("Linux-x86-64", "demo.so"), false));
    for (unsigned i = 0; i < 2; ++i)
    {
        Archive copy(archive);
        Bytes field;
        put32(field, (i ? FVM_ANE_LIBRARY_LIMIT : FVM_ANE_PACKED_LIMIT) + 1);
        std::memcpy(&copy.central[i ? 24 : 20], &field[0], field.size());
        CHECK(read(copy.finish(), "default", FVM_ANE_ACTIONSCRIPT, swf, FVM_ERROR));
    }
    return true;
}


/* EN: Check both names at the ZIP16 path limit, rejecting overflow before lookup.
 * RU: Проверить длину пути ZIP16 и отказ при превышении до поиска. */
bool path_limit()
{
    const char *target = "Linux-x86-64";
    const std::string directory = std::string("META-INF/ANE/") + target + "/";
    const std::string file(65535 - directory.size(), 'a');
    Archive exact;
    Archive over;
    CHECK(exact.add(path, descriptor(target, file), true));
    CHECK(over.add(path, descriptor(target, file + "a"), true));
    CHECK(read(exact.finish(), target, FVM_ANE_NATIVE, movie(9), FVM_NOT_FOUND));
    CHECK(read(over.finish(), target, FVM_ANE_NATIVE, movie(9), FVM_ERROR));
    return true;
}
}


/* EN: Run portable tests without arguments, or inspect a local DSO and target.
 * RU: Без аргументов выполнить переносимые тесты, иначе проверить DSO и цель. */
int main(int argc, char **argv)
{
    if (argc == 3)
    {
        return native(argv[1], argv[2]) ? 0 : 1;
    }
    return argc == 1 && scripts(9, false) && scripts(44, true) &&
        scripts(50, false) && scripts(51, true) && overlap() && budgets() && path_limit() ? 0 : 1;
}
