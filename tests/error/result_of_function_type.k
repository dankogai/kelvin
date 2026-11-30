// a Result of a function type has no spelling yet (#799), as kelvinc
// says it of the type: kc built this
let main():int32 {
    var r:Result<(), int64> = err(1)
    return 0
}
// error: a Result of a function type has no spelling yet
