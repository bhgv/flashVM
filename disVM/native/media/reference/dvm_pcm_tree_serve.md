# dvm_pcm_tree_serve

[Русский](dvm_pcm_tree_serve.ru.md) · [API](../REFERENCE.md)

Serve ordinary audio files over a delegated connection.

## Syntax

```c
#include "pcm_tree.h"

StyxRpcServer *dvm_pcm_tree_serve(DvmPcmTree *tree, struct RemotePhy *phy);
```

Library: `disvm_pcm_tree`.

## Contract

tree: live publication, borrowed; phy: owned connected RemotePhy, consumed on success or failure. Returns owned ordinary server or NULL; installs deferred cancellation for audio only. Call on the owner; step/destroy on that owner. Keep tree alive until server destruction including workers/fids. No listener or negotiation of additional rights.

## Example fragment

```c
StyxRpcServer *server = dvm_pcm_tree_serve(tree, phy);
if (server) {
    while (styxrpc_server_step(server)) { }
    styxrpc_server_destroy(server);
}
```

[Build and availability](../README.md) · [Working example](../TUTORIAL.md)
