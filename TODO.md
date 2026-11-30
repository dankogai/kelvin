# TODO

What is left, checked against the code after #675; done since #657: the
crash of a struct that holds itself (#659); and the wrong message of a
cstr's byte set, which was none: `let s = "abc"` is the error there, as
text is declared with `:=`, and `s[0] = 65` of `let s := "abc"` says a
cstr is immutable (#660); a constant index past a fixed array's end,
kelvinc's error (#661); an integer divided by a constant 0, kelvinc's
error (#662); a literal that does not fit its type, kelvinc's error
(#663); a constant shift past its type's width, kelvinc's error (#665);
the reviews of P662 to P807 (#664, #666, #670, #673 to #675, #679, #691, #709, #723, #731, #735, #739, #745, #751, #759, #765, #770, #775, #778, #782, #785, #788, #790, #793, #797, #802); and a member of arithmetic
whose type is C's, `(n + 1).foo` of a `u8`, which is kelvinc's `i32 has
no member 'foo'`, where it was C's error (#669); and an integer literal
past u64's greatest, or past i64's in a declaration with no type,
kelvinc's error (#678); and kc's top-level let of a pointer, a const
pointer as kelvinc writes it, `const uint8_t *const p`, where kc wrote
`const const uint8_t *` and `const int64_t *`, which C refused `q^ = 5`
of (#680). Added since #657, each
leaving every program as it was: `#import <Prime>`, with a computed
attribute of an integer type (#668); `_` among a literal's digits
(#671); and `BigInt.generatePrime(bits)` (#672). Each item becomes a
numbered change of Design.md when it is ordered; this list says what is
known, not what is planned.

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
  - 0.4.1's are done, the user's order after #745, ready for 0.4.1
    (#750): the CHANGELOG entry, #651 to #749; kelvinc's
    KELVIN_VERSION and the VS Code package's; Design.md's status; the
    README's line of the release notes; and, on the user's word after
    it, the tag v0.4.1 and the release Kelvin 0.4.1.
  - The next CHANGELOG entry is from #751 on: #751 to #804 so far.
  - The version: kelvinc's KELVIN_VERSION and the VS Code package's.
  - The README's line of the release notes.
  - The tag and the release.

## Faults in kelvinc

- The user's order after #802, resolve the four small ones, kelvinc
  then kc, each pushed when clean:
  - a pointer to an array, `[T](N)^`, is an Array's element, a
    Dictionary's value and an Optional's or a Result's case:
    `Array<[i64](2)^>`, `${String: [i64](2)^}` and `[i64](2)^?` are
    built, as kc builds them, where kelvinc wrote the type's
    declarator, `int64_t (*)[2]`, where one type name goes, C's
    error, expected identifier or '(';
  - rows of a count C computes declared with zeros, `var
    g:[[i64](n)](2) = [[i64](n)](2)`, are zeroed after they are
    declared, as an array of a count C computes is, where they were
    `= {0}`, C's error, variable-sized object may not be initialized
    (#803).
  With it kelvinc's of this order are done; kc's are: `$[[i64](2)^]`,
  whose `[` kelvinc reads as an Array's in turn (#64); a pointer to
  an array of another element as an element or a case; and zeros
  inside an Array's or a Dictionary's literal, done with #804: the
  four are done.

- The user's answer after #799, of the two left of the eight: zeros
  of a count C computes where a pointer goes are refused in both, with
  a sentence, pushed when clean:
  - `var q:i64^ := [i64](n)` is `[i64](n) of a count computed at run
    time is no value in C: declare the array, 'var a:[i64](n)', and
    give it`, at the value, a let's count and a global let's too
    (#779), a cstr's, an any^'s, an Optional's case, an assignment's
    and an argument's alike. kelvinc wrote `(int64_t [n]){0}`, which
    built where a C compiler folded a let's const, an extension, and
    was C's error of a var's count, as kc's was of both. Zeros of a
    count written, `[i64](3)`, of an enumerator's too, go where a
    pointer goes as they did; and an array declared with them, `var
    a:[i64](n) = [i64](n)`, is as it was (#800).

- The user's order after #797, resolve kelvinc then kc, of the eight
  older items that differ still, each pushed when clean, and the two
  answers asked:
  - a pointer to an array is given an array of its elements and
    count, the user's answer, kelvinc follows kc: `let r:[i64](2)^ :=
    &v` of a `v:[f64](2)` is `'r' is a [i64](2)^, and this is
    [f64](2)^`, a count that differs, `&x` of a number and an
    argument alike, where kelvinc built them, C warning; a let's
    array is no borrow of a pointer that may change it, `[T](N)^`,
    `f64^` and `any^` alike; a parameter's rows of a count C computes,
    `m:[[i64](n)]`, are C's to check still. kc says it
    of an assignment, `r := &v`, too, which it built; takes a let's
    array where a `[const T](N)^` goes, and an array of arrays where
    a pointer to its row goes, which it refused (#798).
  - a name that is no type, `var p:Nope = 1` and `let j:JSON = 1`, is
    left to C in both, the user's answer: neither compiler can tell a
    type only C sees from a misspelling. No difference of theirs.
  With it kelvinc's one of this order is done; the five left are kc's.

- The user's order after #794, resolve kelvinc then kc, of the two
  found, each pushed when clean:
  - pointer arithmetic where a typed value goes is checked as a
    pointer of its type is: `var a:$[String] = $[p + 1]` of a `p:i64^`
    is `an element of Array<String> is a String, and this is i64^`,
    which kelvinc built, the pointer taken for text; `var n:i64 = p +
    1`, a struct's, a bool's and an argument's alike, where it was C's
    error; `p - q` is a number, and `q + 1` of a u8^ text where a cstr
    goes. kc says the same: `1 + p` is the pointer's type, `$[p - q]`
    of numbers is built, which kc refused; and a pointer that is no
    u8^ or i8^ is no cstr, `'c' is a cstr, and this is i64^`, as
    kelvinc's, which kc built, a u8^ a cstr's element and case (#795).
  With it kelvinc's one of this order is done; kc's is the cstr's
  sentence where a function goes, done with #796: the two are done.

- The user's choice after #793, the one left listed, pushed when
  clean:
  - pointer arithmetic where a function goes, `take(p + 1)`, `1 + p`
    and `p - 1`, an array's too, is `this is i64^, where (i64):i64
    goes`, as kc says it, and an element's `..., and this is i64^`,
    where kelvinc built it, C warning; two pointers' difference, `p -
    q`, is a number. kc names `1 + p` the pointer's type and `p - q` a
    number, where it named them by their left operand, and a fixed
    array read `i64^`, where it said `[i64](2)` (#794).

- The user's order after #790, resolve kelvinc then kc, of the two the
  review listed, each pushed when clean:
  - arithmetic of numbers where a function goes, `take(x + 1)` and
    `var f:(i64):i64 := x + 1`, is `this is a number, where (i64):i64
    goes`, the user's answer, and `..., and this is a number` of an
    element, a value and an entry, where kelvinc left it to C,
    incompatible integer to pointer conversion; each arm of a choice
    is asked, `take(true ? twice : x)`, which kelvinc built by its
    first arm's type; kc says the same, where it said `this is i64`
    (#791).
  With it kelvinc's one of this order is done; kc's is a method an
  owner has not in a choice's arms and before a member, done with
  #792: the two are done.

- The user's order after #785, resolve kelvinc then kc, of the six
  left listed, each pushed when clean:
  - `var d:${String: i64} = ${}`, an empty Dictionary written `${}`
    where its type is written, is `an empty Dictionary is written
    ${:}` at the value's start, the `$`, the user's answer, kelvinc
    follows kc, where kelvinc said it at the `}` (#786).
  With it kelvinc's one of this order is done; the five left are kc's,
  done with #787: the six are done.

- The user's order after #782, resolve kelvinc then kc, of the three
  left listed, each pushed when clean:
  - a count that is no integer, `var v:[i64](3.0)`, text, a struct, a
    pointer, a String and `nowhere`, is kc's `an array's count is an
    integer, and this is f64`, at the count, wherever a type is read,
    where it was C's error, size of array has non-integer type; kc
    says it before a list's sentence, and of a float or text written
    in a member's and a parameter's type, where it left them to C
    (#783).
  With it kelvinc's one of this order is done: a pointer of another
  element where a pointer is an Array's element is kc's to follow
  kelvinc in, which leaves it to C, as both do of a declaration, and
  kc's since #784, as the rows of a global let's count printed are:
  the three are done.

- The user's order after #778, resolve kelvinc then kc, of the four
  left listed, each pushed when clean:
  - a list, a compound literal or text given to an array whose count
    is no constant of C's, `var v:[i64](n) = [1, 2, 3]`, its rows'
    too, and a list given to a v.type of such an array, is kc's `an
    array of a count computed at run time takes no elements in C:
    give them one by one, a[i] = ...`, at the value, where it was C's
    error, variable-sized object may not be initialized, and of a
    v.type kelvinc's `this is v.type: write a value`; a let's name is
    no constant, the user's answer, kelvinc follows kc, where kelvinc
    left it to C, which folds a const by an extension; kc says the
    sentence of a `w:v.type` too (#779);
  - a type that a value gives is checked at the value: `var a = ${o}`
    of a struct, an enum or a float, a Dictionary's key and value of
    no type written too, and `Array(b)` of an array of arrays, say
    their errors at the element, the key, the value and `b`, as kc
    does, where kelvinc said them at the type of the variable's
    declaration, lines away (#780).
  With it kelvinc's two of this order are done.

- The user's order after #775, resolve kelvinc then kc, of the five
  left listed, with the answers, each pushed when clean:
  - an array of arrays whose rows' count names a local, `var
    g:[[i64](n)](2)`, and rows that are a v.type of one, are not
    printed whole, by println, print, `.pretty` or a template: `an
    array of arrays of a count C computes is not printed whole: print
    its rows, println(g[i])`, the user's answer, an error that names
    the rows, in both, where it was C's error, use of undeclared
    identifier, and kc's own or C's (#776).
  With it kelvinc's one of this order is done.

- The user's order after #770, resolve kelvinc then kc, of what was
  left listed, with the answers, each pushed when clean:
  - `Array<T>(x)` of an x that is no count, no fixed array of T and no
    borrow of an Array of T says kc's sentences, the user's answer:
    `Array<i64>(n) takes a count, and this is text`, a String's, a
    struct's, a cstr's, a pointer's and `nowhere`'s alike;
    `Array<i64>(&a) copies an Array<i64>, and this lends i64`; and
    `Array<i64>(a) takes a fixed array of i64, and this is [f64](3)`,
    where they were C's errors, and a cstr's, an `&x`'s and another
    element's fixed array were built (#771);
  - an array declared with a struct, a union, an Array, a String, an
    enum with values or a function, and a member that is an array
    given one, is named as it is written, `'a' is a [i64](2), and
    this is pt`, where kelvinc named the pointer it is in C, `an
    i64^`, and hinted a borrow of a `[pt](2)`; an Optional's is `this
    is i64?, an Optional, where [i64](2) goes`; kc says them of what
    it said an array is not assigned (#772).
  With it kelvinc's two of this order are done.
  - found while #772 was made, the user's answer, one kind sentence:
    zeros, `[T](n)`, and a compound literal, `([T])[a, b]`, where an
    array goes are of its shape, `'a' is a [i64](2), and this is
    [i64](3)`, a member's and a row's by their leads, where kelvinc
    took any, and kc said `'a' is [i64](2)` of zeros and `this is
    [i64](3), where [i64](2) goes` of a literal; a member and a row
    take them, where they were C's errors; `var a:[i64] = [i64](2)`
    counts 2, where it counted 1 (#773).

- The user's order after #765, resolve kelvinc then kc, of what was
  left listed, with the answers, each pushed when clean:
  - `t -= "a"` and `t *= 2` of a String, and `b -= 1` of a Bytes, are
    `a String has no '-='` and `a Bytes has no '-='`, the user's
    answer, no hint, at the operator, in both, where they were C's
    errors and kc's an owner is assigned only as a String; `**=` of
    them, and of an Array, a Dictionary and a Set, is said so by kc
    too, where it said `'**' takes numbers` (#766);
  - an array declared with another, `var a:[i64](2) = b`, a member's,
    a call's, a pointer and `nowhere`, a struct's member given one,
    `{b}`, and a row, `[[1, 2], b]`, are the assignment's sentence,
    `an array is not assigned: assign its elements, a[i]`, the user's
    answer, at the value, in both, where they were C's errors and
    kc's an array is not copied by '=' (#767);
  - `Set<i64>([1, 2])` and `Dictionary<String, i64>(["a": 1])` are
    kelvinc's own `Set<i64> takes nothing, the elements in {a, b, c},
    or a borrow of another, '&s'` and the Dictionary's, at the `[`,
    where kelvinc said an array is not a value here: write a compound
    literal, which a Set does not take either; kc says them at the
    `[` too, and what a Set or a Dictionary takes before `:=` of a
    value, as kelvinc reads them (#768).
  With it kelvinc's three of this order are done.

- The user's order after #759, resolve kelvinc then kc, of what was
  left listed, with the answers, each pushed when clean:
  - a number where a pointer goes, `var p:i64^ := 5`, `first(5)`,
    `[5]` of a `[i64^](1)`, a bool too, is `'p' is an i64^, and this
    is a number` in each place a value goes, in both, where it was
    C's error; `0` is C's null still, the user's answer, refuse any
    but 0 (#760);
  - a number, a bool, a struct, a union, an enum and a fixed array
    declared with no value in a function are zero, as kc writes them
    and as a pointer is nowhere, the user's answer, zero them in
    kelvinc, where kelvinc left them unset as C does; an array of a
    count C computes and a v.type by `memset` (#761);
  - `var v:[i64]`, an array of no count and no value in a function,
    is `[i64] takes its count from its elements: write [i64](N), or
    the elements`, kc's sentence, where it was C's error (#762);
  - `s -= x` of a Set, an Array or a Dictionary is an error that names
    `.remove`, the user's answer, `a Set has no '-=': remove an
    element with s.remove(x)`, and any other operator but `+=` of
    them `a Set has no '*='`, in both, where it was C's error and
    kc's an owner is assigned only as a String; kc says kelvinc's `a
    Dictionary has no '+='` too (#763).
  With it kelvinc's four are done.
  - found while kc's eight were made, and changed with them (#764):
    a function's name where functions are an Array's elements,
    `$[twice]` of the type written, `xs += twice`, `append` and
    `insert`, is the overload of their type, where kelvinc said it
    `names 2 functions`; an anonymous function there, `xs += { $0 +
    1 }`, `append`, `insert` and `d[k] = { $0 + 1 }`, takes their
    type, where it said a list is not a value here; `nowhere` where
    no pointer goes is an `any^`, `'n' is an i64, and this is any^`,
    where it was C's error, and a bool's was built.

- The user's order after #751, resolve kelvinc then kc, of the
  differences found while #746 to #749 were made, each pushed when
  clean, the version 0.4.1 still:
  - a fixed array's element and a Dictionary literal's value of
    another kind, where the type is written, are kelvinc's errors in
    kc's sentences, `an element of [i64](2) is an i64, and this is
    text` and `a value of Dictionary<String, i64> is an i64, and this
    is text`, where they were C's, a struct's element built with a
    number (#752);
  - `let h := apply` of a function that takes an
    `f:([[i64](n)](2)):i64`, and `let g := grid` of one that takes an
    `m:[[i64](n)](2)`, are built, the row written with no count in a
    function type, `T (*)[]`, where C found no `n` in the variable's
    type; kc, which built the first, builds the second so (#753).
  With it kelvinc's two are done.
  - a container of structs is named by the struct's bare name,
    `Array<point>` and `Dictionary<String, point>`, by `.typename` and
    in kelvinc's errors, as kc names it, where kelvinc said
    `Array<struct point>`; found while #752 was made, and of the same
    order (#758).

- The user's order after #745, resolve kelvinc's listed faults, then
  kc's, each pushed when clean, then the chores of 0.4.1 short of the
  tag:
  - a literal's element read through const, `$[q[0]]` of a `q:const
    i64^`, `${"k": q[0]}`, `[q[0], q[0]]` and `$[p]` of a `p:i64^
    const`, is of the plain type, as a variable inferred of it is
    since #738, where C warned or refused and the fixed array's
    elements were const; a volatile's too, in kc as well (#746);
  - `apply.typename` of a function that takes an
    `f:([[i64](n)](2)):i64`, which was `?`, and with it the name of
    every type of a count C computes, `[i32](n)`, a `b:a.type`'s too,
    the user's answer, as a's (#747);
  - a function of rows of another type given to such a parameter,
    C's error, and with it every value where a function type goes: a
    function of another type, `this is (f64):i64, where (i64):i64
    goes`, kc's sentence, and a value that is no function, of which C
    took text and a pointer; member_value's clause that is never
    false is gone with it (#748).
  With it kelvinc's listed faults are done.
- The user's order after #731, the three faults of kelvinc's found
  while #724 to #730 were made, one number each, pushed when clean:
  - a compound literal's commas where a macro's argument goes,
    `println(sizeof ([i32](3))[1, 2, 3])`, which was C's error of
    kelvinc's C, and of kc's: the argument in parentheses (#732);
  - an element changed through a `[const i64](3)^`, C's error of
    kelvinc's C, and with it every element of a `[const T](N)` and
    `p[i] = v` through a `const T^`: errors in Kelvin's words (#733);
  - a global whose value needs a struct written after a function that
    names the global: the struct is moved up with the global (#734).
  With it the three are done.
- None known: an integer literal past u64's greatest is kelvinc's error,
  and so is one past i64's in a declaration with no type (#678), found
  while literals.md was written (#677).
- A member of arithmetic, `(n + 1).foo`, is kelvinc's error (#669).
- The sweep's three that C only warned of are kelvinc's errors (#661 to
  #663), and so is a constant shift past its width (#665).

## kc

- The user's order after #802, kc's of the four small ones, after
  kelvinc's (#803), pushed when clean (#804):
  - `var a:$[[i64](2)^]` is `an Array grows, and has no count in its
    type: write $[[i64]], ...`, as kelvinc reads a `[` inside `$[`, an
    Array's in turn (#64), where kc read a pointer to an array and
    built it; `Array<[i64](2)^>` is its spelling;
  - a pointer to an array of another element or count is no element
    of an `Array<[i64](2)^>`, no value of a Dictionary of them and no
    case of a `[i64](2)^?`, `an element of Array<[i64](2)^> is a
    [i64](2)^, and this is [f64](2)^`, as kelvinc says since #798,
    which kc built;
  - zeros inside an Array's literal, `$[[i64](2)]`, are `'[...]' here
    makes an Array, and an element of Array<i64^> is i64^`, and as a
    Dictionary literal's value `'i64' is a type; convert a value with
    i64(v) or v as i64`, as kelvinc reads the `[` there, where they
    were C's errors of kc's C, or its sentence of #800 of a count
    computed.

- The user's answer after #799, of the two left of the eight: braces
  as a function of no parameters, the declaration form, pushed when
  clean (#801):
  - `let t:() := { println("t") }`, braces where a function of no
    parameter is declared, `()` or `():T`, are its body, as kelvinc
    reads them by the type, where kc read a list, `this is no
    function, where () goes`;
  - left, not cheap, kc's parser not knowing the type wanted: the same
    braces as an argument, `run({ println("r") })`, in an assignment,
    `t := { ... }`, and as a struct's member, each built by kelvinc
    and refused by kc.
  With it the eight older items are done, but these three places.

- The user's order after #797, kc's of the eight older items, after
  kelvinc's one (#798), pushed when clean, the first of them (#799):
  - `var r:Result<(), i64>`, a Result of a function type, is `a Result
    of a function type has no spelling yet`, at the type, as
    kelvinc's, which kc built (#743's);
  - `typeof(k)` where an expression goes is `expected an expression,
    found 'typeof'`, as kelvinc's, where kc read a call of it, `'z'
    needs a type` or C's error (#738's);
  - an argument of a function defined inside a function is checked as
    a top-level function's is, by the name written, `'c' of 'inner' is
    a cstr, and this is a number`, where it was C's error (#741's);
  - a borrow, `&x`, where a number, a bool, a String, a struct or a
    cstr goes says its sentence, `'s' is a String, and this is i64^`,
    where it was C's error; `tx(&s)` of a String where a cstr goes was
    built (#798 found).
  - left of the eight: an anonymous function of no parameter where
    `()` goes, built by kelvinc; zeros of a count C computes where a
    pointer goes are refused by both since #800, the user's answer.

- The user's order after #794, kc's of the two found, after kelvinc's
  one (#795), pushed when clean (#796):
  - `+` and `-` of a cstr say their own sentences before a typed
    value's: `take(s + 1)` is `a cstr is text, not a cursor (#52):
    ...`, as kelvinc says it where it reads the arithmetic, where kc
    said `this is cstr, where (i64):i64 goes`; an element's, a value's,
    an entry's and a case's too, `var a:$[i64] = $[s + 1]`, where kc
    said `an element of Array<i64> is an i64, and this is cstr`; `var
    n = s - s`, where kc said `'n' needs a type`; and `s + "x"` is `'+'
    joins Strings, and a cstr is not one (#282)`.

- The user's order after #790, kc's of the two the review listed and
  what they found, after kelvinc's one (#791), pushed when clean
  (#792):
  - a method an Array, a String, a Dictionary or a Set has not, in an
    arm of a choice or its condition, `var n = true ? a.frob() : 1`,
    and before a member of what it would give, `a.frob().count`, says
    the type's sentence, as kelvinc's, where kc said `'n' needs a
    type` or `this member is not known`;
  - a choice of two variables of one type, which kelvinc types, is
    checked as a variable is where another type goes: `var s:String =
    true ? x : y` is `'s' is a String, and this is i64`, a struct's, a
    Bytes' and a pointer's alike, where it was C's error; where a
    pointer is the element it ends `: give a borrow, '&x'`; and where
    a String is the element it is no String, where kc said an owner
    is not copied.
  - left: what is listed under "Found while #791 was made", pointer
    arithmetic where a function goes.

- The user's choice after #788, the batch of the four known, pushed
  when clean (#789):
  - arithmetic of numbers where a struct, a Bytes, an Array, a
    Dictionary or a Set goes, in a declaration and an assignment, ends
    `and this is a number`, `'o' is a pt, and this is a number`, as
    kelvinc's, where it was C's error of kc's C;
  - an anonymous function given with `=` is `'f' is a reference
    ((struct pt):i64)`, a struct's and a pointer to one by their words
    in a function's type, as kelvinc spells them there, where kc said
    `(pt):i64`;
  - a method an Array, a String, a Dictionary or a Set has not, in a
    declaration of no type written, `var n = d.frob()`, says the
    type's sentence, where kc said `'n' needs a type`; a method it has
    that gives no value says `'n' needs a type` in both still;
  - `var b := a` of an owner's variable, no type written, is `an owner
    is not copied by '=' (#54)`, as kelvinc says it first, where kc
    said `'b' is a value`: found while the batch was made.
  With it the differences found since #782 are resolved; what older
  numbers found and left is listed below still.

- The user's order after #785, kc's of the six left listed and what
  they found, after kelvinc's one (#786), pushed when clean (#787):
  - a fixed array of a count C computes, a local's or a global let's,
    read where a pointer's Optional or an Array's element goes is its
    first element's address, `var q:i64^? = b` and `$[b]` of a
    `b:[i64](n)`, as kelvinc takes it, where it was C's error of kc's
    C or kc's `an Array of [i64](n) is not here yet`;
  - a method an Array, a String, a Dictionary or a Set has not,
    `d.set("k", 1)`, is told with what the type has, `a Dictionary
    has no method 'set': has, find, get, ...`, as kelvinc's, where kc
    said `this method is not known`;
  - arithmetic of numbers, `x + 1`, `-x`, `x > 0` and a choice of
    them, where a pointer, a String or a cstr goes ends `and this is
    a number`, as kelvinc names what it sees no type of: where kc
    named its type, i64, of an element, a value, an entry and a case,
    and left a declaration's and `a += x + 1` to C;
  - rows of owners of a count C computes, `var g:[[String](N)](2)`,
    are `an array of owners is not here yet`, as kelvinc's;
  - `{}` given to a Dictionary is `an empty Dictionary is written
    ${:}`, at its `{`, as kelvinc's, which kc built.
  - left: what is listed under "Found while #787 was made".

- The user's order after #782, kc's of the three left listed and what
  they found, after kelvinc's one (#783), pushed when clean (#784):
  - a pointer of another element where a pointer is an Array's
    element, a Dictionary's value or an Optional's case is left to C,
    as kelvinc leaves it and as both leave a declaration's: `var
    a:$[f64^] = $[b]` of a `b:[i64](2)` and `$[&x]` of an i64, where
    kc said `an element of Array<f64^> is an f64^, and this is i64^`;
    a const pointer's variable that is no owner's too;
  - a fixed array read goes where a pointer's Optional goes, `var
    q:i64^? = b`, its first element's address, where it was C's error;
  - rows of a count that is a global let's are printed whole,
    `println(g)` of a `g:[[i64](N)](2)`, as kelvinc prints them, where
    it was C's error, fields must have a constant size;
  - a let's borrow where a T^ that may change what it borrows is an
    Array's element, a Dictionary's value or entry, or an Optional's
    case ends kelvinc's way, `..., which may change what it borrows,
    and this is const i64^, a let's: write const in the type taken, or
    borrow a var`; of `a += &x`, `.append` and `.insert`, which kc
    built;
  - a value of the type a pointer borrows, given where the pointer is
    a list's element, a Dictionary's value or entry, or an Optional's
    case, ends `: give a borrow, '&x'`, as kelvinc's;
  - left: what is listed under "Found while #784 was made".

- The user's order after #778, kc's of the four left listed and what
  #780 found, after kelvinc's two, pushed when clean (#781):
  - a choice of two properties, `c ? a.count : a.count`, of `.size`
    and of sizeof, is `'q' needs a type`, as kelvinc's, which kc
    built; a struct's member is typed still;
  - a fixed array read where an element goes is its first element's
    address: `$[b]`, `${"k": b}`, `Array([b])` and `[b, c]` of no type
    written are of `i64^`, and it goes where an `i64^` or an `any^`
    is the element, as kelvinc's, where kc said an Array of [i64](2)
    is not here yet;
  - left: rows of a global let's count printed, kc's C error; printed
    since #784.

- The user's order after #775, kc's of the five left listed, after
  kelvinc's one (#776), pushed when clean (#777):
  - a choice, `c ? a : b`, in a declaration of no type written is
    `'q' needs a type` unless its arms are two values of one type
    kelvinc sees that is no pointer's, text's or array's, or one is a
    function, the user's answer, kc follows kelvinc: of numbers
    written, of pointers, of text, of arithmetic and of two types,
    which kc built;
  - `Array("a")`, `Array(o)` and `Array(&x)` of no type written are
    kelvinc's `Array(x) has no element type`, and `Array(b)` of rows
    its `an Array of [i64](2) is not here yet`, where kc said `'a'
    needs a type`;
  - rows of no count written whose first is zeros take the zeros'
    count, where it was C's error;
  - left: what is listed under "Found while #777 was made", and the
    places of `${o}` of a struct and of `Array(b)` of rows.

- The user's order after #770, kc's of what was left listed and what
  #771 to #773 found, after kelvinc's three, pushed when clean (#774):
  - `[v.type](2)` of a `v` whose count C computes, the last of the
    eight, is built, C's `__typeof__(v) w[2]`, its typename `?`;
  - `nowhere` is an `any^` to kc, where it was a type only C sees: a
    literal of no type written that holds it is built, `$[nowhere]`,
    `${"a": nowhere}` and `[nowhere]`, as kelvinc's;
  - a key of a `${...}` of no type written that is no key is
    kelvinc's `a key of a Dictionary is an integer or a String, not
    f64`, `${nowhere}`'s too, and a pointer's of a type written is
    said at its `^`;
  - `$[1, "a"]` is kelvinc's `the elements have no one type kelvinc
    sees here`, at its `[`;
  - `Array<T>(p)` and `Array(p)` of a borrow a variable holds are
    copies;
  - left: what is listed under "Found while #774 was made".

- The user's order after #765, kc's of what was left listed and what
  #766 to #768 found, after kelvinc's three, pushed when clean (#769),
  each kelvinc's sentence at its place:
  - an operator in an assignment: `q -= 1` of an Optional and `-q`,
    `no operator - takes i64? and i64`; `o -= 1` of a struct at the
    operator; `c += 1` of a cstr, `a cstr is text, not a cursor`,
    which kc built;
  - `var u = t - "a"` of a String, a Bytes, an Array, a Dictionary and
    a Set says the operator they have not before `'u' needs a type`,
    and `t * 2` of a String is said so, where it was C's error;
  - an overloaded function's name in a literal of no type written,
    `$[twice]`, `${"a": twice}`, `${twice}` and `[twice]`, and
    `twice(nowhere)`, which fits a pointer's parameter alone;
  - `var x := y as i64` is `'x' would be a value (i64)`; `typealias
    ip = i64^` is `expected ';' or a new line before '^'`;
  - `Array<i64>({1, 2})` is `a list is not a value here`; a number's
    variable where an array is declared is `a number`; a Set's
    element that is a struct is `struct pt`;
  - rows of bytes take text, `var m:[[u8](3)](2) = ["ab", "cd"]`,
    which kc refused;
  - left: `[v.type](2)` of a `v` whose count C computes, and what is
    listed under "Found while #769 was made".

- The user's order after #759, kc's eight left listed, after kelvinc's
  four (#760 to #763), pushed when clean (#764):
  - a function of two types defined inside a function is named as
    written in an error, `no function 't' is (String):i64`, where kc
    named `_kv_main_t1`, and its name as an element is said so;
  - `Set([q[0]])` is `expected an expression, found 'Set'`; `{$[1]}`
    of a struct of one Array is its value; a Dictionary in a
    Dictionary's literal is checked as the inner one; `a := $[]` is
    `:=` of a value before the empty Array is asked its type;
  - `nowhere` where no pointer goes is `'n' is an i64, and this is
    any^` in both; `a += { $0 + 1 }` of functions is built by both;
  - found with them, kelvinc's in kc: a function's name where
    functions are the elements is the overload of their type, an
    entry's and a struct's member's too; a function's own name where
    a number goes, `'n' is an i64, and this is ((i64):i64):i64`, and
    a function where a pointer goes, which were C's errors or built;
    braces appended, a Set's key and a number's entry, `a list is
    not a value here`; `d[k]` of a Dictionary of functions, `an
    Optional of a function type has no spelling yet`, which kc built;
  - left: `[v.type](2)` of a `v` whose count C computes, kc's "not
    yet", and what is listed under "Found while #764 was made".

- The user's order after #751, kc's differences found while #746 to
  #753 were made, after kelvinc's two (#752, #753), each batch pushed
  when clean:
  - a function whose parameter is a fixed array is a value of its type
    as written, `([i64](3)):i64`, `([[i64](3)](2)):i64` and
    `([const i64](3)):i64`, as kelvinc names it, where kc named the
    array's pointer; and it goes where a function type that is the
    same in C goes, `take3(three)`, the array's pointer, an array of
    no count and rows behind a pointer too, an anonymous function's
    alike, where kc said no function of the name is of the type (#754);
  - `:=` of an Array, a Dictionary or a Set is an error in both, `'d'
    is a value (Array<i64>): assign it with '=', not ':='`, at a
    declaration too, the user's answer, a value: refuse := everywhere,
    where kelvinc could not tell and built `a := b`, which freed one
    twice, and kc refused it after the declaration in its own words;
    kc says the rule of an element and of `p^` too, `this target is a
    value (i64)`, which it built (#755). tests/run's
    set_declared_reference.k, #749's, is tests/error's.
  - three that kc did not read (#756): a `w:v.type` of an array of a
    count C computes, read as the array, its `.count`, its elements, a
    walk and its text; an array of a constant count with no value,
    `var a:[i64](sizeof(i64))`, `[i64](K)` and `[i64](2 * 4)`; and a
    struct's braces whose first value is an Array, `{$[1], 2}`.
  - sentences and places that were kc's own or C's (#757): a Set's
    element of another kind, in a literal of a written type, `s += v`,
    insert, has and remove, `a key of Set<i64> is an integer`; an
    Array's `+=`, append and insert of another kind, `an element of
    Array<i64> is an i64, and this is text`, a function's too; an
    element and a value where an Optional goes, by its case; a
    designated element's value; a value that is a member read, said at
    its `.`; and a member that is no owner where an owner's parameter
    goes, said by its kind.
  - left then, each listed under its "Found while", and done since by
    #763 and #764, but `[v.type](2)` of a `v` whose count C computes.

- The user's order after #745, kc's two listed differences, after
  kelvinc's faults (#746 to #748), pushed when clean (#749):
  - a cstr variable where a String goes, `var t:String = s`, is
    kelvinc's `'t' is a String, and this is cstr`, where it was C's
    error of kc's C: a declaration, an assignment, a parameter, a
    member, an Array's element, a `return`, and an Optional's and a
    Result's case, `case 'some' of String? holds a String, and this is
    cstr`, a template that is a cstr too;
  - `var d := ${"a"}` declares a Set, as kelvinc takes it, as an
    Array's and a Dictionary's.
  With it both are done; what was found on the way is listed below.

- kc says each of the 1231 programs kelvinc refuses in kelvinc's words:
  the 990 of #652 to #656, and those of #659 to #678, #702, #705, #724,
  #725, #727, #733, #736, #740, #741, #742, #743, #744, #748, #749,
  #752, #754, #755, #757, #760, #762, #763, #764, #766 to #769, #771 to #774, #776, #777, #779, #781, #783, #784, #786, #787, #789, #791, #792, #794, #795, #796, #798, #799, #800 and #804 alike.
- kc places each of those errors at kelvinc's line and column, matched
  in batches as the user ordered after #680 (#681 to #689), and
  selfhost/errors.sh compares them (#690), but one, listed in
  selfhost/errors.txt as `place`: anon_list_c_arg, {'a', 'b', 'c'}
  given to a C function, which kelvinc says at its second comma, where
  its parse of an anonymous function ends.
- kc prints a struct's members of no printer of their own by their text,
  a pointer, a function, an IO, a plain enum and a C header's type, as
  kelvinc's (#692), where it said "not yet what this holds".
- kc shows a fixed array in a template and by `.pretty`, and a let
  parameter's by its count as declared, a parameter's `[T]` by its
  address, as kelvinc's (#693).
- kc reads a top-level enum with no name whose cases have values, its
  spelling's type, its cases words of the program (#120), and the
  methods of a type with no tag (#121), as kelvinc's (#694).
- kc reads overloads of a variadic function, `f__T__va`, chosen as
  kelvinc chooses, C's choice falling back to the one whose `...` takes
  the value (#695).
- kc reads `typeof` of an expression and `x.type` where `x`'s type is
  inferred or only C sees, written `__typeof__(x)` as kelvinc writes it,
  and `(T){...}` of such a type (#696).
- kc reads a function defined inside a function, `_kv_outer_name` in C,
  its block's, as kelvinc's #180 (#697).
- kc walks a pointer up to a 0, from nowhere none, and what only C sees
  so, as kelvinc's #30 and #610, and takes nowhere among a `[cstr]`'s
  elements (#698).
- kc reads `[T?](n)`, a fixed array of Optionals, and prints a fixed
  array of a count C computes, `[f64](n)`, as kelvinc's (#699).
- kc gives a global C cannot initialize its value at its first use, once,
  by `pthread_once`, as kelvinc's #493, so a value's text is made in a
  global's initializer too (#700).
- kc reads `T^ atomic`, the pointer itself C's `_Atomic`, `T *_Atomic`,
  as kelvinc's #642 (#701).
- An enum, a struct or a union with no name in a block or inside a type
  is kelvinc's error, which kc says in its words where it said "not
  yet" or its own, with two tests of tests/error (#702).
- kc reads a parameter's array of arrays whose inner count C computes,
  `m:[[i64](n)](2)`, as kelvinc's (#703).
- kc takes none and a value some(v) is made of among a fixed array of
  Optionals' elements, `([i64?](2))[none, 1]`, as kelvinc's (#704).
- A Dictionary's key, a Set's element and a fixed array where an
  element goes are checked where the type is written, kelvinc's errors
  at its place, where kc built `Set<f64>` and said the rest at the
  variable, with three tests of tests/error (#705).
- kc prints a choice of bools, `a < b ? a > 0 : b > 9`, as a bool,
  where C's ?: of them gave an int, 1 (#706).
- kc writes a record's text as kelvinc's, `_kv_T_cstr` to its own
  longest, for `.cstr` and a template, an Array member `[...]` (#707).
- kc keeps a let's const in `typeof(k)`, `const i64`, as kelvinc's
  (#708).
- kc reads `x as T ? a : b` as a choice, as kelvinc's, where it read
  `T?`, and holds `&$"b"` given to a search, so that SION.k and the
  tests that import it build (#710).
- kc reads `Optional<T>()` and `Optional<T>(v)`, a typed none and
  some(v), and moves an owner into a `T?` parameter as some of it, as
  kelvinc's (#711).
- kc makes an Optional's and a Result's `.map`, `.flatMap` and
  `.mapErr`, as kelvinc's #80 and #81 (#712).
- kc makes a Bytes's `.toBase64()`, `Bytes.fromBase64(text)`, its slice
  `b[lo..<hi]` and `b + c`, as kelvinc's (#713).
- kc takes an empty last case, `default:`, `p[i] = v` through a let
  pointer parameter, `IO.strerror(code)` and `(shape){.rect = ...}` of
  an enum with values, as kelvinc's (#714).
- kc reads an operator at a line's end, `$"a" "b"`, labels and goto,
  `[[2] = 9]`, `(T){` in a condition as kelvinc tells it, a comma in a
  condition, a method's prototype and `var a = 1, b = 2` of globals, as
  kelvinc's (#715).
- kc appends to an Array `&ys`'s elements, an Array an expression gives,
  what `&p` points to and text as a String, and reads `xs.capacity`, as
  kelvinc's (#716).
- kc reads `let s:[u8] = "hi"`, `[[T]]` of rows, `let ap := arr` of an
  array and infers C's `size_t` from sizeof, `.size`, `.align` and a
  count, as kelvinc's (#717).
- kc reads `v.pretty(n)`, `cstr restrict`, `$(...)` in a function of a
  type and an anonymous function's `:()`, as kelvinc's (#718).
- kc reads a list of initializers that hold functions, `$(...)` in an
  anonymous function, a `?:` across lines and `f as (i64) : g`, a call
  in a top-level struct's count and an anonymous function's array
  parameters, as kelvinc's (#719).
- kc reads `((i64):i64)^`, arrays of functions, a file imported again
  by another path, a header next to an imported file and `{.s = v}`
  where a variable `s` hides the case, as kelvinc's (#720).
- kc reads `.pretty` of an enum with values, `async` of a function
  value and a number's text in a brace-less for body, as kelvinc's
  (#721).
- kc writes a let's local array with C's `const`, `const int32_t
  a[2]`, and says a list where no array is declared in kelvinc's words,
  `'[...]' initializes an array, and this is Array<i64>: write a
  value`, the two differences found while #717 was made (#724).
- The user's order after #735, kc's small differences, those found
  while #724 to #733 were made, in batches, each pushed when clean:
  - the words of errors (#736): an array where a value goes named by
    its pointer, `i64^`; braces assigned to a member, an element and
    `p^`; `ok({1, 2})`; a method a fixed array has not; a row where a
    number goes;
  - zeros where a pointer goes, `var p:i64^ := [i64](3)`, and a
    pointer to an array of a count C computes, `[i64](n)^` (#737);
  - the names of `q[1]` through a `const i64^`, `[cstr const](2)` and
    `const i64^ const^`, and a fault of kelvinc's found there: a
    variable inferred from a read through const was const itself, and
    is the plain type, the user's answer (#738);
  - left then, each C's error in kelvinc, which kc said in Kelvin's
    words or built, six: the user's order after #739, below.
- The user's order after #739, the six left to C, with the answers of
  their words, each pushed when clean:
  - a call through a function value of the wrong count, `f(1)` of an
    `f:(i64, i64):i64` and `v()` of a variadic one: kc's sentence,
    kelvinc's too, `this function, of type (i64, i64):i64, takes 2
    arguments, and it is given 1`, `or more` of a variadic one (#740);
  - a struct's member given the wrong kind of initializer, as a
    parameter's, `'y' of pt is an i64, and this is text`, an array
    member's and `var a:[i64](3) = 5` too (#741);
  - `T^ const` and `cstr const`, a pointer that is itself const, read
    and named by both, `p := &y`, `p += 1` and a member's `h.p := &y`
    of one `'p' is an i64^ const, a pointer that does not change:
    declare it without const to point it elsewhere` (#742);
  - `ok({})` and `err({})`, the list error of `ok({1, 2})` in both,
    where kelvinc said the case holds a T, and this is (), and kc
    built it or left it to C (#743);
  - `while (i == 0) (i) += 1`, kc's as kelvinc's, `assignment is a
    statement in Kelvin, not a value`; and a function type's parameter
    of an inner count another parameter gives, `f:([[i64](n)](2)):i64`,
    whose typedef kc wrote with `n` and writes with no count, `T
    (*)[]` (#744);
  - left: none of the six.
- Found while #724 was made:
  - `var o:i64? = [i64](3)` is kelvinc's `case 'some' of i64? holds an
    i64, and this is i64^`, and kc's too since #736.
  - `var p:i64^ := [i64](3)`, zeros where a pointer goes, is kelvinc's
    zeroed compound literal, `(int64_t [3]){0}`, and kc's too since
    #737.
  - A type name that is not known, `let j:JSON = 1` with no import, is
    C's error of each one's C, `unknown type name 'JSON'` of kelvinc's
    and, where kc's C differs, another of kc's: no error of Kelvin's in
    either (#736 looked).
- Places where kc reads not yet what kelvinc reads, 29 as counted after
  #675, ordered taught in batches after #691:
  - `(T?){}`, which kelvinc built as `some(0)` and kc refused, is none
    in both, the user's answer after #723 (#725); a fixed array in
    another type is kelvinc's error too, said alike since #705;
  - the number of a prelude enum's word that only C gives, which no
    enum of the prelude has, so no program reaches it.
- kc's output that differed from kelvinc's, found while #692 to #696
  were made, is kelvinc's, the user's order after #705 (#706 to #708).
- kc takes and gives owners through function values, as kelvinc's
  (#722).
- kc builds and prints what kelvinc's prints of all 513 programs of
  tests/run and examples, the quines as run.sh compares them, as of
  #738.
  The 49 that stopped on errors of kc's own, which the user ordered
  taught in batches after #709, are taught, #710 to #722.
- Found while #725 was made, kc's too since #736:
  - Braces assigned to a member, an element or through a pointer,
    `p.x = {1}`, `a[0] = {3}`, `h^ = {3, 4}`, are kelvinc's `a list is
    not a value here: ...`.
  - `ok({1, 2})` where a `Result<pt, i64>` goes is kelvinc's error.
- Found while #726 was made, not changed:
  - `r[1][2] = 5` through a `[const i64](3)^` was C's error of
    kelvinc's C, and kc's `this changes an element of a [const
    i64](3)`: kelvinc's words too since #733.
  - A pointer to an array of a count C computes, `[i64](n)^`, is
    kelvinc's, and kc's too since #737.
  - `q[1].typename` through a `const i64^` is kelvinc's `const i64`,
    and a cstr's `s[1]` `const u8`: kc's too since #738.
  - A method a fixed array has not, `r[1].sum()`, is kelvinc's
    `[i64](3) has no member 'sum'`, and kc's too since #736.
- Found while #801 was made, not changed:
  - Braces as a function of no parameters where no declaration writes
    the type: an argument, `run({ println("r") })` of a `f:()`, an
    assignment, `t := { println("t") }`, and a struct's member, `{{
    println("m") }}`, are built by kelvinc, which reads them by the
    type wanted, and kc's `this is no function, where () goes` or `a
    list is not a value here`. kc's parser does not know the type
    there.
  - `let t:():pt := { {1, 2} }`, braces in such a body, is `this value
    would be dropped: ...` in both, kelvinc's at the body's `{` and
    kc's at the inner one.
- Found while #800 was made, not changed:
  - `var a:$[i64^] = $[[i64](n)]` and `${"k": [i64](n)}`, zeros inside
    an Array's or a Dictionary's literal, are kelvinc's `'[...]' here
    makes an Array, and an element of Array<i64^> is i64^` and `'i64'
    is a type; convert a value with i64(v) or v as i64`, which read
    the `[` as a list's, and kc's sentence of #800: kelvinc's in both
    since #804.
  - `var g:[[i64](n)](2) = [[i64](n)](2)`, rows of a count C computes
    declared with zeros, was C's error of kelvinc's C, variable-sized
    object may not be initialized, and is built by kc: built by both
    since #803.
- Found while #798 was made, not changed:
  - `var a:$[[i64](2)^] = $[&v]`, an Array of pointers to arrays, is
    kelvinc's `an Array grows, and has no count in its type: ...`,
    which reads the `[` inside `$[` as an Array's in turn (#64), and
    was built by kc: kelvinc's in both since #804; written
    `Array<[i64](2)^>` it was C's error of kelvinc's C, and is built
    by both since #803.
  - `var o:[i64](2)^? = &v` of a `v:[f64](2)`, an Optional of a
    pointer to an array, is kelvinc's `case 'some' of [i64](2)^? holds
    a [i64](2)^, and this is [f64](2)^` since #798, and was built by
    kc: kelvinc's in both since #804; of a `v:[i64](2)` it was C's
    error of kelvinc's C, expected identifier or '(', and is built by
    both since #803.
  - `var s:String = &x`, a borrow where a String, a number or a struct
    goes, is kelvinc's `'s' is a String, and this is i64^` and was C's
    error of kc's C: kelvinc's in both since #799.
- Found while #797, the review, was made, not changed: the older
  items listed below, of #724 to #749, given to both compilers again,
  14 statements.
  - The same in both now, differences no longer: a cstr variable as a
    Dictionary literal's value, `a value of Dictionary<String, String>
    is a String, and this is cstr` (#749's); a fixed array's element
    and a Dictionary literal's value of another kind, `an element of
    [i64](1) is an i64, and this is text` (#748's); `while (i == 0)
    (i) += 1`, `assignment is a statement in Kelvin, not a value`
    (#727's); braces assigned through a pointer and `ok({1, 2})` where
    a Result goes, `a list is not a value here` (#725's).
  - Differing still:
    - `ok({ n += 1 })` where a `Result<(), i64>` goes: kelvinc's `a
      Result of a function type has no spelling yet`, kc's `expected
      an expression, found '+='` (#743's): kelvinc's in both since
      #799, of the type.
    - A number given to a `cstr` parameter of a function defined
      inside a function: kelvinc's `'c' of 'inner' is a cstr, and this
      is a number`, C's error of kc's C (#741's): kelvinc's in both
      since #799.
    - `let t:() := { println("t") }`: built by kelvinc, kc's `this is
      no function, where () goes` (#740's): built by both since #801.
    - `var z = typeof(k)`: kelvinc's `expected an expression, found
      'typeof'`, kc's `'z' needs a type` (#738's, which had C's error
      of kc's C): kelvinc's in both since #799.
    - `var q:i64^ := [i64](n)`, zeros of a count C computes where a
      pointer goes: built by kelvinc, C's error of kc's C, compound
      literal cannot be of variable-length array type (#737's, which
      had C's error of both): kelvinc built it of a let's count alone,
      a C compiler folding it; refused by both since #800, the user's
      answer.
    - `let r:[i64](n)^ := &v` of a `v:[f64](n)`: built by kelvinc,
      kc's `'r' is a [i64](n)^, and this is [f64](n)^` (#737's): kc's
      in both since #798, the user's answer.
    - `var p:Nope^ := nowhere` and `let j:JSON = 1`, a name that is no
      type: C's errors of both, each in its own C's words and place
      (#736's, #724's): left to C in both, the user's answer after
      #797, and no difference to resolve.
- Found while #794 was made, not changed:
  - Pointer arithmetic where another type goes: `var a:$[String] =
    $[p + 1]` of a `p:i64^` is built by kelvinc, which sees no type of
    it and takes it for text, and kc's `an element of Array<String> is
    a String, and this is i64^`; `$[p + 1]` where an i64 is the
    element is C's error of kelvinc's C and kc's sentence; a
    declaration's, `var s:String = p + 1`, is C's error of both: each
    kc's sentence in both since #795.
  - `take(s + 1)` of a cstr `s` is kelvinc's `a cstr is text, not a
    cursor (#52): ...` and was kc's `this is cstr, where (i64):i64
    goes`; a declaration's, `var t:cstr := s + 1`, is kelvinc's
    sentence in both: kelvinc's in both since #796, an element's too.
- Found while #791 was made, not changed:
  - `take(p + 1)` of a `p:i64^`, pointer arithmetic where a function
    goes, was built by kelvinc, which saw no type of it, C warning,
    and is kc's `this is i64^, where (i64):i64 goes`: kc's in both
    since #794.
  - A choice of two variables of one type, `true ? x : y`, where
    another type goes: `var s:String = true ? x : y`, a struct's and a
    pointer's alike, is kelvinc's `'s' is a String, and this is i64`
    and C's error of kc's C; `var a:$[i64^] = $[true ? x : y]` ends
    `: give a borrow, '&x'` in kelvinc and not in kc; and `$[true ? x
    : y]` where a String is the element is kelvinc's `..., and this is
    i64` and kc's `an owner is not copied by '='`: kelvinc's in
    both since #792, each of the three.
  - #787 and #789 named such a choice `a number` in kc, where kelvinc
    names its type, i64, as it types a choice of two values of one
    type (#777): put right by #791, which names a number only what
    kelvinc sees no type of.
- Found while #790, the review, was made, not changed:
  - `var n = true ? a.frob() : 1`, a method an Array has not in an
    arm of a choice, in a declaration of no type written, is kelvinc's
    `an Array has no method 'frob': ...` and was kc's `'n' needs a
    type`; alone, in arithmetic and in parentheses both say kelvinc's
    since #789, in a choice since #792.
  - `var f:(i64):i64 := x + 1`, arithmetic where a function goes, was
    C's error of kelvinc's C, incompatible integer to pointer
    conversion, and kc's `this is i64, where (i64):i64 goes`: `this is
    a number, where (i64):i64 goes` in both since #791.
- Found while #788, the review, was made, not changed:
  - `var o:pt = x + 1` of a struct, arithmetic of numbers where a
    struct, a Bytes, an Array, a Dictionary or a Set goes, in a
    declaration and an assignment, is kelvinc's `'o' is a pt, and this
    is a number` and was C's error of kc's C; where a pointer, a
    String or a cstr goes both say it since #787, and here since #789.
  - `let f = { (o:pt):i64 in o.x }`, an anonymous function given with
    `=`, is `'f' is a reference (...): assign it with ':='` in both,
    its type named `(struct pt):i64` by kelvinc and, until #789,
    `(pt):i64` by kc.
- Found while #787 was made, not changed:
  - `var n = d.frob(1, 2)`, a method a Dictionary has not in a
    declaration of no type written, is kelvinc's `a Dictionary has no
    method 'frob': ...` and was kc's `'n' needs a type`; as a
    statement both say kelvinc's since #787, and here since #789.
- Found while #786 was made, not changed:
  - `var d:${String: i64} = {}`, a bare `{}` given to a Dictionary, is
    kelvinc's `an empty Dictionary is written ${:}`, at the `{`, and
    was built by kc, an empty Dictionary: kelvinc's in both since
    #787.
- Found while #785, the review, was made, not changed:
  - `var q:i64^? = b` of a `b:[i64](n)` whose count C computes, a
    local's or a global let's, a fixed array read where a pointer's
    Optional goes, is built by kelvinc, its first element's address,
    and was C's error of kc's C, initializing a struct with an array;
    of a count written both build it since #784, of a count C computes
    since #787.
  - `var a:$[i64^] = $[b]` of a `b:[i64](n)` whose count C computes,
    a local's or a global let's, is built by kelvinc and C's error of
    kc's C, use of undeclared identifier 'n' or a variable length
    array at file scope; `var a = $[b]` of it was kc's `an Array of
    [i64](n) is not here yet: an element is a value C returns`: built
    by both since #787.
- Found while #784 was made, not changed:
  - `var d:${String: i64} = ${}`, an empty Dictionary written `${}`
    where its type is written, is `an empty Dictionary is written
    ${:}` in both, kelvinc's at the `}` and kc's at the `$`: at the
    `$` in both since #786.
  - `d.set("k", 1)` of a Dictionary is kelvinc's `a Dictionary has no
    method 'set': has, find, get, remove, clear, reserve and copy, and
    the properties count and isEmpty`, and kc's `this method is not
    known`: kelvinc's in both since #787.
  - `var a:$[i64^] = $[x + 1]` of an i64 `x`, arithmetic where a
    pointer is the element, and an Optional's case alike, ends `and
    this is a number` in kelvinc and ended `and this is i64` in kc: a
    number in both since #787.
  - `var g:[[String](N)](2)` of a global let's `N` is kelvinc's `an
    array of owners is not here yet: a struct may hold them`, as of a
    count written in both, and was kc's `kc reads a fixed array as a
    variable, a struct's member, ...`: kelvinc's in both since #787.
- Found while #782, the review, was made, not changed:
  - `var v:[i64](3.0) = [1, 2, 3]`, a list given to an array whose
    count is a float written, was C's error of kelvinc's C, size of
    array has non-integer type, and kc's `an array of a count computed
    at run time takes no elements in C`: `an array's count is an
    integer, and this is f64` in both since #783.
- Found while #781 was made, not changed:
  - `var a:$[f64^] = $[b]` of a `b:[i64](2)`, a fixed array read where
    a pointer of another element goes, is built by kelvinc, which
    leaves a pointer's element to C, and was kc's `an element of
    Array<f64^> is an f64^, and this is i64^`: left to C by both since
    #784.
- Found while #780 was made, not changed:
  - `var a = $[b]` of a fixed array `b`, `${"k": b}` and `Array([b])`
    are built by kelvinc, of `i64^`, the array read its first
    element's address, and were kc's `an Array of [i64](2) is not here
    yet`: built by both since #781.
- Found while #777 was made, not changed:
  - `var q = c ? a.count : a.count`, a choice of two properties, is
    kelvinc's `'q' needs a type` and was built by kc: kelvinc's in
    both since #781.
- Found while #776 was made, not changed:
  - `println(g)` of a `g:[[i64](N)](2)` whose `N` is a global let is
    printed by kelvinc, `[[0, 0, 0], [0, 0, 0]]`, and was C's error of
    kc's C, fields must have a constant size: printed by both since
    #784.
- Found while #774 was made, not changed:
  - `var q = c ? 1 : 2`, a choice in a declaration of no type written,
    is kelvinc's `'q' needs a type` of numbers and of pointers, and was
    built by kc; kelvinc infers one of two Strings, as kc's own source
    has: kelvinc's rule in both since #777.
  - `println(w)` of a `w:[v.type](2)` whose `v` is of a count C
    computes was C's error of kelvinc's C, use of undeclared
    identifier, and kc's `kc prints a number, a bool, text`: `an array
    of arrays of a count C computes is not printed whole` in both
    since #776; `var
    w:[v.type](2) = [[1, 2, 3], [4, 5, 6]]` was kelvinc's `'[...]'
    initializes an array, and this is v.type` and kc's `an array of a
    count computed at run time takes no elements in C`: kc's in both
    since #779.
  - `var a = ${o}` of a struct and `${c}` of an enum are kelvinc's `a
    key of a Dictionary is an integer or a String, not struct pt`, at
    the variable's type where it is declared, and kc's at the element,
    an enum's in kelvinc's words too since #774: at the element in
    both since #780.
- Found while #773 was made, not changed:
  - `var m:[[i64]](2) = [[i64](2), [3, 4]]`, rows of no count written
    whose first is zeros, is built by kelvinc, the rows of the zeros'
    count, and was C's error of kc's C, array has incomplete element
    type: built by both since #777.
- Found while #772 was made, not changed:
  - A member that is an array given zeros, `{[i64](2)}`, or a compound
    literal, `{([i64])[3, 4]}`, was C's error of kelvinc's C,
    incompatible pointer to integer conversion, and built by kc: built
    by both since #773.
- Found while #771 was made, not changed:
  - `Array<i64>(p)` of a `p` that is an `Array<i64>^`, a borrow held
    in a variable, is a copy by kelvinc and was kc's `Array<i64>(n)
    takes a count, and this is Array<i64>^`: a copy by both since
    #774.
  - `var a = Array("a")` is kelvinc's `Array(x) has no element type`
    and was kc's `'a' needs a type`; `var a = Array(b)` of rows is
    kelvinc's `an Array of [i64](2) is not here yet` and was kc's `'a'
    needs a type`: kelvinc's words in both since #777, the second at
    the array given by kc and at its declared type by kelvinc, at the
    array given in both since #780.
- Found while #769 was made, not changed:
  - `nowhere` in a literal of no type written, `var a = $[nowhere]`,
    `${"a": nowhere}` and `[nowhere]`, is built by kelvinc, of `any^`,
    and was refused by kc; `var a = ${nowhere}` is kelvinc's `a key of
    a Dictionary is an integer or a String, not any^` and was C's
    error of kc's C: kelvinc's in both since #774.
  - `var a = $[1, "a"]` is kelvinc's `the elements have no one type
    kelvinc sees here: write Array<T>([...])` and was kc's `the
    elements have no one type kc sees here: write the Array's type`,
    kelvinc's in both since #774; `var a =
    $[{ $0 + 1 }]` is kelvinc's `'$0' is a parameter of an anonymous
    function` and kc's `the elements have no type kc sees here`.
  - `var a:[i64](2) = o` of a struct was kelvinc's `'a' is an i64^, and
    this is pt` and kc's `'a' is a [i64](2), and this is pt`: kc's in
    both since #772.
- Found while #768 was made, not changed:
  - `var a = Array<i64>("a")` was C's error of kelvinc's C and kc's
    `Array<i64>(n) takes a count, and this is text`: kc's in both
    since #771.
  - `Set<pt>` of a struct is kelvinc's `a key of a Dictionary is an
    integer or a String, not struct pt` and was kc's `not pt`:
    kelvinc's in both since #769.
- Found while #767 was made, not changed:
  - `var m:[[u8](3)](2) = ["ab", "cd"]`, rows of bytes given text, is
    built by kelvinc and was refused by kc, `an element of
    [[u8](3)](2) is a [u8](3), and this is text`: built by both since
    #769.
- Found while #766 was made, not changed:
  - `c += 1` and `c -= 1` of a cstr are kelvinc's `a cstr is text, not
    a cursor` and were built by kc: kelvinc's in both since #769.
  - `q -= 1` of an `i64?` is kelvinc's `no operator - takes i64? and
    i64` and C's error of kc's C; `q += "a"` of a `String?` is
    kelvinc's `no operator + takes String? and text` and kc's `an owner
    is assigned only as a String`; `o -= 1` of a struct with no such
    operator is said at the operator by kelvinc and at the line's
    start by kc: each kelvinc's in both since #769.
  - `var u = t - "a"` of a String, a Bytes, an Array and a Dictionary
    is kelvinc's `a String has no operator '-'` and kc's `'u' needs a
    type`; `var u:String = t * 2` is C's error of kc's C: kelvinc's in
    both since #769.
  - `Array<i64>({1, 2})` is kelvinc's `a list is not a value here` and
    C's error of kc's C; `var a:[i64](2) = twice(3)` is kelvinc's `this
    is a number` and kc's `this is i64`: kelvinc's in both since #769.
- Found while #764 was made, not changed:
  - An overloaded function's name in a literal of no type written,
    `var a := $[twice, twice]` and `${"a": twice}`, is kelvinc's `the
    elements have no one type kelvinc sees here` and `the value of
    this entry has no type kelvinc sees`, and was kc's `'twice' names
    2 functions`: kelvinc's in both since #769.
  - `twice(nowhere)` of an overloaded function is kelvinc's `fits none
    of its 2 overloads` and was C's error of kc's C: kelvinc's in both
    since #769.
  - `var a:[i64](2) = nowhere` was C's error of kelvinc's C, array
    initializer must be an initializer list, and kc's `an array is
    not copied by '='`: `an array is not assigned` in both since #767.
  - `var x := 5 as i64`, `:=` of a conversion, is kelvinc's `'x' would
    be a value (i64): use '=' for a value` and was kc's `'x' is a
    value (i64): assign it with '=', not ':='`: kelvinc's in both
    since #769.
  - `typealias ip = i64^` is kelvinc's `expected ';' or a new line
    before '^'` and was kc's `expected a declaration`: kelvinc's in
    both since #769.
  - `var s := Set<i64>([1, 2])` was kelvinc's `an array is not a value
    here` and kc's `'s' is a value (Set<i64>)`: `Set<i64> takes
    nothing, the elements in {a, b, c}` in both since #768.
- Found while #763 was made, not changed:
  - `t -= "a"` and `t *= 2` of a String, and `b -= 1` of a Bytes, were
    C's errors of kelvinc's C and kc's `an owner is assigned only as a
    String`: `a String has no '-='` in both since #766.
- Found while #758 was made, not changed:
  - `a := $[]` of an Array is kelvinc's `'a' is a value (Array<pt>)`
    and was kc's `Array([]) has no element type`: kelvinc's in both
    since #764.
- Found while #757 was made, not changed:
  - `a += { $0 + 1 }` of an Array of functions was kelvinc's `a list
    is not a value here` and built by kc: built by both since #764.
  - `s -= "a"` of a Set was C's error of kelvinc's C and kc's `an owner
    is assigned only as a String`: `a Set has no '-='` in both since
    #763.
- Found while #756 was made, not changed:
  - `{$[1]}`, one value and no comma, of a struct of one Array is its
    value by kelvinc, which knows the struct, and was `$0` by kc: its
    value in both since #764.
  - `var v:[i64]`, no count and no value, was C's error of kelvinc's C
    and kc's `[i64] takes its count from its elements`: kc's sentence
    in both since #762.
- Found while #755 was made, not changed:
  - `{$[1], 2}` of a struct whose first member is an Array is built by
    kelvinc and was kc's `'$0' is a parameter of an anonymous
    function`: built by both since #756.
- Found while #753 was made, not changed:
  - `h(3, corners)` in a function whose `h` is a parameter of the type
    `(i64, ([[i64](3)](2)):i64):i64` was refused by kc, `no function
    'corners' is ([[i64](3)](2)):i64`, of a function's fixed array
    parameter: built since #754.
- Found while #752 was made, not changed:
  - A container of structs was named with `struct` by kelvinc,
    `Array<struct pt>` and `Dictionary<String, struct pt>`, by
    `.typename` and in its errors, and `Array<pt>` by kc: `Array<pt>`
    by both since #758.
  - A number where a pointer goes as an element or a value, `[5]` of a
    `[i64^](1)` and `${"a": 5}` of a `${String: i64^}`, was C's error
    of kelvinc's C; of the second kc said `a value of ... is an i64^,
    and this is a number`: said so in both, of any number but 0,
    since #760.
  - An element or a value where an Optional goes is kelvinc's `case
    'some' of i64? holds an i64, and this is text`, and was kc's `an
    element of [i64?](1) is an i64?, and this is text`: kelvinc's in
    both since #757.
  - A designated element, `[[1] = "a"]`, is kelvinc's error and was
    C's of kc's C; a Set's element of another kind, `${"a"}` of a
    `${i64}`, is kelvinc's `a key of Set<i64> is an integer` and was
    C's of kc's C: kelvinc's in both since #757.
  - A Dictionary in a Dictionary's literal of another value's kind is
    said of the inner one by kelvinc and was of the outer by kc: of
    the inner in both since #764.
  - `nowhere` where an i64 value goes was C's error of kelvinc's C and
    kc's `this is a type only C sees`: `'n' is an i64, and this is
    any^` in both since #764.
  - A function's name of another type as an element, of a function
    defined inside a function, is kelvinc's `no function 'half' is
    (i64):i64` and was kc's element sentence: kelvinc's in both since
    #764.
- Found while #749 was made, not changed:
  - `d := ${2}` and `a := $[2]`, an owner assigned by `:=` after its
    declaration, were built by kelvinc and kc's `an owner is assigned
    only as a String`: `'d' is a value (Set<i64>)` in both since #755.
  - A cstr variable as a Dictionary literal's value, `${"k": s}` of a
    `${String: String}`, is C's error of kelvinc's C and kc's `a value
    of Dictionary<String, String> is a String, and this is cstr`.
- Found while #748 was made, not changed:
  - A fixed array's element and a Dictionary literal's value of
    another kind are C's errors of kelvinc's C, `var fs:[i64](1) =
    ["a"]` and `${"a": "x"}` of a `${String: i64}`, a function's too,
    and kc's `an element of [i64](1) is an i64, and this is text`.
  - `a += "x"` of a `$[i64]` is kelvinc's `an element of Array<i64>
    is an i64, and this is text`, and was C's error of kc's C; `a +=
    5` of a `$[(i64):i64]` is kelvinc's element sentence and was kc's
    `this is i64, where (i64):i64 goes`: kelvinc's in both since #757.
  - A member where a function goes, `num(o.n)`, is said at the `.` by
    kelvinc and was said at the member's name by kc: at the `.` in
    both since #757.
  - A function of a pointer to a row, `{ (m:[i64](3)^):i64 in ... }`,
    where rows of a count C computes go is built by kelvinc and was
    refused by kc: built since #754.
  - A function of two types defined inside a function, `t`, given
    where neither goes was said of `_kv_main_t1` by kc: of `t` since
    #764.
- Found while #747 was made, not changed:
  - A function's parameter that is a fixed array is named as written
    by kelvinc, `g3.typename` of a `g3(m:[[i64](3)](2))`
    `([[i64](3)](2)):i64`, and was named as its pointer by kc,
    `([i64](3)^):i64`; `let f:([[i64](3)](2)):i64 := g3` is built by
    kelvinc and was refused by kc: as kelvinc's in both since #754.
  - `let h := apply` of a function that takes an
    `f:([[i64](n)](2)):i64` was C's error of kelvinc's C, `n` in the
    variable's type, and built by kc: built by both since #753.
  - `w.count` of a `w:v.type` whose `v` is a `[i64](n)` was kc's `this
    member is not known`, and 3 by kelvinc: 3 by both since #756.
  - `var w:[v.type](2)` of such a `v` is `?` by kelvinc's `.typename`
    and was kc's "not yet": built by kc, and `?`, since #774.
  - `var v:[i64](sizeof(i64))` is built by kelvinc and was refused by
    kc, `[i64](...) takes its count from its elements`: built by both
    since #756.
- Found while #746 was made:
  - `var d = v` of a `v:volatile i64` was an `i64` by kelvinc and a
    `volatile i64` by kc: an `i64` in both since #746.
  - selfhost/README.md's line of #741's tests stood after #744's,
    where #742's lines were written into #741's: put back by #746,
    which the review #745 had not seen.
  - `var d = Set([q[0]])` is kelvinc's `expected an expression, found
    'Set'`, and was kc's `'d' needs a type`: kelvinc's in both since
    #764.
- Found while #745, the review, was made:
  - parser.c's member_value asked, of a pointer member, `!(w->kind ==
    T_BASE && ...)` after `w->kind == T_PTR`, a clause that is never
    false: gone since #748.
- Found while #744 was made, not changed:
  - `apply.typename` of a function that takes an
    `f:([[i64](n)](2)):i64` was `?` by kelvinc, and `(i64,
    ([[i64](n)](2)):i64):i64` by kc: kelvinc's too since #747.
  - A function of rows of another type given to it, `{
    (m:[[f64](3)](2)):i64 in 1 }`, was C's error of kelvinc's C, and
    kc's `this is ([f64](3)^):i64, where ([[i64](n)](2)):i64 goes`:
    kelvinc's `this is ([[f64](3)](2)):i64, where ...` since #748, the
    array named as written, where kc names its pointer.
  - A function of rows of four given where `n` is 3 is built by both,
    as C takes a row of any count there.
- Found while #743 was made, not changed:
  - `Result<T, U>.ok({})` and `.ok({1, 2})`, the case by the type's
    name, are built by both, the braces its value's initializer.
  - `ok({ n += 1 })` where a `Result<(), i64>` goes is kelvinc's `a
    Result of a function type has no spelling yet`, said of the type,
    and kc's `expected an expression, found '+='`.
- Found while #742 was made, not changed:
  - A literal's element read through const kept the const in
    kelvinc: `$[q[0]]` of a `q:const i64^` and `$[p]` of a `p:i64^
    const` were C's warning, `${"k": q[0]}` C's error, and
    `[q[0], q[0]]` a `[const i64](2)`; kc held the plain type, as a
    variable inferred of one is since #738, and kelvinc does since
    #746.
  - `var t:String = s` of a cstr variable is kelvinc's `'t' is a
    String, and this is cstr`, and was C's error of kc's C: kc's too
    since #749.
  - `var d := ${"a"}`, a Set of text given by `:=`, was built by
    kelvinc and refused by kc, `'d' is a value (Set<String>)`: built
    by both since #749, and refused by both since #755, a Set a value.
- Found while #741 was made, not changed:
  - A number given to a `cstr` parameter of a function defined inside
    a function, `take(5)`, is kelvinc's `'c' of 'take' is a cstr, and
    this is a number`, and C's error of kc's C; of a top-level function
    kc says it.
  - C's brace elision, `{1, 7, 8, 9}` for a number and an array of
    three, is refused by both since #741, the array's `[...]` asked.
- Found while #740 was made, not changed:
  - `let t:() := { println("t") }`, an anonymous function of no
    parameter and no result where `()` goes, is kelvinc's, and kc's
    `this is no function, where () goes`.
- Found while #738 was made, not changed:
  - `typeof(k)` where an expression goes is kelvinc's `expected an
    expression, found 'typeof'`, and C's error of kc's C.
- Found while #737 was made, not changed:
  - Zeros of a count C computes where a pointer goes, `var q:i64^ :=
    [i64](n)`, are C's error of both, `compound literal cannot be of
    variable-length array type`.
  - `let r:[i64](n)^ := &v` of a `v:[f64](n)`, and a let's row given
    to a `[i64](2)^` that may change it, are kc's errors, in Kelvin's
    words, where kelvinc's C warns, as #362 has it.
- Found while #736 was made, not changed:
  - `ok({})` where a `Result<pt, i64>` goes was kelvinc's `case 'ok' of
    Result<pt, i64> holds a pt, and this is ()`, and kc's build: `a
    list is not a value here` in both since #743.
  - `var p:Nope^ := nowhere` of a name that is no type is C's error of
    both.
- Found while #733 was made, not changed:
  - `[const cstr](2)` is named `[cstr const](2)` by kelvinc's
    `.typename`, and a pointer to a const pointer `const i64^ const^`:
    kc's too since #738.
  - `var c:[i64](2)` with no value was not zeroed by kelvinc, and is by
    kc: zeroed by both since #761.
- Found while #730 was made, not changed:
  - A number where a struct's array member goes, `{1, [7, 8, 9], 5}`
    of a `name:[u8](8)`, was left to C by kelvinc, which built it:
    `'name' of bag is a [u8](8), and this is a number` in both since
    #741.
  - Text longer than a struct's `[u8](N)` member is C's in both: the
    member filled, with no NUL.
  - A function's parameter of a function type whose own parameter's
    inner array counts by another parameter, `f:([[i64](n)](2)):i64`,
    is built by kelvinc; kc wrote `n` into the type's typedef, C's
    error, and builds it since #744.
- Found while #729 was made, not changed:
  - `v()` of a `v:(i32, ...):i64`, fewer arguments than its
    parameters, was C's error of kelvinc's C: `this function, of type
    (i32, ...):i64, takes 1 argument or more, and it is given 0` in
    both since #740.
  - `var q:cstr const := name` is kelvinc's `const uint8_t *const q`;
    kc read the const and wrote none, so that `q := other` was C's to
    kelvinc and built by kc: `'q' is a cstr const, a pointer that does
    not change` in both since #742, kc writing the const.
  - `volatile` of a struct, and `const volatile` of what is no pointer,
    are read by kc as kelvinc reads them, and tried by no test.
- Found while #727 was made, not changed:
  - A struct written before an `#inline C` that holds one of its types
    is C's error in both; a function written before it that takes a
    struct written after it, which holds its type, is kelvinc's C's
    error, and kc's build.
  - `while (i == 0) (i) += 1` is kelvinc's `assignment is a statement
    in Kelvin, not a value`, and kc's `expected '{': the body of
    'while' is a block`.
- The user's order after #723, go on with them all, each pushed when
  its battery is clean:
  - the two differences found while #717 was made (#724);
  - `(T?){}` and `x:T? = {}`, none in both compilers, as an Optional
    declared with no value, the user's answer (#725);
  - `q[i]` of a `q:[T](N)^`, read by kc as kelvinc reads it, the user's
    answer, where kc said its own error of #362 (#726);
  - the 30 programs kc does not build, in batches, `#inline C` passed
    through to C among them:
    - `#inline C` (#727): inline_c, inline_c_fn, inline_c_hash,
      no_trigraphs, stmt_macros;
    - lines that go on and five forms beside them (#728):
      semicolons_edge, semicolons_more, pointer_step, methods_edge,
      order_free, tag_names_edge;
    - C's types and values (#729): casts_edge, casts_edge2,
      casts_edge3, cstr, text_numbers, text_numbers_more,
      function_types, nowhere, is_null, addr, properties_c;
    - the last eight (#730): io_process, io_kill, io_signal,
      coalesce_text, anonymous_edge, array_types, anonymous_values,
      local_storage; with them all 30 are built, the order done.
- Self-hosting's mid goal, no C emission, has no number yet.

## Provisional rows

- P808 and P809, the details of #803 and #804, until reviewed; the
  reviews confirmed every row to P807, and a review's own detail row is
  confirmed by that review (#675).

## Open design

- Closures and protocols: neither is in 0.4.0, and protocols come first
  when one is taken up.
- `long double` and `f128` have no Kelvin spelling yet.
- Safe primes of `<Prime>`, a prime p with (p - 1) / 2 prime, as
  OpenSSL's `BN_generate_prime_ex` makes with `safe`: not now, as the
  user answered for #672.
