// a struct, a union and an enum's with values where a condition goes are
// named by Kelvin's names, box, not struct box, in both compilers (#879)
struct box { v:f64 }

let main():int32 {
    let b:box = {1.0}
    if b { println(1) }
    return 0
}
// error: a condition must be a bool, not box
