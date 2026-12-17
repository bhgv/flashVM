/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind URLRequest fields and validate requests for mounted VFS reads.
 * RU: Связать поля URLRequest и проверять запросы чтения из смонтированной VFS.
 */
#ifndef FVM_AVM2_URL_REQUEST_HPP
#define FVM_AVM2_URL_REQUEST_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Make a request in context using the optional URL in args, and return it through out.
 * RU: Создать запрос в context с необязательным URL из args и вернуть его через out. */
FVM_Result construct_url_request(FVM_Context *context, size_t count, const FVM_Value *args, FVM_Value &out);


/* EN: Read a public member by its counted name from an authenticated request.
 * RU: Прочитать открытый член по имени с длиной из проверенного запроса. */
FVM_Result read_url_request(FVM_Object &request, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Validate a value for name before replacing it on request. Unknown names return NOT_FOUND.
 * RU: Проверить значение name перед заменой в request. Неизвестные имена дают NOT_FOUND. */
FVM_Result write_url_request(FVM_Object &request, const FVM_Value &name, FVM_Value value);


/* EN: Borrow the path for a VFS read. Reject unsupported transport options before queuing work.
 * RU: Заимствовать путь чтения VFS. Отклонить неподдерживаемые параметры транспорта до постановки в очередь. */
FVM_Result url_request_vfs_path(FVM_Object &request, FVM_Value &out);
}
#endif
