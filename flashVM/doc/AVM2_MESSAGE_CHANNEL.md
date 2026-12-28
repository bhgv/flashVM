# Standard AS3 MessageChannel (FP11.4)

[Русский](AVM2_MESSAGE_CHANNEL.ru.md) · [Worker group](AVM2_STANDARD_WORKERS.md) · [R23](SWF13_3D_ROADMAP.md)

The channel carries detached messages between two standard Workers in the same
native group. It is not a FlashVM extension channel or a connection between
arbitrary processes. Each context gets its own pinned facade of the same stable
channel ID. Admission is FP11.4/SWF17, including bound calls and legacy callers.

| Trait | Contract |
| --- | --- |
| Worker.[createMessageChannel](AVM2_WORKER_CREATE_CHANNEL.md) | Create a directional channel from the method receiver to the specified Worker. |
| MessageChannel.[send](AVM2_MESSAGE_CHANNEL_SEND.md), [receive](AVM2_MESSAGE_CHANNEL_RECEIVE.md), [close](AVM2_MESSAGE_CHANNEL_CLOSE.md) | Bounded FIFO, cooperative wait and close/drain. |
| MessageChannel.state, messageAvailable | Read-only state string and Boolean indicating queued payloads. |
| MessageChannelState.OPEN, CLOSING, CLOSED | Read-only `open`, `closing`, `closed` strings. |
| Event.CHANNEL_MESSAGE, CHANNEL_STATE | `channelMessage` receiver notification and `channelState` endpoint phase notification, delivered by polling. |

Direct construction is forbidden. Only the sender may send; only the receiver
may receive; either may close. The primordial controller may create channels
for distinct group members; a child may create one involving itself. Self-loops
and channels with retired endpoints are rejected.

## Transport

Primitive values preserve their tags and counted strings (including NUL).
Other supported values use the existing callback-free AMF3 transport: plain
objects, dense/associative Arrays, Date, ordinary ByteArray, supported
Vector/Dictionary data, with references and cycles within one packet. Each read
decodes a new graph in the receiving heap; it does not share the sender's heap.
A direct MessageChannel value is encoded as a stable group ID rather than AMF3,
so repeated transfer resolves the same local facade. The same transport is used
for Worker shared properties. Direct [shareable ByteArray](AVM2_BYTE_ARRAY_SHAREABLE.md) values also carry a group slot ID (FP11.5); nested ByteArrays are AMF copies. Nested channel tokens, Worker facades, externalizable/aliased instances and arbitrary native resources are not supported. No guest serializers or callbacks run during transport.

Up to 64 channel identities per group, never recycled, and 64 packets per FIFO.
Each counted string or AMF3 wire packet is limited to 65536 bytes; the group
retention bound also includes queued logical payload bytes, copied SWF images
and shared properties. Packet/record metadata and transient codec allocation
have separate bounded counts and context budgets. A default send to a full FIFO
or retention exhaustion reports OUT_OF_MEMORY. A positive queueLimit waits
until the queue is below min(queueLimit,64); positive integral values and -1
are admitted. Primordial blocking waits have a 15-second deadline. Child waits
check for cancellation and retirement; native condition waits release the group
mutex. No guest callback, serialization/deserialization or join holds that lock.

Close forbids new sends, but existing messages drain in FIFO order. A closed
receive throws; an empty open nonblocking receive returns null. A decode error
consumes the dequeued item. Sender retirement closes after drain; receiver
retirement discards the queue. Notifications are delivered outside the lock,
one message notice per channel per poll, up to 64 pending notices; larger bursts
coalesce. Phase transitions may similarly coalesce. A notice may be delivered
after a direct read, so listeners test messageAvailable. Group replacement and
teardown cancel blocked children before joining. Historical exact error IDs,
timing, full AMF and physical acceptance remain open.

## Example

Primordial SWF with a loaded worker SWF in swfBytes:

```actionscript
import flash.system.Worker;
import flash.system.WorkerDomain;
import flash.system.MessageChannel;
import flash.events.Event;

var worker:Worker = WorkerDomain.current.createWorker(swfBytes);
var request:MessageChannel = Worker.current.createMessageChannel(worker);
var reply:MessageChannel = worker.createMessageChannel(Worker.current);
worker.setSharedProperty("request", request);
worker.setSharedProperty("reply", reply);
reply.addEventListener(Event.CHANNEL_MESSAGE, function(e:Event):void {
    while (reply.messageAvailable) trace(reply.receive());
});
worker.start();
request.send({answer: 42});
```

Child initialization:

```actionscript
var request:MessageChannel = Worker.current.getSharedProperty("request");
var reply:MessageChannel = Worker.current.getSharedProperty("reply");
reply.send(request.receive(true));
reply.close();
```

[ABC regression](../tests/avm2_standard_workers.cpp) uses actual native Worker
threads in interpreter and JIT. [Identity/events](../src/avm2/standard_message_channel.cpp) ·
[FIFO](../src/avm2/standard_message_queue.cpp) · [Packet codec](../src/avm2/standard_worker_packet.cpp) ·
[Public reference](https://airsdk.dev/reference/actionscript/3.0/flash/system/MessageChannel.html).
