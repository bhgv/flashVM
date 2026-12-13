# fir_source_abc_class

[Русский](fir_source_abc_class.ru.md) · [Declaration](../include/fir_abc_class.h) · [Implementation](../compiler/source_abc_module.inc)

Call `fir_source_abc_class(input, entry, unit, declarations, error, capacity,
diagnostic)` with `fir1_source_api` and `fir1_io`. The function reads the
borrowed UTF-8 `input` stream and writes marked FIR to the borrowed `entry`
stream. `unit` receives the copied imports and export. A class without
`extends` has the native `Object` base. An authored superclass
sets `FIR_ABC_AUTHORED_BASE` and supplies its qualified name and coordinates.
An interface uses `FIR_ABC_INTERFACE`. Its methods have
`abstract_member` set and no body. `unit.interfaces` retains the qualified
names and coordinates of direct interface dependencies.
`declarations` is
writable storage for the explicit constructor, slots and method streams.
Pass fresh storage or first [dispose the previous class](fir_abc_class_dispose.md).
With NULL declarations, the single-body profile applies.

For a class with an explicit constructor, use the owned constructor stream
in `declarations`. Otherwise the entry stream supplies the implicit
constructor. `constructor_parameters` counts all Number formals and
`constructor_defaults` holds the trailing numeric literals in source order.
The FIR retains the arguments to a leading `super(...)`. Each method stream contains a complete FIR module with its
own local bindings and authored line markers. Public method declarations
retain their `override` marker. The `accessor` field identifies a Number getter or
a one-Number void setter in a class or interface. The caller retains the
entry stream and owns the successful declaration table.
`wildcard_parameters` marks the ordinary method parameters declared with
`*`. The source adapter exposes those parameters as read-only bindings.
[Parameter declaration](../compiler/source_project.c) ·
[Member metadata](../include/fir_abc_class.h)

The call returns 1 on success. On failure it closes staged member streams
and preserves the parsed export name for locating bad dependencies. The
optional `error` buffer holds `capacity` bytes. An optional `diagnostic`
receives the first source coordinates. A final I/O error can leave a
prefix in the caller stream. Serialize calls with the other source parser
entries. Link a successful result with [fir_abc_document](fir_abc_document.md).
