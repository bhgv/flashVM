/* Copyright (c) 2026 bhgv
 * EN: Exercise capability identity and in-flight rendezvous lease retirement.
 * RU: Проверить идентичность полномочий и завершение аренды при передаче.
 */
#include "styxrpc/named_cell.h"
#include "styxrpc/named_srecord.h"
#include <stdlib.h>
#include "styxrpc/module_ref.h"
#include <stdio.h>
#include <string.h>


/* EN: Repeat entropy deliberately, so the test depends on a non-reused serial.
 * RU: Повторять энтропию намеренно, чтобы проверить непереиспользуемый номер. */
static int entropy(void *state, unsigned char *bytes, size_t size)
{
    (void)state;
    memset(bytes, 0xA5, size);
    return 1;
}


/* EN: Submit header and body as separate wire fragments.
 * RU: Передать заголовок и тело двумя сетевыми фрагментами. */
static int request(StyxRpcNamedEndpoint *endpoint, unsigned operation, const void *body, size_t size)
{
    unsigned char header[STYXRPC_NAMED_HEADER] = {(unsigned char)operation, 0, 0, 0, (unsigned char)size};
    return endpoint && styxrpc_named_submit(endpoint, 0, header, sizeof(header)) &&
        (!size || styxrpc_named_submit(endpoint, sizeof(header), body, size));
}


/* EN: Read one expected short reply in separate length and payload reads.
 * RU: Прочитать ожидаемый короткий ответ отдельными чтениями длины и данных. */
static int response(StyxRpcNamedEndpoint *endpoint, void *body, size_t size)
{
    unsigned char header[STYXRPC_NAMED_REPLY];
    size_t used;
    return styxrpc_named_reply(endpoint, 0, header, sizeof(header), &used) &&
        used == sizeof(header) && !header[0] && !header[1] && !header[2] && header[3] == size &&
        (!size || (styxrpc_named_reply(endpoint, sizeof(header), body, size, &used) && used == size));
}


/* EN: Enroll a rendezvous over the current named wire format.
 * RU: Подключить синхронный канал по текущему формату имён. */
static int enroll(StyxRpcNamedEndpoint *endpoint, const char *path)
{
    unsigned char enrollment[STYXRPC_VFS_PATH_MAX];
    size_t length = strlen(path);
    enrollment[0] = 0;
    memcpy(enrollment + 1, path, length);
    return request(endpoint, STYXRPC_NAMED_OPEN_SRECORD, enrollment, length + 1);
}


/* EN: Encode the fixture's cell or container and submit the checked wire frame.
 * RU: Закодировать ячейку либо контейнер сценария и передать готовый кадр. */
static int send_counted(StyxRpcNamedEndpoint *endpoint, const unsigned char *frame, size_t size)
{
    unsigned char wire[256], *container = NULL;
    size_t used;
    int ok;
    if (frame[0] == STYXRPC_NAMED_VECTOR || frame[0] == STYXRPC_NAMED_STRUCTURED)
    {
        ok = styxrpc_named_srecord_pack_container(frame, size, &container, &used) &&
            request(endpoint, STYXRPC_NAMED_WRITE, container, used);
        free(container);
        return ok;
    }
    return fvm_sunified_write(frame[0], frame + 1, size - 1, wire, sizeof(wire), &used) == FVM_S_OK &&
        request(endpoint, STYXRPC_NAMED_WRITE, wire, used);
}


/* EN: Consume the wire record and project one checked tag-plus-body fixture.
 * RU: Принять запись и получить проверенный тег с телом для сценария. */
static int recv_counted(StyxRpcNamedEndpoint *endpoint, unsigned char *body, size_t size)
{
    unsigned char header[STYXRPC_NAMED_REPLY], wire[256];
    size_t used;
    FVM_SUnified record;
    if (!styxrpc_named_reply(endpoint, 0, header, sizeof(header), &used) ||
        used != sizeof(header) || header[0] || header[1] || header[2] || !header[3] ||
        !styxrpc_named_reply(endpoint, sizeof(header), wire, header[3], &used) || used != header[3] ||
        !styxrpc_named_srecord_read(wire, used, &record))
    {
        return 0;
    }
    if (record.tag == STYXRPC_SRECORD_VECTOR || record.tag == STYXRPC_SRECORD_STRUCTURE)
    {
        unsigned char *container = NULL;
        size_t length;
        int ok = styxrpc_named_srecord_unpack_container(wire, used, &container, &length) && length == size;
        if (ok)
        {
            memcpy(body, container, size);
        }
        free(container);
        return ok;
    }
    if (record.body_size + 1U != size)
    {
        return 0;
    }
    body[0] = (unsigned char)record.tag;
    memcpy(body + 1, record.body, record.body_size);
    return 1;
}


/* EN: Store opaque snapshot bytes. An invalid write must preserve the prior graph.
 * RU: Хранить непрозрачные байты снимка. Неверная запись сохраняет предыдущий граф. */
static int check_graph_frame(StyxRpcNamedRegistry *registry, const unsigned char *graph, size_t size)
{
    unsigned char token[STYXRPC_CELL_TOKEN], corrupt[256], actual[256];
    if (!size || size >= sizeof(corrupt))
    {
        return 0;
    }
    StyxRpcNamedEndpoint *owner = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *writer = styxrpc_named_endpoint(registry);
    memcpy(corrupt, graph, size);
    corrupt[size - 1] ^= 1;
    int ok = styxrpc_cell_value(graph, size) && !styxrpc_cell_scalar(graph, size) &&
        !styxrpc_cell_value(graph, size - 1) && !styxrpc_cell_value(corrupt, size) &&
        request(owner, STYXRPC_CELL_NEW, graph, size) &&
        response(owner, token, sizeof(token)) &&
        request(writer, STYXRPC_CELL_ATTACH, token, sizeof(token)) &&
        !request(writer, STYXRPC_CELL_SET, corrupt, size) &&
        request(owner, STYXRPC_CELL_GET, NULL, 0) &&
        response(owner, actual, size) && !memcmp(actual, graph, size);
    styxrpc_named_retire(writer);
    styxrpc_named_retire(owner);
    return ok;
}

/* EN: Cover the CRC test vector and a real readonly Table descriptor independently of either VM.
 * RU: Проверить вектор CRC и настоящий дескриптор readonly Table независимо от обеих VM. */
static int check_graph(StyxRpcNamedRegistry *registry)
{
    const unsigned char vector[] = {STYXRPC_NAMED_VALUE, 'F', 'V', 'M', 'G', 0, 0, 0, 8,
        0, 0, 0, 9, 0xcb, 0xf4, 0x39, 0x26, '1', '2', '3', '4', '5', '6', '7', '8', '9'};
    /* EN: One Table with the constant own name tag and the whole-shape flag.
     * RU: Один Table с постоянным собственным именем tag и флагом всей формы. */
    const unsigned char table[] = {
        STYXRPC_NAMED_VALUE, 'F', 'V', 'M', 'G', 0, 0, 0, 8, 0, 0, 0, 122,
        0x61, 0xeb, 0x2f, 0x41,
        5, 0, 0, 0, 0, 0, 0, 0, 1, /* Link zero, then one node. */
        0, 0, 0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 255, 0, 0, 0, 0,
        0, 0, 0, 1, 0, 0, 0, 3, 't', 'a', 'g', 4, 0, 0, 0, 7, 'C', 'a', 'p', 't', 'i', 'o', 'n',
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 2, 0, 0, 0, 3, 't', 'a', 'g', 0, STYXRPC_TABLE_CONST_NAME >> 16, 0, 0,
        0, 0, 0, 0, 0, STYXRPC_TABLE_READONLY >> 16, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 255, 255, 255, 255, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 255, 255, 255, 255, 0,
        0, 0, 0, 0, 0, 0, 0, 0
    };
    return check_graph_frame(registry, vector, sizeof(vector)) &&
        check_graph_frame(registry, table, sizeof(table));
}

/* EN: Retire the sender before the receiver attaches, then prove final revocation.
 * RU: Закрыть отправителя до получения аренды и подтвердить окончательный отзыв. */
static int check(StyxRpcNamedRegistry *registry)
{
    const char path[] = "/jobs";
    const unsigned char initial[] = {STYXRPC_NAMED_BOOLEAN, 1};
    const unsigned char changed[] = {STYXRPC_NAMED_TEXT, 'b', 0, 'c'};
    const unsigned char invalid[] = {STYXRPC_NAMED_BOOLEAN, 2};
    unsigned char frame[1 + STYXRPC_CELL_TOKEN] = {STYXRPC_NAMED_CELL_REF};
    unsigned char forwarded[sizeof(frame)], value[sizeof(changed)], fresh[STYXRPC_CELL_TOKEN];
    StyxRpcNamedEndpoint *creator = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *writer = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *reader = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *attached = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *invalid_writer = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *replacement = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *stale = styxrpc_named_endpoint(registry);
    size_t waiting = 1;
    int ok = creator && writer && reader && attached && invalid_writer && replacement && stale &&
        request(creator, STYXRPC_CELL_NEW, initial, sizeof(initial)) &&
        response(creator, frame + 1, STYXRPC_CELL_TOKEN) &&
        enroll(writer, path) &&
        enroll(reader, path) &&
        send_counted(writer, frame, sizeof(frame)) &&
        styxrpc_named_reply(writer, 0, value, sizeof(value), &waiting) && !waiting;
    styxrpc_named_retire(creator);
    ok = ok && request(reader, STYXRPC_NAMED_READ, NULL, 0) &&
        response(writer, NULL, 0) && recv_counted(reader, forwarded, sizeof(forwarded)) &&
        !memcmp(forwarded, frame, sizeof(frame));
    styxrpc_named_retire(writer);
    ok = ok && request(attached, STYXRPC_CELL_ATTACH, forwarded + 1, STYXRPC_CELL_TOKEN);
    styxrpc_named_retire(reader);
    ok = ok && request(attached, STYXRPC_CELL_GET, NULL, 0) &&
        response(attached, value, sizeof(initial)) && !memcmp(value, initial, sizeof(initial)) &&
        request(attached, STYXRPC_CELL_SET, changed, sizeof(changed)) &&
        request(invalid_writer, STYXRPC_CELL_ATTACH, forwarded + 1, STYXRPC_CELL_TOKEN) &&
        !request(invalid_writer, STYXRPC_CELL_SET, invalid, sizeof(invalid)) &&
        request(attached, STYXRPC_CELL_GET, NULL, 0) &&
        response(attached, value, sizeof(changed)) && !memcmp(value, changed, sizeof(changed));
    styxrpc_named_retire(invalid_writer);
    styxrpc_named_retire(attached);
    ok = ok && request(replacement, STYXRPC_CELL_NEW, changed, sizeof(changed)) &&
        response(replacement, fresh, sizeof(fresh)) && memcmp(fresh, frame + 1, sizeof(fresh)) &&
        !request(stale, STYXRPC_CELL_ATTACH, frame + 1, STYXRPC_CELL_TOKEN);
    styxrpc_named_retire(replacement);
    styxrpc_named_retire(stale);
    return ok;
}


/* EN: Verify complete framing, retention for two cells, and rollback when the last
 * descriptor is stale. Both issuers close before the recipient attaches.
 * RU: Проверить кадр, удержание двух ячеек и откат при устаревшем последнем
 * дескрипторе. Оба владельца закрываются до подключения получателя. */
static int check_vector(StyxRpcNamedRegistry *registry, int invalid)
{
    const char path[] = "/vector";
    const unsigned char text[] = {STYXRPC_NAMED_TEXT, 'a', 0, 'b'};
    const unsigned char flags[] = {STYXRPC_NAMED_BOOLEAN, 1};
    unsigned char left[1 + STYXRPC_CELL_TOKEN] = {STYXRPC_NAMED_CELL_REF};
    unsigned char right[1 + STYXRPC_CELL_TOKEN] = {STYXRPC_NAMED_CELL_REF};
    const StyxRpcNamedField entries[] = {{text, sizeof(text)}, {left, sizeof(left)}, {right, sizeof(right)}};
    StyxRpcNamedField decoded[sizeof(entries) / sizeof(*entries)];
    unsigned char frame[128], echo[sizeof(frame)], value[sizeof(text)];
    size_t size = 0, count = 0;
    StyxRpcNamedEndpoint *one = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *two = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *writer = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *reader = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *recv_left = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *recv_right = styxrpc_named_endpoint(registry);
    int ok = request(one, STYXRPC_CELL_NEW, text, sizeof(text)) &&
        response(one, left + 1, STYXRPC_CELL_TOKEN) &&
        request(two, STYXRPC_CELL_NEW, flags, sizeof(flags)) &&
        response(two, right + 1, STYXRPC_CELL_TOKEN) &&
        enroll(writer, path) &&
        enroll(reader, path) &&
        styxrpc_named_vector_write(entries, sizeof(entries) / sizeof(*entries), frame, sizeof(frame), &size) &&
        !styxrpc_named_vector_read(frame, size - 1, decoded, sizeof(decoded) / sizeof(*decoded), &count) &&
        !count && !styxrpc_cell_value(frame, size);
    if (invalid)
    {
        styxrpc_named_retire(two);
        two = NULL;
    }
    ok = ok && send_counted(writer, frame, size) == !invalid;
    styxrpc_named_retire(one);
    styxrpc_named_retire(two);
    if (invalid)
    {
        ok = ok && !request(recv_left, STYXRPC_CELL_ATTACH, left + 1, STYXRPC_CELL_TOKEN);
    }
    else
    {
        ok = ok && request(reader, STYXRPC_NAMED_READ, NULL, 0) &&
            response(writer, NULL, 0) && recv_counted(reader, echo, size) && !memcmp(echo, frame, size) &&
            styxrpc_named_vector_read(echo, size, decoded, sizeof(decoded) / sizeof(*decoded), &count) &&
            count == sizeof(entries) / sizeof(*entries) &&
            request(recv_left, STYXRPC_CELL_ATTACH, decoded[1].bytes + 1, STYXRPC_CELL_TOKEN) &&
            request(recv_right, STYXRPC_CELL_ATTACH, decoded[2].bytes + 1, STYXRPC_CELL_TOKEN);
    }
    styxrpc_named_retire(writer);
    styxrpc_named_retire(reader);
    if (!invalid)
    {
        ok = ok && request(recv_left, STYXRPC_CELL_GET, NULL, 0) &&
            response(recv_left, value, sizeof(text)) && !memcmp(value, text, sizeof(text)) &&
            request(recv_right, STYXRPC_CELL_GET, NULL, 0) &&
            response(recv_right, value, sizeof(flags)) && !memcmp(value, flags, sizeof(flags));
    }
    styxrpc_named_retire(recv_left);
    styxrpc_named_retire(recv_right);
    return ok;
}


/* EN: Round trip a projected descriptor and check that a transfer retains
 * the root even after its issuer and sender retire. Reject a truncated path.
 * RU: Проверить дескриптор члена и удержание корня после закрытия владельца
 * и отправителя. Усечённый путь отвергается. */
static int check_path(StyxRpcNamedRegistry *registry, int typed)
{
    const char channel[] = "/path";
    const unsigned char initial[] = {STYXRPC_NAMED_BOOLEAN, 1};
    const unsigned char name[] = {'a', 0, 'b'};
    const StyxRpcNamedField keys[] = {{name, sizeof(name)}, {(const unsigned char *)"8", 1}};
    const StyxRpcCellPathKey path[] = {{STYXRPC_CELL_PATH_NAME, 0, keys[0]},
        {STYXRPC_CELL_PATH_INDEX, 8, {NULL, 0}}};
    unsigned char token[STYXRPC_CELL_TOKEN];
    unsigned char frame[64], echo[sizeof(frame)];
    size_t size = 0, count = 0;
    StyxRpcCellPathKey decoded[2];
    StyxRpcNamedEndpoint *source = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *writer = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *reader = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *invalid = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *lease = styxrpc_named_endpoint(registry);
    int ok = request(source, STYXRPC_CELL_NEW, initial, sizeof(initial)) &&
        response(source, token, sizeof(token)) &&
        (typed ? styxrpc_named_cell_path_write(token, path, 2, frame, sizeof(frame), &size) :
            styxrpc_named_cell_ref_write(token, keys, 2, frame, sizeof(frame), &size)) &&
        !styxrpc_named_cell_path_read(frame, size - 1, decoded, 2, &count) && !count &&
        styxrpc_named_cell_path_read(frame, size, decoded, 2, &count) && count == 2 &&
        decoded[0].name.size == sizeof(name) && !memcmp(decoded[0].name.bytes, name, sizeof(name)) &&
        enroll(writer, channel) &&
        enroll(reader, channel) &&
        enroll(invalid, channel) &&
        !send_counted(invalid, frame, size - 1) &&
        send_counted(writer, frame, size);
    styxrpc_named_retire(invalid);
    styxrpc_named_retire(source);
    ok = ok && request(reader, STYXRPC_NAMED_READ, NULL, 0) && response(writer, NULL, 0) &&
        recv_counted(reader, echo, size) && !memcmp(frame, echo, size);
    styxrpc_named_retire(writer);
    ok = ok && request(lease, STYXRPC_CELL_ATTACH, echo + 1, STYXRPC_CELL_TOKEN);
    styxrpc_named_retire(reader);
    ok = ok && request(lease, STYXRPC_CELL_GET, NULL, 0) &&
        response(lease, echo, sizeof(initial)) && !memcmp(echo, initial, sizeof(initial));
    styxrpc_named_retire(lease);
    return ok;
}


/* EN: Check typed wire records and preserve every output on malformed input.
 * RU: Проверить типизированные записи и сохранение выходов при ошибочном вводе. */
static int check_typed_codec(void)
{
    const unsigned char token[STYXRPC_CELL_TOKEN] = {0};
    const unsigned char name[] = {'2', 0};
    const StyxRpcCellPathKey keys[] = {
        {STYXRPC_CELL_PATH_INDEX, STYXRPC_CELL_PATH_INDEX_MAX, {NULL, 0}},
        {STYXRPC_CELL_PATH_NAME, 0, {name, sizeof(name)}}
    };
    const unsigned char tail[] = {0, 2, 0, 255, 255, 255, 254, 1, 0, 2, '2', 0};
    const size_t root = 1 + STYXRPC_CELL_TOKEN;
    unsigned char frame[64], bad[sizeof(frame)];
    StyxRpcCellPathKey decoded[2];
    size_t size, measured, count = 0;
    if (!styxrpc_named_cell_path_write(token, keys, 2, frame, sizeof(frame), &size) ||
        !styxrpc_named_cell_path_write(token, keys, 2, NULL, 0, &measured) || measured != size ||
        size != root + sizeof(tail) || memcmp(frame + root, tail, sizeof(tail)) ||
        !styxrpc_named_cell_path_read(frame, size, decoded, 2, &count) || count != 2 ||
        decoded[0].kind != STYXRPC_CELL_PATH_INDEX || decoded[0].index != STYXRPC_CELL_PATH_INDEX_MAX ||
        decoded[1].kind != STYXRPC_CELL_PATH_NAME || decoded[1].name.size != sizeof(name) ||
        memcmp(decoded[1].name.bytes, name, sizeof(name)))
    {
        return 0;
    }
    memcpy(bad, frame, size);
    bad[root + 6] = 255; /* The reserved UInt32 value. */
    size_t untouched = size;
    int ok = !styxrpc_named_cell_path_read(bad, size, decoded, 2, &count);
    bad[root + 2] = 3; /* Unknown key kind. */
    ok = ok && !styxrpc_named_cell_path_read(bad, size, decoded, 2, &count) &&
        !styxrpc_named_cell_path_read(frame, size - 1, decoded, 2, &count) &&
        !styxrpc_named_cell_ref_read(frame, size, NULL, 0, &count) && count == 2 &&
        decoded[0].kind == STYXRPC_CELL_PATH_INDEX && decoded[0].index == STYXRPC_CELL_PATH_INDEX_MAX &&
        decoded[1].kind == STYXRPC_CELL_PATH_NAME && decoded[1].name.bytes == frame + root + 10 &&
        !styxrpc_named_cell_path_write(token, keys, 2, frame, size - 1, &untouched) &&
        untouched == size && !memcmp(frame + root, tail, sizeof(tail));
    return ok;
}


/* EN: Check typed admission for one snapshot and exact attachments.
 * RU: Проверить допуск снимка и точных вложений к типизированной передаче. */
static int check_carrier(const StyxRpcNamedField *snapshot, StyxRpcNamedAttachment slot)
{
    const unsigned char scope[STYXRPC_MODULE_REF_SCOPE_SIZE] = {1};
    const StyxRpcModuleRef exact = {42, STYXRPC_MODULE_REF_FORWARD, 1,
        "mounted/test.dis/.var/total", STYXRPC_MODULE_REF_BIG};
    unsigned char reference[1 + STYXRPC_MODULE_REF_WIRE_MAX] = {STYXRPC_NAMED_MODULE_REF};
    unsigned char wire[256];
    size_t size;
    slot.reference.bytes = reference;
    slot.reference.size = 1 + styxrpc_module_ref_encode(&exact, scope, reference + 1, sizeof(reference) - 1);
    if (slot.reference.size == 1 ||
        !styxrpc_named_carrier_value(reference, slot.reference.size) ||
        !styxrpc_named_carrier_value(snapshot->bytes, snapshot->size) ||
        styxrpc_named_carrier_value(snapshot->bytes, STYXRPC_NAMED_CARRIER_MAX + 1) ||
        !styxrpc_named_structured_write(snapshot, &slot, 1, wire, sizeof(wire), &size))
    {
        return 0;
    }
    return styxrpc_named_carrier_value(wire, size) && !styxrpc_named_carrier_value(wire, size - 1);
}


/* EN: Validate a nested mixed wire frame and attach its live cell after both senders retire.
 * RU: Проверить вложенный смешанный кадр и привязать ячейку после закрытия отправителей. */
static int check_structured(StyxRpcNamedRegistry *registry)
{
    const unsigned char graph[] = {STYXRPC_NAMED_VALUE, 'F', 'V', 'M', 'G', 0, 0, 0, 8,
        0, 0, 0, 9, 0xcb, 0xf4, 0x39, 0x26, '1', '2', '3', '4', '5', '6', '7', '8', '9'};
    const StyxRpcNamedField snapshot = {graph, sizeof(graph)};
    const unsigned char value[] = {STYXRPC_NAMED_BOOLEAN, 1};
    const unsigned char zero[STYXRPC_CELL_TOKEN] = {0};
    const StyxRpcCellPathKey address[] = {{STYXRPC_CELL_PATH_NAME, 0, {(const unsigned char *)"items", 5}},
        {STYXRPC_CELL_PATH_INDEX, 8, {NULL, 0}}};
    const char name[] = "/structured";
    unsigned char keys[64], wire[192], reply[sizeof(wire)];
    unsigned char ref[1 + STYXRPC_CELL_TOKEN] = {STYXRPC_NAMED_CELL_REF};
    StyxRpcNamedEndpoint *owner = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *writer = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *reader = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *lease = styxrpc_named_endpoint(registry);
    size_t length = 0, measured = 0, size = 0, count = 0;
    int ok = request(owner, STYXRPC_CELL_NEW, value, sizeof(value)) &&
        response(owner, ref + 1, STYXRPC_CELL_TOKEN) &&
        styxrpc_named_cell_path_write(zero, address, 2, keys, sizeof(keys), &length);
    StyxRpcNamedAttachment slot = {{keys, length}, {ref, sizeof(ref)}}, decoded;
    StyxRpcNamedField copy;
    ok = ok && styxrpc_named_structured_write(&snapshot, &slot, 1, NULL, 0, &measured) &&
        styxrpc_named_structured_write(&snapshot, &slot, 1, wire, sizeof(wire), &size) && size == measured &&
        !styxrpc_named_structured_read(wire, size - 1, &copy, &decoded, 1, &count) && !count &&
        !styxrpc_named_carrier_value(ref, sizeof(ref)) && !styxrpc_named_carrier_value(wire, size) &&
        check_carrier(&snapshot, slot) &&
        styxrpc_named_structured_read(wire, size, &copy, &decoded, 1, &count) && count == 1 &&
        copy.size == sizeof(graph) && !memcmp(copy.bytes, graph, sizeof(graph)) &&
        decoded.path.size == length && !memcmp(decoded.path.bytes, keys, length) &&
        decoded.reference.size == sizeof(ref) && !memcmp(decoded.reference.bytes, ref, sizeof(ref)) &&
        enroll(writer, name) &&
        enroll(reader, name);
    keys[1] = 1; /* A selector must never carry a nonzero capability token. */
    ok = ok && !styxrpc_named_structured_write(&snapshot, &slot, 1, NULL, 0, &measured) &&
        measured == size && send_counted(writer, wire, size);
    styxrpc_named_retire(owner);
    ok = ok && request(reader, STYXRPC_NAMED_READ, NULL, 0) && response(writer, NULL, 0) &&
        recv_counted(reader, reply, size) && !memcmp(reply, wire, size) &&
        styxrpc_named_structured_read(reply, size, &copy, &decoded, 1, &count);
    styxrpc_named_retire(writer);
    ok = ok && request(lease, STYXRPC_CELL_ATTACH, decoded.reference.bytes + 1, STYXRPC_CELL_TOKEN);
    styxrpc_named_retire(reader);
    ok = ok && request(lease, STYXRPC_CELL_GET, NULL, 0) && response(lease, reply, sizeof(value)) &&
        !memcmp(reply, value, sizeof(value));
    styxrpc_named_retire(lease);
    return ok;
}


/* EN: Interleave two leases to prove coherent revisions and conflict replies.
 * RU: Чередовать две аренды для проверки согласованных ревизий и ответа о конфликте. */
static int check_revision(StyxRpcNamedRegistry *registry)
{
    const unsigned char initial[] = {STYXRPC_NAMED_BOOLEAN, 1};
    const unsigned char changed[] = {STYXRPC_NAMED_BOOLEAN, 0};
    unsigned char token[STYXRPC_CELL_TOKEN];
    unsigned char sample[STYXRPC_CELL_REVISION + sizeof(initial)];
    unsigned char reply[1];
    StyxRpcNamedEndpoint *first = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *other = styxrpc_named_endpoint(registry);
    int ok = request(first, STYXRPC_CELL_NEW, initial, sizeof(initial)) &&
        response(first, token, sizeof(token)) &&
        request(other, STYXRPC_CELL_ATTACH, token, sizeof(token)) &&
        request(first, STYXRPC_CELL_SAMPLE, NULL, 0) &&
        response(first, sample, sizeof(sample)) &&
        !memcmp(sample + STYXRPC_CELL_REVISION, initial, sizeof(initial)) &&
        request(other, STYXRPC_CELL_SET, changed, sizeof(changed)) &&
        request(first, STYXRPC_CELL_COMMIT, sample, sizeof(sample)) &&
        response(first, reply, sizeof(reply)) && !reply[0] &&
        request(first, STYXRPC_CELL_SAMPLE, NULL, 0) &&
        response(first, sample, sizeof(sample)) &&
        !memcmp(sample + STYXRPC_CELL_REVISION, changed, sizeof(changed));
    memcpy(sample + STYXRPC_CELL_REVISION, initial, sizeof(initial));
    ok = ok && request(first, STYXRPC_CELL_COMMIT, sample, sizeof(sample)) &&
        response(first, reply, sizeof(reply)) && reply[0] == 1 &&
        request(other, STYXRPC_CELL_COMMIT, sample, sizeof(sample)) &&
        response(other, reply, sizeof(reply)) && !reply[0] &&
        request(other, STYXRPC_CELL_GET, NULL, 0) &&
        response(other, sample, sizeof(initial)) && !memcmp(sample, initial, sizeof(initial));
    styxrpc_named_retire(first);
    styxrpc_named_retire(other);
    return ok;
}


#include "named_cell_buffer.inc"


/* EN: Construct and retire one test registry. Return nonzero on any contract failure.
 * RU: Создать и удалить тестовый реестр. Вернуть ненулевой код при нарушении контракта. */
int main(void)
{
    StyxRpcNamedRegistry *registry = styxrpc_named_registry(NULL, NULL, NULL, NULL);
    int ok = styxrpc_named_cells_enable(registry, entropy, NULL) && check(registry) && check_graph(registry) &&
        check_vector(registry, 0) && check_vector(registry, 1) && check_revision(registry) &&
        check_path(registry, 0) && check_path(registry, 1) && check_typed_codec() && check_structured(registry) &&
        check_buffered_fifo(registry) && check_buffered_discard(registry);
    styxrpc_named_destroy(registry);
    if (!ok)
    {
        fputs("named cell transfer or lease lifetime differed\n", stderr);
        return 1;
    }
    return 0;
}
