/* Copyright (c) 2026 bhgv
 * EN: Test-only isolated arena for exercising native ByteArray consumers without a Worker group.
 * RU: Изолированная тестовая арена для нативных потребителей ByteArray без группы Worker.
 */
#ifndef FVM_TEST_SHARED_NATIVE_FIXTURE_HPP
#define FVM_TEST_SHARED_NATIVE_FIXTURE_HPP
#include "../src/avm2/byte_array_shared.hpp"

namespace avm2_test
{


/* EN: Move a freshly prepared local fixture into a retained native slot.
 * Release the initial arena and publishing references; only the facade is left.
 * This intentionally tests native access independently of guest profile admission.
 * RU: Перенести подготовленный локальный образец в удерживаемый нативный слот.
 * Освободить исходную и публикующую ссылки; остаётся только представление.
 * Проверяем нативный доступ отдельно от гостевого допуска профиля. */
inline bool share_native_fixture(fvm_avm2::ByteArray &bytes, size_t limit)
{
    fvm_avm2::SharedByteArena *arena=new fvm_avm2::SharedByteArena(limit);
    size_t id=0;
    const bool published=arena->ready() && arena->publish(bytes.data,false,id)==FVM_OK;
    const bool attached=published && bytes.attach_shared(*arena,id)==FVM_OK;
    if (published)
    {
        arena->release();
    }
    arena->release();
    return attached;
}
}
#endif
