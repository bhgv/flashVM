/* Copyright (c) 2026 bhgv
 * EN: Trusted-memory STEPcode adapter. Two passes use the same immutable bytes,
 * no filename reopening; serialized native registry lifetime and bounded output.
 * RU: Адаптер STEPcode для доверенной памяти. Оба прохода читают одни байты,
 * без повторного открытия файла; последовательный реестр и ограниченный выход.
 */
#include "step_scan.h"
#include "fvm_stepcode/profiles.hpp"
#include "cleditor/STEPfile.h"
#include "clstepcore/Registry.h"
#include <cstdlib>
#include <cstring>
#include <limits>
#include <locale>
#include <mutex>
#include <new>
#include <sstream>
#include <stdexcept>
#include <streambuf>

namespace {
std::mutex codec_mutex;  /* Serializes only this adapter / только вызовы адаптера. */


/* EN: Resolve enabled schema initializer; no registry allocation or shared state mutation.
 * RU: Найти инициализатор включённой схемы без выделения реестра и изменения состояния.
 */
CF_init profile_init(modelio_step_profile profile)
{
    switch (profile) {
#ifdef FVM_SC_HAS_AP203
        case MODELIO_STEP_AP203:
            return fvm_stepcode_schema_init_ap203;
#endif
#ifdef FVM_SC_HAS_AP203E2
        case MODELIO_STEP_AP203E2:
            return fvm_stepcode_schema_init_ap203e2;
#endif
#ifdef FVM_SC_HAS_AP214
        case MODELIO_STEP_AP214:
            return fvm_stepcode_schema_init_ap214;
#endif
#ifdef FVM_SC_HAS_AP242
        case MODELIO_STEP_AP242:
            return fvm_stepcode_schema_init_ap242;
#endif
        default:
            return NULL;
    }
}


/* EN: A bounded output stream buffer; refuse an entire oversize write.
 * RU: Ограниченный буфер выходного потока; отклонить запись сверх лимита.
 */
class LimitedOutput : public std::streambuf {
public:


    /* EN: max_size limits encoded bytes; no allocation here. / RU: Лимит байт без выделения. */
    explicit LimitedOutput(size_t max_size) : limit(max_size), exceeded(false)
    {
    }


    /* EN: Return borrowed encoded bytes, stable until the next write or destruction.
     * RU: Вернуть заимствованные байты до следующей записи или уничтожения.
     */
    const std::string &bytes() const
    {
        return data;
    }


    /* EN: True after the output limit was exceeded. / RU: Был ли превышен лимит. */
    bool hit_limit() const
    {
        return exceeded;
    }

protected:


    /* EN: Append count bytes or return zero if output would exceed the limit.
     * RU: Добавить count байт либо вернуть ноль при превышении лимита.
     */
    std::streamsize xsputn(const char *source, std::streamsize count) override
    {
        if (count < 0 || static_cast<unsigned long long>(count) > limit - data.size()) {
            exceeded = true;
            return 0;
        }
        data.append(source, static_cast<size_t>(count));
        return count;
    }


    /* EN: Append a single byte or accept the streambuf EOF flush marker.
     * RU: Добавить байт либо принять служебный EOF буфера потока.
     */
    int_type overflow(int_type c = traits_type::eof()) override
    {
        if (traits_type::eq_int_type(c, traits_type::eof())) {
            return traits_type::not_eof(c);
        }
        if (data.size() == limit) {
            exceeded = true;
            return traits_type::eof();
        }
        data.push_back(traits_type::to_char_type(c));
        return c;
    }

private:
    size_t limit;      /* Maximum bytes / лимит. */
    bool exceeded;    /* Sticky bound failure / превышение. */
    std::string data; /* Owned output / результат. */
};


/* EN: Use STEPcode protected header and DATA routines without pathname-based AppendFile.
 * RU: Использовать protected-методы HEADER и DATA без файлового AppendFile.
 */
class MemoryExchange : public STEPfile {
public:


    /* EN: registry and instances are borrowed for this reader's lifetime.
     * RU: registry и instances заимствованы на время существования читателя.
     */
    MemoryExchange(Registry &registry, InstMgr &instances) : STEPfile(registry, instances, "", true)
    {
        _verbose = false;
        _maxErrorCount = 0;
    }


    /* EN: Read both DATA passes from the same stream and exact probed boundaries.
     * Refuse recoverable parser warnings, loss of records or boundary deviation.
     * RU: Прочитать оба прохода из одного потока по точным проверенным границам.
     * Отклонить предупреждения, потери записей или нарушение границ.
     */
    bool read(std::istream &input, const step_sections &sections)
    {
        _headerId = 5;
        SetFileType(VERSION_CURRENT);
        SetFileIdIncrement();
        if (ReadHeader(input) != SEVERITY_NULL || Error().severity() != SEVERITY_NULL ||
            ErrorCount() || WarningCount()) {
            return false;
        }
        const std::streamoff start = static_cast<std::streamoff>(sections.data_start);
        const std::streamoff end = static_cast<std::streamoff>(sections.data_end);
        const int expected = static_cast<int>(sections.info.instance_count);
        input.clear();
        input.seekg(start);
        if (!input.good() || ReadData1(input) != expected || input.tellg() != end ||
            _entsNotCreated || ErrorCount() || WarningCount() || Error().severity() != SEVERITY_NULL) {
            return false;
        }
        input.clear();
        input.seekg(start);
        if (!input.good() || ReadData2(input, true) != expected || input.tellg() != end ||
            _entsInvalid || _entsWarning || ErrorCount() || WarningCount() ||
            Error().severity() != SEVERITY_NULL || instances().InstanceCount() != expected) {
            return false;
        }
        return true;
    }


    /* EN: Serialize through the existing STEPcode header/DATA helpers, but
     * preserve the imported FILE_NAME record. The default writer replaces its
     * time_stamp with the wall clock, breaking deterministic memory exchange.
     * RU: Сериализовать штатными методами HEADER/DATA STEPcode, сохраняя
     * импортированный FILE_NAME. Обычная запись заменяет time_stamp текущим
     * временем и нарушает воспроизводимость обмена в памяти.
     */
    bool write(std::ostream &output)
    {
        SetFileType(VERSION_CURRENT);
        Error().ClearErrorMsg();
        const Severity result = instances().VerifyInstances(Error());
        Error().GreaterSeverity(result);
        if (result != SEVERITY_NULL || Error().severity() != SEVERITY_NULL) {
            return false;
        }
        InstMgr *header = HeaderInstances();
        SDAI_Application_instance *name = header->GetApplication_instance("File_Name");
        if (!name || name == ENTITY_NULL) {
            return false; /* Required record / Обязательная запись. */
        }
        output << FILE_DELIM << "\nHEADER;\n";
        WriteHeaderInstanceFileDescription(output);
        WriteHeaderInstance(name, output); /* Preserve recorded timestamp / Сохранить метку. */
        WriteHeaderInstanceFileSchema(output);
        const int n = header->InstanceCount();
        for (int i = 0; i < n; ++i) {
            SDAI_Application_instance *entry = header->GetMgrNode(i)->GetApplication_instance();
            const int id = entry->StepFileId();
            if (id != HeaderId("File_Name") && id != HeaderId("File_Description") &&
                id != HeaderId("File_Schema")) {
                WriteHeaderInstance(entry, output);
            }
        }
        output << "ENDSEC;\n";
        WriteData(output, 1);
        output << END_FILE_DELIM << "\n";
        return Error().severity() == SEVERITY_NULL && output.good();
    }
};


/* EN: Parse, validate, and emit the schema-selected exchange; hold native lifetime in one lock.
 * RU: Разобрать, проверить и записать выбранную схему; весь нативный срок под одной блокировкой.
 */
modelio_step_status encode(const void *data, size_t size, const modelio_step_limits &limits,
    const step_sections &sections, CF_init init, LimitedOutput &buffer)
{
    if (size > static_cast<unsigned long long>(std::numeric_limits<std::streamoff>::max())) {
        return MODELIO_STEP_LIMIT;
    }
    std::lock_guard<std::mutex> guard(codec_mutex);
    std::istringstream input(std::string(static_cast<const char *>(data), size));
    input.imbue(std::locale::classic());
    Registry registry(init);
    InstMgr instances;
    MemoryExchange file(registry, instances);
    if (!file.read(input, sections)) {
        return MODELIO_STEP_CODEC;
    }
    std::ostream output(&buffer);
    output.imbue(std::locale::classic());
    const bool written_ok = file.write(output);
    if (buffer.hit_limit()) {
        return MODELIO_STEP_LIMIT;
    }
    if (!written_ok) {
        return MODELIO_STEP_CODEC;
    }
    /* Detect loss of whole records, references or profile during reserialization. */
    modelio_step_limits output_limits = limits;
    output_limits.max_input_bytes = limits.max_output_bytes;
    step_sections written;
    const modelio_step_status status = step_scan_exchange(buffer.bytes().data(), buffer.bytes().size(),
        &output_limits, &written);
    if (status != MODELIO_STEP_OK) {
        return status;
    }
    if (written.info.profile != sections.info.profile ||
        written.info.instance_count != sections.info.instance_count ||
        written.info.largest_id != sections.info.largest_id) {
        return MODELIO_STEP_CODEC;
    }
    return MODELIO_STEP_OK;
}
} // namespace


/* EN: Whether the profile was selected at configuration time. / RU: Включён ли профиль при сборке. */
extern "C" int modelio_step_profile_enabled(modelio_step_profile profile)
{
    return profile_init(profile) != NULL;
}


/* EN: Call structural and native readers, publish allocated output only after success.
 * RU: Вызвать структурный и нативный читатели, передать выделенный выход при успехе.
 */
extern "C" modelio_step_status modelio_step_transcode(const void *data, size_t size,
    const modelio_step_limits *limits, void **out, size_t *out_size, modelio_step_info *info)
{
    if (!out || !out_size) {
        return MODELIO_STEP_ARGUMENT;
    }
    step_sections sections;
    modelio_step_status status = step_scan_exchange(data, size, limits, &sections);
    if (status != MODELIO_STEP_OK) {
        return status;
    }
    CF_init init = profile_init(sections.info.profile);
    if (!init) {
        return MODELIO_STEP_UNSUPPORTED;
    }
    try {
        LimitedOutput buffer(limits->max_output_bytes);
        status = encode(data, size, *limits, sections, init, buffer);
        if (status != MODELIO_STEP_OK) {
            return status;
        }
        const std::string &bytes = buffer.bytes();
        void *copy = std::malloc(bytes.size());
        if (!copy) {
            return MODELIO_STEP_MEMORY;
        }
        std::memcpy(copy, bytes.data(), bytes.size());
        *out = copy;
        *out_size = bytes.size();
        if (info) {
            *info = sections.info;
        }
        return MODELIO_STEP_OK;
    } catch (const std::bad_alloc &) {
        return MODELIO_STEP_MEMORY;
    } catch (const std::length_error &) {
        return MODELIO_STEP_LIMIT;
    } catch (...) {
        return MODELIO_STEP_CODEC;
    }
}


/* EN: Free the exchange result allocated by the adapter. / RU: Освободить результат адаптера. */
extern "C" void modelio_step_free(void *buffer)
{
    std::free(buffer);
}
