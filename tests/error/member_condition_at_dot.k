// a member where a bool goes, b.p of a struct: the error at its '.', in
// kc as in kelvinc, where kc said it at the member's name (#895)
struct pt { x:f64 }
struct box { p:pt }
let main():int32 {
    var b:box
    if b.p {
        println("p")
    }
    return 0
}
// error: a condition must be a bool, not pt
