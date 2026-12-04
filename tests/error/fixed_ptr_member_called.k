// a member a pointer to a fixed array has not, called: kelvinc's
// sentence in kc too, where kc said this method is not known (#884)
let main():int32 {
    var a:[float64](1) = [1.0]
    let r := &a
    r.nosuch()
    return 0
}
// error: [f64](1)^ has no member 'nosuch'
