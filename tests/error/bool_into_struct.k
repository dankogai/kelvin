// true where a struct goes is a bool, in both, where kelvinc said a
// number and kc gave C's error (#879)
struct pt { x:f64 }

let main():int32 {
    var b:pt = {1.0}
    b = true
    return 0
}
// error: 'b' is a pt, and this is a bool
