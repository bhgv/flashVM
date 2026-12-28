# Standard Worker synchronization (FP11.5)

[Русский](AVM2_STANDARD_SYNC.ru.md) · [Worker lifecycle](AVM2_STANDARD_WORKERS.md) · [MessageChannel](AVM2_MESSAGE_CHANNEL.md) · [Roadmap R23](SWF13_3D_ROADMAP.md)

The AS3 package `flash.concurrent` provides Mutex and Condition. In FlashVM
0.2765 these synchronize independent standard Worker contexts without sharing
an AVM2 object or any GC reference. They are separate from `flashvm.Mutex`,
which is a FlashVM extension.

The current calling domain must admit FP11.5 (SWF18 or later with an appropriate
API ceiling), even if a newer domain previously captured a method or class.
The C99 compiler uses the same class-name minimum-profile catalogue. It does
not prove complete static member checking. `Mutex.isSupported` and
`Condition.isSupported` are read-only Booleans; false in detached extension
tasks, true in a standard group or a context that can establish one.

## Identity and lifetime

A group has at most 64 total Mutex/Condition records, including retired ones,
and up to 16 Worker IDs including the primordial worker. Each VM pins a
local facade on first access. A direct `setSharedProperty` or MessageChannel
packet transmits a stable native ID; reading it twice returns the same local
object. A Condition always refers to the same group Mutex. These are not AMF3
objects; embedding a synchronization object inside an AMF graph is unsupported.
No guest callback is invoked with the native group lock held.

Ownership is recursive and acquisition is FIFO. A Condition has its own FIFO;
notification transfers waiters to the associated Mutex's acquisition queue.
Normal wait completion, including an explicit timeout, reacquires the lock
and restores the recursion count. Notifications are not stored for future
waiters. Worker stop requests cancel blocked operations; an owner is reclaimed
only once its guest execution terminates. The primordial context stops and
joins children before destroying group storage. Successful root replacement
invalidates old facades.

## API reference

| Constructor/property/method | Contract |
|---|---|
| [Mutex()](AVM2_MUTEX_CREATE.md) | Create an initially unlocked recursive Mutex |
| [Mutex.lock()](AVM2_MUTEX_LOCK.md) | Wait for acquisition |
| [Mutex.tryLock()](AVM2_MUTEX_TRY_LOCK.md) | Nonblocking acquisition |
| [Mutex.unlock()](AVM2_MUTEX_UNLOCK.md) | Release one recursive level |
| [Condition(mutex)](AVM2_CONDITION_CREATE.md) | Create condition associated with mutex |
| [Condition.mutex](AVM2_CONDITION_MUTEX.md) | Read-only associated Mutex |
| [Condition.wait(timeout)](AVM2_CONDITION_WAIT.md) | Release, wait, reacquire |
| [Condition.notify()](AVM2_CONDITION_NOTIFY.md) | Transfer oldest current waiter |
| [Condition.notifyAll()](AVM2_CONDITION_NOTIFY_ALL.md) | Transfer all current waiters in order |

## Usage

```actionscript
import flash.concurrent.Mutex;
import flash.concurrent.Condition;
import flash.system.Worker;

var mutex:Mutex = new Mutex();
var changed:Condition = new Condition(mutex);
// Before starting an already-created child Worker:
child.setSharedProperty("mutex", mutex);
child.setSharedProperty("changed", changed);
// In the child, read the identities through Worker.current.
mutex.lock();
try {
    changed.notifyAll();
} finally {
    mutex.unlock();
}
```

This fragment assumes an existing child. It does not use a shared heap or
shared ByteArray; the notification is only useful for a current waiter.
Design a state predicate and protect it with the same Mutex. See the executable
[original ABC fixture](../tests/avm2_standard_sync.cpp) for coordinated startup,
three waiters, notification order and direct Condition transmission.

## Bounds and verification

Primordial blocking operations have a 15-second hard wait ceiling.
Condition timeout accepts -1 or a finite nonnegative number up to
2147483647 milliseconds; waits poll in short intervals, not a real-time clock.
Cancellation, native failure or exhaustion of the hard deadline may exit
without reacquiring: these are abnormal paths, not the Boolean timeout result.
Registry exhaustion reports an allocation failure; recursion overflow and
non-owner operations raise an IllegalOperationError. Exact historical error
IDs and the timeout ceiling require original Player acceptance.

Run `flashvm_tests_avm2_standard_sync` with the native test build.
Linux x86-64 interpreter and native JIT verified independent child execution,
mixed SWF17/18 domains, captured calls, FIFO, recursion, timeout, non-owner
errors, stable identity, GC, cancellation and root replacement. Hardware and other OS/architecture acceptance remain open.
[Local ByteArray CAS](AVM2_BYTE_ARRAY_ATOMIC.md) is implemented separately;
shared ByteArray and cross-worker CAS remain open.

[Facade implementation](../src/avm2/standard_sync.cpp) ·
[Native wait implementation](../src/avm2/standard_sync_wait.cpp).
