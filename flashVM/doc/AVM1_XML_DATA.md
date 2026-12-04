# XML documents and form data in ActionScript

[Русский](AVM1_XML_DATA.ru.md) · [Standard objects](STANDARD_OBJECTS.md) · [SWF 1–8 compatibility](SWF8_ROADMAP.md)

Use `XML` to read and edit a document tree and `LoadVars` to exchange
URL-encoded fields. Both can read an external resource when the player has a
data provider. `XML` and `XMLNode` are available from SWF 5. `LoadVars`
is available from SWF 6 and its public `decode()` starts at SWF 7.

## Read and edit a document

```actionscript
var document = new XML();
document.ignoreWhite = true;
document.parseXML('<list><item id="old">Tea &amp; milk</item></list>');
if (document.status == 0) {
    var item = document.firstChild.firstChild;
    var newItem = document.createElement("item");
    newItem.appendChild(document.createTextNode("Coffee"));
    document.firstChild.insertBefore(newItem, item);
    trace(document.toString());
}
```

`parseXML()` replaces the contents. `status` is zero after a successful
parse and negative when the source is malformed or exceeds the parser
limits. `ignoreWhite` drops whitespace-only text nodes. The example
outputs `<list><item>Coffee</item><item id="old">Tea &amp; milk</item></list>`.
Text includes CDATA contents and decoded predefined or numeric entities.
The parser retains the text of an XML declaration and a DOCTYPE. It does not
load external DTDs or expand custom entities.

Inspect `nodeName`, `nodeValue`, `nodeType`, `attributes`, `parentNode`
and the child and sibling links to navigate the tree. `childNodes` returns
a live array that updates when you edit the tree with `appendChild()`,
`insertBefore()` or `removeNode()`. `cloneNode(true)` copies descendants into a detached
tree. SWF 8 exposes `localName`, `prefix`, `namespaceURI`,
`getNamespaceForPrefix()` and `getPrefixForNamespace()`. The SWF 8
`idMap` accumulates IDs across parses and replaces a previous entry when
the new document contains the same ID. Read `document.idMap.old` to find
the second `item` in the example.

## Load a document or form

```actionscript
var form = new LoadVars();
form.onLoad = function(ok) {
    if (ok) {
        trace(this.message);
    }
};
form.load("message.txt");
```

Save `message=hello+world` in UTF-8 as `message.txt` beside the SWF. Run
`flashvm_player --loads 4 movie.swf`. `load()` returns true when the player
queues the request. The default `onData` decodes the body and calls
`onLoad(ok)`. Override `onData` to handle the complete body as text or
`undefined` on failure. An override handles notification itself.
`getBytesLoaded()` and `getBytesTotal()` distinguish received bytes and
the known final size.

`form.decode(text)` reads fields without loading a file. `form.toString()`
percent-encodes its enumerable data properties. Call
`form.sendAndLoad(url, recipient, "GET")` to add those fields to the query
and deliver the result to a `LoadVars` or `XML` recipient.

## Send an HTTP request body

`LoadVars.sendAndLoad(url, recipient)` posts the encoded fields by default.
`XML.sendAndLoad(url, recipient)` posts the serialized document. Define the
listener on the recipient so it receives the status and response data.

```actionscript
var sender = new LoadVars();
sender.item = "coffee";
sender.addRequestHeader("X-Example", "order");
var reply = new LoadVars();
reply.onHTTPStatus = function(code) {
    this.httpStatus = code;
};
sender.sendAndLoad("submit", reply);
```

In an HTTP-hosted SWF with a server endpoint `submit` beside it, the server
receives `item=coffee`. Respond with HTTP 200 and `accepted=yes` to set
`reply.accepted` to `"yes"`. Use the desktop's CURL or SOCKET_HTTP build.
Pass `--async-loads` to continue playing frames during HTTP requests.

Set `contentType` on the sender or add a Content-Type header. A header can
be added as a name/value pair or in an array of alternating names and
values. A later addition replaces the same header case-insensitively.
The host supplies framing headers. Reserved names and control characters
are rejected when building outgoing headers. SWF 8 receives
`onHTTPStatus(code)` before `onData` and `onLoad`. A status of zero denotes
an HTTP request without an available response code. A new request from a
status handler supersedes the older response.

Run with `--async-loads --redirects 2` or `--background-loads --redirects 2`
to allow two redirects per request. A 301, 302 or 303 switches a POST to GET and
drops its body and custom headers. A 307 or 308 resends the copied POST only
when the scheme, host and port match. With redirects disabled, the redirect
status reaches the recipient followed by a failed load.

The recipient receives one `onHTTPStatus` for the whole request. It carries
the final response code or zero if the last attempted connection supplied no
final response. A redirect stopped by the policy reports that redirect's code.
The host discards intermediate response bodies and keeps one deadline across
the request. [HTTP redirect policy](HTTP_REDIRECTS.md#redirect-actionscript-data-requests)

URLs resolve against the movie that called the method. The desktop player
uses its existing load budget and provider. When the build has a background
provider, `--async-loads` transfers HTTP bytes on a worker and delivers results
between VM actions. The standard library limits XML source, XML output and
data responses to 1 MiB. XML traversal is bounded to 128 levels and 65,536
parsed nodes per call.

## Embedding and implementation

An embedder can [register a GET/POST sink](FVM_AVM1_SET_DATA_REQUEST_EX.md)
or [use the GET-only callback](FVM_AVM1_SET_DATA_REQUEST.md)
and [deliver progress and completion](FVM_AVM1_DATA_UPDATE.md). Standard
object graphs retain XML links and callbacks on transfer between contexts.
The host owns active fetches and their cancellation.

[XML tree](../src/standard/xml/xml_tree.cpp) · [XML class](../src/standard/xml/xml_objects.cpp) · [LoadVars class](../src/standard/data/loadvars.cpp) · [GET regression](../frontend/tests/data_object_loading.py) · [POST regression](../frontend/tests/data_post.py)

## Cross-domain HTTP data

For a movie loaded over HTTP(S), the built-in desktop data transport compares
the scheme, host and effective port of the movie with each outgoing request
or redirect target. A cross-origin request first retrieves `/crossdomain.xml`
from the target origin. Only a complete HTTP 200 policy document within
16 KiB can grant permission. The policy URL itself cannot redirect. The
resource request connects to the numeric peer that served the policy while
keeping the original Host and TLS name.

The policy needs an `allow-access-from` rule for the movie's host. For an
HTTPS target, rules require an HTTPS source unless they specify
`secure="false"`. A custom POST header also needs an
`allow-http-request-headers-from` rule. The default
`application/x-www-form-urlencoded` content type uses the access rule alone.
A disallowed or malformed policy, including `site-control` or
`X-Permitted-Cross-Domain-Policies` set to `none`, prevents transmission of
the data request. Request errors are reported through the usual callbacks.

The master check applies to the built-in data providers, including NetStream
FLV loads. FlashVM's attached video can be read through BitmapData.draw.
A separate display-only playback mode with protected pixel readback remains
open. Applications that install a native request provider own its security
decisions. Code-resource loading and the local sandbox have separate rules.
Additional HTTP policy file locations remain open.

[Provider](../frontend/common/http_cross_domain.c) ·
[Loopback regression](../frontend/tests/http_cross_domain.py) ·
[ActionScript NetStream reference](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html)
