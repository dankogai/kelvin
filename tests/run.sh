#!/bin/sh
# Kelvin test runner.
#
#   tests/run/*.k    must compile, exit 0, and print exactly the lines
#   examples/*.k     given by `// out: ...` comments (in order); the C
#                    that kelvinc writes (--emit-c --no-line) must hold
#                    the text of each `// c: ...` comment. A quine says
#                    `// quine: ...` and prints its own file (#465).
#   tests/project/*.k  must compile, with the flags of a `// cflags: ...`
#                    comment, exit 0 and print the `// out: ...` lines,
#                    built from inside a copy of tests/project, whose
#                    modules/ is ./modules, with libanswer.a built into
#                    it (#46).
#   tests/error/*.k  must fail to build (in kelvinc or in the C compiler),
#                    with output containing the `// error: ...` text.
#   tests/c/*.c      C programs using libkelvin; built against
#                    modules/libkelvin.a and against the shared library,
#                    each must print the `// out: ...` lines.

cd "$(dirname "$0")/.." || exit 1
KELVINC=${KELVINC:-./kelvinc}
# the trap removes $tmp: it must be the directory mktemp made, and
# nothing else, also where TMPDIR is relative or mktemp fails
tmp=$(mktemp -d "${TMPDIR:-/tmp}/kelvin-test.XXXXXX") || exit 1
[ -n "$tmp" ] && [ -d "$tmp" ] || exit 1
case $tmp in
/*) ;;
*) tmp=$(pwd)/$tmp ;; # so that it holds from other directories too
esac
trap 'rm -rf "$tmp"' EXIT
CC=${CC:-cc}

pass=0
fail=0

ok() { pass=$((pass + 1)); }
bad() {
    fail=$((fail + 1))
    printf 'FAIL %s: %s\n' "$1" "$2"
    [ -s "$tmp/log" ] && sed 's/^/    /' "$tmp/log" | head -20
}

for f in tests/run/*.k examples/*.k; do
    [ -e "$f" ] || continue
    sed -n 's|^[[:space:]]*// out: \{0,1\}||p' "$f" > "$tmp/expected"
    # a quine (#465) prints its own source, byte for byte: the file is what it prints
    if grep -q '^[[:space:]]*// quine:' "$f"; then cp "$f" "$tmp/expected"; fi
    if ! "$KELVINC" -o "$tmp/prog" "$f" > "$tmp/log" 2>&1; then
        bad "$f" "does not compile"
        continue
    fi
    if [ -s "$tmp/log" ]; then
        bad "$f" "compiles with diagnostics"
        continue
    fi
    # after `if ! cmd`, $? would be the 0 of the negation: save it first
    "$tmp/prog" > "$tmp/actual" 2> "$tmp/log"
    status=$?
    # a test of a failure (#174) says its status with `// exit: N`, and what
    # the program says on stderr with `// err:` lines
    want_status=$(sed -n 's|^[[:space:]]*// exit: *||p' "$f" | head -1)
    if [ "$status" -ne "${want_status:-0}" ]; then
        bad "$f" "exited with status $status"
        continue
    fi
    if grep -q '^[[:space:]]*// err: ' "$f"; then
        sed -n 's|^[[:space:]]*// err: \{0,1\}||p' "$f" > "$tmp/experr"
        if ! cmp -s "$tmp/experr" "$tmp/log"; then
            diff "$tmp/experr" "$tmp/log" > "$tmp/log2"; mv "$tmp/log2" "$tmp/log"
            bad "$f" "stderr differs (expected < > actual)"
            continue
        fi
    fi
    if ! cmp -s "$tmp/expected" "$tmp/actual"; then
        diff "$tmp/expected" "$tmp/actual" > "$tmp/log"
        bad "$f" "output differs (expected < > actual)"
        continue
    fi
    if grep -q '^[[:space:]]*// c: ' "$f"; then
        "$KELVINC" --emit-c --no-line "$f" > "$tmp/c" 2> "$tmp/log"
        missing=$(sed -n 's|^[[:space:]]*// c: ||p' "$f" | while IFS= read -r want; do
            grep -qF -- "$want" "$tmp/c" || printf '%s\n' "$want"
        done)
        if [ -n "$missing" ]; then
            printf '%s\n' "$missing" > "$tmp/log"
            bad "$f" "the C lacks (// c:)"
            continue
        fi
    fi
    ok
done

# kelvinc by a path that holds from inside tests/project too
case $KELVINC in
/*) kelvinc_path=$KELVINC ;;
*/*) kelvinc_path=$(pwd)/$KELVINC ;;
*) kelvinc_path=$KELVINC ;;
esac
cp -R tests/project "$tmp/project"
# ar needs a TMPDIR it can write to (macOS's fails where it is empty)
if ! { "$CC" -c -o "$tmp/answer.o" tests/project/answer.c &&
    TMPDIR=$tmp ar rcs "$tmp/project/modules/libanswer.a" "$tmp/answer.o"; } > "$tmp/log" 2>&1; then
    bad tests/project/answer.c "does not build into libanswer.a"
fi
# a Kelvin file built into a module by kelvinc --lib (#146): geo.kh and libkgeo.a
case $(uname -s) in Darwin) so=dylib ;; *) so=so ;; esac
if ! (TMPDIR=$tmp "$kelvinc_path" --lib tests/project/lib/geo.k -o "$tmp/project/modules") > "$tmp/log" 2>&1; then
    bad tests/project/lib/geo.k "does not build into libkgeo.a"
elif [ -s "$tmp/log" ]; then
    bad tests/project/lib/geo.k "builds with diagnostics"
elif ! grep -qx 'double geo_area(geo_size s);' "$tmp/project/modules/geo.kh" ||
    ! grep -qx 'extern int64_t geo_calls;' "$tmp/project/modules/geo.kh" ||
    ! grep -qx 'extern struct geo_rect { double w, h; } geo_unit;' "$tmp/project/modules/geo.kh" ||
    ! grep -qx 'struct geo_cache { int hits; };' "$tmp/project/modules/geo.kh" ||
    grep -q 'geo_half\|geo_cache_now' "$tmp/project/modules/geo.kh"; then
    bad tests/project/lib/geo.k "does not give geo.kh the declarations of its #inline C, and them alone (#199)"
elif ! grep -qx 'inline let halved(v:float64):float64 { v / 2.0 }' "$tmp/project/modules/geo.kh" ||
    ! grep -q '^ *inline let swapped():Self { return {.y, .x} }' "$tmp/project/modules/geo.kh"; then
    bad tests/project/lib/geo.k "does not give geo.kh an inline function's body (#392)"
elif [ ! -f "$tmp/project/modules/libkgeo.$so" ]; then
    bad tests/project/lib/geo.k "does not build libkgeo.$so, the shared library (#147)"
elif ! "$CC" -o "$tmp/geo_c" tests/project/geo_c.c "$tmp/project/modules/libkgeo.$so" "$(pwd)/modules/libkelvin.$so" \
        -Wl,-rpath,"$(pwd)/modules" -Wl,-rpath,"$tmp/project/modules" > "$tmp/log" 2>&1; then
    bad tests/project/geo_c.c "does not link libkgeo.$so"
elif [ "$(LD_LIBRARY_PATH="$(pwd)/modules:$tmp/project/modules" "$tmp/geo_c" 2>&1)" != "7 0" ]; then
    bad tests/project/geo_c.c "does not run against libkgeo.$so"
else
    ok
fi
# a module with a header and a library, shout.kh and libkshout.a (#143)
if ! { "$CC" -c -o "$tmp/shout.o" tests/project/shout.c &&
    TMPDIR=$tmp ar rcs "$tmp/project/modules/libkshout.a" "$tmp/shout.o"; } > "$tmp/log" 2>&1; then
    bad tests/project/shout.c "does not build into libkshout.a"
fi
for f in tests/project/*.k; do
    [ -e "$f" ] || continue
    sed -n 's|^[[:space:]]*// out: \{0,1\}||p' "$f" > "$tmp/expected"
    flags=$(sed -n 's|^[[:space:]]*// cflags: ||p' "$f")
    if ! (cd "$tmp/project" && TMPDIR=$tmp KELVIN_CFLAGS="${KELVIN_CFLAGS:+$KELVIN_CFLAGS }$flags" \
        "$kelvinc_path" -o "$tmp/prog" "${f##*/}") > "$tmp/log" 2>&1; then
        bad "$f" "does not compile"
    elif [ -s "$tmp/log" ]; then
        bad "$f" "compiles with diagnostics"
    elif ! "$tmp/prog" > "$tmp/actual" 2> "$tmp/log"; then
        bad "$f" "exits with a failure"
    elif ! cmp -s "$tmp/expected" "$tmp/actual"; then
        diff "$tmp/expected" "$tmp/actual" > "$tmp/log"
        bad "$f" "output differs (expected < > actual)"
    else
        ok
    fi
done

# separate compilation (#281): kelvinc -c makes util.o and main.o, which
# link alone, with the libraries of every module, and with main.k itself
mkdir -p "$tmp/objects"
sed -n 's|^[[:space:]]*// out: \{0,1\}||p' tests/project/objects/main.k > "$tmp/expected"
here=$(pwd)
if ! (cd "$tmp/objects" && TMPDIR=$tmp "$kelvinc_path" -c "$here/tests/project/objects/util.k" -o util.o &&
    TMPDIR=$tmp "$kelvinc_path" -c "$here/tests/project/objects/main.k") > "$tmp/log" 2>&1; then
    bad tests/project/objects "kelvinc -c does not make util.o and main.o"
else
    for link in "main.o util.o" "$here/tests/project/objects/main.k util.o"; do
        if ! (cd "$tmp/objects" && TMPDIR=$tmp "$kelvinc_path" -o "$tmp/prog" $link) > "$tmp/log" 2>&1; then
            bad tests/project/objects "kelvinc does not link ${link##*/objects/}"
        elif ! "$tmp/prog" > "$tmp/actual" 2> "$tmp/log"; then
            bad tests/project/objects "exits with a failure, linked of ${link##*/objects/}"
        elif ! cmp -s "$tmp/expected" "$tmp/actual"; then
            diff "$tmp/expected" "$tmp/actual" > "$tmp/log"
            bad tests/project/objects "output differs, linked of ${link##*/objects/} (expected < > actual)"
        else
            ok
        fi
    done
fi

# Kelvin's own modules built into libraries by kelvinc --lib (#146), used
# from a directory whose ./modules holds JSON.kh, libkJSON.a and complex's
mkdir -p "$tmp/libs/modules"
for m in JSON math; do
    if ! (TMPDIR=$tmp "$kelvinc_path" --lib modules/$m.k -o "$tmp/libs/modules") > "$tmp/log" 2>&1; then
        bad "modules/$m.k" "does not build into libk$m.a"
    elif [ -s "$tmp/log" ]; then
        bad "modules/$m.k" "builds with diagnostics"
    fi
done
printf '%s\n' '#import <math>' 'let main():int32 { println(abs(cf64(3.0, 4.0)), " ", conj(cf64(1.0, 2.0))); return 0 }' > "$tmp/libs/cx.k"
printf '%s\n' '5.0 (1.0-2.0.i)' > "$tmp/libs/cx.expected"
for f in tests/run/json_parse.k tests/run/json_stringify.k "$tmp/libs/cx.k"; do
    case $f in
    "$tmp"/*) cp "$tmp/libs/cx.expected" "$tmp/expected"; lib=libkmath.a; src=$f ;;
    *) sed -n 's|^[[:space:]]*// out: \{0,1\}||p' "$f" > "$tmp/expected"; lib=libkJSON.a; src=$OLDPWD/$f ;;
    esac
    if ! (cd "$tmp/libs" && TMPDIR=$tmp "$kelvinc_path" -v -o "$tmp/prog" "$src") > "$tmp/log" 2>&1; then
        bad "$f (libk)" "does not compile against the library"
    elif ! grep -qF "modules/$lib" "$tmp/log"; then
        bad "$f (libk)" "does not link $lib"
    elif ! "$tmp/prog" > "$tmp/actual" 2> "$tmp/log"; then
        bad "$f (libk)" "exits with a failure"
    elif ! cmp -s "$tmp/expected" "$tmp/actual"; then
        diff "$tmp/expected" "$tmp/actual" > "$tmp/log"
        bad "$f (libk)" "output differs (expected < > actual)"
    else
        ok
    fi
done

# Kelvin's modules/ as make install lays it out, next to an installed
# kelvinc and through KELVIN_HOME, from a directory without ./modules (#46)
mkdir -p "$tmp/inst/bin" "$tmp/inst/lib/kelvin/modules" "$tmp/away"
cp "$(command -v "$kelvinc_path")" "$tmp/inst/bin/kelvinc"
cp modules/kelvin_prelude.h modules/k*.h modules/libkelvin.a modules/libk*.a \
    modules/*.k modules/*.kh "$tmp/inst/lib/kelvin/modules/"
sed -n 's|^[[:space:]]*// out: \{0,1\}||p' examples/complex.k > "$tmp/expected"
# a program that imports IO, whose IO.kh and libkIO.a are found as the installed modules/ (#143, #144)
printf '%s\n' '#import <IO>' 'let main():int32 { IO.stdout.println("io"); return 0 }' > "$tmp/away/io.k"
for how in installed KELVIN_HOME; do
    if [ "$how" = installed ]; then
        set -- env -u KELVIN_HOME "$tmp/inst/bin/kelvinc"
    else
        set -- env KELVIN_HOME="$tmp/inst" "$kelvinc_path"
    fi
    if ! (cd "$tmp/away" && TMPDIR=$tmp "$@" -v -o "$tmp/prog" "$OLDPWD/examples/complex.k") > "$tmp/log" 2>&1; then
        bad "modules/ ($how)" "does not compile"
    elif ! grep -qF "lib/kelvin/modules/libkelvin.a" "$tmp/log"; then
        bad "modules/ ($how)" "does not link the installed libkelvin.a"
    elif ! (cd "$tmp/away" && TMPDIR=$tmp "$@" -v -o "$tmp/io" io.k) > "$tmp/log" 2>&1; then
        bad "modules/ ($how, IO)" "does not compile"
    elif ! grep -qF "lib/kelvin/modules/libkIO.a" "$tmp/log" || ! grep -qF "lib/kelvin/modules/libkOS.a" "$tmp/log"; then
        bad "modules/ ($how, IO)" "does not link the installed libkIO.a and libkOS.a"
    elif [ "$("$tmp/io" 2>&1)" != io ]; then
        bad "modules/ ($how, IO)" "does not run"
    elif ! "$tmp/prog" > "$tmp/actual" 2> "$tmp/log"; then
        bad "modules/ ($how)" "exits with a failure"
    elif ! cmp -s "$tmp/expected" "$tmp/actual"; then
        diff "$tmp/expected" "$tmp/actual" > "$tmp/log"
        bad "modules/ ($how)" "output differs (expected < > actual)"
    else
        ok
    fi
done

for f in tests/error/*.k; do
    [ -e "$f" ] || continue
    # bytes, not characters: a test of invalid UTF-8 (#295) holds byte 0xFF,
    # where a UTF-8 locale's sed (macOS) stops, and want would be empty
    want=$(LC_ALL=C sed -n 's|^[[:space:]]*// error: ||p' "$f" | head -1)
    if "$KELVINC" -o "$tmp/prog" "$f" > "$tmp/log" 2>&1; then
        bad "$f" "built, but should have been rejected"
    elif ! grep -qF -- "$want" "$tmp/log"; then
        bad "$f" "error output does not contain '$want'"
    else
        ok
    fi
done

for f in tests/c/*.c; do
    [ -e "$f" ] || continue
    sed -n 's|^[[:space:]]*// out: \{0,1\}||p' "$f" > "$tmp/expected"
    for link in static shared; do
        if [ "$link" = static ]; then
            set -- modules/libkelvin.a -lm -lpthread
        else
            set -- -Lmodules -lkelvin -Wl,-rpath,"$(pwd)/modules" -lm -lpthread
        fi
        if ! "$CC" -std=c11 -isystem modules -o "$tmp/cprog" "$f" "$@" > "$tmp/log" 2>&1; then
            bad "$f ($link)" "does not build"
            continue
        fi
        "$tmp/cprog" > "$tmp/actual" 2> "$tmp/log"
        status=$?
        if [ "$status" -ne 0 ]; then
            bad "$f ($link)" "exited with status $status"
        elif ! cmp -s "$tmp/expected" "$tmp/actual"; then
            diff "$tmp/expected" "$tmp/actual" > "$tmp/log"
            bad "$f ($link)" "output differs (expected < > actual)"
        else
            ok
        fi
    done
done

# a C compiler with no __int128 gets Kelvin's sentence of it (#828): the macro that says it has one is taken away
printf '#include <kelvin_prelude.h>\n' > "$tmp/no128.c"
"$CC" -std=c11 -U__SIZEOF_INT128__ -fsyntax-only -isystem modules "$tmp/no128.c" > "$tmp/log" 2>&1
if grep -q 'Kelvin needs a C compiler that has __int128' "$tmp/log"; then
    ok
else
    bad "kelvin_prelude.h" "does not say that Kelvin needs __int128 where the C compiler has none"
fi

# one version (#467): kelvinc's, and the editor package's, which names the .vsix
want=$(sed -n 's/^  "version": "\(.*\)",$/\1/p' editors/vscode/package.json)
have=$("$KELVINC" --version)
if [ "$have" = "kelvinc $want" ]; then
    ok
else
    printf '%s\n' "kelvinc --version: $have; editors/vscode/package.json: $want" > "$tmp/log"
    bad "kelvinc --version" "differs from the editor package's version"
fi

rm -f "$tmp/log"
printf '%d passed, %d failed\n' "$pass" "$fail"
[ "$fail" -eq 0 ]
