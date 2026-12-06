# trace

Send a value to the host's diagnostic output.

## Syntax

```actionscript
trace(value);
```

## Parameter

value · Value to format as text, such as a frame number or a diagnostic message.

## Result

The call returns no value. In a Test Movie session the Output button opens the guest's trace log.

## Example

```actionscript
trace("frame " + _root._currentframe);
```
