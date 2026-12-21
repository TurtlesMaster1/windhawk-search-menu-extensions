"""Assembles the single-file Windhawk mod from src/ and extensions/.

Every extensions/*.cpp is picked up on its own: its code goes into a namespace, and its header
comments become the settings switch and the readme row. Run by build.sh.
"""
import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).parent


def read(path):
    return (ROOT / path).read_text(encoding='utf-8')


def load(path):
    text = path.read_text(encoding='utf-8')
    e = {'id': path.stem, 'try': [], 'online': ''}
    problems = []
    if not re.fullmatch(r'[a-z][A-Za-z0-9]*', e['id']):
        problems.append('the file name must be camelCase letters and digits')
    header = re.match(r'(?://.*\n)+', text)
    for key, value in re.findall(r'^// @(\w+) +(.+?) *$', header.group(0) if header else '', re.M):
        if key == 'try':
            e['try'].append(value)
        elif key in ('name', 'about', 'glyph', 'default', 'online'):
            e[key] = value
        else:
            problems.append(f'unknown header line "@{key}"')
    for key in ('name', 'about', 'glyph', 'default'):
        if key not in e:
            problems.append(f'missing "// @{key}"')
    if not e['try']:
        problems.append('needs at least one "// @try" example')
    if e.get('default') not in ('on', 'off'):
        problems.append('"@default" is "on" or "off"')
    if not re.fullmatch(r'[0-9A-F]{4}', e.get('glyph', '')):
        problems.append('"@glyph" is a Segoe Fluent Icons code such as E706')
    if e['online'] and e.get('default') == 'on':
        problems.append('an extension that goes online must be "@default off"')
    block = re.search(r'^/\* @settings\n(.*?)^\*/\n', text, re.M | re.S)
    e['settings'] = block.group(1).rstrip('\n') if block else ''
    e['code'] = (text.replace(block.group(0), '') if block else text)[header.end() if header else 0:].strip('\n')
    # Look at the code without its comments.
    code = re.sub(r'//[^\n]*|/\*.*?\*/', '', e['code'], flags=re.S)
    has = lambda signature: re.search(r'^static ' + signature, code, re.M) is not None
    if not has(r'std::wstring Items\(std::wstring const& \w+\)'):
        problems.append('needs "static std::wstring Items(std::wstring const& text)"')
    e['wants'] = has(r'bool Wants\(std::wstring const& \w+\)')
    e['invoke'] = has(r'void Invoke\(std::wstring const& \w+\)')
    if e['online'] and not e['wants']:
        problems.append('an online extension needs "static bool Wants(std::wstring const& text)"')
    if not e['online'] and re.search(r'\b(HttpGet|CachedGet|WinHttp\w*|Internet\w*|socket)\b', code):
        problems.append('goes online without saying so: add "// @online <service> gets <what is sent>"')
    if re.search(r'^\s*#\s*include', code, re.M):
        problems.append('#include lines belong at the top of src/body.cpp')
    return e, [f'{path.name}: {p}' for p in problems]


def quote(s):
    return json.dumps(s, ensure_ascii=False)


def switches(exts):
    out = []
    for e in exts:
        tries = ' or '.join(f'"{t}"' for t in e['try'][:2])
        about = e['about'].rstrip('.') + f'. Type {tries}'
        out += [f'  - {e["id"]}: {"true" if e["default"] == "on" else "false"}',
                f'    $name: {quote(e["name"] + (" (goes online)" if e["online"] else ""))}',
                f'    $description: {quote(about)}']
    return '\n'.join(out)


def own_settings(exts):
    """The extensions' own settings, hidden by Windhawk 2.0 while the extension is off."""
    out = []
    for e in exts:
        for item in filter(None, re.split(r'^(?=- )', e['settings'], flags=re.M)):
            out += [item.rstrip('\n'), '  #! $showIf:', f'  #!   features.{e["id"]}: true']
    return '\n'.join(out)


def table(exts):
    rows = ['| | Type something like | |', '|---|---|---|']
    tick = chr(96)
    for e in exts:
        tries = '<br>'.join(tick + t.replace('|', '\\|') + tick for t in e['try'])
        rows.append(f'| **{e["name"]}** | {tries} | {e["about"]}{"" if e["default"] == "on" else " *(off by default)*"} |')
    return '\n'.join(rows)


def privacy(exts):
    return '\n'.join(f'* **{e["name"]}**: {e["online"]}.' for e in exts if e['online'])


def registry(exts):
    code = ''
    for e in exts:
        code += f'\n// ---- extensions/{e["id"]}.cpp ----\nnamespace ext_{e["id"]} {{\n{e["code"]}\n}}  // namespace ext_{e["id"]}\n'
    code += '\nstatic Ext g_exts[] = {\n'
    for e in exts:
        ns = f'ext_{e["id"]}'
        code += (f'    {{L{quote(e["id"])}, L{quote(e["name"])}, L{quote(e["about"])}, L"\\x{e["glyph"]}", {"true" if e["online"] else "false"},\n'
                 f'     {ns + "::Wants" if e["wants"] else "nullptr"}, {ns}::Items, {ns + "::Invoke" if e["invoke"] else "nullptr"}}},\n')
    return code + '};\n'


def main():
    exts, problems = [], []
    for path in sorted((ROOT / 'extensions').glob('*.cpp')):
        e, p = load(path)
        exts.append(e)
        problems += p
    if problems:
        sys.exit('\n'.join(problems))
    exts.sort(key=lambda e: (bool(e['online']), e['name'].lower()))
    head = read('src/head.cpp')
    for marker, text in (('@@SWITCHES@@', switches(exts)), ('@@OWN_SETTINGS@@', own_settings(exts)),
                         ('@@TABLE@@', table(exts)), ('@@PRIVACY@@', privacy(exts))):
        head = head.replace(marker, text)
    built_in = read('src/helpers.cpp') + read('src/commands.cpp') + read('src/registry.cpp').replace('//@@EXTENSIONS@@', registry(exts))
    mod = (head + read('src/body.cpp').replace('//@@ABI@@', read('src/pal_abi_min.h')) +
           read('src/body2.cpp').replace('//@@BUILTINS@@', built_in))
    if '@@' in mod:
        sys.exit('a marker was left in: ' + mod[mod.index('@@'):][:40])
    (ROOT / 'search-menu-extensions.wh.cpp').write_text(mod, encoding='utf-8', newline='\n')
    print(f'{len(exts)} extensions: ' + ', '.join(e['id'] for e in exts))


if __name__ == '__main__':
    main()
