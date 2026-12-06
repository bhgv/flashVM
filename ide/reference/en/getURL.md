# getURL

[Русский](../ru/getURL.md)

Ask the application containing the SWF to navigate or submit a request. Call it from a button handler when the destination follows a user action.

## Syntax

```actionscript
getURL(url:String, [window:String], [method:String]):Void
```

## Parameters

- `url` — Address sent to the host. The host resolves relative addresses using the movie's location and decides which schemes it accepts.
- `window` — Optional target. `"_self"` selects the current browser frame, `"_blank"` a new window, `"_parent"` the enclosing frame, and `"_top"` the top-level frame in a browser host. An omitted or empty value leaves the choice to the host.
- `method` — Optional `"GET"` or `"POST"`. Omission leaves the method unspecified. In FlashVM the host receives the method selector with the target and the URL.

## Result and errors

The function returns no ActionScript value. In FlashVM the sink runs synchronously on the context owner and its status propagates. A missing sink reports `FVM_UNSUPPORTED`. An unrecognized nonempty method reports `FVM_INVALID_ARGUMENT`. The sink decides how to handle a navigation request and what network or UI operations are available.

## Availability

- Classic Flash Player — versions 2–8 in the AVM1 reference range. `GET` and `POST` are available from version 4.
- FlashVM — the bytecode bridge dates to 0.109. The named ActionScript global is available from 0.1989 with the standard library installed. The host registers a [URL request sink](../../../flashVM/doc/AVM1_URL.md).
- FlashVM with DisVM — uses the paired movie host's target policy. The paired player can accept a legacy SWF request to `_level0`. Browser window targets need a host that provides browser navigation. DisVM is optional for the global.

## Example

Use this in a movie hosted by an application that accepts navigation requests. The example asks for a new browser window when the user releases the button.

```actionscript
helpButton.onRelease = function() {
    getURL("https://example.org/help", "_blank");
};
```

## See also

[ExternalInterface.call](../../../flashVM/doc/AVM1_HOST_SERVICES.md) · [Flash ActionScript dictionary](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#getURL())
