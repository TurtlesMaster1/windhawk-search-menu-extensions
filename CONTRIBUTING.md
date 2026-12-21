# Adding an extension

An extension is **one file in `extensions/`**. The build picks it up on its own and makes its settings
switch and readme row from the comments at the top. You don't touch anything else.

You need [Windhawk](https://windhawk.net) (for its compiler), Python 3 and Git Bash. You **don't** need a
Windows Insider build: `./build.sh try` runs extensions in the console.

## 1. Write it

`extensions/shout.cpp` (the file name is the id, in camelCase):

```cpp
// @name     Shout
// @about    Turns text into capitals
// @try      shout hello
// @glyph    E8D2
// @default  on

static std::wstring Items(std::wstring const& text) {
    std::wstring rest;
    if (!After(Trim(text), {L"shout "}, &rest)) return kNothing;  // not for us
    CharUpperBuffW(rest.data(), (DWORD)rest.size());
    return L"[" + Item(L"shout", rest, L"Enter to copy", Glyph(0xE8D2), CopyAction(rest)) + L"]";
}
```

| Header | |
|---|---|
| `@name`, `@about` | Shown in the settings and the readme. Say what it does for the user |
| `@try` | An example of what to type. Repeat the line for more |
| `@glyph` | A [Segoe Fluent Icons](https://learn.microsoft.com/windows/apps/design/style/segoe-fluent-icons-font) code |
| `@default` | `on` or `off` |
| `@online` | Only if it uses the internet: which hosts, what they're sent, and how long answers are kept. Must be `@default off` |

Functions the mod looks for:

* `static std::wstring Items(std::wstring const& text)`: the rows for what was typed, or `kNothing`. It
  runs on a worker thread for every key press, so return quickly when the text isn't for you.
* `static bool Wants(std::wstring const& text)`: is this text for you? Needed with `@online`, where
  `Items` then only runs once typing has paused.
* `static void Invoke(std::wstring const& item)`: optional, runs on Enter for rows with `kInvokeAction`.

The helpers (`Item`, `CopyAction`, `OpenAction`, `Card`, `Normalize`, `After`, `Before`, `Evaluate`,
`CachedGet`, `Setting` ...) are in [`src/helpers.cpp`](src/helpers.cpp). Cards, tags and other item JSON are in
[`docs/developers.md`](docs/developers.md#item-json). For an extension with its own settings and online data, copy
[`extensions/weather.cpp`](extensions/weather.cpp).

## 2. Try it

```sh
./build.sh try "shout hello" "something else"
```

Add a few lines to `test/queries.txt` (what should answer, and what shouldn't), then run `./build.sh check`.

## 3. Send the pull request

Leave the generated `search-menu-extensions.wh.cpp` out of it; it's rebuilt for each release. A check on the
pull request compiles the mod and runs the tests. Once merged, your extension goes out to everyone with the
mod's next release, with you credited in the changelog.

## What gets merged

* **It's for users.** Something people would type into search, that Windows doesn't already do.
* **It stays out of the way.** Ordinary searches ("notepad", "password") must not trigger it.
* **It's honest about the internet.** No online requests without `@online`. HTTPS only, no API keys, no
  tracking, and send the least you can. Never send text that isn't clearly meant for the extension.
* **It's safe.** It runs inside a Windows process: no hooks, no threads of your own, no waiting for long,
  nothing destructive without the row saying so.
* **You may share it.** Your own work or MIT-compatible, under this repo's MIT license.

Not up for C++? [Open an issue](../../issues/new/choose) with the idea.
