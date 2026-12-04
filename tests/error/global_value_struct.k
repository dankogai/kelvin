// a number where a global struct goes: kelvinc's sentence in kc too,
// where kc's C failed (#884)
struct P { x:float64 }
var gp:P = 1.0
let main():int32 {
    println(gp.x)
    return 0
}
// error: 'gp' is a P, and this is a number
