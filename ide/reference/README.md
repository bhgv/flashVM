[Global help for every component](../../docs/GLOBAL_HELP.md)

# IDE API reference

**Global reference:** open the general Help menu → Global reference → SWF 1–43 and Flash Player 1–32. The article is also searchable; the offline bundle is generated from the [shared Markdown reference](../../flashVM/doc/SWF_HISTORY.md). The R01–R55 roadmap to Flash Player 32 and AIR is available via Full project contents → FlashVM player and API and [global help](../../docs/GLOBAL_HELP.md). Also searchable: [AIR and SWF 44–51: R49–R55, C ABI, DisVM and ANE/FRE](../../flashVM/doc/AIR_COMPATIBILITY_ROADMAP.md).

[Русский](README.ru.md) · [Source editor](../CODE-EDITOR.md)

In a code window, open **Built-ins** for the selected language or **Extensions** for FlashVM and DisVM additions. Open **Help** from an item's context menu. Local links stay in that window. **Back** and **Forward** preserve article position, and the section arrows move through longer articles. **Copy code** preserves indentation and line breaks and also fills the editor clipboard.

**Find** offers suggestions from the names, declarations and text of bundled articles as you type. A **History** row repeats a previous search. The local DesktopIDE launcher stores the 50 most recent distinct submitted queries in SQLite. On Linux the usual file is `$XDG_DATA_HOME/FlashVM/DesktopIDE/help-search.sqlite3`, with `~/.local/share` as SDL's default data directory. When running an independent trusted IDE player session, set `FVM_IDE_HISTORY=1` on the FlashVM host. Set `FVM_IDE_HISTORY_FILE` on that host to select a different local file.

| Reference | Entry |
| --- | --- |
| Display and timeline | [MovieClip](en/MovieClip.md), [localToGlobal](en/MovieClip.localToGlobal.md), [hitTest](en/MovieClip.hitTest.md), [snapshotBitmap](en/MovieClip.snapshotBitmap.md), [Button.setMask](en/Button.setMask.md) |
| Raster images and filters | [BitmapData](en/flash.display.BitmapData.md), [copyPixels](en/flash.display.BitmapData.copyPixels.md), [decodeImage](en/flash.display.BitmapData.decodeImage.md), [flash.filters](en/flash.filters.md), [applyFilter](en/flash.display.BitmapData.applyFilter.md) |
| Collections and strings | [Array](en/Array.md), [sort](en/Array.sort.md), [String](en/String.md), [scalarOffset](en/String.scalarOffset.md) |
| Numbers, dates and timers | [Math](en/Math.md), [Date](en/Date.md), [Number](en/Number.md), [setInterval](en/setInterval.md) |
| Text | [TextField](en/TextField.md), [setTextFormat](en/TextField.setTextFormat.md), [onScroller](en/TextField.onScroller.md), [TextFormat](en/TextFormat.md), [getTextExtent](en/TextFormat.getTextExtent.md) |
| Input and focus | [Key](en/Key.md), [Mouse](en/Mouse.md), [Selection](en/Selection.md), [Button](en/Button.md) |
| Audio and video | [Sound](en/Sound.md), [Video](en/Video.md), [NetStream](en/NetStream.md), [Camera](en/Camera.md), [Microphone](en/Microphone.md) |
| Data and connections | [XML](en/XML.md), [LoadVars](en/LoadVars.md), [SharedObject](en/SharedObject.md), [LocalConnection](en/LocalConnection.md), [FileReference](en/flash.net.FileReference.md) |
| Host services | [getURL](en/getURL.md), [ExternalInterface.call](en/flash.external.ExternalInterface.call.md), [trace](en/trace.md) |
| Scheduling and workers | [Async](en/Async.md), [AsyncTask](en/AsyncTask.md), [thread](en/thread.md), [Thread](en/types/Thread.md) |
| Queues and synchronization | [Channel](en/types/Channel.md), [mutex](en/mutex.md), [Mutex](en/types/Mutex.md) |
| Heap and metadata | [gc](en/gc.md), [metatable](en/metatable.md) |
| FlashVM files and paired VFS | [fs](en/fs.md), [vfs](en/vfs.md), [loadModule](en/vfs.loadModule.md), [openMessages](en/vfs.openMessages.md), [pack](en/vfs.pack.md) |
| Paired terminal | [styxTerminal](en/styxTerminal.md) |
| Limbo files | [Sys](limbo/en/Sys.md), [open](limbo/en/Sys.open.md), [create](limbo/en/Sys.create.md), [dirread](limbo/en/Sys.dirread.md) |
| ActionScript 3 | [trace](as3/en/trace.md) |

The catalogue combines [classic Flash signatures and version metadata](avm1.tsv), [registered FlashVM APIs](native.tsv), [bundled Limbo interfaces](../../disVM/module/) and AS3 editing declarations. The article builder brings in existing FlashVM contracts and examples. Classic version metadata and external links use the ActionScript 2 dictionary. The lesson scenarios draw on the Flash 8 textbook.

Every API declaration in the AS1/AS2 catalogue has its own English and Russian page. The Availability section distinguishes classic player versions, FlashVM support and services that require a host or DisVM. For example, [Stage](en/Stage.md) documents the classic namespace and its FlashVM status. [Implementation guide index](guides.tsv) links to the project contracts. [Inferno manual links](limbo-manuals.tsv) supplement the DisVM interfaces. AS3 declarations link to the AS3 language reference.

[Flash ActionScript dictionary](https://open-flash.github.io/mirrors/as2-language-reference/) · [Learning ActionScript 2.0 in Flash](https://open-flash.github.io/mirrors/learning-as2.pdf) · [Paired IDE](../DESKTOP-PAIRED.md)
