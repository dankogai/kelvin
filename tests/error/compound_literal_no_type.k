// (Nope){...} of a name that is no type, where no C header is imported:
// at the name, in both compilers, where kelvinc's C and kc said other
// things (#887)
let main():int32 {
    let q = (Nope){1.0, 2.0}
    println(q)
    return 0
}
// error: 'Nope' names no type
