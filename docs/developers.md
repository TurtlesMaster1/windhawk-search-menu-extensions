# Developer guide

Two ways to add results from **outside** the mod. To add a feature to the mod itself, see
[CONTRIBUTING.md](../CONTRIBUTING.md); that's simpler, and everyone who has the mod gets it.

Items are injected as genuine native search providers. Windows' own search is built from *Palette
extensions* (`Windows.UI.Palettes`): Apps, Files, Settings and so on are each one extension. This mod
adds one more per provider, so the items are real `PaletteItem`s with native ranking, keyboard
navigation, icons, toggles and Adaptive Card content. Providers see every query and decide for
themselves when to answer, so no prefix is needed.

The settings named here are under **Developer options** in the mod's settings: turn that on first.
**Demo provider** adds sample items (type `wh hello`: an echo/copy item, a toggle, a "run" item and a card).

![Demo provider items mixed into the new Windows search](../images/demo.png)

![A pipe client showing live weather with an Adaptive Card](../images/weather.png)

*Above: `examples/weather_client.py`, an out-of-process provider talking over the named pipe.*

## Two ways to provide items

### 1. From another Windhawk mod (in-process)

Your mod must also `@include shellhost.exe`. Find this mod's DLL and call its
exported C API (Windhawk exports every symbol of a mod DLL):

```cpp
typedef struct WSE_ProviderCallbacks {
    UINT32 cbSize;
    void* ctx;
    // Called for every query (text may be empty = zero state). Answer with
    // WSE_SubmitResults(queryHandle, itemsJson, done) from any thread, now or later.
    void (WINAPI* onQuery)(void* ctx, UINT64 queryHandle, PCWSTR text, PCWSTR queryJson);
    // An item was invoked: actionId is "invoke", "toggle" or a card action id.
    void (WINAPI* onInvoke)(void* ctx, PCWSTR itemId, PCWSTR actionId, PCWSTR dataJson, PCWSTR inputsJson);
    // Optional. Query abandoned (user typed more / closed search).
    void (WINAPI* onCancel)(void* ctx, UINT64 queryHandle);
    // Optional. This mod is unloading: drop the provider handle, don't call the API again.
    void (WINAPI* onDetach)(void* ctx);
} WSE_ProviderCallbacks;

int    WINAPI WSE_GetApiVersion(void);                                   // 1
UINT64 WINAPI WSE_RegisterProvider(PCWSTR providerJson, const WSE_ProviderCallbacks* cb);
BOOL   WINAPI WSE_SubmitResults(UINT64 queryHandle, PCWSTR itemsJson, BOOL done);
BOOL   WINAPI WSE_SetStaticItems(UINT64 provider, PCWSTR itemsJson);     // items always offered (GetItems)
BOOL   WINAPI WSE_UpdateCard(UINT64 provider, PCWSTR itemId, PCWSTR dataJson); // live-update a card's data
BOOL   WINAPI WSE_NotifyChanged(UINT64 provider);                        // ask search to re-query
BOOL   WINAPI WSE_UnregisterProvider(UINT64 provider);                   // waits for running callbacks
```

Finding this mod: enumerate the modules of the process and use the first one
that exports `WSE_GetApiVersion`. Mods load in any order, so retry for a few
seconds if it isn't there yet (and again later: this mod can be disabled,
updated or re-enabled while your mod is running; `onDetach` tells you it's going).

Callbacks run on this mod's worker threads, never on Windows' own threads.
Call `WSE_UnregisterProvider` in your `Wh_ModUninit`: it returns once none of
your callbacks is running any more, so your DLL can unload safely. (Calling it
from inside one of your own callbacks is fine too; it then waits for the others.)

### 2. From any process (named pipe)

Connect to `\\.\pipe\WindhawkSearchExtensions-<session id>` (the Windows
session id of your process, e.g. `ProcessIdToSessionId`) and exchange
**newline-delimited UTF-8 JSON** messages. Each connection can register any
number of providers. They're removed automatically when the connection closes.

Only processes running as the same user can open the pipe. Any of them can
register a provider, and a provider sees the text typed into search. That's
why the **Named pipe API** setting is off by default: turn it on to use the pipe.

Client to mod:

```json
{"op":"register","provider":{"id":"weather","name":"Weather","glyph":"\uE706"}}
{"op":"results","queryId":"17","items":[ ... ],"done":true}
{"op":"setItems","provider":"weather","items":[ ... ]}
{"op":"updateCard","provider":"weather","itemId":"now","data":{ ... }}
{"op":"refresh","provider":"weather"}
{"op":"unregister","provider":"weather"}
```

Mod to client:

```json
{"op":"registered","provider":"weather","extensionId":"Windhawk.weather"}
{"op":"query","provider":"weather","queryId":"17","text":"weather lond","query":{...}}
{"op":"cancel","provider":"weather","queryId":"17"}
{"op":"invoke","provider":"weather","itemId":"now","actionId":"invoke","data":"","inputs":""}
{"op":"error","message":"..."}
```

## Provider JSON

```json
{
  "id": "weather",                       // unique, [A-Za-z0-9._-]; "builtin." is taken by the mod's own
  "name": "Weather",                     // shown in search settings/diagnostics
  "description": "Current conditions",
  "glyph": "\uE706", "font": "Segoe Fluent Icons",  // or "icon": "C:\\path\\icon.png"
  "zeroState": false,                    // also asked when the box is empty
  "kinds": ["QueryResult.SystemComposer"],          // advanced: palette kinds this source serves
  "itemKinds": ["Command"]               // default kinds for items
}
```

## Item JSON

```json
{
  "id": "now",                           // stable id within the provider
  "title": "London: 14°C, light rain",
  "subtitle": "Feels like 12°C",         // string or array of strings
  "icon": {"glyph": "\uE9E2", "font": "Segoe Fluent Icons"},  // or {"uri": "https://..."} / {"path": "C:\\x.png"} / "C:\\x.png"
  "tags": [{"text": "Live", "tooltip": "Updated just now"}],
  "kinds": ["Command"],
  "score": 0.9,                          // goes to the native ranking (KnownPaletteProperties.Score)
  "properties": {"Path": "C:\\Users"},   // any extra KnownPaletteProperties
  "action": {"type": "callback"},        // default: onInvoke(id, "invoke")
  //  {"type":"uri","uri":"https://bbc.co.uk/weather"}
  //  {"type":"run","command":"notepad.exe","args":"x.txt"}
  //  {"type":"copy","text":"14°C"}          add "secret":true to keep it out of clipboard history
  //  {"type":"toggle","isToggled":true}   -> onInvoke(id, "toggle", "true"|"false")
  "card": {                              // optional Adaptive Card content (template + data)
    "template": { "type": "AdaptiveCard", "version": "1.5", "body": [ ... ], "actions": [ ... ] },
    "data": { ... }                      // Action.Submit/Execute -> onInvoke(id, actionId, data, inputs)
  }
}
```

## Notes

* This mod only works on builds that have the new composer search
  (`Windows.UI.Palettes`). Elsewhere it does nothing.
* Windows reads its provider list once, when the composer starts. If the mod
  is enabled while the composer is already running, it restarts the composer
  (setting **Restart search when enabled late**). The composer comes back the
  next time you open search. Providers registered later (other mods, pipe
  clients) are picked up live.
* When the mod is disabled or updated, Windows may still hold some of its
  objects (items it's showing, finished queries). The mod then restarts the
  composer instead of unloading under them; search reopens normally next time.
* **Card buttons:** cards render under the selected row and you can update them
  live (`WSE_UpdateCard` / `updateCard`). But Windows ignores Action.Submit
  buttons in that inline preview ("slot previews do not support card actions").
  Put the action on the item itself.
* **Pipe clients:** if you open the pipe as an ordinary synchronous handle
  (Python `open()`, .NET `FileStream` without async), don't write from one
  thread while another is blocked reading. Windows serializes I/O on
  synchronous handles and the write waits forever. Either answer from the
  reading thread or open the pipe overlapped.
* Enable logging for the mod in Windhawk to see the queries and what Windows
  asks of the providers.
