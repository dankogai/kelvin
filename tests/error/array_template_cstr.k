// an Array's .cstr in a template, where print shows the Array itself:
// kc's sentence in both, where kelvinc's C was C's error (#858, #860)
let main():int32 {
    var xs = Array<int64>()
    xs.append(1)
    println($`xs: ${xs.cstr}`)
    return 0
}
// error: an Array has no member 'cstr': see its properties and methods in documents/arrays.md
