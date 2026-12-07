# flash.net.FileReference.download

[Русский](../ru/flash.net.FileReference.download.md)

Request a download and a destination choice. For Linux transfers the host publishes the file after successful completion.

## Syntax

```actionscript
download(url:String, [defaultFileName:String]):Boolean
```

## Parameters

- `url` — Download resource. The standalone Linux provider requires the movie's scheme, host and port.
- `defaultFileName` — Optional basename suggested to the user. The host chooses the actual destination with consent.

## Result and behavior

True indicates queue acceptance. Listen for onComplete, onIOError and onCancel. The Linux provider rejects an occupied destination.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes FileReference in SWF 8 with an authorized chooser or transfer service supplied by the host. The standalone Linux GTK chooser is optional.

## Example

Use a permitted same-origin transfer endpoint and a host that provides user consent and file transport. Select a file with the chooser before uploading.

```actionscript
var file = new flash.net.FileReference();
choose.onRelease = function() { trace(file.download("manual.txt", "manual.txt")); };
```

## See also

[flash.net.FileReference](flash.net.FileReference.md) · [flash.net.FileReference.cancel](flash.net.FileReference.cancel.md) · [flash.net.FileReference.upload](flash.net.FileReference.upload.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_HOST_SERVICES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html#download%28%29)
