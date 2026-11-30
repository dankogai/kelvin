// typeof(k) is a type's word, and no expression (#799), as kelvinc
// says it: kc read a call of it, 'z' needs a type
let main():int32 {
    var k:int64 = 1
    var z = typeof(k)
    return 0
}
// error: expected an expression, found 'typeof'
