// q(1), a struct defined in a function, its name called: the sentence
// of a top-level one's, where C's error came; an enum's so (#886)
let main():int32 {
    struct q { x:f64 }
    let v:q = q(1)
    println(v.x)
    return 0
}
// error: 'q' is a struct, not a function: write a value of it in braces, '{...}'
