// true where a struct member of a struct goes, b.p = true: a bool, in
// both, by the member's name, where kelvinc said a number and kc gave
// C's error (#892)
struct pt { x:float64 }
struct box { p:pt; n:int32 }
let main():int32 {
    var b:box = {{1.0}, 2}
    b.p = true
    println(b.n)
    return 0
}
// error: '.p' is a pt, and this is a bool
