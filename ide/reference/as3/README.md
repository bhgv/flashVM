# AS3 reference data

[Русский](README.ru.md)

The DesktopIDE packer builds one English and one Russian Markdown article per
catalogued callable or constant. The reader opens the files from the same
topic ZIPs as the rest of the IDE help. An authored Markdown article takes
precedence over the page generated for its declaration.

`player9.tsv` contains declaration facts from the Adobe Flash Player 9.0
`playerglobal.swc` mirrored in [nexussays/playerglobal at fef5602](https://github.com/nexussays/playerglobal/tree/fef560243029214656d83fc673be0267a1ea0816/9.0).
The input SHA-256 is `52283ec8b3b29de31f3523c8a69e272303a3ff031d4509d62b960a7e33c15b1f`.
The table records public names, parameter types and defaults, return types,
static or instance scope, and literal constants from the SWC's ABC metadata.
The mirrored SDK's [license notice](https://github.com/nexussays/playerglobal/tree/fef560243029214656d83fc673be0267a1ea0816#license-notice)
applies to the SDK. No SDK binaries or Adobe prose are packaged here.

`flashvm.tsv` adds declarations from the local native bindings and documented
extensions, including a few display and event names outside that SDK edition.
An instance constant whose value is set by the runtime when creating an object
has a type and no literal. The table describes callable syntax. Runtime support
for optional host services depends on the embedding and available features.

The registered signature feeds the API shelf, the parameter table, and the ZIP
article. Put AS3-specific explanations and complete examples in
[as3_reference_examples.py](../../as3_reference_examples.py). The shared article
renderer supplies typed call-site examples for methods without a dedicated
example. The package build rejects an undocumented callable or constant
without a checked declaration.
