# Limbo scripts

[Русский](SCRIPT.ru.md)

Save Limbo source with a `.bs` suffix. Use ordinary Limbo declarations,
function definitions and includes. Executable statements outside a
function run in order in the implicit entry. The compiler supplies the
module declaration and entry signature.

```limbo
include "sys.m";

sys: Sys = load Sys Sys->PATH;
sys->print("%s: %s\n", ARGS[0], greet(ARGS[1:]));

greet(names: array of string): string
{
    if (len names == 0) {
        return "Hello!";
    }
    return "Hello, " + names[0] + "!";
}
```

Save this example as `hello.bs` and run it in Inferno `sh` or the
paired IDE's **Build → Term**.

```sh
./hello.bs 'two words'
sh hello.bs Ada
./hello.bs Ada >out >[2]err
```

`ARGS` is an `array of string` available in declared functions too.
`ARGS[0]` holds the script name as invoked. The remaining elements are
the shell's arguments. The script inherits descriptors `0`, `1` and `2`
with their redirections. Use `Sys->fildes`, `read`, `print` and `fprint`
as in Limbo modules. Read permission is sufficient to run `./hello.bs`.

Two runnable examples in `compiler/limbo/examples` read a [shell argument](examples/hello.bs)
and [standard input](examples/stdin.bs). Run them from that directory in Inferno `sh`.

```sh
./hello.bs 'two words'
echo 'text from a pipe' | ./stdin.bs
```

Functions and explicit typed declarations have module scope. Bindings
introduced with `:=` among executable statements have entry-local scope.
An initializer such as `sys: Sys = load Sys Sys->PATH;` runs where it
appears in the script, after `ARGS` is set up. A declaration with several
names evaluates its initializer once and assigns the result to all names.

Each invocation reads the current file through the DisVM namespace.
Coco/R, FIR and the NC64 linker produce an image and a source map. DisVM
loads the image in memory and interprets the script code. The compiler
preserves function calls for the backtrace. The workspace holds the source.

Compilation errors go to stderr. An exception that leaves the script
also prints a backtrace with function and method names, source lines and columns.
The implicit entry appears as `<script>`. From the
IDE terminal, the editor opens the corresponding file, selects the
location and shows the message inside the window. A line-only diagnostic
selects the line. If an open buffer differs from the file, the build log
shows the diagnostic.

Each compiler input and the expanded module have a 2 MiB limit. Running
scripts uses the packaged `limbo-native` and `include/limbo` SDK.
