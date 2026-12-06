# Copyright (c) 2026 bhgv
"""Version and provider metadata for the IDE catalog. / Версии и поставщики записей каталога IDE."""

from pathlib import Path
from functools import lru_cache

REFERENCE = Path(__file__).resolve().with_name("reference")  # Bundled API sources / исходники справочника.
FLASH_DICTIONARY = "https://open-flash.github.io/mirrors/as2-language-reference/"  # Original API facts / справочник API.
AS3_DICTIONARY = "https://airsdk.dev/reference/actionscript/3.0/"  # AS3 language reference / справочник AS3.
INFERNO_MAN = "https://github.com/inferno-os/inferno-os/blob/36616fe590c21a8d04981dcce15db66639f7bbd7/man/2/"  # Original man(2) tree.
AVM1_EXTENSION_ROOTS = frozenset({  # FlashVM namespace objects and handle types / расширения FlashVM.
    "Async", "AsyncTask", "Channel", "Mutex", "Thread", "channel", "fs", "gc", "metatable", "mutex", "os", "styxChannel",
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
    "attr": "STYX_RPC_OS",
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
    "Async.cancel": "ASYNC",
    "Async.post": "ASYNC",
    "Async.run": "ASINC_RUN",
    "Async.wait": "ASINC_WAIT",
    "Channel.close": "ACTIONSCRIPT_EXTENSIONS",
    "Channel.recv": "AS_CHANNEL_OPTIONS",
    "Channel.send": "AS_CHANNEL_OPTIONS",
    "channel": "AS_CHANNEL_OPTIONS",
    "channel.create": "ACTIONSCRIPT_EXTENSIONS",
    "channel.ref": "AS_VARIABLE_REFS",
    "fs": "STYX_RPC_FILESYSTEM",
    "gc": "ACTIONSCRIPT_EXTENSIONS",
    "metatable": "FILE_CHANNELS",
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


# EN: Read reusable implementation articles keyed by class or exact member name.
# RU: Прочитать статьи реализации по классу или точному имени члена.
@lru_cache(maxsize=1)
def guide_map():
    rows = (REFERENCE / "guides.tsv").read_text(encoding="utf-8").splitlines()
    return dict(row.split("\t") for row in rows if row and not row.startswith("#"))


# EN: Select the nearest documented provider for a qualified AVM1 declaration.
# RU: Выбрать ближайший документированный контракт объявления AVM1.
def avm1_guide(name):
    guide = native_reference(name)
    if guide:
        return guide
    guides = guide_map()
    while name:
        if name in guides:
            return guides[name]
        name = name.rpartition(".")[0]
    return ""


# EN: Read exact manual links for Limbo names verified against the upstream manual's NAME sections.
# RU: Прочитать ссылки Limbo, проверенные по разделам NAME руководства Inferno.
@lru_cache(maxsize=1)
def limbo_manuals():
    rows = (REFERENCE / "limbo-manuals.tsv").read_text(encoding="utf-8").splitlines()
    result = {}
    for row in rows:
        if row and not row.startswith("#"):
            name, path = row.split("\t")
            result[name] = INFERNO_MAN + path
    return result


# EN: Return the ASDoc entry for a standard package, class, member or top-level function.
# RU: Вернуть статью ASDoc для стандартного пакета, класса, члена или глобальной функции.
def as3_reference(name, kind):
    parts = name.split(".")
    if kind == "module":
        return AS3_DICTIONARY + "/".join(parts) + "/package-detail.html"
    if kind in {"class", "type"}:
        return AS3_DICTIONARY + "/".join(parts) + ".html"
    if kind == "function" and name in {"setInterval", "clearInterval"}:
        return AS3_DICTIONARY + "flash/utils/package.html#" + name + "%28%29"
    if kind == "function" and len(parts) == 1:
        return AS3_DICTIONARY + "package.html#" + name + "%28%29"
    if kind in {"method", "property", "constant"} and len(parts) > 1:
        anchor = parts[-1] + ("%28%29" if kind == "method" else "")
        return AS3_DICTIONARY + "/".join(parts[:-1]) + ".html#" + anchor
    return ""


# EN: Split a generated resource by encoded size without splitting UTF-8 characters.
# RU: Делить генерируемый ресурс по размеру в байтах без разрезания символов UTF-8.
def reference_chunks(text, limit=8000):
    encoded = text.encode("utf-8")
    start = 0
    while start < len(encoded):
        end = min(start + limit, len(encoded))
        while end < len(encoded) and encoded[end] & 0xC0 == 0x80:
            end -= 1
        yield encoded[start:end].decode("utf-8")
        start = end
