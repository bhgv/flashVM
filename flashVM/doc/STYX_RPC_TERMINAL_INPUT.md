# Delegate a terminal window to DisVM

[Русский](STYX_RPC_TERMINAL_INPUT.ru.md) · [Paired input](STYX_RPC_PLAYER_INPUT.md) · [SDL2 provider and API](../../disVM/native/media/SDL_INPUT.md)

## Architecture

A paired presentation terminal owns its window, not the guest's input authority. Use two independently connected streams. The existing paired stream carries playback control and the reverse DisVM namespace. The second stream exports a DVI1 tree from the same window host; DisVM mounts it, then routes guest reads through its reverse namespace.

```text
SDL owner -> DVI1 provider -> Styx (second stream)
                                    |
                            DisVM /terminal-input
                                    |
                       reverse VFS (paired stream)
                                    |
                          FlashVM worker -> VM owner
```

The SDL owner never reads its own publication on behalf of the guest. The caller chooses both the mount and the exact granted paths. Nothing creates a terminal input grant implicitly. If the mount or grant is missing, no key, mouse, touch or committed-text callbacks arrive through the old direct SDL route.

## Start

Build the [windowed paired player](STYX_RPC_PLAYER.md#start-the-two-owners) with CMake 3.10, the existing SDL2 source dependency and the hosted DisVM/Styx SDK. Run both owners under a supervisor with two socketpairs. The numbers below are example inherited file descriptors in the respective processes, not commands to run in unrelated shells:

```sh
flashvm_styx_player --fd 3 --window --no-jit \
    --terminal-input-fd 5 --input terminal-input/input terminal-input/inputctl 2

disvm --styx-mount-fd 4 --at /flash \
    --library-fd 6 --library-at /terminal-input -- \
    --native-spawn --no-jit controller.dis
```

FDs 3/4 are opposite ends of the first pair and 5/6 are opposite ends of the second. Close supervisor copies after spawning. The controller's [upload and start](STYX_RPC_PLAYER.md#start-the-two-owners) are unchanged; the input tree exists even before the first movie. The third `--input` argument is exactly the declared simultaneous touch capacity (0–16). Choose paths relative to DisVM's namespace root. DisVM can bind the exported tree at any authorized path or refuse it.

`--terminal-input-fd FD` requires a connected stream distinct from the main connected FD (including duplicates), `--window`, an explicit `--input` grant and a single DisVM session. It also works with the player's single TCP listen/connect transport if a separate provider FD was inherited. It is not a daemon, FlashVM peer or headless option. Invalid configuration exits with an error; no implicit grant or fallback. The provider owns the FD on start and withdraws, shuts down and joins its server before freeing state.

## Window lifecycle

The input server starts unbound. When the owner creates or updates the movie window it binds the provider using the actual selected SDL window, stage extent and initial focus; scene generation changes detach before input polling. Rebinding discards old queued transitions and resets a live reader. The worker's separate generation check fences input already in flight. Resize calculations use the displayed Stage viewport, including fractional scale and authored origin, or already normalized SDL logical coordinates; they are not drawable pixels. Only the owner calls SDL video/text APIs. Committed text admission requires editable movie focus and an admitted data fid. SDL preedit and gestures remain unsupported by DVI1. Close, failure or disconnect do not implicitly enable direct input. See [explicit route selection and handover](STYX_RPC_PLAYER_INPUT.md#select-the-input-route).

## Reproduce the test

The [supervisor](../tests/styxrpc/terminal_input.py) creates both connections and source-generates an AVM1 SWF with Key/Mouse listeners. The [Limbo controller](../tests/styxrpc/terminal-input.b) verifies the metadata before upload, starts the movie and reads control metadata again while the movie has an idle input reader. The [test-only SDL wrapper](../tests/styxrpc/player-terminal-input-probe.c) sends focus, motion at (41,23), A down/up through the normal SDL event queue; no test-only injection is built into the production player.

Configure a Linux native window build with:

```sh
# In the already configured FlashVM build directory:
cmake /absolute/path/flashVM/flashVM \
  -DFVM_DVM_INPUT_RUNTIME=/absolute/path/disvm \
  -DFVM_DVM_INPUT_LIMBO=/absolute/path/limbo-bootstrap
cmake --build . --target flashvm_terminal_input_probe
ctest --output-on-failure -R '^flashvm_terminal_input_'
```

The interpreter/JIT tests require the actual SWF callbacks in order, exactly once, with X=41. The authored-origin test shifts the SWF left bound to 10 and requires X=51 for the same event. The denied-path test injects in the same window but deliberately grants a nonexistent data file: no input callbacks may appear; it also checks rejection of a duplicated main FD. This uses Linux SDL dummy and real DisVM, not physical devices or an Android/Windows/macOS acceptance run.

The [old IDE hostInput FIFO](STYX_RPC_HOST_INPUT.md), clipboard, window-specific controls, IME composition, gestures and physical acceptance still need their own migration and tests. The standalone player remains independent.
