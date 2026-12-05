// let g.5(...) at the top level: '.5' is one number to kelvinc's lexer,
// which kc names so too, where it said '.' (#899)
let g.5(x:float64):float64 { return x }
let main():int32 {
    return 0
}
// error: expected ':', found '.5'
