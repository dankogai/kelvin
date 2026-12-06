// let v = (Late){1.0} of a function written after main: kelvinc's
// reference sentence at the '=' in kc, as of let v = Late, where kc said
// expected ';' or a new line before '{' (#902)
let main():int32 {
    let v = (Late){1.0}
    return 0
}
let Late(x:float64):float64 { return x }
// error: 'v' is a reference ((f64):f64): assign it with ':=', not '='
