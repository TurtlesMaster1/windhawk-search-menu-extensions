// ==WindhawkMod==
// @id              search-menu-extensions
// @name            New Windows Search Extensions
// @description     Weather, calculator, unit and currency conversion, world clock, dictionary and more in the NEW Windows 11 Insider search box (build 26320+). Pick what you want in the settings
// @version         0.2.0
// @author          TurtlesMaster1
// @github          https://github.com/TurtlesMaster1
// @include         shellhost.exe
// @architecture    x86-64
// @compilerOptions -lole32 -loleaut32 -lruntimeobject -lshlwapi -lshell32 -luuid -ladvapi32 -lwinhttp -lbcrypt
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
> **Needs the NEW Windows search box**, the compact one in recent Windows 11
> Insider builds (26320 and up). It does nothing for the classic Start menu
> search or on regular Windows 11 and 10.

# New Windows Search Extensions

Type a question into Windows search and get the answer right there, mixed in
with your apps and files. Press Enter to copy it.

![Weather with a 5-day forecast, and a dictionary definition, in Windows search](https://raw.githubusercontent.com/TurtlesMaster1/windhawk-search-menu-extensions/main/images/weather-dictionary.png)

![Calculator, currency conversion, world clock and colors in Windows search](https://raw.githubusercontent.com/TurtlesMaster1/windhawk-search-menu-extensions/main/images/answers.png)

## What you can type

@@TABLE@@
| **Custom commands** | `g windhawk`<br>`yt lofi` | Your own keywords for websites, programs and folders. `g` searches Google and `yt` YouTube to start with |

**Pick what you want under Features in the mod's settings.** Everything is a
separate switch.

## What goes online

Features that need the internet are off until you turn them on. They only send
something when what you typed looks meant for them. That happens while you type,
so if you pause in the middle of a word, the part so far can be sent ("par" on
the way to "paris"). Answers are only kept in memory.

@@PRIVACY@@

Everything else is worked out on your PC.

## Good to know

* Turning the mod on, off or updating it can close the search box once. It's
  back the next time you open it.
* **Weather:** for some cities Windows shows Bing's own weather card. You'll see
  that one instead.
* **Calculator:** Trig is in radians. Dates and phone numbers like `2026-11-11`
  aren't calculated; put `=` in front to force a sum.
* **Units:** cups, pints and gallons are US. KB, MB and GB are binary, as in File
  Explorer; bits are decimal, so `100 Mb to MB` is 11.92 MB.
* **Custom commands:** put `{query}` where the text after your keyword should go.
  In a program's arguments, write `"{query}"` to keep several words together.
* Insider builds change quickly, so a new one may break this until it's updated.

## Add your own

Every feature is one small file. To add one, send a pull request:
[how to write an extension](https://github.com/TurtlesMaster1/windhawk-search-menu-extensions/blob/main/CONTRIBUTING.md).
Other mods and scripts can add results too:
[developer guide](https://github.com/TurtlesMaster1/windhawk-search-menu-extensions/blob/main/docs/developers.md).
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- features:
@@SWITCHES@@
  $name: Features
  $description: Pick what you want in search. The ones that go online are off until you turn them on
@@OWN_SETTINGS@@
- commands:
  - - keyword: g
      $name: Keyword
      $description: What to type in search
    - title: Search Google for {query}
      $name: Title
      $description: Shown in the results
    - command: https://www.google.com/search?q={query}
      $name: Program, file, folder or URL
      $description: Put {query} where the text typed after the keyword should go
    - args: ""
      $name: Arguments
      $description: Optional, for programs. {query} is passed as typed, so wrap it in quotes to keep several words together. Inside a URL it's encoded
  - - keyword: yt
    - title: Search YouTube for {query}
    - command: https://www.youtube.com/results?search_query={query}
    - args: ""
  $name: Custom commands
  $description: Your own keywords. Without {query}, the command also shows up when you type the start of the keyword or part of the title
- developerOptions: false
  $name: Developer options
  $description: Only for people writing their own extensions. The settings below do nothing while this is off
- developer:
  - demoProvider: false
    $name: Demo provider
    $description: Adds sample items when you type "wh"
  - pipeServer: false
    $name: Named pipe API
    $description: Lets other programs you run add results, and see what you type into search
  - queryTimeoutMs: 4000
    $name: Provider timeout (ms)
    $description: How long to wait for a provider's results
  - restartIfLate: true
    $name: Restart search when enabled late
    $description: Windows only looks for providers when search starts
  $name: Developer
  #! $showIf:
  #!   developerOptions: true
*/
// ==/WindhawkModSettings==
