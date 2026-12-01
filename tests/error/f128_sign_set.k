// error: 'sign' is a let attribute, computed and never set: a var attribute has a setter, 'var T.sign:R { get { ... } set(v) { ... } }'
let main():i32 {
    var x:f128 = 1.5
    x.sign = -1
    println(x)
    return 0
}
