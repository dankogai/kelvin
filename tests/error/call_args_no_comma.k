// P{x:1.0} as an argument, a struct's value written with a field's name
// and a colon, which is not Kelvin's: kelvinc's sentence at the '{' in
// kc, where kc read the braces as another argument (#891)
struct P { x:f64 }
let P.m():f64 { return .x }
let main():int32 {
    println(P{x:1.0}.m())
    return 0
}
// error: expected ')', found '{'
