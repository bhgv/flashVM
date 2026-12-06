# Copyright (c) 2026 bhgv
"""Version and provider metadata for the IDE catalog. / Версии и поставщики записей каталога IDE."""

from pathlib import Path

REFERENCE = Path(__file__).resolve().with_name("reference")  # Bundled API sources / исходники справочника.
FLASH_DICTIONARY = "https://open-flash.github.io/mirrors/as2-language-reference/"  # Original API facts / справочник API.
AVM1_EXTENSION_ROOTS = frozenset({  # FlashVM namespace objects and handle types / расширения FlashVM.
    "Async", "Channel", "Thread", "channel", "fs", "gc", "metatable", "mutex", "os", "styxChannel",
    "styxRpc", "styxTerminal", "thread", "vfs",
})
AVM1_EXTENSION_MEMBERS = frozenset({  # Additions to classic class surfaces / дополнения классических классов.
    "Button.hitTest", "Button.setMask", "MovieClip.cubicCurveTo", "MovieClip.getChildDepthAtPoint",
    "MovieClip.getTextScalarAtPoint", "MovieClip.snapshotBitmap", "String.scalarCount", "String.scalarOffset",
    "TextField.getCaretX", "TextField.getScalarCount", "TextField.getViewLineCapacity", "TextField.setSelectionPreview",
    "flash.display.BitmapData.decodeImage",
})
LIMBO_EXTENSION_ROOTS = frozenset({  # DisVM additions to Inferno modules / расширения DisVM.
    "Asinctasks", "Asincviews", "Fircompiler", "Limboscript", "Nilmod", "Processctl", "Scalarmanagedinvoke",
    "Scriptcmd", "Styxchannel", "StyxexecHandler", "Styxmodule", "Styxnamed", "StyxnodeHandler", "Styxservers",
    "Styxupload", "Styxvalue", "Terminal", "Uibridge", "Unibus", "Vfsctl", "Vfsnative", "Vfspublish",
})
AVM1_LEGACY_NAMES = frozenset({  # Compatible spellings omitted from browsing / совместимые имена вне списка.
    "thread.run_suspended", "thread.sleepms", "thread.sleepus", "vfs.newchan", "vfs.newnode", "vfs.publishchan",
    "vfs.rmnode", "styxRpc.newchan", "styxRpc.newnode", "styxRpc.publishchan", "styxRpc.rmnode",
})
AVM1_IMPLEMENTATION_NAMES = frozenset({"_limbo", "Async._call"})  # Bytecode bridge names / внутренние имена.
NATIVE_DOCS = {  # Per-command repository reference pages / страницы команд в проекте.
    "acceptIntRef": "STYX_RPC_REFS",
    "callInt": "STYX_RPC_SESSION_CALL_INT",
    "cd": "STYX_VFS_CD",
    "chan": "STYX_RPC_NAMED_CHANNEL",
    "close": "STYX_RPC_SESSION",
    "exec": "STYX_VFS_EXEC",
    "intRefBytes": "STYX_RPC_REFS",
    "intVariable": "STYX_RPC_INT_VARIABLE",
    "launch": "STYX_RPC_SESSION",
    "liveVariable": "STYX_RPC_LIVE_VARIABLE",
    "loadModule": "STYX_RPC_LOAD_MODULE",
    "mkdir": "STYX_VFS_MKDIR",
    "newChannel": "STYX_RPC_NEWCHAN",
    "newNode": "STYX_RPC_NEWNODE",
    "open": "STYX_RPC_OS",
    "openMessages": "STYX_RPC_OPEN_MESSAGES",
    "opendir": "STYX_RPC_OS",
    "packSparse": "STYX_RPC_PACK_SPARSE",
    "publishChannel": "STYX_RPC_PUBLISHCHAN",
    "publishMessages": "STYX_RPC_PUBLISH_MESSAGES",
    "publishObject": "STYX_RPC_PUBLISH_OBJECT",
    "pwd": "STYX_VFS_PWD",
    "read": "STYX_RPC_SESSION",
    "ready": "STYX_RPC_CHAN_READY",
    "recv": "STYX_RPC_CHAN_RECV",
    "removeNode": "STYX_RPC_RMNODE",
    "rm": "STYX_VFS_RM",
    "send": "STYX_RPC_CHAN_SEND",
    "srecord": "STYX_RPC_PACK_SPARSE",
    "srecordData": "STYX_RPC_UNPACK_SPARSE",
    "stat": "STYX_RPC_SESSION",
    "status": "STYX_RPC_STATUS",
    "unpackSparse": "STYX_RPC_UNPACK_SPARSE",
    "write": "STYX_RPC_SESSION",
}
AVM1_NATIVE_REFERENCES = {  # Provider guides for namespaces and individually documented members / руководства и страницы.
    "Async": "ASINC_TASK",
    "Async.cancel": "ASINC_CANCEL",
    "Async.run": "ASINC_RUN",
    "Async.wait": "ASINC_WAIT",
    "Channel.close": "ACTIONSCRIPT_EXTENSIONS",
    "Channel.recv": "AS_CHANNEL_OPTIONS",
    "Channel.send": "AS_CHANNEL_OPTIONS",
    "channel": "AS_CHANNEL_OPTIONS",
    "channel.create": "ACTIONSCRIPT_EXTENSIONS",
    "channel.ref": "ASINC_LOCAL_CHANNEL",
    "fs": "STYX_RPC_OS",
    "gc": "ACTIONSCRIPT_EXTENSIONS",
    "metatable": "ACTIONSCRIPT_EXTENSIONS",
    "mutex": "MUTEX_CHANNEL_DEBUG",
    "styxChannel": "STYX_RPC_CHANNEL_FACTORY",
    "styxRpc": "STYX_RPC_DEFAULT",
    "styxTerminal": "STYX_RPC_PLAYER",
    "styxTerminal.bidir": "STYX_RPC_PLAYER",
    "styxTerminal.enableNotifications": "STYX_RPC_PLAYER",
    "styxTerminal.recv": "STYX_RPC_PLAYER",
    "thread": "ACTIONSCRIPT_EXTENSIONS",
    "vfs": "STYX_RPC_OS",
}
AVM1_LOCAL_NATIVE = frozenset({  # Names also provided by the local namespace / общий вариант без сессии Styx.
    "getCaretX", "getScalarCount", "getViewLineCapacity", "setSelectionPreview",
})


# EN: Read checked factual AS2 dictionary metadata, without bundling dictionary prose or examples.
# RU: Прочитать факты из справочника AS2 без копирования его текста или примеров.
def avm1_facts():
    rows = (REFERENCE / "avm1.tsv").read_text(encoding="utf-8").splitlines()
    for row in rows:
        if row and not row.startswith("#"):
            name, kind, syntax, since, anchor = row.split("\t")
            yield name, kind, syntax, since, FLASH_DICTIONARY + anchor


# EN: Choose the standard or extension shelf for a qualified name in its language.
# RU: Выбрать полку стандарта или расширений по полному имени и языку.
def edition(language, name):
    root = name.split(".", 1)[0]
    if language == "limbo":
        return "2" if root in LIMBO_EXTENSION_ROOTS else "1"
    if language in {"as1", "as2"} and (root in AVM1_EXTENSION_ROOTS or name in AVM1_EXTENSION_MEMBERS):
        return "2"
    return "1"


# EN: Find a local reference for a native AVM1 declaration, without guessing a link.
# RU: Найти существующую страницу нативного объявления AVM1 без догадок о ссылке.
def native_reference(name):
    root, _, member = name.partition(".")
    if member and root in {"styxRpc", "vfs"}:
        return NATIVE_DOCS.get(member, "")
    if root in {"gc", "thread", "metatable", "mutex"}:
        return AVM1_NATIVE_REFERENCES[root]
    return AVM1_NATIVE_REFERENCES.get(name, "")
