# Experimental microphone FFT band isolation (R10)

[Runtime compute acceleration](COMPUTE_ACCELERATION.md).

[Русский](MICROPHONE_SPECTRAL.ru.md) · [Capture and echo preference](AVM1_MICROPHONE.md) · [Offline converter](../examples/multimedia/microphone_spectral/README.md)

This opt-in experiment implements the author's five-band scheme, not an
adaptive AEC. Divide positive FFT bins into repeating five-band groups.
Each band is three bins wide. Retain the fifth band, translate its complex
bins downward to the third, and zero all other bins (including DC and
Nyquist); restore conjugate symmetry for real PCM.

| Band in each group (one-based) | Input | Output |
| --- | --- | --- |
| 1 | Discard | Zero |
| 2 | Discard | Zero |
| 3 | Discard | Translated band 5 |
| 4 | Discard (guard) | Zero (guard) |
| 5 | Retain | Zero |

For zero-based output bin k, accept it only when floor(k/3) mod 5 = 2,
and read input k+6 if below Nyquist. With sample rates 5512, 11025, 22050
and 44100 Hz the FFT sizes are 256, 512, 1024 and 2048 respectively.
Bin spacing is about 21.53 Hz, band width about 64.6 Hz, shift about
−129.2 Hz. The fourth band separates the retained input and emitted
output. If both endpoints use this mode, the received voice should
already occupy the third bands; playing it once (without applying the
input transform again) makes the retained fifth-band capture reject much
of this linear acoustic leakage. Arbitrary music, ambient noise,
nonlinear speaker distortion or a peer without this filter are not
guaranteed to stay outside the input pass bands.

The streaming radix-two FFT uses periodic Hann analysis and synthesis,
75% overlap (N/4 hop), conjugate symmetry, phase correction for the
integer-bin shift, and normalization of the sum of squared windows.
No allocation or OS audio calls occur during FFT processing. Each valid
capture block produces exactly as many S16 samples as it received, with
initial silence and one-window nominal delay (~46.4 ms). Clipping is
saturating. The ordinary gain and optional correlation suppressor run
before the spectral filter; activity, publication and monitoring see
the filtered PCM. Timestamps/cadence are preserved. Mute, rate change,
revocation and mode change clear filter history. If capture is interrupted,
the host should send mute before resuming; contiguous capture blocks are
the DSP's input contract.

## Host API

```c
#include "flashvm/microphone_spectral.h"
/* After explicit microphone-source grant, on its owner thread. */
unsigned int mode, latency;
FVM_Result status;
status = fvm_avm1_microphone_set_spectral_mode(
    context, FVM_MICROPHONE_SPECTRAL_5_TO_3);
if (status == FVM_OK)
    status = fvm_avm1_microphone_get_spectral_mode(context, &mode, &latency);
```

[Set mode](FVM_AVM1_MICROPHONE_SET_SPECTRAL_MODE.md) · [Get mode and latency](FVM_AVM1_MICROPHONE_GET_SPECTRAL_MODE.md).
The default is OFF. These methods do not change capture permission, device
configuration, echo request, or the AS3 API catalogue. FFT remains a separate opt-in
and neither advertises nor enables an enhanced adapter automatically.
If enhanced processing is already confirmed by the host, FFT can be an
additional explicitly enabled filter. The mode is local
to the current grant and never inherited by a replacement microphone.

## Evidence and limits

The [native regression](../tests/microphone_spectral.cpp) uses original
synthetic tones at all four rates. For selected input peaks 6000 and
3000 the relocated peaks are about 5999.7–5999.9 and 2999.8–2999.9;
the original-bin measured amplitudes stay below 0.04 PCM units.
A centered 12000-unit tone in the output band gives zero S16 peak after
settling; at a fractional bin, the measured leakage peak is 14 units
(about −59 dB by amplitude ratio). Tests also cover chunk-independent
processing, actual progressive owner PCM, mode refusal, repeat, mute,
rate change and revocation. These are deterministic synthetic results,
not physical acoustic echo-return-loss tests. Speech intelligibility,
perceived pitch/coloration, interaction with real devices and end-to-end
latency remain to be tested. The comb intentionally discards most input
bands; audible timbre change is possible. No claim of full-duplex AEC.
When a [dedicated FFT provider](COMPUTE_PROVIDER.md) is admitted for this window size, the common FFT plan attempts its synchronous path. CPU SIMD fallback preserves the same transform on refusal.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_get_spectral_mode` | function | [include/flashvm/microphone_spectral.h:38](../include/flashvm/microphone_spectral.h#L38) |
| `fvm_avm1_microphone_set_spectral_mode` | function | [include/flashvm/microphone_spectral.h:29](../include/flashvm/microphone_spectral.h#L29) |
| `FVM_MICROPHONE_SPECTRAL_5_TO_3` | macro / define | [include/flashvm/microphone_spectral.h:15](../include/flashvm/microphone_spectral.h#L15) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
