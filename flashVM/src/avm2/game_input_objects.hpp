/* Copyright (c) 2026 bhgv
 * [GC:] EN: Private managed slots and identity helpers for GameInput devices.
 * RU: Закрытые управляемые поля и идентичность устройств GameInput.
 */
#ifndef FVM_AVM2_GAME_INPUT_OBJECTS_HPP
#define FVM_AVM2_GAME_INPUT_OBJECTS_HPP /* Internal slots guard / Защита полей. */
#include "library_values.hpp"
#include "flashvm/game_input.h"

namespace fvm_avm2
{


/* EN: No native resource pointer is retained in device/control values.
 * RU: В значениях устройств/контролов нет нативных указателей на ресурсы. */
enum GameInputSlot
{
    GameDeviceHandle = LibraryFirst, /* Connection token / Маркер подключения. */
    GameDeviceEnabled = LibrarySecond, /* Requested guest-enable flag / Запрошенный флаг гостя. */
    GameDeviceId = LibraryThird, /* Copied managed ID / Управляемое ID. */
    GameDeviceName = LibraryFourth, /* Copied managed name / Управляемое имя. */
    GameDeviceCount = LibraryFifth, /* Immutable control count / Число контролов. */
    GameDeviceControlFirst = LibrarySixth, /* Strong control edges / Ссылки на контролы. */
    GameDeviceInterval = GameDeviceControlFirst + FVM_GAME_INPUT_MAX_CONTROLS, /* Requested ms / Интервал мс. */
    GameControlDevice = LibraryFirst, /* Strong parent edge / Ссылка на устройство. */
    GameControlIndex = LibrarySecond, /* Zero-based descriptor index / Индекс описания. */
    GameControlId = LibraryThird, /* Copied control ID / Копия ID. */
    GameControlMin = LibraryFourth, /* Immutable lower bound / Нижний предел. */
    GameControlMax = LibraryFifth /* Immutable upper bound / Верхний предел. */
};


/* EN: Read an exact connection token from a native device's internal slot.
 * RU: Прочитать точный маркер подключения из закрытого поля устройства. */
FVM_GameInputHandle game_device_handle(FVM_Object &device);


/* EN: Test native connection, host usability and guest enable state without guest execution.
 * RU: Проверить подключение, доступность и enabled без входа в гостевой код. */
bool game_device_enabled(FVM_Object &device);


/* [GC:] EN: Copy descriptors and publish one device identity per connection.
 * The context roots connected devices; detach removes only that root.
 * RU: Копировать описания и опубликовать одну идентичность на подключение.
 * Контекст удерживает живые устройства; detach удаляет только этот корень. */
FVM_Result game_device_value(FVM_Context *context, const FVM_GameInputDeviceInfo &info, FVM_Value &out);
}
#endif
