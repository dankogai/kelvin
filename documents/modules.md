# Modules: `#import` and `modules/`

How a program brings in Kelvin files, headers and libraries with `#import`, and what `modules/` holds.

## Synopsis

```swift
#import <Rational>              // modules/Rational.kh, and libkRational.a beside it (#599)
#import <SION>                  // modules/SION.k, its source compiled with the program
#import <IO>                    // modules/IO.kh, and libkIO.a beside it
#import <ctype.h> as C          // a C header's names

let main():int32 {
    IO.stdout.println("io")
    println(1.over(3) + 1.over(6), " ", toupper(97))
    return 0
}
```

## Description

A Kelvin file is brought into a program with `#import`, and Kelvin's own
files, its prelude header and its libraries live in one directory,
`modules/`. A module is a Kelvin source, `M.k`, or a header and a
library, `M.kh` and `libkM` (#143). This document has the import, the
search, the overlays (#551), the layout, and the modules so far:
`SION.k` and `MsgPack.k`, sources, and `IO`, `OS`, `UnicodeData`,
`RegExp`, `BigInt`, `f128`, `math`, `JSON`, `Rational`, `BigNum`,
`Combinatorics`, `Prime` and `GaussianPrime`, each a header and a library. C headers are in
[c-interfaces.md](c-interfaces.md).

### Kelvin files: `#import <Rational>`

`#import` of a `.k` file, without `as C`, brings in its source: its
declarations are compiled with the program as if written where the
import is (#40), which is at the top level. `#import <SION>` is one,
modules/SION.k; `<Rational>` was one, and is a header and a library
since #599, below.

- A name with no extension is a module: `#import <JSON>` is
  `#import <JSON.kh>`, a header with a library (#143), where there is
  one, else `#import <JSON.k>` (#112).
- `"x.k"` is found next to the importing file, and `<x.k>` in
  `./modules`, of the directory kelvinc runs in, and then in Kelvin's
  own `modules/` (#46), which also holds the runtime,
  `kelvin_prelude.h` and `libkelvin`.
  - That is in the source tree, or in `$PREFIX/lib/kelvin/modules`
    after `make install`, or under `$KELVIN_HOME`.
- A file is brought in once, however often it is imported, also
  through other files or other paths.
- A declaration ends where a file does, and errors in a file, also an
  unfinished one at its end, name its own lines.
- A C header it imports as `"x.h"` is the one next to it.
- Its functions are named by their parameter types in C (#41), so that
  they never clash with C's, except the C functions it declares by
  hand, which keep their names.

### A header and a library: `M.kh` and `libkM`

A large module is a header and a library, as a C library is (#143):
`M.kh`, a Kelvin file of declarations, and `libkM.a`, or a shared
`libkM.dylib` or `libkM.so`, beside it, both in `modules/`. `#import
<M>` brings in the header and links the library, with no flag to
write.

<!-- fragment -->
```swift
#import <IO>                    // modules/IO.kh, and libkIO.a beside it
#import <shout>                 // ./modules/shout.kh, and ./modules/libkshout.a

let main():int32 {
    IO.stdout.println("io")
    shout("modules")
    return 0
}
```

- **`M.kh`** is a Kelvin file, read as `M.k` is (#40): declarations,
  and `#import <kM.h> as C` of the C header its library needs.
  - It may import other modules: `IO.kh` imports `<OS>`, which IO's
    files are built on, so `#import <IO>` brings OS in too.
- **`libkM`** is linked where `M.kh` is found: `libkM.a` by its path,
  else `-lkM` where only a shared one is, before `libkelvin`, in the
  order imported, so that a library a later one calls comes after it.
  - A `.kh` with no library beside it is a header alone, as a C
    header-only library is.
  - **`libkM.link`** beside the library holds what it needs of the
    system, flags split on whitespace, such as
    `-L/opt/local/lib -lssl -lcrypto`, linked right after it (#482):
    `make` writes `fetch`'s, OpenSSL's flags.
- **`#import <M>`** takes, in `./modules` and then in Kelvin's
  `modules/`, the first of:
  1. `M.kh`, with `libkM.a`, `.so` or `.dylib` beside it: the header is
     read, and the library linked;
  2. `M.k`: the source, included in the importing program as if written
     there (#40).
  - `#import <M.kh>` and `#import <M.k>` name one or the other.
- **Kelvin's own** are `IO` ([io.md](io.md)) and `OS`
  ([os.md](os.md)), built by `make` from runtime/io.c and runtime/os.c
  into `libkIO` and `libkOS`, with the C headers `kIO.h` and `kOS.h`;
  a program without them links the core alone, which is why they are
  modules: one day a program may run where there is no IO.
  - `UnicodeData` ([unicodedata.md](unicodedata.md), #156) is written in
    Kelvin, modules/UnicodeData.k over its C tables; `make` builds it
    with `kelvinc --prelude` (#504) into `UnicodeData.kh` and an object
    that libkelvin holds; it is the prelude's (#520), in every program
    with no import, as String is.
  - `RegExp` ([regexp.md](regexp.md), #157) is the same over its engine,
    runtime/regexp.c, on `UnicodeData`; it is the prelude's (#504): a
    program that names `RegExp`, or writes a `$/.../` literal, has it
    with no import.
  - `BigInt` ([bigint.md](bigint.md), #507), integers of any size, is a
    module of the prelude too, written in Kelvin alone: a program that
    names `BigInt` has it.
  - `f128` ([floatingpoint.md](floatingpoint.md#f128-ieee-754s-binary128), #811), IEEE 754's binary128, is a
    module of the prelude too, written in Kelvin alone on `BigInt`: a
    program that names `f128` or `float128` has it, and one that
    names `cf128` or `complexFloat128`, its complex number (#832).
  - `math` ([math.md](math.md), #43) is a module of the prelude too
    (#591), written in Kelvin over C's `math.h`: a program that names
    one of its names, `sin`, `cf64`, `f64.tau`, has it.
  - A module of the prelude is read before all else, written
    `#import <math>` or not, wherever that import stands (#601).
    - A module's header does not write the prelude's imports, so one
      that names `cf64` counts on math's being read before it.
    - `BigNum.kh` writes `#import <math>`: a header that named `cf64`
      and was imported before `<BigNum>` came before math, and C did
      not know its `cf64`.
    - `f128.kh` writes `#import <BigInt>`: a program that wrote
      `#import <BigInt>` and named `f128` had f128's declarations read
      before BigInt's, and kelvinc refused them (#851).
  - A module of the prelude is linked from the static libkelvin.a, as
    the rest of it: a program that uses none of it links none of it.
  - `JSON` ([json.md](json.md)) is built the same from `JSON.k` alone
    (#484), so that `fetch` ([fetch.md](fetch.md)) may import it: a
    module built by `kelvinc --lib` that imports a Kelvin source holds
    its code, and a program that imports the source too would define
    it twice, which the linker refuses.
  - `math.k` stays a Kelvin source, included where it is imported.
    `JSON.k` is the example of how a module is written in Kelvin.

### Building a module: `kelvinc --lib M.k`

`kelvinc --lib M.k` (#146) builds a Kelvin file into a module: `M.kh`,
its declarations with the bodies dropped, and `libkM.a`, its code,
with `libkM.dylib` or `libkM.so` beside it (#147), all in `./modules`,
or in the directory `-o` names.

```
kelvinc --lib geo.k                  # ./modules/geo.kh, libkgeo.a and libkgeo.dylib|.so
kelvinc --lib modules/JSON.k -o lib  # lib/JSON.kh, lib/libkJSON.a and lib/libkJSON.dylib|.so
```

- **The header** holds what a program needs, as the source wrote it:
  its imports, its structs, unions and enums whole, and a prototype of
  each function, method, function of the type, operator, attribute
  and subscript, in their `extend` blocks.
  - A global is `extern let x:T` or `extern var x:T`, with the type
    kelvinc inferred.
    - One that owns is declared there alone, with no `= {0}`, which would
      define it in the program a second time; the library frees it as
      the program exits, registered as it is loaded, as a program's main
      registers its own (#491).
  - A C function's prototype, `let exp(x:f64):f64` with no body, is
    `extern let exp(x:f64):f64` there: in a `.kh`, a prototype without
    `extern` is the library's own function.
  - An `inline` function, method or operator (#392) is copied with its
    body, so that a program inlines it, as C's `static inline` in a
    header: it uses what the header declares, not a `static` helper of
    the module.
  - `T.cstr()` is copied with its body: a text method is inline, sized
    by its template, in each file that uses the type.
  - A `static let f()` of the file, C's static, is left out; a
    `static let` of a type is a function of the type, and kept.
  - A computed attribute of a type, `static let x:R { ... }` (#595),
    is written `static let x:R { get }`: with nothing after its type
    it would read as a stored one's declaration.
  - A type attribute, `static var T.x = v`, waits: a program cannot
    declare one yet, so a library may not hold one.
  - An `#inline C { ... }` at the top level is an `#inline C` of its
    declarations (#199), so that a program sees its names; see
    [c-interfaces.md](c-interfaces.md#inline-c).
- **The library** is the file's C, compiled with `-fPIC` into one
  object and archived; its functions are named by their types, as a
  program's prototypes of them are, so that the names meet.
  - A library has no `main`, which is an error.
- **A library is linked before those its module imports** (#599), as
  C's linker reads each once, in order, and takes from one what the
  ones before it ask for.
  - `BigNum.kh` imports `<Rational>`, so `libkBigNum` is linked before
    `libkRational`, whichever of the two a program imports first.
  - One imported already is moved after the module whose header
    imports it, and what it imports after it.
- **The shared library** (#147), `libkM.dylib` on macOS and `libkM.so`
  elsewhere, is the same object linked against the shared `libkelvin`
  and the shared libraries of the modules the file imports, or their
  static ones where there is no shared one, for C and other toolchains:
  a C program links it, and the shared `libkelvin` with it, and calls
  the module's functions by the names `--emit-c` shows, with
  `-Wl,-rpath` for the directories the libraries are in, since on Linux
  a program's run path does not reach a library's own dependencies.
  `#import <M>` links `libkM.a`.
- **Attributes and subscripts** may be prototypes in a `.kh` only:
  `let norm1:f64`, `var first:f64`, `let [](i:i64):f64`, each declaring
  the getter, and the setter where it is a `var`.

### Separate compilation: `kelvinc -c`

`kelvinc -c F.k` (#281) compiles a file into an object, `F.o` in the
current directory or the path `-o` names, as `cc -c` does, and links
nothing.

```
kelvinc -c util.k                    # ./util.o
kelvinc -c main.k -o build/main.o    # build/main.o
kelvinc -o app build/main.o util.o   # links the objects into ./app
kelvinc main.k util.o                # compiles main.k, linking util.o, into ./main
```

- **Linking:** `.o` and `.a` files are linked with the source, or
  alone, with `libkelvin`.
  - With objects alone, the program is named after the first, `main`
    of `main.o`, unless `-o` names it; `--run` runs it.
  - Objects no longer show what they import, so kelvinc links the
    library of every module in `./modules` and Kelvin's `modules/`, each
    before the ones it imports. A static library brings in only what is
    called.
- **Calling another file:** a file declares the functions of another
  by their prototypes, `let twice(x:i64):i64`, with no body.
- **Not yet:** two objects that `#import "x.k"` both hold x's functions,
  which the linker refuses as duplicate symbols; a module built with
  `--lib` is how files share code for now.
- **kc** (selfhost/) has `-c` too, and kelvinc links its objects.

### Overlays: `A+B.k`

An overlay is a module that comes with two others (#551), as Swift's
cross-import overlay: where `<A>` and `<B>` are both imported,
`A+B.k` is imported too, with no `#import` of it written.

<!-- fragment -->
```swift
#import <len>                   // ./modules/len.k:  struct len { m: f64 }
#import <time>                  // ./modules/time.k: struct time { s: f64 }
                                // ./modules/len+time.k comes with the two:
let v = len(100.0) / time(8.0)  //   its operator, a length over a time,
println(v)                      //   and its type, a speed
```

- **What it is for:** what `A` offers of `B`'s types, which neither
  module knows of alone.
  - A program that imports one of the two neither sees the overlay nor
    compiles it.
  - Kelvin has no `#if`, on purpose
    ([c-interfaces.md](c-interfaces.md)): a file cannot ask what else
    is imported, so the question is the file's name.
- **Where it is looked for:** `A+B.kh`, else `A+B.k`, in `./modules`
  and then in Kelvin's `modules/`, as any module.
  - `A+B` and `B+A` are two overlays, `A`'s of `B` and `B`'s of `A`;
    each is read where it is there.
- **Where it stands:** right after the later of the two, as if
  `#import <A+B>` were written there, whichever the program imports
  first.
  - The two need not be imported by one file: one may come through
    another module.
  - Overlays that stand at one place are in the order found (#579),
    so one may be written with another's, which it imports:
    `#import <A+B>` in `A+C.k`.
  - A prelude's module counts: `BigInt`, where the program names it.
- **What it holds:** anything a module does.
  - It imports `<A>` and `<B>` itself, so that it reads alone too;
    they are brought in once.
  - What it imports may make another pair, whose overlay is read too.
  - An overlay of an overlay, `A+B+C`, is not looked for.
- **Written out**, `#import <A+B>` is a module as any, read once.
- **Kelvin's own** were two, `math+Rational.k` (#552 to #554) and
  `math+BigFloat.k` (#580 to #582), until #590 made them parts of one
  module, `<BigNum>` ([bignum.md](bignum.md)): Kelvin's modules/ has
  none now, and a project's own are read as before.
- **kc** (selfhost/) reads overlays too.

### `modules/`

```
modules/                  in the source tree, or $PREFIX/lib/kelvin/modules
    kelvin_prelude.h      the prelude: print, println, the properties
    libkelvin.a           built by make, linked into every program
    libkelvin.dylib|.so   the same, for use from C and other toolchains
    IO.kh, kIO.h          #import <IO> (#144, io.md): the header, and its C header
    libkIO.a|.dylib|.so   its library, linked by the import
    OS.kh, kOS.h          #import <OS> (#145, os.md); SYS is the prelude's (sys.md)
    libkOS.a|.dylib|.so   its library
    UnicodeData.kh        the prelude's, in every program (#156, #520, unicodedata.md), built by make from UnicodeData.k
    kUnicodeData.h        its C header; the Unicode tables are libkelvin's (#504)
    RegExp.kh             the prelude's RegExp (#157, #504, regexp.md), built by make from RegExp.k; $/.../ literals
    BigInt.kh             the prelude's BigInt (#507, bigint.md), built by make from BigInt.k
    f128.kh               the prelude's f128 (#811, floatingpoint.md) and cf128 (#832, complex.md), built by make from f128.k
    kRegExp.h             its C header; the engine is libkelvin's (#504)
    math.kh               the prelude's math (#148, #591, math.md), built by make from math.k: math.h for f64 and f32, cf64 and cf32, ci64 and ci128
    Rational.k            #import <Rational> (#538-#540, rational.md): rat64 to rat8, BigRat, n.over(d)
    Rational.kh           its header, built by make from Rational.k with kelvinc --lib (#599)
    libkRational.a|.dylib|.so   its library, linked by the import
    BigNum.kh             <BigNum>'s header, built so too (#599)
    libkBigNum.a|.dylib|.so     its library, linked before Rational's, which it uses
    BigNum.k              #import <BigNum> (#590, bignum.md): BigFloat, a float of any precision (#576, bigfloat.md), CBR and CBF, complex numbers of two BigRats and of two BigFloats, and math's functions of them and of a BigRat; it imports <math> and <Rational>
    Combinatorics.k       #import <Combinatorics> (#614, combinatorics.md): Permutation, Combination, PowerSet, BaseN, CartesianProduct, UniquePermutation, Permutations, Combinations
    Combinatorics.kh      its header, built by make so too
    libkCombinatorics.a|.dylib|.so   its library
    Prime.k               #import <Prime> (#668, prime.md): n.isPrime, n.nextPrime, n.prevPrime, n.isSurelyPrime and N.primes of every integer type and of BigInt; BigInt.generatePrime(bits) (#672)
    Prime.kh              its header, built by make so too
    libkPrime.a|.dylib|.so   its library
    GaussianPrime.k       #import <GaussianPrime> (#831, prime.md): z.isGaussianPrime of a ci64, a ci128 and a CBI
    GaussianPrime.kh      its header, built by make so too
    libkGaussianPrime.a|.dylib|.so   its library, linked before Prime's and BigNum's, which it uses
    JSON.k                #import <JSON> (#113, json.md)
    SION.k                #import <SION> (#152, sion.md): SION values, text in and out
    MsgPack.k             #import <MsgPack> (#153, msgpack.md): MessagePack of a SION
./modules/                a project's own, looked in first
    x.kh, libkx.a         #import <x>: the header, and its library linked by the import (#143)
    x+y.k                 an overlay (#551): read where <x> and <y> are both imported
    x.k, x.h, libx.a      #import <x.k>, #import <x.h> as C, KELVIN_CFLAGS=-lx
```

- `#import <x.k>`, or `#import <x>` (#112), looks in `./modules` of the
  directory kelvinc runs in, then in Kelvin's `modules/`.
  - Kelvin's `modules/` is the first of `$KELVIN_HOME`, kelvinc's own
    directory (the source tree) and its parent (an installation,
    `bin/../lib/kelvin/modules`) that holds `kelvin_prelude.h` (#46).
- C looks in both for headers and libraries too (`-I`, `-L`), so a
  project's `./modules` may hold a C header or a static library beside
  its Kelvin files, and `KELVIN_CFLAGS=-lx` links `./modules/libx.a`.
  - `KELVIN_CFLAGS` go after the program's C, as a library must.
- `make install PREFIX=...` puts `kelvinc` in `$PREFIX/bin` and the whole
  of `modules/` in `$PREFIX/lib/kelvin/modules`, the `.kh` files, the C
  headers and the `libkM` libraries too.

### Math: `modules/math.k`

`math` is `math.h` and its complex counterpart (#148), the prelude's
since #591, with no import:
the functions of `math.h` for `f64` and `f32`, each a method too,
`x.sin()`, the constants as attributes of the type, `f64.pi`, and `cf64`
and `cf32`, complex numbers, `complexFloat64` and `complexFloat32` by their
aliases (#150), with `x.i` a quarter turn, and `ci64`, a Gaussian
integer (#819): see [math.md](math.md) and
[complex.md](complex.md).

- Its functions of a `BigRat`, a `CBR`, a `BigFloat` and a `CBF` are
  `<BigNum>`'s (#590), below.

### UnicodeData: `modules/UnicodeData.k`

The prelude's `UnicodeData` (#156, #520), in every program with no
import, is the Unicode Character Database:
`s.normalize(nfc)`, `nfd`, `nfkc` and `nfkd`, `s.graphemes`, the
grapheme clusters as an `Array<String>`, bound before it is walked, the
case mappings `s.upper()`, `s.lower()` and `s.fold()`, and a
codepoint's, a `u32`'s, `.name`, `.category`, `.combining`,
`.decomposition` and the rest: see [unicodedata.md](unicodedata.md).

### RegExp: `modules/RegExp.k`

`RegExp` (#157) is regular expressions, JS's over Strings, and the
`$/pattern/flags` literal, the prelude's since #504, with no import: `re.test(&s)`,
`re.exec(&s)`, `s.match(&re)`, `s.replace(&re, "$1")`, `s.split(&re)`,
with `\p{...}` by category, script and property, and `\X` for a
grapheme cluster: see [regexp.md](regexp.md).

### BigInt: `modules/BigInt.k`

`BigInt` (#507) is integers of any size, the prelude's, with no import:
`BigInt(1) << 100`, `BigInt("12345678901234567890") * 3`, `b / 7` and
`b % 7` truncated, `b.text(16)`, `b & 0xff`: see [bigint.md](bigint.md).

### Rational: `modules/Rational.k`

`#import <Rational>` brings in rational numbers (#538): `rat64`, two
`i64`s in lowest terms, made by `n.over(d)`, with exact arithmetic and
a float's infinities and NaN, `rat32`, `rat16` and `rat8` of the
narrower integers (#539), and `BigRat` of two `BigInt`s (#540): see
[rational.md](rational.md).

- It is a header and a library (#599), `Rational.kh` and
  `libkRational`, which `make` builds from the source with
  `kelvinc --lib`, as it builds `JSON`'s: a program reads the
  declarations and links the code, and compiles neither.
  - `<BigNum>`'s header imports it, so it is one too: its source in a
    program beside the library's own copy would not link.

### BigNum: `modules/BigNum.k`

`#import <BigNum>` brings in the numbers of any size (#590): see
[bignum.md](bignum.md).

- `BigFloat` (#576), a floating-point number whose mantissa is a
  `BigInt`, every result rounded to `BigFloat.precision` significant
  bits, 256, with `x.round(precision, rule)` and a float's infinities
  and NaN; print writes the fewest digits that `BigFloat(text)` reads
  back (#577): see [bigfloat.md](bigfloat.md).
- `CBR` (#552) and `CBF` (#581), complex numbers of two BigRats and of
  two BigFloats, and math's functions of a `BigRat`, a `CBR`, a
  `BigFloat` and a `CBF`, each to a precision: all in
  [bignum.md](bignum.md).
- It imports `<math>` and `<Rational>`, so math's own and `BigRat`
  come with it.
- It is a header and a library (#599), `BigNum.kh` and `libkBigNum`,
  built by `make`: its source is some 3700 lines, and a program that
  imported it took 4 seconds to build, where it takes a quarter of
  one.
- It was `#import <BigFloat>` and two overlays before, read where
  `<math>` was imported beside `<Rational>` or `<BigFloat>`.

### SION and MessagePack: `modules/SION.k` and `modules/MsgPack.k`

`#import <SION>` (#152) brings in `SION`, a SION value, JSON with more,
as an enum with values keyed by any value, with `SION.parse(text)` and
`SION.stringify(&s, space)`: see [sion.md](sion.md). `#import <MsgPack>`
(#153) packs one into MessagePack and back, `MsgPack.pack(&s)` and
`MsgPack.unpack(&b)`: see [msgpack.md](msgpack.md).

### Combinatorics: `modules/Combinatorics.k`

`#import <Combinatorics>` (#614) brings in `Permutation`, `Combination`,
`PowerSet`, `BaseN` and `CartesianProduct`, each a Sequence of the
indices of its elements that is indexed by an `i64` or a `BigInt`,
`UniquePermutation`, `Permutations` and `Combinations` (#615), and
`factorial`, `permutation`, `combination`, `factoradic` and
`combinadic`: see [combinatorics.md](combinatorics.md).

- It is a header and a library, `Combinatorics.kh` and
  `libkCombinatorics`, built by `make` as `<Rational>`'s are.
- It is built on the prelude's `BigInt`, in which it counts.

### Prime: `modules/Prime.k`

`#import <Prime>` (#668) gives each integer type and `BigInt`
`n.isPrime`, `n.nextPrime`, `n.prevPrime`, `n.isProbablePrime` and
`n.isSurelyPrime`, and `N.primes`, an Iterator of the type's primes, as
swift-bignum has them, and `BigInt.generatePrime(bits)`, a random prime
of that many bits, as OpenSSL's libcrypto makes one (#672): see
[prime.md](prime.md).

- It is a header and a library, `Prime.kh` and `libkPrime`, built by
  `make` as `<Combinatorics>`' are.
- It is built on the prelude's `BigInt`, which tests an `i128`'s, a
  `u128`'s and a `BigInt`'s past 2^64.

### GaussianPrime: `modules/GaussianPrime.k`

`#import <GaussianPrime>` (#831) gives a `ci64`, a `ci128` and a `CBI`
`z.isGaussianPrime`, whether a Gaussian integer is a Gaussian prime: see
[prime.md](prime.md).

- It is a header and a library, `GaussianPrime.kh` and
  `libkGaussianPrime`, built by `make` as `<Prime>`'s are.
- Its header imports `<Prime>` and `<BigNum>`, so a program that
  imports it has both, and its library is linked before theirs.

### JSON: `modules/JSON.k`

`#import <JSON>` brings in `JSON`, a JSON value as an enum with values,
with `JSON.parse(text)` and `JSON.stringify(&j, replacer, space)` as JS
has them (#113): see [json.md](json.md).

## Where it lives

`#import` is the core. What it brings in is loaded explicitly: `modules/Rational.k`, with the rationals, comes only with `#import <Rational>`, `IO` and `OS` only with `#import <IO>` and `#import <OS>` (#144, #145), and a C header's names only with `#import <x.h> as C`.
