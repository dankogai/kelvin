// a choice of bools where a struct goes: bool, as kc says it, where
// kelvinc said a number (#893)
struct pt { x:float64 }
let main():int32 {
    let c = true
    let q:pt = c ? true : false
    println(q.x)
    return 0
}
// error: 'q' is a pt, and this is bool
