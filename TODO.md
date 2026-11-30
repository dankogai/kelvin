# TODO

What is left, checked against the code after #805.

- Each item becomes a numbered change of Design.md when it is ordered;
  this list says what is known, not what is planned.
- What was listed here and is done is under Resolved, by its numbers:
  Design.md has the row of each, and Dialogue.md its talk.

## Open

- kc, where it differs from kelvinc still:
  - Braces where a function goes and no declaration writes its type:
    an argument, `run({ println("r") })`, an assignment, `t := {
    println("t") }`, a struct's member, an element and an entry are
    built by kelvinc, which reads them by the type wanted, a body of
    statements too, `run({ n += 1; println(n) })`, and of any
    parameters, `take({ 5 })` of a `(i64):i64`; kc says `this is no
    function, where () goes`, `a list is not a value here` or `expected
    an expression, found ';'`. kc's parser does not know the type
    there (#801 found).
  - `let t:():pt := { {1, 2} }`, braces in such a body, is `this value
    would be dropped: ...` in both, at the `1` by kelvinc and at the
    `2` by kc (#801 found).
  - `var a = $[{ $0 + 1 }]` is kelvinc's `'$0' is a parameter of an
    anonymous function, and this is not in one`, at the `$0`, and kc's
    `the elements have no type kc sees here`, at the `[` (#769 found).
  - `memcpy(buf, {'a', 'b', 'c'}, 3)`, a list given to a C function,
    is `a list is not a value here` in both, at the list's last comma
    by kelvinc and at its first by kc: the one place
    selfhost/errors.txt lists, anon_list_c_arg (#690).
  - `println({ 5 })`, braces given to println, is kelvinc's `a list is
    not a value here: ... this would do nothing` and C's warning of
    kc's C, which builds it (found while this list was checked, #806).
- kelvinc, one fault:
  - A function written before an `#inline C` that takes a struct
    written after it, which holds one of the C's types, is C's error
    of kelvinc's C, unknown type name, and built by kc: kelvinc moves
    the struct up to the function, past the C that declares its
    member's type (#727 found).

## Not ordered

Larger than a fix, each waiting for the user's word.

- Self-hosting's mid goal, no C emission, has no number yet.
- Closures and protocols: neither is in 0.4.0, and protocols come
  first when one is taken up.
- `long double` and `f128` have no Kelvin spelling yet.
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
- Release chores are done only when ordered.
  - The next CHANGELOG entry is from #751 on: #751 to #806 so far.
  - The version: kelvinc's KELVIN_VERSION and the VS Code package's.
  - The README's line of the release notes.
  - The tag and the release.

## Provisional rows

- P811, the details of #806, until reviewed; the reviews confirmed
  every row to P810, and a review's own detail row is confirmed by that
  review (#675).

## Resolved

What this list held and is done, by its numbers. The state they leave:

- kc builds each of the 544 programs of tests/run and examples, and
  each prints what kelvinc's prints.
- kc says each of the 1231 programs of tests/error in kelvinc's words
  and at kelvinc's line and column, but the one place under Open.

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
    (#748).
- Additions, each leaving every program as it was: `#import <Prime>`
  (#668), `_` among a literal's digits (#671),
  `BigInt.generatePrime(bits)` (#672).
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
- The reviews of the detail rows, P662 to P810: #664, #666, #670, #673
  to #675, #679, #691, #709, #723, #731, #735, #739, #745, #751, #759,
  #765, #770, #775, #778, #782, #785, #788, #790, #793, #797, #802 and
  #805.
