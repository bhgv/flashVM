/* Copyright (c) 2027 bhgv
 * EN: Read immutable ExtensionInfo fields and query the current registration.
 * RU: Читать неизменяемые поля ExtensionInfo и состояние текущей регистрации.
 */


/* [GC:] EN: receiver roots a typed metadata object. Return null for text
 * absent from the supported descriptor. Host registrations do not consume
 * an application descriptor. Method binding proceeds on NOT_FOUND.
 * RU: receiver удерживает объект метаданных. Для отсутствующего текста
 * вернуть null. Регистрации хоста не читают дескриптор приложения.
 * При NOT_FOUND поиск связанного метода продолжается. */
FVM_Result read_extension_info(FVM_Context *context, const FVM_Value &receiver,
    const FVM_Value &name, FVM_Value &out)
{
    if (core_name(name, "isLoaded"))
    {
        return fvm_fre_air_info_state(context, receiver.object, false, out);
    }
    if (core_name(name, "extensionID"))
    {
        out = load_slot(receiver.object, LibraryFirst);
    }
    else if (core_name(name, "versionNumber"))
    {
        out = load_slot(receiver.object, LibrarySecond);
    }
    else if (core_name(name, "isDynamic"))
    {
        out = load_slot(receiver.object, LibraryThird);
    }
    else if (core_name(name, "inAppDescriptor"))
    {
        fvm_value_boolean(&out, 0);
    }
    else if (core_name(name, "name"))
    {
        out = load_slot(receiver.object, LibraryFourth);
    }
    else if (core_name(name, "description"))
    {
        out = load_slot(receiver.object, LibraryFifth);
    }
    else if (core_name(name, "copyright"))
    {
        out = load_slot(receiver.object, LibrarySixth);
    }
    else
    {
        return FVM_NOT_FOUND;
    }
    return FVM_OK;
}
