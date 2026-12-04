/* Copyright (c) 2026 bhgv
 * EN: Exercise XML tree ownership, graph transport, and owner-thread data delivery.
 * RU: Проверка владения деревом XML, переноса графа и доставки данных владельцу.
 */
#include "flashvm/avm1_data.h"
#include "flashvm/gc.h"
#include "flashvm/property.h"
#include "flashvm/serialization.h"
#include "flashvm/standard.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{


/* EN: Report a failed invariant and exit. / RU: Завершить тест при нарушении условия. */
void expect(bool condition, const char *note)
{
    if (!condition)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, note);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Wrap borrowed terminated test text. / RU: Обернуть заимствованный текст теста. */
FVM_Value text(const char *input)
{
    FVM_Value value;
    expect(fvm_value_string(&value, input) == FVM_OK, input);
    return value;
}


/* EN: Read an object member, failing if the VM rejects the access.
 * RU: Прочитать свойство объекта, проверяя результат VM. */
FVM_Value read(FVM_Context *context, FVM_Object *owner, const char *key)
{
    FVM_Value value;
    expect(fvm_object_get(context, owner, key, &value) == FVM_OK, key);
    return value;
}


/* EN: Invoke a member with counted borrowed arguments and return the owned result.
 * RU: Вызвать метод с заимствованными аргументами и вернуть результат VM. */
FVM_Value call(FVM_Context *context, FVM_Object *self, const char *name, unsigned int count = 0,
    const FVM_Value *args = 0)
{
    FVM_Value result;
    expect(fvm_object_call(context, self, name, count, args, &result) == FVM_OK, name);
    return result;
}


/* EN: Compare a VM string with terminated text. / RU: Сравнить строку VM с ожидаемым текстом. */
bool equal(const FVM_Value &value, const char *expected)
{
    const size_t size = std::strlen(expected);
    return value.type == FVM_VALUE_STRING && fvm_value_string_size(&value) == size &&
        std::memcmp(value.string, expected, size) == 0;
}


/* EN: Construct XML, retaining it for the duration of the test in the context.
 * RU: Создать XML и закрепить его в контексте на время теста. */
FVM_Object *xml(FVM_Context *context, const char *input)
{
    FVM_Value arg = text(input);
    FVM_Object *out = 0;
    expect(fvm_construct(context, "XML", 1, &arg, &out) == FVM_OK && out &&
        fvm_gc_pin(context, out) == FVM_OK, "construct XML");
    return out;
}


/* EN: Verify that the first construction initializes defaults only once per prototype.
 * RU: Проверить, что первое создание устанавливает свойства прототипа ровно один раз. */
void lazy_prototype(FVM_Context *context)
{
    FVM_Value klass;
    expect(fvm_get_global(context, "XML", &klass) == FVM_OK && klass.type == FVM_VALUE_OBJECT, "XML class");
    const FVM_Value proto = read(context, klass.object, "prototype");
    expect(proto.type == FVM_VALUE_OBJECT && read(context, proto.object, "status").type == FVM_VALUE_UNDEFINED,
        "no default status before the first document");
    FVM_Object *doc = xml(context, "<first />");
    expect(read(context, proto.object, "status").type == FVM_VALUE_NUMBER, "initialize prototype on construction");
    fvm_gc_unpin(context, doc);
    int deleted = 0;
    expect(fvm_object_delete(context, proto.object, "status", &deleted) == FVM_OK && deleted,
        "delete default prototype status");
    doc = xml(context, "<second />");
    expect(read(context, proto.object, "status").type == FVM_VALUE_UNDEFINED, "preserve a deleted default");
    fvm_gc_unpin(context, doc);
}


/* [GC:] EN: Verify ordered edits, namespace lookup, cloning and the portable node graph.
 * RU: Проверить порядок правок, пространства имён, клонирование и перенос дерева. */
void tree(FVM_Context *context, FVM_Context *receiver)
{
    FVM_Object *doc = xml(context, "<?xml version=\"1.0\"?><root xmlns:p=\"urn:test\"><p:item id=\"x\">"
        "A&amp;&#x1f642;<![CDATA[<>]]></p:item><tail id=\"41\" /></root>");
    FVM_Value root = read(context, doc, "firstChild");
    expect(root.type == FVM_VALUE_OBJECT && read(context, doc, "status").number == 0, "parse XML");
    FVM_Value item = read(context, root.object, "firstChild");
    FVM_Value tail = read(context, root.object, "lastChild");
    expect(equal(read(context, item.object, "localName"), "item") &&
        equal(read(context, item.object, "prefix"), "p") &&
        equal(read(context, item.object, "namespaceURI"), "urn:test"), "qualified name");
    FVM_Value id_map = read(context, doc, "idMap");
    expect(read(context, id_map.object, "x").object == item.object &&
        read(context, id_map.object, "41").object == tail.object, "parsed idMap, including a numeric key");
    expect(read(context, item.object, "nextSibling").object == tail.object &&
        read(context, tail.object, "previousSibling").object == item.object, "sibling links");
    FVM_Value child_list = read(context, root.object, "childNodes");
    expect(read(context, child_list.object, "length").number == 2, "ordered child snapshot");
    FVM_Value item_text = read(context, item.object, "firstChild");
    expect(equal(read(context, item_text.object, "nodeValue"), "A&\xf0\x9f\x99\x82") &&
        read(context, item_text.object, "nodeType").number == 3, "entity and text kinds");
    FVM_Value args[] = {tail, item};
    call(context, root.object, "insertBefore", 2, args);
    expect(read(context, root.object, "firstChild").object == item.object, "same parent keeps the child order");
    call(context, tail.object, "removeNode");
    call(context, root.object, "insertBefore", 2, args);
    expect(read(context, root.object, "firstChild").object == tail.object &&
        read(context, root.object, "childNodes").object == child_list.object &&
        read(context, child_list.object, "0").object == tail.object, "move child and retain the live Array");
    call(context, item.object, "appendChild", 1, &root);
    expect(read(context, root.object, "parentNode").object == doc, "reject an ancestor cycle");
    FVM_Value deep;
    fvm_value_boolean(&deep, 1);
    FVM_Value copy = call(context, root.object, "cloneNode", 1, &deep);
    expect(copy.type == FVM_VALUE_OBJECT && copy.object != root.object &&
        read(context, copy.object, "parentNode").type == FVM_VALUE_NULL, "detached clone");
    expect(equal(call(context, copy.object, "toString"),
        "<root xmlns:p=\"urn:test\"><tail id=\"41\" /><p:item id=\"x\">A&amp;\xf0\x9f\x99\x82&lt;&gt;</p:item></root>"),
        "escaped serialization after moving a child");
    unsigned char *bytes = 0;
    size_t size = 0;
    expect(fvm_value_serialize(context, &root, &bytes, &size) == FVM_OK, "serialize XML graph");
    FVM_Value restored;
    expect(fvm_value_deserialize(receiver, bytes, size, &restored) == FVM_OK, "restore XML graph");
    fvm_serialized_free(bytes);
    expect(read(receiver, restored.object, "parentNode").type == FVM_VALUE_OBJECT &&
        equal(read(receiver, restored.object, "nodeName"), "root") &&
        equal(call(receiver, read(receiver, restored.object, "firstChild").object, "toString"), "<tail id=\"41\" />"),
        "restore XML callbacks and managed edges");
    FVM_Value rename = text("fruit");
    FVM_Value ignored;
    fvm_value_undefined(&ignored);
    expect(fvm_object_set(context, doc, "nodeName", &rename) == FVM_OK &&
        fvm_object_set(context, doc, "nodeName", &ignored) == FVM_OK &&
        equal(read(context, doc, "nodeName"), "fruit"), "undefined leaves the native node name intact");
    expect(fvm_gc_pin(context, tail.object) == FVM_OK, "retain old node");
    FVM_Value expand = text("persist");
    expect(fvm_object_set(context, id_map.object, "expando", &expand) == FVM_OK, "set an idMap field");
    FVM_Value malformed = text("<broken></other>");
    call(context, doc, "parseXML", 1, &malformed);
    expect(read(context, doc, "status").number == -9 &&
        read(context, root.object, "parentNode").type == FVM_VALUE_NULL, "parser status and detached old document");
    expect(read(context, doc, "idMap").object == id_map.object &&
        read(context, id_map.object, "x").object == item.object &&
        equal(read(context, id_map.object, "expando"), "persist"), "retain idMap across parseXML");
    call(context, tail.object, "removeNode");
    expect(read(context, tail.object, "parentNode").type == FVM_VALUE_NULL, "detach child");
    fvm_gc_unpin(context, tail.object);
    fvm_gc_unpin(context, doc);
}


/* EN: Hold observed owner-thread request and script events. / RU: Состояние наблюдения за загрузкой. */
struct Host
{
    char url[128];        /* Independent copy of the most recent URL. */
    unsigned long serial; /* Token supplied to the host. */
    unsigned int notices; /* Total onLoad callbacks. */
    bool success;        /* Status from the latest onLoad callback. */
};


/* EN: Capture the counted URL and token; the test owns its target for both requests.
 * RU: Сохранить URL и номер запроса; тест закрепляет объект обоих запросов. */
FVM_Result request(FVM_Context *, FVM_Object *, const char *url, size_t size, unsigned long serial, void *opaque)
{
    Host *host = static_cast<Host *>(opaque);
    expect(size < sizeof(host->url), "test URL capacity");
    std::memcpy(host->url, url, size);
    host->url[size] = 0;
    host->serial = serial;
    return FVM_OK;
}


/* EN: Verify the Boolean signature and record onLoad. / RU: Проверить тип аргумента и записать onLoad. */
FVM_Result observe(FVM_Context *, FVM_Object *, unsigned int argc, const FVM_Value *argv, FVM_Value *, void *opaque)
{
    Host *host = static_cast<Host *>(opaque);
    expect(argc == 1 && argv[0].type == FVM_VALUE_BOOLEAN, "onLoad signature");
    ++host->notices;
    host->success = argv[0].boolean != 0;
    return FVM_OK;
}


/* EN: Check form round-tripping, supersession, progress and failure through the public transport.
 * RU: Проверить формы, замещение запроса, прогресс и ошибку через открытый транспорт. */
void requests(FVM_Context *context)
{
    Host host = {{0}, 0, 0, false};
    FVM_Object *form = 0, *target = xml(context, "");
    expect(fvm_construct(context, "LoadVars", 0, 0, &form) == FVM_OK && fvm_gc_pin(context, form) == FVM_OK,
        "construct and pin LoadVars");
    FVM_Value input = text("name=hello+world&mark=%26");
    call(context, form, "decode", 1, &input);
    expect(equal(read(context, form, "name"), "hello world") &&
        equal(call(context, form, "toString"), "name=hello%20world&mark=%26"), "form encoding");
    expect(fvm_avm1_set_data_request(context, request, &host) == FVM_OK &&
        fvm_object_define_method_rooted(context, target, "onLoad", observe, &host, 0) == FVM_OK, "bind transport");
    FVM_Value url = text("first.xml");
    expect(call(context, target, "load", 1, &url).boolean, "queue first load");
    const unsigned long stale = host.serial;
    FVM_Value dest;
    fvm_value_undefined(&dest);
    dest.type = FVM_VALUE_OBJECT;
    dest.object = target;
    FVM_Value args[] = {text("receive?initial=1#end"), dest, text("GET")};
    expect(call(context, form, "sendAndLoad", 3, args).boolean &&
        std::strcmp(host.url, "receive?initial=1&name=hello%20world&mark=%26#end") == 0, "queue GET with query");
    expect(fvm_avm1_data_update(context, target, stale, FVM_AVM1_DATA_FAILED, 0, 0) == FVM_NOT_FOUND &&
        host.notices == 0, "ignore stale reply");
    expect(fvm_avm1_data_update(context, target, host.serial, FVM_AVM1_DATA_PROGRESS, 0, 2) == FVM_OK &&
        call(context, target, "getBytesLoaded").number == 2, "observe progress");
    expect(fvm_avm1_data_update(context, target, host.serial, FVM_AVM1_DATA_COMPLETE, "<ok />", 6) == FVM_OK &&
        read(context, target, "loaded").boolean && equal(call(context, target, "toString"), "<ok />") &&
        call(context, target, "getBytesTotal").number == 6 && host.notices == 1 && host.success, "complete load");
    expect(call(context, target, "load", 1, &url).boolean &&
        fvm_avm1_data_update(context, target, host.serial, FVM_AVM1_DATA_FAILED, 0, 0) == FVM_OK &&
        !read(context, target, "loaded").boolean && host.notices == 2 && !host.success, "deliver failure");
    expect(fvm_avm1_set_data_request(context, 0, 0) == FVM_OK, "disable test transport");
    fvm_gc_unpin(context, target);
    fvm_gc_unpin(context, form);
}


/* EN: Exercise old-SWF visibility through ordinary standard bindings after reloading a context.
 * RU: Проверить видимость стандартных классов после смены версии фильма в контексте. */
void versions(FVM_Context *context)
{
    unsigned char swf[] = {'F', 'W', 'S', 4, 16, 0, 0, 0, 8, 0, 0, 12, 1, 0, 0, 0};
    for (unsigned int version = 4; version <= 8; ++version)
    {
        swf[3] = (unsigned char)version;
        FVM_Value klass;
        expect(fvm_load_memory(context, swf, sizeof(swf)) == FVM_OK, "load version fixture");
        expect(fvm_get_global(context, "LoadVars", &klass) == FVM_OK &&
            klass.type == (version >= 6 ? FVM_VALUE_OBJECT : FVM_VALUE_UNDEFINED), "LoadVars visibility");
        expect(fvm_get_global(context, "XML", &klass) == FVM_OK &&
            klass.type == (version >= 5 ? FVM_VALUE_OBJECT : FVM_VALUE_UNDEFINED), "XML visibility");
        if (version >= 5)
        {
            FVM_Object *doc = xml(context, "<local id=\"t\" />");
            expect(read(context, doc, "idMap").type == (version >= 8 ? FVM_VALUE_OBJECT : FVM_VALUE_UNDEFINED),
                "versioned idMap");
            FVM_Value child = read(context, doc, "firstChild");
            expect(read(context, child.object, "localName").type ==
                (version >= 8 ? FVM_VALUE_STRING : FVM_VALUE_UNDEFINED), "versioned QName");
            fvm_gc_unpin(context, doc);
        }
    }
}
}


/* EN: Run independent sending and receiving contexts. / RU: Запустить два независимых контекста. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *first = 0, *second = 0;
    expect(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK, "runtime");
    expect(fvm_context_create(runtime, &first) == FVM_OK && fvm_context_create(runtime, &second) == FVM_OK &&
        fvm_standard_install(first) == FVM_OK && fvm_standard_install(second) == FVM_OK, "standard library");
    lazy_prototype(first);
    tree(first, second);
    requests(first);
    versions(first);
    fvm_context_destroy(second);
    fvm_context_destroy(first);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}
