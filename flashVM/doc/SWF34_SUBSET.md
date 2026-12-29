# SWF34 and Flash Player 23 (R35)

[Русский](SWF34_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) ·
[SWF33](SWF33_SUBSET.md) · [API profiles](AVM2_API_PROFILE.md)

<a id="targets"></a>
## v0.2847 — SWF34, FP23 and local AVM2 policy

AUTO selects FP23 (2300) for SWF34. The shared player, C99 Coco/R compiler,
SWL 0.3.47 and Dis IDE selector admit this target. The two-engine tests
cover 37,856 plan pairs, 264 compiler movies and 74/52 linker files with
and without ZWS. The [FP23 SDK delta](PLAYERGLOBAL_FP20_30.csv) records
the changes in the supplied SDK. These changes do not imply a new
flash.system.Security member.

### Local content

[Choose the sandbox before loading](FVM_CONTEXT_SET_AVM2_LOCAL_SANDBOX.md).
The [AVM2 fixture](../tests/avm2_local_sandbox.cpp) creates independent
SWF33/34 domains. It verifies all four host settings, capped APIs,
Security.sandboxType, VFS queue length, error 2148, ExternalInterface
callbacks, and the actual child source supplied to the socket policy.
A deny-only host probe prevents TCP traffic. A second [test](../tests/avm2_shared_byte_array.cpp)
exercises shared snapshots, replacement after a malformed movie and
Worker isolation. The legacy bridge now uses the SWF8 visibility mask
for every newer container. This restores previously hidden host services.

Scope is the listed AVM2 entry points. The host still controls providers
and the identity of every movie. Browser trust configuration, complete
transport/redirect handling, AVM1-wide policy and comparison with
historical browser and projector builds remain open.
