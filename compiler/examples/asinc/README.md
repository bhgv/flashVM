# Contextual `asinc` source fixture

[Русский](README.ru.md) · [Contract/status](../../ASINC.md)

[captured.as](captured.as) is fully commented and accepted by the generated
AS1/AS2/AS3 **syntax** frontends. It illustrates a named function, a block, lexical
references and an expression handle. It exercises syntax frontends and the
numeric FIR profile's diagnostics. For a test executed in FlashVM, use
[the AS1 and AS2 task guide](../../../flashVM/doc/ASINC_TASK.md).

```sh
as1_parse captured.as
as2_parse captured.as
as3_parse captured.as
fir1_source as2 --input captured.as output.fir --diagnostics-json
```

The first three commands succeed. The last reports a semantic
`lexical-closure/task lowering` diagnostic at the first `asinc` prefix and
preserves any existing `output.fir`.
