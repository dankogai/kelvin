// where an f128 goes, a choice of numbers C reckons in one type, c ? 1.0
// : q of an f64 q and c ? 1 : n of an i64, is converted as q is, and a
// character is a u8, 97.0, as an f64's; and c ? true : false where an
// i64? goes is some of it: built by both compilers (#897), where they
// refused the choices, kelvinc the character, and kelvinc's C the i64?
let twice(x:f128):f128 { return x * 2.0 }
let gx:f128 = 'a'
let main():int32 {
    let c = false
    let q = 2.5
    let n:int64 = 7
    println(twice(c ? 1.0 : q), " ", twice(c ? q : 1.0), " ", twice(c ? 1 : n))
    let w:f128 = c ? 1.5 : n
    let lx:f128 = 'b'
    println(w, " ", lx, " ", gx, " ", twice('c'))
    let o:int64? = c ? true : false
    let p:int64? = !c ? true : false
    println(o, " ", p)
    return 0
}
// out: 5.0 2.0 14.0
// out: 7.0 98.0 97.0 198.0
// out: some(0) some(1)
