// b.toBase64(url, url): each word checked, in kc as in kelvinc, with what
// each does, where kc built it (#895)
let main():int32 {
    let b = Bytes("ab")
    println(b.toBase64(url, url))
    return 0
}
// error: '.toBase64' takes the words url and nopad, in either order, or nothing: url for the URL-safe alphabet, nopad for no '=' at the end
