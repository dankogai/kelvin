// a bool beside a number in a choice where an f128 goes, c ? true : q,
// C's choice of an int and a double, f128 of it, as h(true) is, where
// both refused it (#900)
let h(x:f128):f128 { return x * 2 }
let main():int32 {
    let c = true
    let q = 1.5
    let n = 3
    println(h(c ? true : q), " ", h(c ? q : true), " ", h(!c ? true : q), " ", h(c ? false : n))
    let w:f128 = c ? true : q
    var v:f128 = 0
    v = !c ? true : q
    println(w, " ", v, " ", h(true))
    return 0
}
// out: 2.0 3.0 3.0 0.0
// out: 1.0 1.5 2.0
