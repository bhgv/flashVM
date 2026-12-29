# SWF38 and Flash Player 27 (R39)

[Русский](SWF38_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) ·
[SWF37](SWF37_SUBSET.md) · [API profiles](AVM2_API_PROFILE.md)

<a id="targets"></a>
## v0.2852 — SWF38 and approved audio output changes

The shared AS3 and AVM2 catalogue admits AudioDeviceManager, AudioOutputChangeReason and AudioOutputChangeEvent starting at SWF38 with FP27 or higher. Each calling movie keeps its own ceiling. The networking property networkDownVerificationUrl in the FP27 SDK delta remains deferred.

### Host integration

On the idle owner thread include `flashvm/audio_output.h`. Expose only devices the movie may discover. Keep a private mapping of indices to real device IDs even if labels repeat.

```c
const char *labels[] = {"Speakers", "USB"};
FVM_Result status = fvm_audio_output_configure(context, 2, labels, 0, select_device, userdata);
```

The function copies up to 256 ordered, nonempty UTF-8 labels of at most 1024 bytes each. The selected index is zero-based. Publish an empty list with count 0, names NULL and selected -1. Invalid input or reentry gives [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). A staging allocation failure gives [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). Both preserve the prior list. Keep userdata alive until replacement or VM teardown. A null callback disables selection. The callback `FVM_Result select_device(void *userdata, unsigned int index)` must verify permission, switch the actual output and return [FVM_OK](../include/flashvm/flashvm.h#L44) only on success. Avoid VM reentry.

### ActionScript

```as3
var output:AudioDeviceManager = AudioDeviceManager.audioDeviceManager;
output.addEventListener(AudioOutputChangeEvent.AUDIO_OUTPUT_CHANGE, changed);
function changed(e:AudioOutputChangeEvent):void {
    trace(e.reason, output.selectedDeviceIndex, output.deviceNames);
}
```

Import the two classes from flash.media and flash.events. Test AudioDeviceManager.isSupported before enabling a selector. The manager is a singleton per context. Every deviceNames read returns a separate Array. Set selectedDeviceIndex from a trusted native input handler. An unauthorized or declined switch raises IllegalOperationError 2176. An invalid index raises RangeError 2006. Identical choices skip the callback. A successful switch sends userSelection. An updated host list or selection sends deviceChange. Identical snapshots are silent. Listeners see the committed state, so even a listener error after publication leaves that state in force. Nested changes are refused. See `tests/avm2_audio_output.cpp` for mixed movies, collection, denial and event cloning.

[AudioDeviceManager](https://airsdk.dev/reference/actionscript/3.0/flash/media/AudioDeviceManager.html) · [AudioOutputChangeEvent](https://airsdk.dev/reference/actionscript/3.0/flash/events/AudioOutputChangeEvent.html) · [FP27 SDK](PLAYERGLOBAL_FP20_30.csv).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_audio_output_configure` | function | [include/flashvm/audio_output.h:29](../include/flashvm/audio_output.h#L29) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
