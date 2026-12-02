// An operator of a struct beside a value only C sees, a fixed array's
// count, has a type though the operators that C may choose give more
// than one (#832): a count is no struct of Kelvin's, so those that take
// one there are left out. A BigInt times a count was no type with
// <BigNum>, whose CBR's operators stand beside BigInt's, and an f128
// over one none once cf128's stood beside f128's
#import <BigNum>
let main():i32 {
    let xs = [10, 20, 30]
    let b = 5n
    let t = f128(60)
    let r = 1n.over(3n)
    println(b * xs.count, " ", xs.count * b, " ", (b * xs.count).typename, " ", b + xs.count)
    println(t / xs.count, " ", xs.count * t, " ", (t / xs.count).typename)
    println(r * xs.count, " ", (r * xs.count).typename)
    let q = t / xs.count
    let m = b * xs.count
    println(q, " ", m)
    return 0
}
// out: 15n 15n BigInt 8n
// out: 20.0 180.0 f128
// out: (1n/1n) BigRat
// out: 20.0 15n
