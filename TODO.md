# TODO

What is left, checked against the code after #875.

- Each item becomes a numbered change of Design.md when it is ordered;
  this list says what is known, not what is planned.
- What was listed here and is done is under Resolved, by its numbers:
  Design.md has the row of each, and Dialogue.md its talk.

## Open

- `f128` and `f64`, what differs still, found as #838 to #844 were
  made, not ordered:
  - `x += b` of a `bool`, which an f64's `x + b` refuses too, and an
    f64's `x += b` takes, as C does.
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
  - `pow` and `atan2` at a 0, an infinity and a NaN are as
    `BigFloat`'s were, not C's, tried at #835 and #836: `pow(-inf,
    3)`, `pow(1, nan)`, `pow(nan, 0)` and `pow(-1, inf)` are NaNs,
    `pow(-0.0, 3)` is `0.0` and `atan2(-0.0, -1)` is pi, where C's are
    -inf, 1, 1, 1, -0.0 and -pi.
  - `x.sign = 2` of an f128, a number written out that is neither -1
    nor 1, ends the program, where an f64's is an error before it is
    built: the module's setter, not the compiler's (#825).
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
- `BigFloat`'s `atan2` of a `y` below 0 beside an infinite `x` has the
  sign of a `y` above 0: `atan2(BigFloat(-1), -inf)` is pi, where it
  is -pi beside any finite `x` (#836 found; an f128's is mended).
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
- kc, where it differs from kelvinc, each of any number type (#810
  found):
  - `(2 ** 10).typename`, a power of two literals: kelvinc's `i32`,
    kc's `i64` (#819 found).
  - `Kelvin.pow(x, x)` of what none of the prelude's fits, and
    `Kelvin.abs("a")`: kelvinc's sentence ends at `fits none of its 16
    overloads`, and kc's goes on with C's function of the name (#824
    found).
  - `(Nope){1.0, 2.0}`, a compound literal of a name that is no type:
    C's `unknown type name` of kelvinc's C, and kc's `expected ';' or a
    new line before '{'` (#822 found).
  - A choice of two number literals where an f128 goes, `let x:f128 =
    c ? 3 : 4`: kelvinc's `'x' is an f128, and this is a number`, and
    3.0 of kc (#846 found).
  - `true` where a `cf64` or a `cf128` goes, `let z:cf64 = true`:
    kelvinc's `'z' is a cf64, and this is a number`, and kc's C error,
    `initializing 'struct cf64' with ... 'bool'` (#846 found).
  - `a[i] = v` of a fixed array, `[f64]`, `[f128]`, `[cf64]`, where v
    is not an element: kelvinc's `an element is an f64, and this is
    text`, and C's error of kc, `assigning to 'double' from
    incompatible type ...`, of a clongdouble in an `[f128]` too (#847
    found).
  - `var a:[P] = [{1.0}]`, a fixed array of a struct written as
    braces: kelvinc builds it, and kc says `index 0 is past the end of
    [P](0): it has none` where it is read (#847 found).
  - A choice of a clongdouble and a literal where an f128 goes, `let
    x:f128 = c ? q : 1.0`: kelvinc's `this is a number`, kc's `this is
    a clongdouble: the two do not mix ...` (#847 found).
  - `struct P { let x:f128 }`: kelvinc's `expected a name, found
    'let'`, kc's `a parameter or a member says its type: name:T`; and
    `let p = P{1.0}`: kelvinc's `'p' needs a type ...`, kc's `expected
    ';' or a new line before '{'` (#847 found).
  - `(unsigned long)d`, `(long long)d` and `(unsigned char)d`, a C
    cast of two words other than `long double`: kelvinc's `C casts are
    not Kelvin: ...`, kc's `expected ')', found 'long'`, at the second
    word.
  - `"1".f128()`, an f128 of text called: C's error of kelvinc's C,
    `member reference base type 'char[2]' ...`, and kc's `this method
    is not known` (#850 found).
  - `let q = b.flip(2)` of a bool: kelvinc's `'.flip()' of a bool
    takes nothing: it is b = !b`, and kc's `'q' needs a type` (#850
    found); `b.flip(2)` alone is the same of both.
  - A C struct's member it has not, called, `d.nosuch()` of a
    `div_t`: C's error of kelvinc's C, `no member named 'nosuch' in
    'div_t'`, and kc's `this method is not known`; read, `d.nosuch`,
    C's error of each, at another column (#854 found); a designator of
    one, `{.nosuch = 1}`, the same (#873 found).
  - A pointer to a fixed array, its member called, `r.nosuch()`:
    kelvinc's `[f64](1)^ has no member 'nosuch'`, kc's `this method is
    not known` (#854 found).
  - A field called, `p.x(1)` of an f64: C's error of kelvinc's C,
    `called object type 'double' is not a function ...`, and kc's `this
    method is not known` (#854 found).
  - `let m = s.map { $0 * 2 }` of a struct with no makeIterator():
    kelvinc's sentence of a Sequence, kc's `'m' needs a type`;
    `println(s.map { ... })` is the same of both (#854 found).
  - `1.pretty(2)`: kelvinc's `this is a value kelvinc cannot see`, kc's
    `this is i64` (#854 found).
  - A pointer to an enum with values, its member read or called,
    `r.nosuch`: kelvinc's `'.nosuch' of struct shape^, a pointer: ...`,
    kc's `of shape^`, with no `struct` (#855 found).
  - A case of an enum with values called, `s.circle()`: C's error of
    kelvinc's C, `no member named 'circle' in 'struct shape'`, and kc's
    `this method is not known` (#855 found).
  - `(P)(1.0)`, a program's struct, union or enum in parentheses
    called: kelvinc's `C casts are not Kelvin: ...`, kc's `'P' is a
    struct, not a function: ...`, where it was C's error (#859 found).
  - `let y = v(1)` of a variable of no function type: kelvinc's `'v' is
    a variable of f64, not a function: ...`, kc's `'y' needs a type`;
    `let y:f64 = v(1)` is the same of both (#859 found).
  - `let t = Task(1)`: kelvinc's `expected an expression, found
    'Task'`, kc's `'t' needs a type` (#859 found).
  - `struct Pair<T> { a: T }`: kelvinc's `expected ';' or a new line
    before '<'`, kc's `expected '{', found '<'` (#859 found).
  - A Task given by `:=`, `let r:Task<i64> := t`: kelvinc's `a Task is
    not copied: pass it on, or await it`, kc's `'r' is a value
    (Task<i64>): assign it with '=', not ':='`; of `&t` kelvinc's `'r'
    is a Task<i64>, and this is const Task<i64>^` (#864 found).
  - A method's own `.cstr` where its result is another type, `return
    .cstr` of an f64: kelvinc's sentence at the word, `'M.bad' returns
    an f64, and this is cstr`, kc's at the '.', a column before (#869
    found).
  - A method's call no overload of fits, `r.test("ab")` of a RegExp:
    kelvinc's `'.test' of struct RegExp takes no such arguments: it has
    2 overloads, and these fit none`, kc's `no method 'test' of RegExp
    takes these arguments` (#870 found).
  - A designator of a member's member, `{.p.x = 1.0}` of a struct
    whose `p` is a struct: kelvinc builds it, and kc says `assignment
    is a statement in Kelvin, not a value` (#872 found).
  - A nested struct's member it has not, `s.d` of a `shape.size`:
    kelvinc's `shape.size has no member 'd'`, kc's `shape__size`
    (#872 found).
  - `let pp = &p` of a let `p`: kelvinc's `'pp' is a reference (const
    struct P^)`, kc's `(struct const P^)` (#872 found); `let b = a` of a
    let array of structs, kelvinc's `(const struct P^)`, kc's `(const
    P^)` (#875 found).
  - `let a = [P]({.x = 1.0})`: kelvinc's `a list is not a value here`,
    kc's `'a' is a let of a count computed at run time` (#872 found).
  - `(a, b) = (b, a)` is kelvinc's `what ',' gives is a value, and no
    place to set`, and built by kc.
  - `enum e { v(i64), w }`, a case written as a call: kelvinc's
    `expected '}', found '('`, kc's words another sentence.
  - A struct where a condition goes, `if b {`: kelvinc's `a condition
    must be a bool, not struct box`, kc's `not box` (#811 found).
  - `var i = -f64.infinity`, a type's attribute with a sign: kelvinc's
    `'i' needs a type`, and built by kc (#825 found).
  - A type's attribute as an arm of a choice: `c ? f128.nan :
    f128.infinity` is built by kelvinc, and kc's `'f128' names 14
    functions`; `let y = c ? i64.max : i64.min` is kc's `'y' needs a
    type` (#813 found).
  - A bool where a struct goes, `var b:pt = true`: kelvinc's `'b' is a
    pt, and this is a number`, C's error of kc's C (#813 found).
  - A literal with a fraction where an operator's overload takes an
    i64, `1.over(3) + 1.5` of a rat64: kelvinc takes its integer part,
    `(4/3)`, and kc says `1.5 has a fraction, and i64 has none` (#812
    found); `ci64(1, 2) + 1.5` the same (#819 found).
- Both: an f64 where an operator's overload takes an i64 is cut to its
  integer part, as C converts it: `1.over(3) + d` of 1.5 is `(4/3)`
  (#812 found).
- Both, C's error where Kelvin's words could come (#810 found):
  - `String(x)` of an `i128` or a `u128`.
  - `x % 1`, `x & 1` and `x << 1` of a float.
  - `color.green`, a C enum's value written with its type's name:
    `use of undeclared identifier 'color'` (#855 found).
  - A struct or an enum defined in a function, its name called,
    `q(1)`: `call to undeclared function 'q'` (#859 found).
  - A nested struct's name called, `shape.inner(1)`: kelvinc's C, `use
    of undeclared identifier 'shape'`, and kc's, `call to undeclared
    function 'shape__inner'` (#859 found).
- Both: a C enum's property called, `c.oct()` and `c.cstr()`, is `enum
  color has no member 'oct'`, where it has one, `c.oct`; as of a
  number's, #853, the attribute's sentence would fit (#855 found).
- kelvinc: a program whose file has the name of a module of the
  prelude, math.k or f128.k, is read as that module, built without it:
  `d.sqrt()` in a math.k is `f64 has no member 'sqrt'`, and kc builds
  it (#811 found).
- kelvinc: a literal's method of another type, `1.floor()`, and a
  pointer to a struct called by another type's method, `r.norm()`, are
  C's error of kelvinc's C, `passing ... to parameter of incompatible
  type 'struct kv_no_such_method'`; kc says `i64 has no method 'floor':
  it is a method of 'f64', 'f32'` and the pointer's sentence (#854
  found).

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
  - The next CHANGELOG entry is from #751 on: #751 to #875 so far.
  - The version: kelvinc's KELVIN_VERSION and the VS Code package's.
  - The README's line of the release notes.
  - The tag and the release.

## Provisional rows

- P879 and P880, the details of #874 and #875, until reviewed; the
  reviews confirmed every row to P878, and a review's own detail row is
  confirmed by that review (#675).

## Resolved

What this list held and is done, by its numbers. The state they leave:

- kc builds each of the 607 programs of tests/run and examples, and
  each prints what kelvinc's prints.
- kc says each of the 1346 programs of tests/error in kelvinc's words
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
  where kc counted none (#875).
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
- The reviews of the detail rows, P662 to P878: #664, #666, #670, #673
  to #675, #679, #691, #709, #723, #731, #735, #739, #745, #751, #759,
  #765, #770, #775, #778, #782, #785, #788, #790, #793, #797, #802,
  #805, #809, #817, #822, #827, #845, #852, #855, #857, #860, #863,
  #866, #868, #871 and #873.
