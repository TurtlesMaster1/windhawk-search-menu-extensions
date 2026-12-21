#!/bin/sh
# Assembles the single-file Windhawk mod from src/ and extensions/, and builds it.
#   ./build.sh                    the mod (out/mod.dll, with Windhawk's flags) and the test DLL
#   ./build.sh test               only the test DLL
#   ./build.sh try "query" ...    what the extensions answer, in the console (no Windhawk needed)
#   ./build.sh check              the console tests in test/queries.txt
# WINDHAWK can point to another Windhawk folder (default: C:\Program Files\Windhawk).
cd "$(dirname "$0")" || exit 1
WINDHAWK="${WINDHAWK:-/c/Program Files/Windhawk}"
CXX="$WINDHAWK/Compiler/bin/clang++.exe"
LIB=$(ls -d "$WINDHAWK"/Engine/*/64/windhawk.lib | tail -1)
python assemble.py || exit 1
mkdir -p out
FLAGS="-std=c++23 -O2 -DUNICODE -D_UNICODE -D__USE_MINGW_ANSI_STDIO=0 -target x86_64-w64-mingw32"
LIBS="-lole32 -loleaut32 -lruntimeobject -lshlwapi -lshell32 -luuid -ladvapi32 -lwinhttp -lbcrypt"
if [ "$1" = "try" ] || [ "$1" = "check" ]; then
    cat src/test_shim.h search-menu-extensions.wh.cpp src/test_console.cpp > out/console-build.cpp
    "$CXX" $FLAGS -municode -x c++ out/console-build.cpp -o out/try.exe -static $LIBS || exit 1
    if [ "$1" = "check" ]; then exec ./out/try.exe --check test/queries.txt; fi
    shift
    exec ./out/try.exe "$@"
fi
if [ "$1" != "test" ]; then
    # Exactly what the Windhawk editor runs, then its warning pass
    WHFLAGS="-std=c++23 -O2 -DUNICODE -D_UNICODE -DWINVER=0x0A00 -D_WIN32_WINNT=0x0A00 -D_WIN32_IE=0x0A00 -DNTDDI_VERSION=0x0A000008 -D__USE_MINGW_ANSI_STDIO=0 -DWH_MOD"
    VERSION=$(sed -n 's|^// @version *||p' src/head.cpp)
    "$CXX" $WHFLAGS -shared '-DWH_MOD_ID=L"search-menu-extensions"' "-DWH_MOD_VERSION=L\"$VERSION\"" "$LIB" -x c++ search-menu-extensions.wh.cpp -include windhawk_api.h -target x86_64-w64-mingw32 -Wl,--export-all-symbols -o out/mod.dll $LIBS || exit 1
    "$CXX" $WHFLAGS -DWH_EDITING -Wall -Wextra -Wno-cast-function-type-mismatch -Wno-missing-field-initializers -Wno-unused-parameter -fsyntax-only -x c++ search-menu-extensions.wh.cpp -include windhawk_api.h -target x86_64-w64-mingw32 || exit 1
fi
cat src/test_shim.h search-menu-extensions.wh.cpp src/test_main.cpp > out/test-build.cpp
"$CXX" $FLAGS -shared -x c++ out/test-build.cpp -o "out/${TESTDLL:-wse-test.dll}" -static $LIBS || exit 1
"$CXX" --target=x86_64-w64-mingw32 -municode -std=c++23 -O2 -static test/inject.cpp -o out/inject.exe || exit 1
"$CXX" --target=x86_64-w64-mingw32 -std=c++23 -O2 -shared -static -DUNICODE -D_UNICODE test/neuter.cpp -o out/neuter.dll -lpsapi || exit 1
echo "built out/"
