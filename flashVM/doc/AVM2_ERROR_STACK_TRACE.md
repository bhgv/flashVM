# Error.getStackTrace

[Русский](AVM2_ERROR_STACK_TRACE.ru.md) · [SWF 9 library coverage](SWF9_COMPLETION.md#tested-player-9-members)

`Error.getStackTrace():String` reports the saved exception stack in a
debugger player. FlashVM implements the Flash Player 9 release behavior.
A native Error instance returns `null`. The interpreter and JIT return the
same value for a direct call or a bound method.

The method takes no arguments. An indirect call with extra arguments raises
ArgumentError #1063. A call runs on the script's owner thread, returns a scalar
and leaves the Error's message and ID intact. The call does not wait on I/O.
The Adobe debugger player's stack capture and formatting remain open.

### Error message templates

`Error.getErrorMessage(id:int)` returns the English AVMplus core template
with its `Error #id` prefix. A number absent from the bundled table returns
the prefix alone. `Error.throwError(type:Class, id:uint, ...values)` expands
the template's numbered placeholders, constructs the selected class with
the message and ID, and throws its value. Missing substitution values expand
to empty strings.
[Implementation](../src/avm2/error_messages.cpp) · [Bundled templates](../external/avmplus_errors/README.md)

```actionscript
try
{
    flash.utils.getDefinitionByName("demo.Missing");
}
catch (error:ReferenceError)
{
    trace(error.errorID);          // 1065
    trace(error.getStackTrace());   // null
}
```

`getDefinitionByName` searches the visible application domains. The error
text for a missing public definition includes its short name. The library
fixture checks the method extracted into a `Function`, its arity and the
error ID alongside the independent typed catches. [Native call](../src/avm2/host_bindings.cpp) ·
[Definition lookup](../src/avm2/reflection.cpp) ·
[Library fixture](../tests/fixtures/avm2/demo/Player9LibraryMovie.as) ·
[Reference build](SWF9_COMPLETION.md#reference-sources-rebuilt-as-swf-9)
