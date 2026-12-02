# The documents of Kelvin

One topic each, in the order a reader new to Kelvin might take them;
[versusC.md](versusC.md) has every difference from C at a glance,
[gotcha.md](gotcha.md) what Kelvin is not, and
the design decisions, numbered `#N` throughout, are in
[Design.md](../Design.md), with the conversations that made them in
[Dialogue.md](../Dialogue.md).

## Starting

- [versusC.md](versusC.md): Kelvin versus C, every difference in one
  table, and this list of documents with what each holds.
- [gotcha.md](gotcha.md): what Kelvin is not, for one who knows Swift,
  JavaScript or Python: no closures, no generics or protocols of a
  program's own, no classes, no exceptions, no garbage collector, and
  what to write instead (#619).
- [grammar.md](grammar.md): names, Unicode's and emoji too (#385),
  declarations, type inference, the ways to quote text, expressions,
  lines and `;`, assignment as a statement, the C habits kelvinc catches.
- [literals.md](literals.md): each literal beside its counterpart, `[0, 1]`
  and `$[0, 1]`, `"ab"` and `$"ab"`, `1_000` and `i64("1_000")`: when it
  is read, where it lives, and what type it is (#677).
- [operators.md](operators.md): every operator with C's precedence,
  and what moved: `^`, `~`, `&`, `as`, `:=`, `p++`, ranges; `**`,
  Python's power (#380).
- [flow-controls.md](flow-controls.md): `if`, `while`, `do`, `for`,
  ranges, `for x in s`, and conditions as `bool`.
- [functions.md](functions.md): `let f(...)`, functions of a type,
  function types, anonymous functions, overloading, methods.

## Values

- [integers.md](integers.md): `int8` to `uint128`, their literals,
  conversions of any number, numbers from text, powers, `**`, `b.pow(e)`
  and `b.pow(e, m)` (#380), and bits, `x.bits` and `x.bits[n]` (#530).
- [floatingpoint.md](floatingpoint.md): `float32`, `float64` and
  `float128`, their literals, reading, printing and text, `x ** y`;
  `f128`, IEEE 754's binary128, the prelude's (#811), the same bits on
  every platform, and its functions; `clongdouble`, C's `long double`,
  for C's interfaces alone, and why to use `f128` instead (#838).
- [bool.md](bool.md): `bool`, `true` and `false`, where a `bool` comes
  from, conditions, converting, `b.flip()`.
- [bits.md](bits.md): a number's bits, each a `bool` by its place,
  `x.bits` of an integer and `b.bits` of a `BigInt`, `x.bits[n]`,
  `x.bits[n].flip()`, and `!!n`, a bit's `bool` (#387, #530, #531);
  `Bits` is no more (#532); C's bit-fields'
  stead.
- [cstr.md](cstr.md): `cstr`, C's text, literals, byte arrays and text
  on the stack, reading numbers, walking by byte (#525).
- [strings.md](strings.md): `String`, Kelvin's text on the heap,
  `$"..."` and `` $`...` ``, graphemes, `find`, `has`, `trim`, and
  codepoints, each a `u32`.
- [bytes.md](bytes.md): `Bytes`, any bytes on the heap: `Bytes("text")`,
  `Bytes([...])`, `b[i]`, `b += x`, `b.string()`, `b.escape()`, base64.
- [pointers.md](pointers.md): `T^`, `:=` for references, `any^`,
  `nowhere`, `.next`, `.prev`, `.isNull`.
- [arrays.md](arrays.md): `[T]` and `[T](N)`, `[...]` initializers,
  `.count`; `Array<T>`, `$[T]`, the growable one on the heap, with
  `map`, `filter`, `reduce`, `sort`, `sorted`, `reverse`, `reversed`,
  and `join`, `joined` (#461).
- [dictionaries.md](dictionaries.md): `Dictionary<K, V>`, `${K: V}`:
  entries, lookup, `keys` and `values`, walking.
- [sets.md](sets.md): `Set<T>`, `${T}`: elements, `has`, `insert`, the
  set algebra, walking.
- [ranges.md](ranges.md): `Range<T>`, `a..<b`, `a...b`, `a...`, a
  Sequence of integers, with `map`, `filter`, `reduce`, `lazy` and
  `prefix` (#373).
- [iterators.md](iterators.md): `Iterator<T>`, a state and a function,
  `var T.next():E?`, Sequences' `makeIterator()`, `for x in it`, and
  `map`, `filter`, `reduce` and `flatMap` of one (#318, #319, #321, #325).
- [structs.md](structs.md): structs by their bare name, members,
  initializers, a struct with no tag, methods, attributes, subscripts,
  operators, `extend` and `Self`.
- [unions.md](unions.md): unions the same way, and one with no tag.
- [enums.md](enums.md): C's enums, and enums with values, a union that
  knows its case.
- [optionals.md](optionals.md): `T?`, `none` and `some`, `??`, `if let`.
- [results.md](results.md): `Result<T, U>`, `ok` and `err`, `??`,
  `if let`, `try`, switching on it.
- [ownership.md](ownership.md): the owners on the heap and their rules:
  freed by their block, moved by `return` and by passing, copied by
  `.copy()`, borrowed by `&`; an owner's name starts with a capital.

## Reading and writing

- [properties.md](properties.md): `.size`, `.count`, `.typename`,
  `.cstr`, `.dec`, `.hex`, `.oct`, `.bin`, `.addr`, `.isNull`, and the
  rest, by type.
- [printing.md](printing.md): `print`, `println`, template literals,
  `` $`...` `` a String from one, `.pretty`.
- [io.md](io.md): `IO`, files and the standard streams as owners,
  `#import <IO>`.
- [sys.md](sys.md): `SYS`, the program, the prelude's (#302)
- [namespace.md](namespace.md): `Kelvin.name`, the prelude's name
  whatever the program calls its own, functions and types (#600)
- [tasks.md](tasks.md): `async f(x)`, `await` and `Task<T>`, a call
  on a thread of its own (#312)
- [os.md](os.md): `OS`, the system around the program,
  `#import <OS>`.
- [c-interfaces.md](c-interfaces.md): C headers, typedefs, C's
  functions, `libkelvin` from C, the C compiler.
- [c-contract.md](c-contract.md): the C a program becomes, which
  another compiler of Kelvin must write: the file, the build, types,
  owners, names, main.

## Modules

- [modules.md](modules.md): `#import` of Kelvin files, `modules/`, a
  module as `M.kh` and `libkM`, `kelvinc --lib`.
- [math.md](math.md): math.h for `f64` and `f32`, the prelude's (#591).
- [complex.md](complex.md): complex numbers (#829): `cf64`, `cf32`
  and `cf128`, of floats, and `ci64` and `ci128`, Gaussian integers,
  with no import; and
  `CBR`, `CBF` and `CBI`, of any size, in short.
- [rational.md](rational.md): `#import <Rational>`, `rat64`, a
  numerator over a denominator, `1.over(3)`, exact arithmetic, with
  infinities and a NaN as a float has (#538); `rat32`, `rat16` and
  `rat8` (#539); `BigRat` of two `BigInt`s, of any precision (#540).
- [bignum.md](bignum.md): `#import <BigNum>`, the numbers of any
  size in one library (#590): `BigFloat`; `CBR` and `CBF`, complex
  numbers of two BigRats and of two BigFloats; math's functions of
  them and of a `BigRat`, each to a precision; and `CBI`, a Gaussian
  integer of two BigInts (#820).
- [bigfloat.md](bigfloat.md): `BigFloat`, with `#import <BigNum>`, a
  float of any precision, a `BigInt` times a power of 2, rounded to
  `BigFloat.precision` bits, 256 (#834); `x.round(precision, rule)` (#576).
- [combinatorics.md](combinatorics.md): `#import <Combinatorics>`,
  `Permutation`, `Combination`, `PowerSet`, `BaseN` and
  `CartesianProduct`, walked and indexed by a `BigInt`, and
  `factorial`, `combination` and their kin (#614);
  `UniquePermutation`, `Permutations` and `Combinations` (#615).
- [prime.md](prime.md): `#import <Prime>`, `n.isPrime`,
  `n.nextPrime`, `n.prevPrime` and `N.primes` of every integer type and
  of `BigInt`, as swift-bignum has them (#668), and
  `BigInt.generatePrime(bits)`, a random prime (#672); and
  `#import <GaussianPrime>`, `z.isGaussianPrime` of a Gaussian integer
  (#831).
- [json.md](json.md): `#import <JSON>`, `JSON.parse` and
  `JSON.stringify` as JS has them.
- [sion.md](sion.md): `#import <SION>`, SION values, JSON with more.
- [msgpack.md](msgpack.md): `#import <MsgPack>`, MessagePack of a SION.
- [unicodedata.md](unicodedata.md): the prelude's `UnicodeData` (#520),
  normalization, graphemes, the case mappings, a codepoint's data; a
  String of codepoints, `grapheme(...)` and `String.fromCodepoints(...)`
  (#526).
- [regexp.md](regexp.md): the prelude's `RegExp` (#504), `$/pattern/flags`, JS's
  regular expressions over Strings and Bytes.
- [bigint.md](bigint.md): the prelude's `BigInt` (#507), integers of any
  size, with Kelvin's operators, and its bits, `b.bits` and `b.bits[n]`
  (#531).
- [fetch.md](fetch.md): `#import <fetch>`, JS's `fetch(url)` as a GET
  over HTTP and HTTPS, a `Result<Response, Error>`.
- [localstorage.md](localstorage.md): `#import <localStorage>`, JS's
  `localStorage`, text kept in a file of the program's between runs.
