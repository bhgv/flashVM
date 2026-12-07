# flash.net.FileReference.upload

[Русский](../ru/flash.net.FileReference.upload.md)

Request transport of a previously selected file. The Linux desktop provider asks for confirmation and sends a multipart POST.

## Syntax

```actionscript
upload(url:String, [uploadDataFieldName:String], [testUpload:Boolean]):Boolean
```

## Parameters

- `url` — Destination accepted by the host. The standalone Linux provider restricts it to the movie origin.
- `uploadDataFieldName` — Classic optional field name. The FlashVM desktop provider sends the Filedata part.
- `testUpload` — Classic optional test mode. FlashVM implements the selected-file upload operation and follows its provider's consent rules.

## Result and behavior

True means accepted to the host queue. The desktop host retains the selected file identity, validates it and reports transfer completion or failure.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes FileReference in SWF 8 with an authorized chooser or transfer service supplied by the host. The standalone Linux GTK chooser is optional.

## Example

Use a permitted same-origin transfer endpoint and a host that provides user consent and file transport. Select a file with the chooser before uploading.

```actionscript
var file = new flash.net.FileReference();
var listener = new Object();
listener.onSelect = function(selected) { trace(selected.upload("upload")); };
file.addListener(listener);
choose.onRelease = function() { file.browse(); };
```

## See also

[flash.net.FileReference](flash.net.FileReference.md) · [flash.net.FileReference.browse](flash.net.FileReference.browse.md) · [flash.net.FileReferenceList.fileList](flash.net.FileReferenceList.fileList.md) · [flash.net.FileReference.cancel](flash.net.FileReference.cancel.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_HOST_SERVICES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html#upload%28%29)
