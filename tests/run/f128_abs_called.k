// x.abs() of an f128 is x.abs, as an f64's d.abs() is its method (#848), the user's answer, in both compilers:
// of a variable, of arithmetic, of a call's result and of an element; the other attributes called are their
// sentence, x.sign() as a BigInt's b.abs()
let twice(v:f128):f128 { return v * 2 }

let main():i32 {
    let x:f128 = -1.5
    println(x.abs(), " ", x.abs)
    println((x * 2).abs(), " ", twice(x).abs(), " ", f128(-7).abs())
    let a:[f128] = [-1, 2.5]
    println(a[0].abs() + a[1].abs())
    let d = -1.5
    println(d.abs() == x.abs().f64)
    return 0
}
// out: 1.5 1.5
// out: 3.0 3.0 7.0
// out: 3.5
// out: true
