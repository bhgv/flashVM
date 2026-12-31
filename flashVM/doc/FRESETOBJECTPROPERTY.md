# FRESetObjectProperty

[Русский](FRESETOBJECTPROPERTY.ru.md) · [FRE adapter](FRE_ADAPTER.md#properties) · [API index](API_INDEX.md)

Replace an existing own public data property without executing ActionScript.

```c
#include "flashvm/fre_values.h"
FREResult FRESetObjectProperty(FREObject object, const uint8_t *propertyName,
    FREObject value, FREObject *thrownException);
```

Link with flashvm. `object` is a callback-local ordinary Object token.
`propertyName` is the [same bounded UTF-8 name](FREGETOBJECTPROPERTY.md).
`value` is a current local token (NULL writes ActionScript null); no conversion.
`thrownException` may be NULL and remains unchanged because no script runs.

FRE_OK replaces the existing value through the GC write barrier. String
values enter VM storage before publication and their copied bytes including NUL
consume the remaining callback budget. Do not retain tokens across callbacks.
No allocation of new property slots, no inherited lookup, and no getters,
setters, coercion or watchers. FRE_READ_ONLY for a read-only own property.
FRE_NO_SUCH_NAME, FRE_TYPE_MISMATCH, FRE_INVALID_OBJECT, FRE_INVALID_ARGUMENT,
FRE_WRONG_THREAD, FRE_ILLEGAL_STATE and FRE_INSUFFICIENT_MEMORY follow the read
contract; work-budget refusal is FRE_ILLEGAL_STATE. Failure does not change
the property or exception output. Use only in the active owner callback.

## Example

Inside a registered callback with argc and argv:

```c
FREObject score;
if (argc == 1 && FRENewObjectFromInt32(42, &score) == FRE_OK &&
    FRESetObjectProperty(argv[0], (const uint8_t *)"score", score, NULL) == FRE_OK)
{
    return argv[0];
}
return NULL;
```

[FREGetObjectProperty](FREGETOBJECTPROPERTY.md) · [Tests](../tests/fre_properties.cpp) · [Implementation](../src/capi/fre_properties.cpp) · [Declaration](../include/flashvm/fre_values.h#L248)
