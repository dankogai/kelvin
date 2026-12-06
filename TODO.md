# TODO

What is left, checked against the code after #902.

- Each item becomes a numbered change of Design.md when it is ordered;
  this list says what is known, not what is planned.
- What was listed here and is done is under Resolved, by its numbers:
  Design.md has the row of each, and Dialogue.md its talk.

## Open

- `f128` and `f64`, what differs still, found as #838 to #844 were
  made, not ordered:
  - A `cf64` of a `cf128` and back need `#import <BigNum>`, the
    prelude's module being built without math.
- `f128`, what is left of it, each found as it was made (#811 to
  #815):
  - `lgamma` by its zeros below -2 keeps some 21 bits past the
    result's last, where its other results keep 120 (#841): its two
    parts there, each some tens, cancel to a number of 2^-110, and
    more than 256 bits would be needed for the promise.
  - Its text is BigInt's, and so are a whole power and `hypot`,
    reckoned whole.
- `cf128`, what is left of it (#832, #833):
  - `a * b` and `a / b` are of several f128 operations each, as a
    `cf64`'s are of f64's, and not the nearest to what they are
    exactly.
  - `pow(z, w)` promises less where its angle `w log z` is past 2 to
    the 16 or a part is far below the other, its angle being of the
    working number's 256 bits; `CBF`'s was reckoned to as many bits
    as the angle asked (#842).
  - A `cf64` of one needs the import, the prelude's module being
    built without math.
- `ci64` and `CBI`, what is left of them, each found as it was made
  (#819, #820):
  - `k.i` of an `i32` or a smaller integer is `i32 has no member 'i'`:
    `i64(k).i`. `4.i` of a literal is a ci64.
  - No `ci32` or smaller; no factors of a Gaussian integer, no next
    Gaussian prime and no `isSurelyGaussianPrime`; the nearest
    quotient, which `gcd` takes, is no method.
  - A `ci128`'s quotient past 62 bits is a bit at a time, 256 steps:
    right, and slow (#830).
  - A `CBI` has no `abs` and no `arg`, a `CBR`'s: `abs(CBR(z))`; and
    there is no `CBI` of a `CBR`, a `CBF` or a `cf64`.
- kc, where it differs from kelvinc, found by #891:
  - `.count` and `.isEmpty` of what is no array: `true.count` kelvinc's
    with no type, kc's `bool`; `'a'.count` kc's `i64` of a `u8`; `(1 +
    2).count` kelvinc's `i64 has no member 'count'`, kc's the arrays'
    sentence; `nowhere.count` kc's `any^ has no member`; `3.isEmpty`
    kelvinc's `a number`, kc's `i64`.
  - `f.isEmpty`, `f.x` and `f.count()` of a function: kelvinc's `(i64):i64,
    a function, has no member ...`, kc's `this member is not known` or
    `'t' needs a type`.
  - `println((-3).typename)`: kelvinc's `i32`, kc's `i64`.
  - A compound literal of a type with parameters: `(Array<i64>){1}` C's
    error of kelvinc's C, `(Set<i64>){1}` built by kelvinc,
    `(Dictionary<i64,i64>){1}` kelvinc's `an entry of a Dictionary is
    written key: value`; kc's `expected ';'` of each.
  - `P{x:1.0}` as a statement: kelvinc's `declarations are written 'var
    name:type'` at 5:5, kc's `expected ';'` at 5:6.

- kc, where it differs from kelvinc, found by #900:
  - `println(c ? true : q)` of an `f64` q: kelvinc prints `1.0`, kc
    `true`.
  - `let x = c ? o : 4` of an `i64?` o: kelvinc infers its type, kc's
    `needs a type`.
  - An Optional beside its T or `none` in a choice, `println(c ? o :
    none)`, `println(c ? 4 : o)` and `(c ? o : p)!`: C's error of kc's
    C, where kelvinc builds them or refuses them in its own words.
  - Both: a character in the choice's sentence is spelled `i64`, `these
    are P and i64` of `c ? p : 'a'`, where 'a' is an `i32`.
- kc, where it differs from kelvinc, found by #901:
  - `var P.zero:P = {0.0}`: kelvinc's `expected '{', found '='`, kc's
    assignment sentence.
  - `let v = 1.0 + (P.zero){1.0}`: kelvinc's operator sentence first;
    `let v = (1, (P.zero){1.0})`: kc's `'v' needs a type`.
  - A let's pointer `let q := &p` of a let p: `h(q)` where a `P^` goes
    and `var w:P^ := q` built by kelvinc, refused by kc as a const
    borrow; `q^ = {2.0}` and `q[0] = {2.0}` kc's list sentence,
    kelvinc's read-only borrow's; `-q` and `switch q { }` each
    compiler's own sentence; `let z:i64 = q.typename` kelvinc's `text`,
    kc's `cstr`.
  - `for x in (xs.count) { }`: C's error of kelvinc's C.
- kc, where it differs from kelvinc, found by #902:
  - `sizeof(Late.type)`: kelvinc's `'Late' is a type, and has no member
    'type'`, kc's `'Late' is a type already: write 'Late', not
    'Late.type'`.
  - `sizeof Late.nosuch` with no parentheses: kelvinc's `sizeof a type
    needs parentheses`, kc's `Late has no type 'nosuch' defined in it`.
  - `for if` and `for 3`: kelvinc's `expected '(', found ...`, kc's
    `expected 'in'` at the next line.
  - A local `extern var g:i32` in a function: kelvinc builds it, kc's
    `expected ';' or a new line before 'var'`.

## Not ordered

Larger than a fix, each waiting for the user's word.

- Self-hosting's mid goal, no C emission, has no number yet.
- A 32-bit target, whose C has no `__int128`: kelvin_prelude.h refuses
  such a compiler (#828).
  - `i128` and `u128` would be Kelvin's own there, two `u64`s, as `f128`
    is, each operator a call in both compilers.
  - `BigInt`'s limbs, `f128` and the rationals, which reckon in a
    `u128`, would be written again in 64 bits.
- Closures and protocols: neither is in 0.4.0, and protocols come
  first when one is taken up.
- Safe primes of `<Prime>`, `BigInt.generateSafePrime(bits)`: not now,
  as the user answered for #672.

## Left as it is

Looked at and decided, or the same in both compilers: no item to do.

- `(RegExp){1}` and `(BigInt){1}` are C's error in both: they are the
  prelude's structs, as `(cf64){...}` and `(f128){...}` are, which a
  program writes as compound literals; a built-in type in parentheses
  before braces, `(String){1}`, is `C casts are not Kelvin` (#891).

- A name declared nowhere is left to C where a C header is imported or
  `#inline C` comes before it, a module's too: it may be C's. So are
  a call, `nope()`, a C function called with no import, `strlen(s)`,
  being sound; a name read before its own `let` in the function; and
  a name beginning `__`, C's `__LINE__` (#890).
- `println(stdout)` and `println(EOF)` with no C header imported are
  `'stdout' is declared nowhere`, where an imported module's headers
  had them built and C's error came otherwise: a program names its C
  (#890).

- A `BigFloat` has no -0.0, as a rational has no negative zero:
  `atan2` of a `y` of -0.0 is a `y` of 0, where C's keeps the sign
  (#885 found).

- A name that is no type, `var p:Nope^ := nowhere` and `let j:JSON =
  1` with no import, is C's error of both, each in its own C's words:
  left to C in both, the user's answer after #797, as neither compiler
  can tell a type only C sees from a misspelling.
- Text longer than a struct's `[u8](N)` member is C's in both: the
  member filled, with no NUL (#730 found).
- A function of rows of four given where the rows' count `n` is 3 is
  built by both, as C takes a row of any count there (#744 found).
- `Result<T, U>.ok({})` and `.ok({1, 2})`, the case by the type's
  name, are built by both, the braces its value's initializer (#743
  found).
- A struct written before an `#inline C` that holds one of its types
  is C's error in both, and so is a global of a struct written after
  the C that holds one (#727 found).
- The number of a prelude enum's word that only C gives is read by no
  program: no enum of the prelude has one.

## Versions

- So long as the grammar and the semantics stay the same, the version
  stays 0.4.x.
  - A fix, an error in Kelvin's words where C's came, a document, and
    kc reading more of what kelvinc reads are 0.4.x.
  - An addition that leaves every program as it was is 0.4.x too, as
    the user chose for an integer type's computed attribute (#668) and
    for `_` among a literal's digits (#671).
  - A change of what a program means, or of what it must write, is
    0.5.0.
    - #818 is one, the user's order: a program that wrote `c64` writes
      `cf64`. The version's number changes with the chores, when they
      are ordered.
    - #834 is another, the user's order: a `BigFloat` of no written
      precision prints 77 digits where it printed 38.
- Release chores are done only when ordered.
  - The next CHANGELOG entry is from #751 on: #751 to #902 so far.
  - The version: kelvinc's KELVIN_VERSION and the VS Code package's.
  - The README's line of the release notes.
  - The tag and the release.

## Provisional rows

- P896 and P898 to P907, the details of #891 and #893 to #902, until
  reviewed; the reviews confirmed every row to P895 and P897, a review's
  own detail row being confirmed by that review (#675).

## Resolved

What this list held and is done, by its numbers. The state they leave:

- kc builds each of the 634 programs of tests/run and examples, and
  each prints what kelvinc's prints.
- kc says each of the 1530 programs of tests/error in kelvinc's words
  and at kelvinc's line and column; selfhost/errors.txt lists none.

The numbers:

- Faults of kelvinc's found by the sweep and after it:
  - a struct that holds itself (#659), a cstr's byte set (#660), a
    constant index past an array's end (#661), an integer divided by a
    constant 0 (#662), a literal that does not fit its type (#663), a
    constant shift past its type's width (#665), a member of
    arithmetic (#669), an integer literal past u64's greatest (#678);
  - a compound literal's commas in a macro's argument (#732), an
    element changed through a `[const T](N)^` (#733), a global whose
    value needs a struct written later (#734);
  - a literal's element read through const (#746), the name of a type
    of a count C computes (#747), a value where a function type goes
    (#748);
  - a function written before an `#inline C` that takes a struct
    written after it, which holds one of the C's types (#807).
- Additions, each leaving every program as it was: `#import <Prime>`
  (#668), `_` among a literal's digits (#671),
  `BigInt.generatePrime(bits)` (#672), `clongdouble`, C's `long
  double` (#810), `ci64`, a Gaussian integer (#819), `CBI`, one of
  any size, with `#import <BigNum>` (#820), `ci128`, one of two
  `i128`s (#830), `#import <GaussianPrime>`, `z.isGaussianPrime`
  (#831), `cf128`, a complex number of two `f128`s (#832), and its
  functions, with `#import <BigNum>` (#833).
  - A `ci64` divided by a zero `ci64` was whatever the stack held,
    where it was to be an `i64`'s division by 0 (#821).
  - A `ci64` whose imaginary part is `i64.min` did not read back of
    its own text (#830).
- `f128`, IEEE 754's binary128, the user's order after #809 and
  answers, Kelvin's own software, in the prelude by its name: the type,
  its text and its conversions (#811); its arithmetic (#812); a literal
  where one goes, exact to 113 bits, in both compilers (#813); its
  attributes (#814); its functions, with `#import <BigNum>` (#815).
  - Its gaps, the user's order after #820: `%`, `**` and `cbrt`,
    `log2`, `log10`, `expm1`, `log1p` and `hypot` (#823); a literal
    beside an f128 in a function of many overloads, `pow(x, 0.5)`
    (#824); `x.sign`, `x.exponent` and `x.significand` set, kc reading
    a var attribute of a module's header (#825); a faster division and
    square root, the same bits (#826).
- The complex numbers' names, the user's order after #817: `c64` and
  `c32` are `cf64` and `cf32`, `complex64` and `complex32`
  `complexFloat64` and `complexFloat32`, and the old names name nothing
  of the prelude (#818).
- `BigFloat.precision` is 256 where none is set, the user's order
  after #828, with the advent of `f128`; `BigRat.precision` stays 128
  (#834).
- An f128's functions with no `BigFloat`, the user's order after #828:
  a working number of 256 bits in modules/f128.k, with no heap, and of
  it `exp`, `log`, `pow`, the hyperbolic functions and their kin, with
  no import (#835); the sines and their inverses, by 2 / pi's bits
  (#836); a cf128's functions, but `pow` (#837).
- documents/f128.md merged into documents/floatingpoint.md, with
  `f128` beside `clongdouble`, the user's order after #837 (#838); an
  f128's `exp2`, `fma`, `fmod`, `fmin`, `fmax`, `copysign`, the whole
  numbers and `fabs` and `abs` as functions, `.isnan` and its kin,
  `.bool` and `n.f128` (#839); `erf` and `erfc` (#840); `lgamma` and
  `tgamma` (#841); a `cf128`'s `pow` (#842); a number of any type
  beside an f128, and `f128(q)` and `clongdouble(x)` (#843); an f128
  where any number is written and any number where an f128 is, `x as
  T`, `String(x)` and `"1.5".f128`, in both compilers, and `String(x)`
  of a `rat64` with it (#844).
- The faults review #845 found, and three found beside them, the
  user's order after #845: a bool of any shape where an f128 goes,
  `true`, `a < b`, in kelvinc as in kc (#846); kc's sentence of a
  clongdouble where an f128 goes, kelvinc's, of an argument, a member,
  an element, an Optional and an entry (#847); `x.abs()` of an f128,
  `x.abs`, as an f64's, and another attribute called its sentence in
  kelvinc too, `b.abs()` of a BigInt (#848); the types that have a
  method listed in kc's order (#849); a number's attribute called
  its sentence in both, `x.sign()` of an f64 and `x.f64()` of an f128,
  a member no type has `i64 has no member 'nosuch'` in kc too, and a
  converter of text called kelvinc's sentence in kc, `"1.5".f64()`, a
  `.f64` of it no longer `.i64` (#850); `a.type(2)` of a number with
  it; an f128 in a program that imports BigInt, which kelvinc
  refused, f128's declarations read before BigInt's (#851); the
  fault review #852 found, a number's property called, `x.hex()`, the
  attribute's sentence in both (#853); kc's sentence of a struct's,
  an enum's, an Optional's and a pointer's member called, `p.nosuch()`,
  kelvinc's, and of `x.oct` of an f128 (#854); the fault review #855
  found, a C enum's value's text, `c.cstr`, its number in kc too (#856);
  the faults review #857 found, `.cstr` of an Array, a Dictionary or a
  Set, `i.bits.cstr` among them, kc's sentence in kelvinc (#858); a
  struct's, a union's or an enum's name called, `color(1)` and `P(1)`,
  an error in Kelvin's words in both (#859); the fault review #860
  found, a type's name called as a fixed array's element, `[P(1.0)]`,
  its sentence in kc too (#861); a Task's and an Iterator's member,
  `t.cstr` and `it.nosuch()`, kelvinc's sentence in both, and `.job`,
  `.state` and `.drop` the runtime's fields in kc too (#862); a
  Task's and an Iterator's `fmt()`, `toString()`, `bool()` and number
  words, called or read, `t.bool`, the sentence of a member they have
  not in both (#864); kelvinc's sentence in kc of `t.copy()` and
  `it.copy()`, which kc built to end the program, of a type's name
  called in a fixed array that infers its type, `let a = [P(1.0)]`,
  and of a list given where a fixed array parameter goes,
  `sum1([{1.0}])` (#865); the fault review #866 found, a keyword after
  `.`, `x.int`, `it.float` and `t.String()`, kelvinc's `expected a
  member or method name` in kc too (#867); the fault review #868
  found, a keyword after a method's own '.' and a designator's, `.int`
  and `{.int = 1.0}`, that sentence at the word in both (#869); a
  character no token starts, `\` and `@`, kelvinc's `unexpected
  character` in kc too (#870); the faults review #871 found, a
  designator of a name no field has, `{.y = 1.0}`, `{.bool = 1.0}`
  and `{.f64 = 1.0}`, kc's `is no member` in both, and `p.bool` of a
  struct, kelvinc's sentence of a converter in kc too (#872);
  `pp^.bool` and `pp^.f64` of a reference to a let, the struct's name
  without const in both, as review #873 found (#874); `let a:[P] =
  [{1.0}]`, a fixed array of braces, counted in kc as in kelvinc,
  where kc counted none (#875); the five where one compiler built and
  the other refused, the user's answer after #876: `-f64.infinity` and
  `-d` inferred in kelvinc too, `c ? 3 : 4` where an f128 goes and `c ?
  i64.max : i64.min` built by both, `{.p.x = 1.0}` built by kc, and
  `(a, b) = (b, a)` kelvinc's error in kc, where it wrote nothing
  (#877); an f64 beside an operator's overload that takes an i64,
  `1.over(3) + 1.5` and `+ d`, refused in both, the user's answer
  (#878); a type in both compilers' sentences spelled as Kelvin writes
  it, `not box`, `(const P^)`, `of fig^`, `shape.size`, and a `true`
  where a struct or a `cf64` goes `this is a bool`, the user's answer
  (#879); kelvinc's sentences in kc of `struct P { let x:f128 }`, `let
  p = P{1.0}`, `(unsigned long)d`, `(P)(1.0)`, `struct Pair<T>`, `enum
  e { v(i64), w }`, `Task(1)`, `[P]({.x = 1.0})` and a Task given by
  `:=` (#880); kelvinc's sentences of values in kc, `Kelvin.abs("a")`'s
  ending at its overloads, a fixed array's element, a choice of a
  clongdouble and a literal where an f128 goes, `let q = b.flip(2)`,
  `let y = v(1)`, a method's own `.cstr` at the word, `r.test("ab")` as
  `'.test' of RegExp takes no such arguments` in both, and `let m =
  s.map(f)` of a struct whose makeIterator gives no iterator (#881);
  `x % 2`, `x & 1`, `~x` and `x << 1` of a float, `'%' is of integers,
  and this is an f64: fmod(x, y) is a float's remainder`, `p.x(1)` of a
  field, `'x' is a field of P, an f64, not a method: read it, 'p.x'`,
  and `s.circle()` of a case, the user's answers, and kelvinc's `a U`
  as kc's (#882); `<GaussianPrime>` merged into `<Prime>`, which
  imports `<BigNum>`, and `#import <GaussianPrime>` an error that names
  `<Prime>`, the user's order and answers (#883); kc's and kelvinc's
  fifteen differences listed after #881, each the same of both:
  `(2 ** 10).typename` an i32, `r.nosuch()` of a pointer to a fixed
  array, `1.pretty(2)`'s `this is i64`, `let y = i32.bits`, `(a +
  1)++`, `p.count` of a struct `this is P`, a `true` where an enum with
  values goes, `var s:String = true` `this is a bool`, `b ? 1 : 2` of
  a struct, `struct Pair<T>` in a body `as in 'var x:Pair'`,
  `(Task)(1)`, a global's value, `h(c ? q : 1.0)`, `return p.size`'s
  `this is u64` and `bp^.add("x")`'s `of box` (#884); an f128's `pow`
  and `atan2` at a 0, an infinity and a NaN C's, `BigFloat`'s `atan2`
  of a `y` below 0 beside `-inf` -pi, an f128's `x.sign = 2` an error
  before it is built, its `x += b` of a bool 1 or 0, and `ci128(1, 2) +
  1.5` refused, as a `ci64`'s is (#885); the C's-error group and
  kelvinc's own two, each in Kelvin's words: `"1".f128()` and
  `"1.5".f64()` `read it as '.f64', with no parentheses`, the user's
  answer, `String(x)` of an `i128` its text, `color.green` `names
  nothing`, `q(1)` and `shape.inner(1)` #859's sentences at the first
  name, the user's answer, `c.oct()` the attribute's sentence,
  `1.floor()` and `r.norm()` kc's sentences in kelvinc, a program
  named math.k built, and `d.nosuch()` C's error of both (#886); the
  faults left after #886, each the same of both: `(Nope){1.0, 2.0}`
  `'Nope' names no type` and `P.size` `'P' is a type: '.size' is read
  of a value of it, as 'p.size'`, the user's answers, `(p)++` of a
  struct, `return p.align` of a cstr `this is i64`, `(String)(1)` and
  its kin `C casts are not Kelvin`, `var f:fig = d`, `(a, p)++`, `as
  in 'var p:P'`, a literal past an `i128` or a `u128` refused,
  `r.nosuch()` of an `i64^`, `bool("1", 2)`, `"1".bool()`, an f128's
  `x.sign = true` refused and an f64's `x.sign += 2` checked as it runs
  (#887); the differences #887 found, each the same of both: kc's C
  writing `main`'s body at kelvinc's depth and `d.nosuch` of a C struct
  as kelvinc's, so C's column is the same, `x.sign += 2.0` at the `+=`,
  `var f:fig = d + 1`, `print(r.nosuch)` of a `color^`, `let s:cstr :=
  a.count` `this is i64`, `let b = "1".i64()`, `let s = (String)`,
  `print(fig.circle)`, `(Nope){1.0}` with a C header, `P.cstr` and
  `fig.case` #887's sentences, and an `i128`'s literal rounded past its
  range refused (#888); the differences #888 found, each the same of
  both: a property read where a cstr goes at the member's name,
  `x.exponent += 2.0` at the `+=`, `q^.count` of an `i64^` kelvinc's
  sentence, a type in parentheses not called, `(Array)`, `C casts are
  not Kelvin`, and kc's underscored literal at its column (#889); a
  name declared nowhere, `println(nope)`, `if (nope)`, `let x = nope +
  1`, `'nope' is declared nowhere` at the name in both, where no C is
  imported, the user's answer (#890); the differences left after
  #890, each the same of both: kc's C writing `const` of each let as
  kelvinc's does, so `{.d.quot = "a"}`'s C error is at one column, kc's
  octal literal at its column, `x.exponent += true` `a bool`, `f.count`
  of a function and `3.count` `this is i64`, `(String){1}` and its kin
  `C casts are not Kelvin`, and an argument followed by neither `,` nor
  `)` kelvinc's `expected ')'` in kc, which had built `println(1 2)`
  (#891); the types #892 found, each the same of both: `let y =
  -(-n)` inferred, a choice of bools `this is bool` and a plain enum's
  enumerator `this is color` where another type goes, `q^.count` of a
  let's reference `const P`, `h(c ? 1.0 : q)` of a `clongdouble`
  kelvinc's #223 sentence, `n += 1.5` of an integer built, as `n = n +
  1.5` is, `rat64(1, 3) + (c ? 1.5 : 2.5)` refused as #878 has it, and
  `a.size` of an array parameter refused as `a.count` is, the user's
  answer (#893); what one compiler built and the other refused, #892
  found, each the same of both: `(Nope){1.0}` and `sizeof(Late)` of a
  struct written after main built by kc too; `bool(s)` and `s.bool` of a
  `String` or a `Bytes` the literal's `never nowhere` sentence; a global
  `String`, `$"..."` or `let gx:f128 = true` built by kc too; a method
  named by an operator, `let V.%(...)`, kelvinc's `expected ':'`; and
  `(size_t){1}` and `sizeof(size_t)`, a C type the prelude's headers
  give, built, the user's answer (#894); the sentences and places #892
  found, each the same of both: an error at a member in a condition at
  the `.`, a global `let gx:cstr = 1.5` `assign it with ':='`,
  `true.pretty(2)` `this is bool`, `(!t)++` `'++' is for pointers`, a
  body's `cstr` result `'f' returns a cstr`, `(const char *)s` and
  `(void *)s` kelvinc's words, a type with parameters in parentheses `C
  casts are not Kelvin`, `rr.nosuch()` of a `P^^` `P^^ has no member`,
  `p.quot` of a C struct's pointer `its member is 'p^.quot'`, `let
  d:C.div_t = {...}` `a let needs a value`, C's error at one column, a
  local named as its parameter `'a' is declared already in this block`,
  the user's answer, an own name clashing with a module's at the
  program's place, and `toBase64`'s whole sentence (#895); the sentences
  #892 found misleading in both, each true of both: `c.i64()` and
  `c.bool()` of a plain enum #886's attribute sentence, `s.bool()` of a
  `cstr` `read it as '.bool'`, of a `String` and `$"1"` the literal's
  `never nowhere`, and `rr^.norm()` of a `P^^` `its member is
  'rr^^.norm'` (#896); the types and values #893 and #894 found, each
  the same of both: `-(-'a')` `needs a type` as `-'a'`, `-(sizeof(n))` a
  `size_t`, `let q:i64? = c ? true : false` built, `h(c ? 1.0 : q)` of
  an `f64` q where an `f128` goes built as `h(q)`, `h(c ? q : p)` of a
  `clongdouble` kc's #223 sentence, `n += 300` of an `i8` `300 does not
  fit i8`, the user's answer, `let gx:f128 = 'a'` built, and `var
  c:color = fig.circle(1.0)` kelvinc's (#897); the members #893 to #896
  found, each the same of both: `.count` of a pointer to a struct the
  pointer's sentence, `q.size` of a pointer to an array the arrays'
  sentence, a let's pointer `P^ const` in kc, a `Bytes`'s `.i64`, `.f64`
  and `.u8` built and its `.bool()` `never nowhere`, `.bool` of a choice
  of text built where it may be nowhere and `never nowhere` where it is
  never, and `(shape.nosuch){1.0}` kelvinc's member sentence (#898); the
  declarations and places #894 and #895 found, each the same of both:
  `let g` and `var g` with no type and no value kc's sentences at the
  name, the user's answer, `let g.5` `'.5'`, `var xs:[i64] = $[1, 2]`
  kelvinc's, `sizeof(Late.inner)` of a type written after main built by
  kc, `(x){1}` of a value or a function `expected ')', found '{'` at the
  `{`, `return sizeof(P)` where a `cstr` goes kelvinc's, and an
  anonymous function's body's error before its binding's in kc (#899);
  the types and values #897 found, each the same of both: a choice of
  two values of no common type the user's answer, `a choice's two values
  are of one type, and these are f64 and P` at the '?'; a bool beside a
  number where an `f128` goes built; `let x:i8 = (300)` refused as
  `300`; and the Optional sentence's `where color goes`, `where P goes`
  and `where fig goes` (#900); the members #898 found, each the same of
  both: a let's pointer `const P^` with no `struct` in `.isEmpty`,
  `.pretty`, `!` and `for` over it; `q.count` of an `i64^` the arrays'
  sentence; `(x.nosuch){1.0}` of a local the member's sentence;
  `(P.zero){1.0}` kelvinc's sentence by what holds the parentheses; and
  `let P.zero:P = {0.0}` `write 'let P.zero:P { ... }'` (#901); the
  declarations and places #899 found, each the same of both: `extern var
  g` with no type the var's sentence at the name, `for var i = 0`
  kelvinc's `expected '('`, `sizeof(Late.nosuch)` kelvinc's member
  sentence before or after main, and `let v = (Late){1.0}` of a function
  kelvinc's reference sentence (#902).
- A test of `volatile` of a struct and of `const volatile` of what is
  no pointer, which kc read as kelvinc reads them and no test tried
  (#729 found, #806).
- kc matched to kelvinc, the user's orders:
  - a top-level let of a pointer (#680);
  - the place of each error, line and column (#681 to #690);
  - the 29 places kc did not read (#692 to #705);
  - kc's output that differed (#706 to #708);
  - the 49 programs kc stopped on (#710 to #722);
  - the two differences of #717, `(T?){}`, `q[i]` of a `[T](N)^`, and
    the 30 programs kc did not build, `#inline C` among them (#724 to
    #730);
  - kc's small differences (#736 to #738);
  - the six left to C (#740 to #744);
  - a cstr where a String goes, and `:=` of a Set (#749).
- 0.4.1: the chores (#750), tagged v0.4.1 and released on the user's
  word.
- The differences each order after 0.4.1 listed, kelvinc's first, then
  kc's:
  - #752 to #758: an element and a value of another kind, a function
    of a fixed array parameter, `:=` of an Array, a Dictionary or a
    Set refused;
  - #760 to #764: a number where a pointer goes, variables of no value
    zeroed, `[i64]` of no count, `-=` of a Set;
  - #766 to #769: operators a String or a Bytes has not, an array
    declared with another, what a Set and a Dictionary take;
  - #771 to #774: `Array<T>(x)` of what is no count, an array declared
    with another kind, zeros and compound literals by their shape;
  - #776 and #777: rows of a count C computes not printed whole, a
    choice of no type;
  - #779 to #781: a list given to an array of a count C computes, a
    type's error at the value;
  - #783 and #784: a count that is no integer, a pointer of another
    element left to C;
  - #786 and #787: an empty Dictionary written `${}`, a method an
    owner has not;
  - #789: arithmetic where a struct or an owner goes;
  - #791 and #792: arithmetic where a function goes, a choice of two
    variables;
  - #794 to #796: pointer arithmetic where a typed value goes, a
    cstr's `+` and `-`;
  - #798 to #801: a pointer to an array of another element, a Result
    of a function type, zeros of a count computed at run time where a
    pointer goes, braces where a function of no parameter is declared;
  - #803 and #804: a pointer to an array in a container, zeros of
    rows, `$[[i64](2)^]`.
- The real todos, the user's order after #805:
  - braces where a function goes, read by kc as its body, as kelvinc
    reads them by the type wanted: an argument, an assignment, a
    member, an element, an entry and a `return`, of statements and of
    any parameters (#808);
  - with them, kelvinc's place or words in kc: `{1, 2}` at a body's
    end, `$[{ $0 + 1 }]`, a list given to a C function,
    anon_list_c_arg the last place listed, and braces given to
    println (#808);
  - found with them: braces as an arm of a choice, a list in both;
    braces given to an overloaded function; and a parameter that no
    `,` or `)` follows (#808).
- The reviews of the detail rows, P662 to P895 and P897: #664, #666, #670, #673
  to #675, #679, #691, #709, #723, #731, #735, #739, #745, #751, #759,
  #765, #770, #775, #778, #782, #785, #788, #790, #793, #797, #802,
  #805, #809, #817, #822, #827, #845, #852, #855, #857, #860, #863,
  #866, #868, #871, #873, #876 and #892.
