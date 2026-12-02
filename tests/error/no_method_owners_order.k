// error: i64 has no method 'floor': it is a method of 'Mine', 'f64', 'f32', 'f128'
// the types that have the method, in the order kc reads them in (#849), the user's answer, the prelude's: the
// program's own, then math's f64 and f32, then the f128 the program names, where kelvinc put the f128 first and
// the program's own last
struct Mine { v:f64 }

extend Mine {
    let floor():f64 { return self.v }
}

let main():i32 {
    let x:f128 = 1.5
    let i = 3
    println(x, i.floor())
    return 0
}
