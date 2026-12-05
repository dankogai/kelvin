// var g, h in a function, no type and no value: kc's sentence at the
// name in both, where kelvinc said expected ':' at the ',' (#899)
let main():int32 {
    var g, h
    return 0
}
// error: a variable without a type has a value to infer it from: write name:T
