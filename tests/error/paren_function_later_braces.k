// (Late){1.0} of a function written after main reads as one written
// before, a value in parentheses, in both, where kc said 'Late' names no
// type and kelvinc's C refused it (#899)
let main():int32 {
    println((Late){1.0})
    return 0
}
let Late(x:float64):float64 { return x }
// error: expected ')', found '{'
