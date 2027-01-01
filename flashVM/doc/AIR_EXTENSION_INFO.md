# flash.external.ExtensionInfo · AIR 50/51

[Русский](AIR_EXTENSION_INFO.ru.md) · [FRE](FRE_ADAPTER.md) · [ANE](FVM_FRE_EXTENSION_DEFER_ANE.md) · [AIR SDK](https://airsdk.dev/reference/actionscript/3.0/flash/external/ExtensionInfo.html)

Call `ExtensionContext.getExtensionInfo(id)` from an AIR 50 or 51 movie. Lookup uses the exact ID among [registrations in this VM](FVM_FRE_EXTENSION_PUBLISH.md). The result is null for an unknown ID. A malformed ID raises ArgumentError. Lookup alone never runs a callback. The type is unavailable in SWF 44 and in Player.

~~~as3
import flash.external.ExtensionContext;
import flash.external.ExtensionInfo;
var info:ExtensionInfo = ExtensionContext.getExtensionInfo("org.demo");
if (info != null && (info.isLoaded || info.load())) {
    trace(info.extensionID, info.versionNumber, info.name);
    var ctx:ExtensionContext = ExtensionContext.createExtensionContext(info.extensionID, null);
    if (ctx != null) {
        ctx.dispose();
    }
}
~~~

| Read-only field | FlashVM value |
|---|---|
| extensionID | Published ID |
| versionNumber | Verified ANE version string |
| name, description, copyright | Text from XML or null |
| isLoaded | The current registration has a working factory |
| isDynamic | The host selected delayed activation |
| inAppDescriptor | false for explicit host registrations. No application descriptor is parsed |

[XML](FVM_ANE_SELECT_PLATFORM.md) accepts at most one name, description and copyright element each. FlashVM uses the literal or first nonempty text element with xml:lang in document order and checks all remaining entries. System locale selection is pending. Registration copies the strings. For direct FRE without an ANE the version and text fields are null. Writes raise ReferenceError.

The [implementation](../src/capi/fre_info.inc) retains one object per registration and returns it on repeat queries. Calling load() or its extracted method shares one activation with loadExtension(id, null). After host close, the old text remains readable and both isLoaded and load() return false even if the ID is reused. Query again to obtain the new registration. No pointer to retired native data is held by the object.

The [AIR test](../tests/fre_air_delayed.inc) covers typing, reflection, writes, GC, repeat loads and re-registration in interpreter and JIT modes. The [ANE test](../tests/ane/fre_binding.inc) clears the input bytes before checking version, name, Russian text and attribution.
