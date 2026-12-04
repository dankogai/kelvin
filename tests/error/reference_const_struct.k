// a reference assigned with '=' names its pointer by Kelvin's names,
// const P^ of a let's &p, not const struct P^ nor struct const P^ (#879)
struct P { x:f64 }

let main():int32 {
    let p:P = {1.0}
    let pp = &p
    return 0
}
// error: 'pp' is a reference (const P^): assign it with ':=', not '='
