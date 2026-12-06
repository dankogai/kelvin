// (shape.nosuch){1.0} of a local named as a type: the local's member
// sentence at the member, as kelvinc reads it first, in kc too, where kc
// said expected ';' at the '{' (#901)
struct shape { k:int32 }
let main():int32 {
    var shape = 1
    let v = (shape.nosuch){1.0}
    println(shape)
    return 0
}
// error: i64 has no member 'nosuch'
