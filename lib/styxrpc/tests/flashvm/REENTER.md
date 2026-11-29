# Call a live module from its own reverse file callback

[Русский](REENTER.ru.md) · [Loading Dis modules](../../../../flashVM/doc/STYX_RPC_LIVE_DIS.md) · [C SDK owner step](../../reference/server_owner_step_for.md)

1. The [runner](reenter_pair.b) starts the SWF on the existing paired session. The [ActionScript entry point](reenter_pair.as) loads a live Dis image and registers a two-byte reverse read callback at `/roundtrip/answer`.
2. ActionScript calls `ask(5)`. The [Limbo module and export declarations](reenter_library.b) show how `ask` opens the callback through the DisVM reverse VFS mount.
3. The [ActionScript callback](reenter_callback.as) calls the same loaded proxy's independent `bump: fn(int): int` and `caption: fn(string): string` exports. It returns the scalar and the string length as the file's two bytes. The original call stays pending. The write callback takes byte 33 and confirms that the same nested scalar export returns 34.
4. Limbo returns 4216 using both bytes. ActionScript checks the result, calls the proxy again, removes the reverse node, unloads the proxy and creates a completion marker. Limbo prints `PASS native reenter RPC paired VMs` after the marker appears.

The script then calls `caption("outer")`. It enters the same read callback again, which calls `caption("probe")` on the same loaded proxy. The first `caption` is waiting in descriptor I/O, so DisVM assigns the second to a temporary worker. The outer call returns `round:4216`. Each invocation owns its reply and cancellation scope. The legacy narrow scalar grammar still serializes a given export. Serialize operations on the same open callback fid and keep both the reverse node and the loaded proxy alive until the outer call finishes.

Run `ctest --test-dir <build> -R 'styxrpc-native-reenter' --output-on-failure` in an enabled paired StyxRPC build.
