// a member read through a pointer to an enum with values names the
// pointer by Kelvin's names, fig^, in kelvinc too, where it said
// struct fig^ (#879)
enum fig { circle: f64; square: f64 }

let main():int32 {
    var f = fig.circle(1.0)
    let r := &f
    println(r.nosuch)
    return 0
}
// error: '.nosuch' of fig^, a pointer: its member is 'r^.nosuch'
