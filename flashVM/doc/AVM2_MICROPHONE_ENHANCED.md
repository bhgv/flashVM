# FP10.3 · Enhanced microphone capture

[Русский](AVM2_MICROPHONE_ENHANCED.ru.md) · [Capture](AVM1_MICROPHONE.md) · [AS3 tutorial](../examples/actionscript/swf12_enhanced_microphone/README.md) · [API index](API_INDEX.md)

Ordinary microphone capture uses the single active host source, with existing
gain, activity, publication and monitoring. Enhanced capture adds a separate
capability: a host can attach an **initialized** acoustic echo or voice
processing adapter to that source. No microphone is opened by the guest API.
No adapter is inferred from the previous playback correlation suppressor.

The historical interface is admitted in SWF 12 with FP10.3, not SWF 9–11 or
lower explicit profiles. Both interpreter and JIT call the same C boundary.

## ActionScript interface

| Name | Contract |
| --- | --- |
| `Microphone.getEnhancedMicrophone(index:int=-1):Microphone` | Returns the same active microphone as getMicrophone for index -1/0, only if an enhanced adapter is available. Other indices and absent adapter return null. |
| `Microphone.enhancedOptions:MicrophoneEnhancedOptions` | Reads a new independent snapshot of confirmed settings, or null without an adapter. Assignment validates and copies a request; it does not immediately apply device settings. |
| `new MicrophoneEnhancedOptions()` | Initial mode fullDuplex, echoPath 128 ms, nonLinearProcessing true, isVoiceDetected -1. |
| `echoPath:int` | Requested echo path in milliseconds (128 or 256). |
| `mode:String` | One of MicrophoneEnhancedMode constants, also supported by the actual adapter. |
| `nonLinearProcessing:Boolean` | Request nonlinear processing. |
| `isVoiceDetected:int` | -1 unavailable/disabled, 0 no voice, 1 voice. A host may report measured VAD separately. |

Constants: OFF = "off", FULL_DUPLEX = "fullDuplex", HALF_DUPLEX =
"halfDuplex", HEADSET = "headset", SPEAKER_MUTE = "speakerMute".
A newly created options record is not a device; a device's initial settings
come from its owner adapter. A setter without an enhanced adapter does not
install one. Invalid or unsupported submitted settings are rejected. The
retrieved records do not share native state.

## Owner boundary

Include `flashvm/avm1_microphone.h`, link FlashVM. All structures are
copied C89 values, no guest object pointers persist in the adapter request.

1. Register the real source with [fvm_avm1_set_microphone_source](FVM_AVM1_SET_MICROPHONE_SOURCE.md).
2. Initialize the actual DSP/device on the host. Advertise the supported modes
   and applied configuration with [fvm_avm1_microphone_enhanced_adapter](FVM_AVM1_MICROPHONE_ENHANCED_ADAPTER.md).
3. During guest execution [fvm_avm1_microphone_enhanced_read](FVM_AVM1_MICROPHONE_ENHANCED_READ.md)
   reads the last confirmed settings, and
   [fvm_avm1_microphone_enhanced_request](FVM_AVM1_MICROPHONE_ENHANCED_REQUEST.md)
   copies the latest proposed change.
4. Between guest calls, [fvm_avm1_microphone_enhanced_take](FVM_AVM1_MICROPHONE_ENHANCED_TAKE.md)
   retrieves the latest request and a ticket. Apply processing on the owner
   adapter, then acknowledge via
   [fvm_avm1_microphone_enhanced_complete](FVM_AVM1_MICROPHONE_ENHANCED_COMPLETE.md).
   Reject failure with null. Process and acknowledge a taken request before
   the next guest call, or cancel stale asynchronous work before changing the
   physical processor; the VM rejects stale acknowledgements but cannot undo
   an external device mutation.
5. [fvm_avm1_microphone_enhanced_report_voice](FVM_AVM1_MICROPHONE_ENHANCED_REPORT_VOICE.md)
   updates measured voice status at an owner safe point. Deliver actual
   processed PCM via [fvm_avm1_microphone_frame](FVM_AVM1_MICROPHONE_FRAME.md).
   The old correlation suppressor is bypassed while a confirmed enhanced
   mode is non-OFF, avoiding repeated attenuation.
6. Replacing/revoking the source resets capability and invalidates tickets.
   Stop the previous physical device before feeding the replacement.

The C API is also available to alternate application hosts, including a future
DisVM adapter. The example verifies negotiation, not acoustic effectiveness.
No concrete hardware/OS AEC implementation is claimed by this interface.

Historical reference: [AIR SDK AS3 MicrophoneEnhancedOptions](https://airsdk.dev/reference/actionscript/3.0/flash/media/MicrophoneEnhancedOptions.html).

Scope acquisition by movie URL — [fvm_avm2_set_camera_source_for_movie](AVM2_CAPTURE_GRANTS.md) · [fvm_avm2_set_microphone_source_for_movie](AVM2_CAPTURE_GRANTS.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_enhanced_adapter` | function | [include/flashvm/avm1_microphone.h:140](../include/flashvm/avm1_microphone.h#L140) |
| `fvm_avm1_microphone_enhanced_complete` | function | [include/flashvm/avm1_microphone.h:180](../include/flashvm/avm1_microphone.h#L180) |
| `fvm_avm1_microphone_enhanced_read` | function | [include/flashvm/avm1_microphone.h:150](../include/flashvm/avm1_microphone.h#L150) |
| `fvm_avm1_microphone_enhanced_report_voice` | function | [include/flashvm/avm1_microphone.h:187](../include/flashvm/avm1_microphone.h#L187) |
| `fvm_avm1_microphone_enhanced_request` | function | [include/flashvm/avm1_microphone.h:160](../include/flashvm/avm1_microphone.h#L160) |
| `fvm_avm1_microphone_enhanced_take` | function | [include/flashvm/avm1_microphone.h:170](../include/flashvm/avm1_microphone.h#L170) |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:64](../include/flashvm/avm1_microphone.h#L64) |
| `fvm_avm1_set_microphone_source` | function | [include/flashvm/avm1_microphone.h:27](../include/flashvm/avm1_microphone.h#L27) |
| `fvm_avm2_set_camera_source_for_movie` | function | [include/flashvm/avm1_camera.h:50](../include/flashvm/avm1_camera.h#L50) |
| `fvm_avm2_set_microphone_source_for_movie` | function | [include/flashvm/avm1_microphone.h:43](../include/flashvm/avm1_microphone.h#L43) |
<!-- source-links:end -->
