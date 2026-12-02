/* parser.c - recursive descent over C's grammar with Kelvin's changes:

   - declarations put the type after the name: `var x: int`, `fn f() -> int`
   - types are postfix: `int^` is a pointer to int
   - dereference is postfix: `p^`, so `p->m` is written `p^.m`
   - XOR is binary `~` (and `~=`); `^` only means "pointer"

   Operator precedence is otherwise exactly C's. */
#include "kelvin.h"

#include <ctype.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static Token *toks;
static int cur;
static bool pragma_statement; /* parsing `_Pragma("...");` as a statement */
static bool in_slice;         /* parsing a slice's bounds, xs[lo..<hi], which it checks itself (#68, #373) */
/* In a ternary's middle operand and a case label, `: name` is the
   separator, not a type annotation `expr:T` with a typedef name. */
static bool ident_annotation_ok = true;
/* parsing the condition of if or while, which a `{` ends: there `(x) {`
   is a parenthesized condition, not a compound literal (#23) */
static bool brace_ends_condition;

static int skip_nested(int i);
static int binary_prec(Token *t);

static bool brace_is_compound(int i);
static bool line_break(Token *a, Token *b);
static bool newline_before(void);
static char *kelvin_type(Type *t);
static char *source_text(int i, int end);
static bool stmt_is_body; /* the next statement is the body of if/while/for/do or a label */

/* Names declared so far, innermost scope last. kelvinc tracks them only
   to tell `x = 42` (declare x) from an assignment to an existing x. Names
   from C headers are not known. */
static List scope_names;
static List scope_marks;

/* Method names: the prelude's plus every `type.name(...)` defined at the
   top level, collected before parsing so a call may precede the
   definition. `x.name(...)` with any other name is a field call. */
static List method_names;
/* struct, union and enum declarations so far, to resolve method receivers */
static List records;
/* functions and methods declared so far, for the types of their results */
static List functions;

static bool is_method_name(const char *name) {
    for (int i = 0; i < method_names.len; i++)
        if (!strcmp(method_names.data[i], name))
            return true;
    return false;
}

static List scope_types; /* Type * (or NULL) for each name in scope_names */
/* for each name: 0 for a var, else what kind of let (#27) */
enum { LET_NONE, LET_VALUE, LET_PARAM, LET_RANGE, LET_EACH, LET_LENT }; /* LET_LENT: an operator's owner operand, its caller's (#501) */
static List scope_lets;
static List scope_moved; /* per binding: moved out, so dead until assigned anew (#54) */
/* the expression being parsed (#500): how deep, and per owner an argument
   moved out in it, its E_IDENT, which the whole expression names only once */
static int expr_depth;
static List moves_pending;
static List mixed_choices; /* c ? s : make() of an owner, not yet returned, and its place's name, in turn (#203) */

static void open_scope(void) { list_push(&scope_marks, (void *)(intptr_t)scope_names.len); }

/* the types defined inside a function (#391), Decl *, the block's alone,
   with the depth of scope_marks each was defined at; and the enumerators
   of an enum so defined, Var *, with the index of each one's binding */
static List local_types, local_type_depths, local_enums, local_enum_at;
static List ended_types; /* Decl *: those whose block has ended, of the top-level declaration being read */

static void close_scope(void) {
    scope_names.len = scope_types.len = scope_lets.len = scope_moved.len =
        (int)(intptr_t)scope_marks.data[--scope_marks.len];
    while (local_types.len && (int)(intptr_t)local_type_depths.data[local_types.len - 1] > scope_marks.len) {
        list_push(&ended_types, local_types.data[local_types.len - 1]);
        local_types.len = --local_type_depths.len;
    }
    while (local_enums.len && (int)(intptr_t)local_enum_at.data[local_enums.len - 1] >= scope_names.len)
        local_enums.len = --local_enum_at.len;
}

static bool is_first_use_global(const char *name);
static Decl *function_named(const char *name);
static const char *lent_words(bool what);
static bool declaring_fn; /* a function's name is being declared: its prototype's, an overload's, is one (#505) */

static int case_floor = -1; /* where the names of the case being read begin, of a switch's block (#628) */
static int block_depth, case_depth = -1;

static void declare_binding(const char *name, Type *type, int let) {
    int here = scope_marks.len ? (int)(intptr_t)scope_marks.data[scope_marks.len - 1] : 0;
    if (case_floor > here && case_depth == block_depth) /* each case is a block of its own in C (#63) */
        here = case_floor;
    bool wide = false;
    for (const char *q = name; *q; q++)
        wide = wide || (unsigned char)*q >= 0x80;
    for (int i = scope_names.len - 1; (wide || scope_marks.len) && !(declaring_fn && function_named(name)) && i >= here; i--)
        if (!strcmp(scope_names.data[i], name)) {
            /* a name declared twice in a block, which C would say in the
               name it gives it, past ASCII (#385), and in its words of any
               (#628) */
            Pos pos = toks[cur > 0 ? cur - 1 : 0].pos;
            for (int k = cur; k >= 0 && k > cur - 64; k--)
                if (toks[k].text && !strcmp(toks[k].text, name)) {
                    pos = toks[k].pos;
                    break;
                }
            error_at(pos, "'%s' is declared already in this block", name);
        }
    if (scope_marks.len && is_first_use_global(name)) {
        Pos pos = toks[cur > 0 ? cur - 1 : 0].pos;
        error_at(pos, "'%s' is a global given its value at its first use (#493), which a local of the name would hide "
                      "in C: name this one otherwise",
                 name);
    }
    list_push(&scope_names, (void *)name);
    list_push(&scope_types, type);
    list_push(&scope_lets, (void *)(intptr_t)let);
    list_push(&scope_moved, (void *)0);
}

static void declare_typed(const char *name, Type *type) { declare_binding(name, type, LET_NONE); }

/* the globals given their values at first use (#493), by name, which a
   local may not hide: C reads each by its accessor, under its own name */
static List first_use_globals;
static bool lazy_next; /* extern lazy var x:T, in a module's header (#493) */

static bool is_first_use_global(const char *name) {
    for (int i = 0; i < first_use_globals.len; i++)
        if (!strcmp(first_use_globals.data[i], name))
            return true;
    return false;
}

/* What kind of let `name` is here (#27), or LET_NONE */
static int let_kind(const char *name) {
    for (int i = scope_names.len - 1; i >= 0; i--)
        if (!strcmp(scope_names.data[i], name))
            return (int)(intptr_t)scope_lets.data[i];
    return LET_NONE;
}

static void declare_name(const char *name) { declare_typed(name, NULL); }

/* the declared type of a name in scope, or NULL if unknown */
static Type *lookup_type(const char *name) {
    for (int i = scope_names.len - 1; i >= 0; i--)
        if (!strcmp(scope_names.data[i], name))
            return scope_types.data[i];
    return NULL;
}

/* the struct, union or enum tag `name` declared so far, if any: its bare
   name is a type, as in C++ (#29) */
static Decl *record_named(const char *name) {
    for (int i = records.len - 1; i >= 0; i--) {
        Decl *r = records.data[i];
        if (r->name && !strcmp(r->name, name))
            return r;
    }
    return NULL;
}

static char *tag_type_name(Decl *r) {
    return strfmt("%s %s", r->kind == D_STRUCT ? "struct" : r->kind == D_UNION ? "union" : "enum", r->name);
}

/* Is `name` declared here as a variable, a parameter or a function? */
static bool in_scope(const char *name) {
    for (int i = scope_names.len - 1; i >= 0; i--)
        if (!strcmp(scope_names.data[i], name))
            return true;
    return false;
}

/* where the innermost binding of `name` sits in scope_names, or -1 */
static int binding_index(const char *name) {
    for (int i = scope_names.len - 1; i >= 0; i--)
        if (!strcmp(scope_names.data[i], name))
            return i;
    return -1;
}

static bool is_kw(Token *t, const char *kw);
static bool is_converter(Token *t);
static bool is_maker(Token *t);
static int skip_group(int i);

/* Is the token a member's name after `.`: a name, or cstr, a converter's
   name, case or union, which are keywords? */
static bool member_name_token(Token *t) {
    return t->kind == TK_IDENT || is_kw(t, "cstr") || is_converter(t) || is_kw(t, "case") || is_kw(t, "union");
}

/* Is `.x` at token i self.x (#139): a member's name after the `.`, in a
   body that has self? */
static int implicit_self_at = -1; /* the token of the `.` that an implicit self begins (#139) */
static bool self_member_ahead(int i) {
    return toks[i].kind == TK_PUNCT && !strcmp(toks[i].text, ".") && member_name_token(&toks[i + 1]) &&
           binding_index("self") >= 0;
}

/* Is the item of an initializer at token i a designator, `.x = v` or
   `[2] = v`, the chain followed by `=`? In a function, `.x` that is not
   one is self.x, or an error where there is no self (#139) */
static bool designator_ahead(int i) {
    int j = i;
    for (;;) {
        if (toks[j].kind == TK_PUNCT && !strcmp(toks[j].text, ".") && member_name_token(&toks[j + 1]))
            j += 2;
        else if (toks[j].kind == TK_PUNCT && !strcmp(toks[j].text, "["))
            j = skip_group(j);
        else
            break;
    }
    return j > i && toks[j].kind == TK_PUNCT && !strcmp(toks[j].text, "=");
}

static bool at_statement_level(void);

/* Does the new line at token i start a statement, .x being self.x (#139,
   #142)? A .member on a new line goes on with the expression before it
   (#35), but where there is self, a line that starts with .x is self's: a
   chain over several lines goes inside parentheses there */
static bool self_statement_at(int i) {
    return i > 0 && i != implicit_self_at && self_member_ahead(i) && line_break(&toks[i - 1], &toks[i]) &&
           at_statement_level();
}

/* Is name declared in the innermost scope? */
static bool bound_here(const char *name) {
    return scope_marks.len && binding_index(name) >= (int)(intptr_t)scope_marks.data[scope_marks.len - 1];
}

/* the function or method being parsed, and where its parameters sit in
   scope_names */
static Decl *parsing_fn;
bool lib_mode;
bool runtime_mode;
bool prelude_mode; /* kelvinc --prelude: a module of the prelude, which libkelvin holds (#504) */

/* Is the token from a module's header, M.kh (#146), where a prototype is
   the library's own function? */
static bool in_kh(Pos p) {
    size_t n = p.file ? strlen(p.file) : 0;
    return n > 3 && !strcmp(p.file + n - 3, ".kh");
}
static List modules_imported; /* char *: the modules brought in so far, IO, OS, JSON (#143) */

static bool module_imported(const char *name) {
    for (int i = 0; i < modules_imported.len; i++)
        if (!strcmp(modules_imported.data[i], name))
            return true;
    return false;
}

/* IO (#144) and OS (#145) are modules: a program imports them; SYS, the
   program itself, is the prelude's (#302) */
static void require_module(const char *name, Pos pos) {
    if (module_imported(name))
        return;
    error_at(pos, "%s is a module: write '#import <%s>' at the top of the file", name, name);
}

bool uses_sys; /* a SYS.name read: main gives kv_sys_init its arguments (#302) */
static bool infer_anon_result; /* .map { ... } (#80): the result is the body's, where kelvinc sees it */
/* Iterator(state) { ... } (#325): the function's $0, or first parameter, is
   the state itself, by its address; with no T written, its result is the
   T? its first `return v` gives, and the `return none` before it wait */
static bool anon_ref_first, anon_iter_infer;
static List iter_nones;
static const char *bool_anon_result; /* .filter { ... } (#239): what returns a bool, for its message */
static Decl *filter_fn;               /* the function of a .filter being parsed, so named in a message (#239) */
static int lend_anon_from = -1;       /* .sort { ... } (#242), .map { ... } (#244): its owner parameters from this one on are lent, not moved in */
static const char *filter_name;       /* and the method's name, '.filter' or '.filterWithKey' (#241) */
static bool bare_tags; /* kelvin_type spells a struct bare, as point (#59) */
static int params_start, params_end;
/* the first token of that function's body and its closing `}`, where
   one expression is what the body returns (#35) */
static int body_first = -1, body_end = -1;
/* how many scopes are open in that body's own top block, not one inside
   it, which an inner block that declares nothing shares a mark with */
static int body_scopes = -1;

/* main keeps C's rule that its end returns 0 (#35) */
static bool is_main(Decl *d) { return !d->anon && !d->recv && !strcmp(d->name, "main"); }

/* Is the statement from token first, ending before token end (a `;` or
   what follows it), the one expression that the body being parsed
   returns, as in `{ x * x }` (#35)? */
static bool returned_statement(int first, int end) {
    if (!parsing_fn || !parsing_fn->ret || is_main(parsing_fn) || first != body_first)
        return false;
    return (toks[end].kind == TK_PUNCT && !strcmp(toks[end].text, ";") ? end + 1 : end) == body_end;
}

/* Anonymous functions (#32): those finished, which go before the
   top-level declaration around them; where the innermost one's bindings
   start in scope_names (-1 outside one); how its parameters were given;
   and the token just past a trailing `{ }`, which ends a statement */
static List anon_fns;
static List anon_written; /* the anonymous functions written, { ... }, each a Decl: for #625 */
/* expression statements that give an owner and drop it (O4): decided
   when the function's body ends, since its one expression is returned
   (#81); a Bytes, a String, an Array, a Dictionary or a Set is freed at
   once, a struct that owns is an error */
static List pending_drops;
static void finish_drops(int from);
/* the structs with no tag (#59), Decl *, one per spelling, in order of first use */
static List anon_records;
static List anon_words; /* Decl *: the top-level enums with values that have no tag, whose cases are words (#120) */
static bool self_scope;    /* Self names the receiver's type (#140): in extend T { } and in a member of T */
static Token *self_tok;    /* that T, or NULL */
static Type *self_spelled; /* or its spelling, a type with no tag */
static bool in_extend;     /* inside extend T { } (#130): its members name no receiver */
static Token *ext_tok;     /* that T */
static Type *ext_spelled;  /* or its spelling, extend enum{...} { } */
static List type_attrs;    /* char *: the C names of the type attributes, point__count (#133) */
static void add_top_decl(Program *prog, Decl *d);
static void reject_attribute_member(Type *recv, Token *name);
static void flatten_commas(Expr *e, List *out);
static Decl *choose_subscript(const char *name, List *args, Pos pos, const char *type);
static Var *case_named(Decl *r, const char *name, int *k);
static Expr *case_maker(Token *t, Token *cn, Decl *r, Var *c);

/* the case `name` of a top-level anonymous enum with values (#120), if any */
static Var *anon_word(const char *name, Decl **r, int *k) {
    for (int i = 0; i < anon_words.len; i++) {
        Var *c = case_named(anon_words.data[i], name, k);
        if (c) {
            *r = anon_words.data[i];
            return c;
        }
    }
    return NULL;
}
static List anon_names;     /* their C names, _kv_main_fn and so on (#38) */
static const char *top_name; /* the top-level declaration being parsed */
static int anon_start = -1;
/* the temporaries of the expression being parsed (#187): owners that an
   expression gives, held in hidden locals until the postfix chain, or the
   comparison, they are used in is done; NULL where none can be held */
static List *chain_temps;
static int temp_serial;
static Decl *nested_outer; /* the function a function being parsed is defined inside (#180) */
static List proto_copies;  /* the prototype copies of hoisted functions and their originals, in pairs (#180) */
static List lazy_records;  /* the structs of lazy Sequences (#323), written before the function that makes them */
static int lazy_serial;
enum { ANON_BARE, ANON_WRITTEN, ANON_CONTEXT };
static int anon_kind;
/* the anonymous functions written {}, of no parameters, no result and
   an empty body (#743): where a value goes, ok({}), they are a list that
   is no value, as {1, 2} is */
static List empty_braces;
static bool is_empty_braces(Expr *v) {
    for (int i = 0; i < empty_braces.len; i++)
        if (empty_braces.data[i] == v)
            return true;
    return false;
}
static int trailing_end = -1;
/* for $'s hints: the `{` of a body that follows a call in a condition,
   the `{` of a block on the line after a call (#35), how deep in
   initializer lists the parser is, and whether it is reading an
   anonymous function's written parameters */
static int body_after_call = -1;
static int block_after_call = -1;
static int init_depth;
static bool in_signature;
/* for $'s hint in a function whose parameter kelvinc could not see */
static const char *pending_note, *anon_note;
/* the token where a `{` may start an anonymous function, and the type
   it takes there (NULL: none in sight) */
static int fn_at = -1;
static Type *fn_type;

/* the parameter of the function being parsed that `name` names here,
   unless a local name hides it */
static Var *param_named(const char *name) {
    int i = binding_index(name);
    if (!parsing_fn || i < params_start || i >= params_end)
        return NULL;
    for (int k = 0; k < parsing_fn->params.len; k++) {
        Var *p = parsing_fn->params.data[k];
        if (!strcmp(p->name, name))
            return p;
    }
    return NULL;
}

static Decl *function_named(const char *name);

static bool is_p(Token *t, const char *s);
static Decl *parse_record(Pos pos, DeclKind kind);

/* the struct whose body is being read, whose nested types its members
   name bare (#389), or NULL */
static Decl *record_body;
/* the struct or union a nested definition is read in (#389), which names it */
static Decl *nest_outer;
/* the record parse_record reads next is defined inside a function (#391) */
static bool record_local;
static List hidden_names; /* char *: the C names given so (#391), each once */

/* the C name of a type or an enumerator defined inside a function (#391):
   _kv_main_point, then _kv_main_point1, 2, ... */
static char *hidden_name(const char *name) {
    for (int k = 0;; k++) {
        char *c = k ? strfmt("_kv_%s_%s%d", top_name ? top_name : "local", name, k)
                    : strfmt("_kv_%s_%s", top_name ? top_name : "local", name);
        bool used = false;
        for (int i = 0; !used && i < hidden_names.len; i++)
            used = !strcmp(hidden_names.data[i], c);
        if (!used) {
            list_push(&hidden_names, c);
            return c;
        }
    }
}

/* the struct, union or enum nested in r as `name` (#389), r.name, or NULL */
static Decl *nested_record(Decl *r, const char *name) {
    if (!r || !r->name)
        return NULL;
    Decl *n = record_named(strfmt("%s__%s", r->name, name));
    return n && n->outer == r ? n : NULL;
}

/* a struct, union or enum nested in another (#389) whose own name is
   `name`, the first defined, or NULL */
static Decl *nested_anywhere(const char *name) {
    for (int i = 0; i < records.len; i++) {
        Decl *r = records.data[i];
        if (r->outer && !strcmp(strrchr(r->kelvin_name, '.') + 1, name))
            return r;
    }
    return NULL;
}

/* the struct, union or enum that a name written in the source names: one
   nested (#389) in the record whose body, member or extend this is, or in
   one around it, as Swift's, before one declared at the top level */
static Decl *record_spelled(const char *name) {
    for (Decl *s = record_body; s; s = s->outer) {
        Decl *n = nested_record(s, name);
        if (n)
            return n;
    }
    for (int i = local_types.len - 1; i >= 0; i--) { /* one defined in a block around it (#391) */
        Decl *r = local_types.data[i];
        if (!strcmp(r->kelvin_name, name))
            return r;
    }
    Decl *in = self_scope && self_tok && self_tok->kind == TK_IDENT ? record_named(self_tok->text) : NULL;
    for (Decl *s = record_body ? NULL : in; s; s = s->outer) {
        Decl *n = nested_record(s, name);
        if (n)
            return n;
    }
    return record_named(name);
}

/* the record a path of names from token i names, point.kind (#389), and
   the token after it in *end */
static Decl *record_path(int i, int *end) {
    Decl *r = toks[i].kind == TK_IDENT ? record_spelled(toks[i].text) : NULL;
    int k = i + 1;
    while (r && is_p(&toks[k], ".") && toks[k + 1].kind == TK_IDENT) {
        Decl *n = nested_record(r, toks[k + 1].text);
        if (!n)
            break;
        r = n;
        k += 2;
    }
    if (end)
        *end = k;
    return r;
}

/* Is the token a tag's bare name (#29) where an expression could stand
   too, as in sizeof(point) or (point^)p? Only for a tag defined in Kelvin:
   C headers often give a C struct's name to a function or variable too
   (stat, timezone), which kelvinc cannot see, so there the C compiler
   decides. A Kelvin variable of that name wins, and so does a Kelvin
   function, except in sizeof, where a function's size is never meant. */
static bool tag_name_ahead(Token *t, bool in_sizeof) {
    Decl *r = t->kind == TK_IDENT ? record_spelled(t->text) : NULL;
    if (!r || !r->has_body)
        return false;
    if (!in_scope(t->text))
        return true;
    return in_sizeof && function_named(t->text);
}

/* the function `name` names here, unless a local name hides it */
static Decl *function_named(const char *name) {
    if (!strncmp(name, KV_NS, strlen(KV_NS))) { /* Kelvin.f (#600): the prelude's, which no local's name hides */
        for (int j = 0; j < functions.len; j++) {
            Decl *d = functions.data[j];
            if (!d->recv && !d->nested_in && !d->op && d->prelude && !strcmp(d->name, name + strlen(KV_NS)))
                return d;
        }
        return NULL;
    }
    int global_end = scope_marks.len ? (int)(intptr_t)scope_marks.data[0] : scope_names.len;
    for (int i = scope_names.len - 1; i >= 0; i--) {
        if (strcmp(scope_names.data[i], name))
            continue;
        if (i >= global_end) { /* a local: a function defined in the block (#180), or a variable */
            for (int j = functions.len - 1; j >= 0; j--) {
                Decl *d = functions.data[j];
                if (d->nested_in && !d->recv && d->bind_index == i && !strcmp(d->name, name))
                    return d;
            }
            return NULL;
        }
        for (int j = 0; j < functions.len; j++) {
            Decl *d = functions.data[j];
            if (!d->recv && !d->nested_in && !strcmp(d->name, name))
                return d;
        }
        return NULL;
    }
    return NULL;
}

/* Is name bound in a block, not at the top level? (#180) */
static bool bound_in_block(const char *name) {
    int global_end = scope_marks.len ? (int)(intptr_t)scope_marks.data[0] : scope_names.len;
    for (int i = scope_names.len - 1; i >= 0; i--)
        if (!strcmp(scope_names.data[i], name))
            return i >= global_end;
    return false;
}

static Token *peek(void) { return &toks[cur]; }
static Token *peek_at(int k) {
    int i = cur;
    while (k-- > 0 && toks[i].kind != TK_EOF)
        i++;
    return &toks[i];
}

static Token *peek2(void) { return peek_at(1); }

static Token *advance(void) {
    Token *t = &toks[cur];
    if (t->kind != TK_EOF)
        cur++;
    return t;
}

static bool is_p(Token *t, const char *s) { return t->kind == TK_PUNCT && !strcmp(t->text, s); }
static bool is_kw(Token *t, const char *s) { return t->kind == TK_KEYWORD && !strcmp(t->text, s); }

static bool accept_p(const char *s) {
    if (!is_p(peek(), s))
        return false;
    cur++;
    return true;
}

static bool accept_kw(const char *s) {
    if (!is_kw(peek(), s))
        return false;
    cur++;
    return true;
}

static const char *desc(Token *t) {
    if (t->kind == TK_TPL_HEAD || t->tpl)
        return "a template literal";
    if (t->kind == TK_TPL_MIDDLE || t->kind == TK_TPL_TAIL)
        return "'}', the end of ${...}";
    if (t->kind == TK_FILE_END)
        return strfmt("the end of %s", t->text);
    return t->kind == TK_EOF ? "end of file" : strfmt("'%s'", t->text);
}

static Token *expect_p(const char *s) {
    if (!is_p(peek(), s))
        error_at(peek()->pos, "expected '%s', found %s", s, desc(peek()));
    return advance();
}

static char *expect_ident(const char *what) {
    if (peek()->kind != TK_IDENT)
        error_at(peek()->pos, "expected %s, found %s", what, desc(peek()));
    return advance()->text;
}

/* ---------- types ---------- */

/* Kelvin's numeric types always say their size. C's own names for them
   are rejected with a suggestion. */
static const char *base_words[] = {"i8",  "i16",  "i32", "i64",  "i128",     "u8",   "u16",    "u32",
                                   "u64", "u128", "f32", "f64", "clongdouble", "bool", "any", "cstr", "Bytes", "String", "Array", "Dictionary", "Set", "Optional", "Result", "IO", "Task", "Iterator", "Range", NULL};

static const struct { const char *c, *kelvin; } dead_words[] = {
    {"char", "u8 (or i8)"},
    {"short", "i16 or u16"},
    {"int", "i32 or u32"},
    {"long", "i64 or u64 (or i128/u128)"},
    {"signed", "i8, i16, i32, i64 or i128"},
    {"unsigned", "u8, u16, u32, u64 or u128"},
    {"float", "f32"},
    {"double", "f64"},
    {"_Bool", "bool"},
    {"void", "any^ for C's void *; a function without a result omits ': type'"},
};

/* is n the name of a floating-point type: f32, f64, or clongdouble, C's
   long double, of the platform's size (#810) */
static bool is_float_name(const char *n) { return !strcmp(n, "f32") || !strcmp(n, "f64") || !strcmp(n, "clongdouble"); }

static bool is_base_word(Token *t) {
    for (int i = 0; base_words[i]; i++)
        if (is_kw(t, base_words[i]))
            return true;
    return false;
}

/* built-in types that can be used as converters: i32(x), f64(n), bool(v) */
static bool is_converter(Token *t) {
    return is_base_word(t) && !is_kw(t, "any") && !is_kw(t, "cstr") && !is_kw(t, "Bytes") && !is_kw(t, "String") && !is_kw(t, "Array") && !is_kw(t, "Dictionary") && !is_kw(t, "Set") && !is_kw(t, "Optional") && !is_kw(t, "Result") && !is_kw(t, "IO") && !is_kw(t, "Task") && !is_kw(t, "Iterator") && !is_kw(t, "Range");
}

/* a type whose name before `(` makes a value: a converter (Bits, #387's,
   was one more, and is no more, #532) */
static bool is_maker(Token *t) { return is_converter(t); }

/* toString(), fmt() and String wait for a true string type (#22) */
#define SHELVED_HINT "is not a method: a value's text is 'x.cstr', and String(x.cstr) a String (#22, #55)"

static bool starts_type(Token *t);
static Type *fn_alias(const char *name);

/* Does `(` begin a parenthesized type, as in sizeof(T) or (T){...}?
   `(i32(x) + 1)` does not: a type name directly followed by `(` is a
   converter call. */
static bool is_qualifier(Token *t);

static int typeof_at(int i);
static int type_suffix_end(int i);
static bool is_in(Token *t);
static bool type_is_field(int i, int dot);

static bool paren_type_ahead(bool in_sizeof) {
    if (!is_p(peek(), "("))
        return false;
    int dot = typeof_at(cur + 1);
    if (dot >= 0) /* sizeof(v.type), unless .type is a field there (#34) */
        return !type_is_field(cur + 1, dot) && is_p(&toks[type_suffix_end(dot + 2)], ")");
    if (tag_name_ahead(peek2(), in_sizeof)) {
        /* sizeof(point), (point^)p: a tag's bare name, or a path, point.kind
           (#389), then the type's end */
        int end;
        record_path(cur + 1, &end);
        Token *n = &toks[end];
        return is_p(n, ")") || is_p(n, "^") || is_p(n, "[") || is_qualifier(n);
    }
    if (!starts_type(peek2()))
        return false;
    if (is_converter(peek2()) && is_p(peek_at(2), ".") && peek_at(3)->kind == TK_IDENT)
        return false; /* (i64.max - 1), (f64.pi * 2.0): an attribute of the type, a value (#148, #545) */
    return !(is_maker(peek2()) && is_p(peek_at(2), "("));
}

/* the Kelvin replacement for a C type name, or NULL */
static const char *kelvin_for_c_word(Token *t) {
    if (is_kw(t, "long") && t[0].kind != TK_EOF && is_kw(&t[1], "double"))
        return "clongdouble"; /* (#810) */
    for (size_t i = 0; i < sizeof dead_words / sizeof dead_words[0]; i++)
        if (is_kw(t, dead_words[i].c))
            return dead_words[i].kelvin;
    return NULL;
}

static void reject_c_int_name(Token *t) {
    const char *k = kelvin_for_c_word(t);
    if (k)
        error_at(t->pos, "'%s' is not a Kelvin type; use %s", t->text, k);
}

static bool is_qualifier(Token *t);
static const char *kelvin_for_c_word(Token *t);

/* can this token start an operand (a value or a prefix operator)? */
static bool starts_operand(Token *n) {
    return n->kind == TK_IDENT || n->kind == TK_NUMBER || n->kind == TK_CHAR || n->kind == TK_STRING ||
           n->kind == TK_TPL_HEAD ||
           (n->kind == TK_PUNCT && n->text[0] == '$') ||
           is_p(n, "(") || is_p(n, "-") || is_p(n, "+") || is_p(n, "!") || is_p(n, "~") || is_p(n, "&") ||
           is_p(n, "++") || is_p(n, "--") || is_kw(n, "sizeof") || is_kw(n, "true") || is_kw(n, "false") ||
           is_kw(n, "nowhere") || is_maker(n);
}

/* the index just past the balanced (...) or [...] group starting at i */
static int skip_group(int i) {
    int depth = 0;
    for (; toks[i].kind != TK_EOF; i++) {
        if (is_p(&toks[i], "(") || is_p(&toks[i], "["))
            depth++;
        else if ((is_p(&toks[i], ")") || is_p(&toks[i], "]")) && --depth == 0)
            return i + 1;
    }
    return i;
}

/* the index just past the (...), [...] or {...} group that starts at i */
/* A receiver spelled as a type at token i, `enum{...}`, `union{...}` or
   `{...}`, followed by `.name(` (#121): the index of the `.`, or -1 */
static int spelled_receiver(int i) {
    int open = is_p(&toks[i], "{") ? i
               : (is_kw(&toks[i], "enum") || is_kw(&toks[i], "union") || is_kw(&toks[i], "struct")) && is_p(&toks[i + 1], "{")
                   ? i + 1
                   : -1;
    if (open < 0)
        return -1;
    int j = skip_nested(open);
    return is_p(&toks[j], ".") && (toks[j + 1].kind == TK_IDENT || is_kw(&toks[j + 1], "cstr")) &&
                   (is_p(&toks[j + 2], "(") || is_p(&toks[j + 2], ":") || is_p(&toks[j + 2], "="))
               ? j
               : -1; /* .name( a method; .name: or .name = an attribute (#131, #133) */
}

static int skip_nested(int i) {
    int depth = 0;
    for (; toks[i].kind != TK_EOF; i++) {
        if (is_p(&toks[i], "(") || is_p(&toks[i], "[") || is_p(&toks[i], "{"))
            depth++;
        else if ((is_p(&toks[i], ")") || is_p(&toks[i], "]") || is_p(&toks[i], "}")) && --depth == 0)
            return i + 1;
    }
    return i;
}

/* If the tokens from index i spell a type, such as `size_t[2]`,
   `const div_t^` or `struct pt^`, the index just past it; otherwise -1.
   C's own type words are accepted so they reach the "not a Kelvin type"
   hint. */
static char type_class(Type *t, Decl **record);
static bool record_has_field(Decl *r, const char *name);
static Type *param_type(Type *t);

/* If the tokens from i spell a value's type, `v.type` (#34): a name or
   $k, then .member, ^ or [...] steps, then .type, the index of the `.`
   of the last .type; otherwise -1 */
static int typeof_at(int i) {
    bool dollar = toks[i].kind == TK_PUNCT && toks[i].text[0] == '$';
    if (toks[i].kind != TK_IDENT && !dollar)
        return -1;
    int j = i + 1, dot = -1;
    if (dollar && !toks[i].text[1]) { /* $[k] */
        if (!is_p(&toks[j], "["))
            return -1;
        j = skip_group(j);
    }
    for (;;) {
        if (is_p(&toks[j], ".") && toks[j + 1].kind == TK_IDENT) {
            if (!strcmp(toks[j + 1].text, "type"))
                dot = j;
            j += 2;
        } else if (is_p(&toks[j], "^")) {
            j++;
        } else if (is_p(&toks[j], "[")) {
            j = skip_group(j);
        } else {
            return dot;
        }
    }
}

/* the index just past the ^, [...] and qualifiers after a type ending at i */
static int type_suffix_end(int i) {
    for (;;) {
        if (is_p(&toks[i], "^") || is_kw(&toks[i], "const") || is_kw(&toks[i], "volatile"))
            i++;
        else if ((is_p(&toks[i], "?") || is_p(&toks[i], "??")) &&
                 (line_break(&toks[i], &toks[i + 1]) || !starts_operand(&toks[i + 1]) || is_in(&toks[i + 1])))
            i++; /* T? is Optional<T> (#72), T?? twice; a ? b : c and x ?? y go on with an operand; `in` ends an
                    anonymous function's result type, {(a:T):U? in ...} (#114) */
        else if (is_p(&toks[i], "["))
            i = skip_group(i);
        else
            return i;
    }
}

static Type *fn_type_of(Decl *d);
static Type *base_type(const char *name, Pos pos);
static Type *cstr_type(Pos pos);
static bool is_cstr(Type *t);
static Expr *drop_cstr(Expr *v, Type *target);
static void check_typed_value(Expr *v, Type *want, const char *lead, Pos pos);
static bool literal_to_f128(Expr *v, Type *want);
static bool is_f128(Type *t);
static Type *cf128_part(Type *t);
static bool count_var(Expr *e);
static void member_value(Expr *v, Type *want, const char *lead, Pos pos);
static bool computed_decl; /* while a declaration's value is read, at computed_decl_pos (#779) */
static Pos computed_decl_pos;
static bool counts_var(Type *t);
static const Pos *value_type_at; /* where a type a value gave is checked (#780) */
static const char *literal_type(Expr *e);
static const char *number_kind(Type *t);
static const char *literal_arithmetic(Expr *e);
static const char *fn_shown(Decl *d);
static const char *article(const char *w);
static bool is_bytes(Type *t);
static bool is_string(Type *t);
static void check_bit_number(Expr *n, const char *what);
static bool int_literal_value(Expr *e, unsigned long long *mag, bool *neg);
static bool is_io(Type *t);
static bool is_io_std(Expr *e);
static bool is_task(Type *t);
static bool is_iter(Type *t);
static Type *iter_type(Pos pos, Type *value);
static Type *parse_task_type(Token *kw);
static Expr *parse_async(Token *kw);
static Expr *parse_await(Token *kw);
static Type *task_ctx; /* the Task wanted where async f(x) at task_at is, where kelvinc sees one (#312) */
static int task_at = -1;
static bool number_expr(Expr *e);
static bool int_expr(Expr *e);
static void reject_unknown_member(Expr *e, Token *name, const char *member);
static bool is_array_owner(Type *t);
static Program *program; /* the program being parsed: its Array<T> types (#57) */
static Type *parse_array_elem(void);
static void check_array_elem(Type *elem);
static Expr *array_of_list(Token *t, Type *at, bool dollar);
static Type *array_type(Token *at, Type *elem);
static Type *list_type(Expr *e, Pos pos);
static char *mangled_type(Type *t);
static const char *builtin_owner(Type *t);
static bool is_owner(Type *t);
static bool owner_place(Expr *e);
static bool eq_operand_ok(Expr *x);
static bool is_moved(const char *name);
static void set_moved(const char *name, bool moved);
static void reject_owner_copy(Expr *value, Type *target, Pos pos);
static void reject_record_mismatch(Expr *value, Type *target, Pos pos);
static void check_case_value(Expr *v, Var *c, Type *whole, Pos pos);
static void move_argument(Expr *arg, Type *param, const char *what);
static void check_appended(Expr *given, const char *kind, const char *what);
static const char *array_append_kind(Expr *given, Type *array);
static Expr *element_copy(Expr *given, Type *array);
static void check_element_value(Expr *v, Type *array, Pos pos);
static const char *let_target(Expr *e);
static void reject_const_change(Expr *e, Pos pos);
static Type *value_type(Expr *e);

/* the enum defined in a block (#391) of the enumerator that a name, or
   its C name, names here, or NULL */
static Decl *local_enum_of(const char *name) {
    int b = binding_index(name);
    for (int i = local_enums.len - 1; i >= 0; i--) {
        Var *v = local_enums.data[i];
        if (strcmp(v->cname, name) && (int)(intptr_t)local_enum_at.data[i] != b)
            continue;
        for (int k = 0; k < records.len; k++) {
            Decl *r = records.data[k];
            for (int m = 0; r->kind == D_ENUM && m < r->members.len; m++)
                if (r->members.data[m] == v)
                    return r;
        }
    }
    return NULL;
}

/* Is name a Kelvin enumerator that no local hides? */
static bool enumerator_named(const char *name) {
    if (local_enum_of(name))
        return true;
    int global_end = scope_marks.len ? (int)(intptr_t)scope_marks.data[0] : scope_names.len;
    int i = binding_index(name);
    if (i < 0 || i >= global_end)
        return false;
    for (int k = 0; k < records.len; k++) {
        Decl *r = records.data[k];
        for (int m = 0; r->kind == D_ENUM && m < r->members.len; m++)
            if (!strcmp(((Var *)r->members.data[m])->name, name))
                return true;
    }
    return false;
}

/* Is e a value C initializes a global with (#493): a literal, text, an
   enumerator, a function, an address, sizeof, and these joined by
   operators, a cast or a list; a name kelvinc does not know, C's macro,
   is C's to judge. A call, a String, an Array, another global's value
   and the rest are not, and the global is given its value at first use */
static bool const_init(Expr *e) {
    if (!e)
        return true;
    switch (e->kind) {
    case E_LITERAL:
    case E_STRING:
    case E_SIZEOF_TYPE:
    case E_SIZEOF_EXPR:
    case E_FUNC:
        return true;
    case E_IDENT:
        if (enumerator_named(e->text) || function_named(e->text) || !strcmp(e->text, "nowhere") ||
            !strcmp(e->text, "true") || !strcmp(e->text, "false"))
            return true;
        return binding_index(e->text) < 0; /* C's: a macro, a constant of a header */
    case E_PREFIX:
        if (e->op && !strcmp(e->op, "&")) /* an address, as of a global */
            return e->a && (e->a->kind == E_IDENT || e->a->kind == E_FIELD || e->a->kind == E_INDEX);
        return const_init(e->a);
    case E_BINARY:
        return const_init(e->a) && const_init(e->b);
    case E_TERNARY:
        return const_init(e->a) && const_init(e->b) && const_init(e->c);
    case E_CAST:
        return (!e->op || !strcmp(e->op, "as")) && const_init(e->a); /* v as T, not a try nor a converter */
    case E_INIT:
        for (int i = 0; i < e->items.len; i++)
            if (!const_init(e->items.data[i]))
                return false;
        return true;
    default:
        return false;
    }
}

/* the type kelvinc sees for the value that the tokens from i to end
   spell (a name or $k, then .member, ^ and [...] steps), or NULL */
static Type *chain_type(int i, int end) {
    Type *t = NULL;
    int j = i + 1;
    if (toks[i].kind == TK_IDENT) {
        t = lookup_type(toks[i].text);
        if (t && t->kind == T_TYPEOF)
            t = t->elem;
        Decl *f = t ? NULL : function_named(toks[i].text);
        if (f)
            t = fn_type_of(f);
        if (!t && enumerator_named(toks[i].text))
            t = base_type("i32", toks[i].pos); /* C's int */
    } else if (anon_start >= 0 && parsing_fn) { /* $k, $[k] */
        const char *digits = toks[i].text + 1;
        if (!*digits) {
            digits = toks[i + 2].text;
            j = skip_group(i + 1);
        }
        int k = strlen(digits) > 6 ? -1 : atoi(digits);
        if (k >= 0 && k < parsing_fn->params.len)
            t = lookup_type(((Var *)parsing_fn->params.data[k])->name);
        if (t && t->kind == T_TYPEOF)
            t = t->elem;
    }
    while (t && j < end) {
        if (is_p(&toks[j], ".")) {
            const char *m = toks[j + 1].text;
            Decl *r = NULL;
            Type *f = NULL;
            if (t->kind == T_BASE && type_class(t, &r) == 's') {
                for (int k = 0; k < r->members.len; k++)
                    if (!strcmp(((Var *)r->members.data[k])->name, m))
                        f = ((Var *)r->members.data[k])->type;
            } else if (t->kind == T_PTR && (!strcmp(m, "next") || !strcmp(m, "prev"))) {
                f = t;
            }
            t = f && f->kind == T_TYPEOF ? f->elem : f;
            j += 2;
        } else if (is_p(&toks[j], "^") || is_p(&toks[j], "[")) {
            t = t->kind == T_PTR || t->kind == T_ARRAY ? t->elem : NULL;
            j = is_p(&toks[j], "^") ? j + 1 : skip_group(j);
        } else {
            break;
        }
    }
    return t;
}

/* Where a value could stand too, as in `sizeof(ev.type)` or `(ev.type)`,
   is the `.type` at dot a field, as it is for a struct with such a field,
   a C struct, and a value kelvinc cannot see? (#34) */
static bool type_is_field(int i, int dot) {
    Type *t = chain_type(i, dot);
    Decl *r;
    char c = type_class(t, &r);
    return !t || c == 'c' || c == 'u' || (c == 's' && record_has_field(r, "type"));
}

static int type_shape_end(int i);

/* the end of a function type's shape at the ( at token i (#403):
   (T, U):R, its result written, or ((T):R)^, a pointer to one; -1 for any
   other, as (x) and (a + b) are */
static int fn_shape_end(int i) {
    int k = i + 1, params = 0;
    bool grouped = false;
    while (!is_p(&toks[k], ")")) {
        int e = is_p(&toks[k], "...") ? k + 1 : type_shape_end(k);
        if (e < 0)
            return -1;
        grouped = params == 0 && is_p(&toks[k], "(");
        params++;
        if (is_p(&toks[e], ","))
            k = e + 1;
        else if (is_p(&toks[e], ")"))
            k = e;
        else
            return -1;
    }
    int j = k + 1;
    if (is_p(&toks[j], ":")) {
        if (is_p(&toks[j + 1], "(") && is_p(&toks[j + 2], ")") && !is_p(&toks[j + 3], ":"))
            return j + 3; /* :(), no result (#141) */
        return type_shape_end(j + 1);
    }
    return grouped && params == 1 && is_p(&toks[j], "^") ? type_suffix_end(j) : -1;
}

static int type_shape_end(int i) {
    int start = i;
    while (is_qualifier(&toks[i]))
        i++;
    if (is_p(&toks[i], "(")) /* (i64):i64, ((i64):i64)^ (#403) */
        return fn_shape_end(i);
    if (is_kw(&toks[i], "typeof") && is_p(&toks[i + 1], "(")) /* typeof(x) (#398) */
        return type_suffix_end(skip_group(i + 1));
    if (is_p(&toks[i], "$") && is_p(&toks[i + 1], "[")) /* $[T], an Array<T> (#64) */
        return type_suffix_end(skip_group(i + 1));
    if (is_p(&toks[i], "$") && is_p(&toks[i + 1], "{")) /* ${K: V}, a Dictionary<K, V> (#70) */
        return type_suffix_end(skip_nested(i + 1));
    if (is_kw(&toks[i], "Result") && is_p(&toks[i + 1], "<")) { /* Result<T, U> (#75) */
        int e = type_shape_end(i + 2);
        if (e < 0 || !is_p(&toks[e], ","))
            return -1;
        e = type_shape_end(e + 1);
        if (e < 0 || (!is_p(&toks[e], ">") && !is_p(&toks[e], ">>")))
            return -1;
        return type_suffix_end(is_p(&toks[e], ">>") ? e : e + 1);
    }
    if (is_kw(&toks[i], "Optional") && is_p(&toks[i + 1], "<")) { /* Optional<T> (#72) */
        int e = type_shape_end(i + 2);
        if (e < 0 || (!is_p(&toks[e], ">") && !is_p(&toks[e], ">>")))
            return -1;
        return type_suffix_end(is_p(&toks[e], ">>") ? e : e + 1);
    }
    if (is_kw(&toks[i], "Set") && is_p(&toks[i + 1], "<")) { /* Set<T> (#71) */
        int e = type_shape_end(i + 2);
        if (e < 0 || (!is_p(&toks[e], ">") && !is_p(&toks[e], ">>")))
            return -1;
        return type_suffix_end(is_p(&toks[e], ">>") ? e : e + 1);
    }
    if (is_kw(&toks[i], "Dictionary") && is_p(&toks[i + 1], "<")) { /* Dictionary<K, V> (#65) */
        int e = type_shape_end(i + 2);
        if (e < 0 || !is_p(&toks[e], ","))
            return -1;
        e = type_shape_end(e + 1);
        if (e < 0 || (!is_p(&toks[e], ">") && !is_p(&toks[e], ">>")))
            return -1;
        return type_suffix_end(is_p(&toks[e], ">>") ? e : e + 1);
    }
    if (is_kw(&toks[i], "Array") && is_p(&toks[i + 1], "<")) { /* Array<T> (#57) */
        int e = type_shape_end(i + 2);
        if (e < 0 || (!is_p(&toks[e], ">") && !is_p(&toks[e], ">>")))
            return -1;
        return type_suffix_end(is_p(&toks[e], ">>") ? e : e + 1); /* >> closes two */
    }
    if (is_p(&toks[i], "{")) /* {x:f64, y:f64}, a struct with no tag (#59) */
        return type_suffix_end(skip_nested(i));
    if (is_p(&toks[i], "[")) { /* [T] or [T](N), an array (#49) */
        int e = type_shape_end(i + 1);
        if (e < 0 || !is_p(&toks[e], "]"))
            return -1;
        i = e + 1;
        if (is_p(&toks[i], "(") && !line_break(&toks[i - 1], &toks[i]))
            i = skip_group(i);
        return type_suffix_end(i);
    }
    int dot = typeof_at(i);
    if (dot >= 0) /* after a qualifier, only a type can follow */
        return i == start && type_is_field(i, dot) ? -1 : type_suffix_end(dot + 2);
    if (is_kw(&toks[i], "struct") || is_kw(&toks[i], "union") || is_kw(&toks[i], "enum")) {
        if (is_p(&toks[i + 1], "{")) /* union{i:i32, f:f32}, enum{...}: no tag (#60, #61) */
            return type_suffix_end(skip_nested(i + 1));
        if (toks[++i].kind != TK_IDENT)
            return -1;
    } else if (toks[i].kind != TK_IDENT && !is_base_word(&toks[i]) && !kelvin_for_c_word(&toks[i]) &&
               !is_kw(&toks[i], "String")) {
        return -1; /* String is shelved (#22), but read as a type to say so */
    }
    for (i++;;) {
        if (kelvin_for_c_word(&toks[i]) || is_qualifier(&toks[i]) || is_p(&toks[i], "^"))
            i++;
        else if (is_p(&toks[i], "["))
            i = skip_group(i);
        else
            return type_suffix_end(i); /* T? too, as {(a:T):U? in ...} writes it (#114) */
    }
}

/* Do the tokens between the `(` at index i and its `)` spell a type?
   Used to tell (T){...} from a missing `;` before a block. */
static bool paren_holds_type(int i) {
    int end = type_shape_end(i + 1);
    return end >= 0 && is_p(&toks[end], ")");
}

/* the token after the `)` that matches the `(` at token index i, or NULL */
static Token *after_matching_paren(int i) {
    int depth = 0;
    for (; toks[i].kind != TK_EOF; i++) {
        if (is_p(&toks[i], "("))
            depth++;
        else if (is_p(&toks[i], ")") && --depth == 0)
            return &toks[i + 1];
    }
    return NULL;
}

#define CAST_HINT "C casts are not Kelvin: write 'v as T', or 'T(v)' for a built-in type"

static bool is_qualifier(Token *t) { return is_kw(t, "const") || is_kw(t, "volatile"); }

static bool starts_type(Token *t) {
    reject_c_int_name(t);
    return is_base_word(t) || is_qualifier(t) || is_kw(t, "struct") || is_kw(t, "union") || is_kw(t, "enum") ||
           is_kw(t, "typeof") || is_p(t, "[") || /* [T], an array (#49); typeof(x) (#398) */
           (t->kind == TK_IDENT && fn_alias(t->text)); /* an alias of a function type (#403) */
}

static Token *atomic_tok; /* the last atomic read (#642) */

static void parse_qualifiers(Type *t) {
    for (;;) {
        if (accept_kw("const"))
            t->is_const = true;
        else if (accept_kw("volatile"))
            t->is_volatile = true;
        else if (peek()->kind == TK_IDENT && !strcmp(peek()->text, "atomic") &&
                 (t->kind == T_PTR || starts_type(peek2()) || peek2()->kind == TK_IDENT)) { /* atomic i64 (#642) */
            atomic_tok = advance();
            t->is_atomic = true;
        } else if (is_kw(peek(), "_Atomic"))
            error_at(peek()->pos, "'_Atomic' is C's spelling: Kelvin writes 'atomic', as const is, 'var n:atomic i64' (#642)");
        else if (is_kw(peek(), "restrict")) { /* u8^ restrict (#393): the pointer's, as C's */
            Token *r = advance();
            if (t->kind != T_PTR)
                error_at(r->pos, "'restrict' is a pointer's: write it after the ^, as in 'u8^ restrict'");
            t->is_restrict = true;
        } else
            return;
    }
}

static Expr *parse_assign(void);

/* type := qualifiers base qualifiers { '^' qualifiers | '[' size ']'... }

   Suffixes apply left to right: `i32^[4]` is an array of four pointers to
   i32, and `i32[4]^` is a pointer to an array of four i32. Consecutive
   brackets read in C order, so `i32[2][3]` is C's `int32_t[2][3]`. */
typedef enum {
    TYPE_DECL,   /* after `:` or in sizeof(...) */
    TYPE_AS,     /* after `as`: stop at `*`, which is multiplication */
    TYPE_PAREN,  /* inside `(...)` in an expression: a C cast or compound literal */
} TypeContext;

static Type *parse_type_suffixes(Type *t, TypeContext ctx);
static Type *parse_type_in(TypeContext ctx);
static Type *parse_anon_record(DeclKind kind, bool tagged);
static Type *pipe_type(Token *at);
static Type *stat_type(Token *at);
static Type *temp_type(Token *at);
static Type *anon_struct(Token *at, const char *spec);
static int untagged_count(void);
static const char *struct_spec(const char *gives);
static Type *parse_dollar_array(Token *at);
static Type *parse_dollar_dict(Token *at);
static Type *dict_type(Token *at, Type *key, Type *val);
static bool is_dict_owner(Type *t);
static Type *set_type(Token *at, Type *elem);
static char owner_letter(const char *kind);
static bool builtin_owner_kind(const char *kind);
static bool no_value(Expr *e);
static void reject_valueless_args(Expr *call);
static void reject_var_method_receiver(Expr *recv, const char *member, Pos pos);
static Decl *iterator_next(Type *t);
static Expr *parse_iterator(Token *t);
static Decl *iter_builtin_next(Type *it);
static Stmt *new_stmt(StmtKind kind, Pos pos);
static Decl *new_decl(DeclKind kind, Pos pos, const char *storage);
static Expr *iterator_array(Expr *it, Decl *next, Token *at);
static Decl *sequence_maker(Type *t);
static Expr *sequence_iterator(Expr *seq, Decl *mk, Pos at);
static Expr *parse_lazy_op(Expr *base, Token *name, const char *member);
static Expr *parse_iter_lazy(Expr *base, Token *name, const char *member);
static Expr *parse_prefix(Expr *e, Token *name, bool call);
static bool prefix_receiver(Type *t);
static Type *range_type(Pos pos, Type *elem);
static bool is_integer_type(Type *t);
static bool bool_shape(Expr *e);
static bool is_range(Type *t);
static bool is_range_literal(Expr *e);
static Expr *make_range(Expr *lo, Expr *hi, int kind, Pos pos);
static Expr *range_iter(Expr *r, const char *eager, Pos pos);
static Expr *parse_lazy_fn(Expr *x, Token *name, const char *member, Type *elem, const char *me);
static void reject_lazy_text(Expr *x, const char *who);
static Type *optional_type(Token *at, Type *inner);
static Type *variant_type(Token *at, const char *kind, Type *a, Type *b);
static Decl *optional_record(Type *t);
static Decl *variant_record(Type *t);
static int value_case(Decl *r);
static Expr *optional_of(Expr *v, Type *target, Pos pos);
static Type *parse_optional_type(Token *kw);
static Type *parse_result_type(Token *kw);
static Expr *variant_constructor(Token *t, Type *vt);
static bool starts_operand(Token *t);
static bool is_set_owner(Type *t);
static bool showable(Type *t);
static bool shown_array(Type *t);
static Expr *shown_count(Expr *x);
static bool zero_size(Type *t);
static Type *shown_value_type(Expr *x);
static bool length_holds(Expr *e);
static Type *parse_set_type(Token *kw);
static Expr *set_of_list(Token *t, Type *st, Token *open, Expr *first);
static Expr *dollar_text(Expr *x);
static Expr *dollar_retarget(Expr *x, Type *target);
static Type *parse_dict_types(Token *kw);
static Expr *dict_of_list(Token *t, Type *dt, Token *open, Expr *first, bool dollar);
static Expr *dict_key(Expr *k, Type *dt);
static Expr *string_of_literal(Expr *x, Type *target);
static Expr *string_of_ranged(Expr *x, Type *target);
static Type *inferred_type(Expr *e, Pos pos);
static Type *element_type(Expr *e, Pos pos);
static Expr *property(Expr *e, Token *name, char *member);
static bool is_text_type(Type *t);
static bool is_text_expr(Expr *e);
static Type *array_type(Token *at, Type *elem);
static Decl *anon_record_of(Type *t);
static void reject_kv_name(Token *t);
static void parse_cases(Decl *d);
static void set_no_eq(Decl *d);
static bool eq_type(Type *t);
static bool brace_has_colon(int i);
static Var *case_named(Decl *r, const char *name, int *index);
static Expr *case_value(Type *t);
static Decl *tagged_record(Type *t);
static char *case_list(Decl *r);
static char *record_spelling(Decl *r);
static Type *unqualified(Type *t);
static Type *own_unqualified(Type *t);
static Expr *parse_case_initializer(Type *t, Decl *r);
static void move_argument(Expr *arg, Type *param, const char *what);
/* the enum with values a switch is on, while its body is parsed (#61) */
static Decl *switch_record;
/* the depth of blocks being parsed, and the depth at which the cases of
   the switch being parsed are written: at the top of its block (#63) */
/* a fallthrough of the case being parsed (#386), and where: the next case
   is its, which must come and must bind nothing */
static bool fall_pending;
static Pos fall_pos;
static void parse_case_label(Stmt *s);
static void check_switch(Stmt *s);
static Type *parse_type(void);
static Type *parse_typeof(int dot);
static Type *parse_c_typeof(void);
static char *raw_text(int i, int end);

/* Does e name a local or a parameter, which means something else, or
   nothing, in another scope? (#32) */
static bool type_names_local(Type *t);

static bool names_local(Expr *e) {
    if (!e)
        return false;
    if (e->kind == E_IDENT) {
        int locals = scope_marks.len ? (int)(intptr_t)scope_marks.data[0] : scope_names.len;
        return binding_index(e->text) >= locals;
    }
    /* call and method arguments, initializer items, and types written in
       sizeof, conversions and compound literals */
    bool items = e->kind == E_CALL || e->kind == E_METHOD || e->kind == E_INIT || e->kind == E_TEMPLATE;
    for (int i = 0; items && i < e->items.len; i++)
        if (names_local(e->items.data[i]))
            return true;
    for (int i = 0; e->kind == E_INIT && i < e->designators.len; i++)
        if (names_local(e->designators.data[i]))
            return true;
    if ((e->kind == E_SIZEOF_TYPE || e->kind == E_CAST || e->kind == E_COMPOUND) && type_names_local(e->type))
        return true;
    return names_local(e->a) || names_local(e->b) || names_local(e->c);
}

/* Does t have an array length that names a local or a parameter? */
static bool type_names_local(Type *t) {
    if (!t)
        return false;
    switch (t->kind) {
    case T_ARRAY:
        return t->size_local || names_local(t->size) || type_names_local(t->elem);
    case T_PTR:
        return type_names_local(t->elem);
    case T_TYPEOF:
        return names_local(t->of);
    case T_FUNC:
        for (int i = 0; i < t->params.len; i++)
            if (type_names_local(t->params.data[i]))
                return true;
        return type_names_local(t->elem);
    default:
        return false;
    }
}

/* Does t have an array length that names a local or a parameter? */
static bool has_local_size(Type *t) {
    if (!t)
        return false;
    switch (t->kind) {
    case T_ARRAY:
        return t->size_local || has_local_size(t->elem);
    case T_PTR:
        return has_local_size(t->elem);
    case T_TYPEOF:
        return t->size_local;
    case T_FUNC:
        /* a parameter's outer array is printed as a pointer, without its
           length */
        for (int i = 0; i < t->params.len; i++) {
            Type *p = t->params.data[i];
            if (has_local_size(p->kind == T_ARRAY ? p->elem : p))
                return true;
        }
        return has_local_size(t->elem);
    default:
        return false;
    }
}

/* (T, U):R, a function type (#31): C's pointer to a function, as
   `bool (*)(int64_t, int64_t)` for (i64, i64):bool. (T) has no result, as
   a function without `:R` has none. The result takes every suffix after
   it: (i64):i64^ returns a pointer. */
/* Self is the receiver's type, T, inside extend T { } and in a method,
   an attribute or a subscript of T, as Swift's Self (#140): the token
   becomes T's. A type with no tag has no name, so Self there is only a
   type, read in parse_type_in */
static void self_word(Token *t) {
    if (t->kind != TK_IDENT || strcmp(t->text, "Self"))
        return;
    if (!self_scope)
        error_at(t->pos, "'Self' is the type's name inside 'extend T { }' and in a method, an attribute or a subscript "
                         "of T: here there is no T");
    if (self_spelled)
        error_at(t->pos, "'Self' here is a type with no tag, which has no name to call a function by: write a method, "
                         "or the type's spelling");
    t->text = self_tok->text;
    t->kind = self_tok->kind;
}

static void rewrite_self(int i, Token *recv);

/* `:()` after the parameters: no result, C's void, written out (#141);
   `:():R` is a function type as the result */
static bool void_result_ahead(void) {
    return is_p(peek(), "(") && is_p(peek2(), ")") && !is_p(peek_at(2), ":");
}

/* whether t is a function type, or a pointer or an array of one (#403) */
static bool fn_typed(Type *t) {
    return t && (t->kind == T_FUNC || ((t->kind == T_PTR || t->kind == T_ARRAY) && fn_typed(t->elem)));
}

/* typealias op = (i64):i64 (#403): the aliases of function types, which
   are no one token another may stand for, as other aliases are: char *,
   Type * in pairs */
static List fn_aliases;

static Type *fn_alias(const char *name) {
    for (int i = 0; i + 1 < fn_aliases.len; i += 2)
        if (!strcmp(fn_aliases.data[i], name))
            return fn_aliases.data[i + 1];
    return NULL;
}

static Type *parse_type_suffixes(Type *t, TypeContext ctx);

static Type *parse_fn_type(TypeContext ctx) {
    Token *open = expect_p("(");
    Type *t = xcalloc(1, sizeof *t);
    t->kind = T_FUNC;
    t->pos = open->pos;
    while (!is_p(peek(), ")")) {
        if (accept_p("...")) {
            if (!t->params.len)
                error_at(open->pos, "a variadic function type needs a parameter before '...', as in '(i32, ...)'");
            t->variadic = true;
            break;
        }
        if (peek()->kind == TK_IDENT && is_p(peek2(), ":"))
            error_at(peek()->pos, "a function type lists its parameters' types without names, as in "
                                  "'(i64, i64):bool'");
        list_push(&t->params, parse_type());
        if (!accept_p(","))
            break;
    }
    expect_p(")");
    /* in `c ? f as (i64) : g` or `: nowhere`, the `:` is the ?:'s: there a
       result must start with a type word, as an annotation must */
    Token *n = peek2();
    bool result = is_p(peek(), ":") &&
                  (ident_annotation_ok || ((is_base_word(n) && !(is_maker(n) && is_p(peek_at(2), "("))) ||
                                           is_qualifier(n) || is_kw(n, "struct") || is_kw(n, "union") ||
                                           is_kw(n, "enum") ||
                                           (is_p(n, "(") && is_p(peek_at(2), ")") && !is_p(peek_at(3), ":"))));
    if (result) {
        advance();
        if (void_result_ahead()) { /* (T):() gives nothing (#141) */
            advance();
            advance();
        } else
            t->elem = parse_type_in(ctx);
    } else if (is_p(peek(), "^") && t->params.len == 1 && !t->variadic && fn_typed(t->params.data[0])) {
        /* ((i64):i64)^, a pointer to a function type, as kelvinc prints it
           (#403): the parentheses group the type, as (i64):i64^ is a
           function giving an i64^ */
        return parse_type_suffixes(t->params.data[0], ctx);
    } else if (is_p(peek(), "^")) {
        error_at(peek()->pos, "a pointer to a function type groups the type in parentheses: ((i64):i64)^ (#403)");
    } else if (is_p(peek(), "[")) {
        error_at(peek()->pos, "an array of functions is written [T](N), as any array: [(i64):i64](4) (#403)");
    }
    return t;
}

/* the first token of the type being parsed, for the hint that rewrites
   C-order T[N] as [T](N) (#49) */
static int type_start;

/* const $[T]^ (#273): a borrow of an Array, a Dictionary or a Set it does
   not change, as &xs of a let is; else a qualifier would be the
   variable's, which a let says. t is shared, so the qualified one is a copy */
static Type *qualified_owner(Type *base, Type *t, const char *what) {
    if (!base->is_const && !base->is_volatile)
        return t;
    if (!is_p(peek(), "^"))
        error_at(base->pos, "a qualifier of %s is the variable's: a let does not change", what);
    Type *q = xcalloc(1, sizeof *q);
    *q = *t;
    q->is_const = base->is_const;
    q->is_volatile = base->is_volatile;
    return q;
}

static Type *parse_type_in0(TypeContext ctx);

/* a type, and of its atomic (#642): a number's, a bool's or a pointer's,
   C's _Atomic, which holds what C's atomic operations change at once */
static void check_atomic(Type *t) {
    for (Type *x = t; x; x = x->kind == T_PTR || x->kind == T_ARRAY ? x->elem : NULL) {
        if (!x->is_atomic)
            continue;
        Decl *r;
        char c = x->kind == T_BASE ? type_class(x, &r) : 0;
        bool ok = x->kind == T_PTR || c == 'i' || c == 'f' || (x->kind == T_BASE && !strcmp(x->name, "bool"));
        if (!ok)
            error_at(atomic_tok ? atomic_tok->pos : x->pos, "'atomic' is of a number, a bool or a pointer, which C's "
                                                            "atomic operations change at once (#642), and this is %s",
                     kelvin_type(x));
    }
}

static Type *parse_type_in(TypeContext ctx) {
    Type *t = parse_type_in0(ctx);
    check_atomic(t);
    return t;
}

static Type *parse_type_in0(TypeContext ctx) {
    type_start = cur;
    if (is_p(peek(), "("))
        return parse_fn_type(ctx);
    Type *base = xcalloc(1, sizeof *base);
    base->kind = T_BASE;
    base->pos = peek()->pos;
    parse_qualifiers(base);
    if (is_kw(peek(), "Result")) { /* Result<T, U> (#75) */
        Token *kw = advance();
        Type *t = parse_result_type(kw);
        t->is_const = base->is_const;
        t->is_volatile = base->is_volatile;
        parse_qualifiers(t);
        type_start = cur;
        return parse_type_suffixes(t, ctx);
    }
    if (is_kw(peek(), "Optional")) { /* Optional<T> (#72) */
        Token *kw = advance();
        Type *t = parse_optional_type(kw);
        t->is_const = base->is_const;
        t->is_volatile = base->is_volatile;
        parse_qualifiers(t);
        type_start = cur;
        return parse_type_suffixes(t, ctx);
    }
    if (is_kw(peek(), "Iterator")) { /* Iterator<T> (#325) */
        Token *kw = advance();
        if (!accept_p("<"))
            error_at(peek()->pos, "an Iterator says what it gives, as in 'Iterator<int64>'");
        Type *value = parse_type_in(TYPE_DECL);
        if (is_p(peek(), ">>"))
            toks[cur].text = ">";
        else if (!accept_p(">"))
            error_at(peek()->pos, "expected '>' after the value type of Iterator<T>");
        Type *t = qualified_owner(base, iter_type(kw->pos, value), "an Iterator");
        type_start = cur;
        return parse_type_suffixes(t, ctx);
    }
    if (is_kw(peek(), "Range")) { /* Range<T>, Range (#373) */
        Token *kw = advance();
        Type *value = NULL;
        if (accept_p("<")) {
            value = parse_type_in(TYPE_DECL);
            if (is_p(peek(), ">>"))
                toks[cur].text = ">";
            else if (!accept_p(">"))
                error_at(peek()->pos, "expected '>' after the integer type of Range<T>");
        }
        Type *t = range_type(kw->pos, value ? value : base_type("i64", kw->pos));
        t->is_const = base->is_const;
        t->is_volatile = base->is_volatile;
        parse_qualifiers(t);
        type_start = cur;
        return parse_type_suffixes(t, ctx);
    }
    if (is_kw(peek(), "Task")) { /* Task<T>, Task (#312) */
        Token *kw = advance();
        Type *t = qualified_owner(base, parse_task_type(kw), "a Task");
        type_start = cur;
        return parse_type_suffixes(t, ctx);
    }
    if (is_kw(peek(), "Set")) { /* Set<T> (#71) */
        Token *kw = advance();
        Type *t = qualified_owner(base, parse_set_type(kw), "a Set");
        type_start = cur;
        return parse_type_suffixes(t, ctx);
    }
    if (is_kw(peek(), "Dictionary")) { /* Dictionary<K, V> (#65) */
        Token *kw = advance();
        Type *t = qualified_owner(base, parse_dict_types(kw), "a Dictionary");
        type_start = cur;
        return parse_type_suffixes(t, ctx);
    }
    if (is_kw(peek(), "Array")) {
        Token *kw = advance();
        Type *t = qualified_owner(base, array_type(kw, parse_array_elem()), "an Array");
        type_start = cur;
        return parse_type_suffixes(t, ctx);
    }
    if (is_p(peek(), "$") && peek2()->kind == TK_STRING) {
        /* $"" is String, the type (#616), as $"text" is a String: the text empty, as nothing else is told by it */
        Token *d = advance();
        Token *q = advance();
        if (strcmp(q->text, "\"\""))
            error_at(d->pos, "$\"\" is the type String; a type has no text: write $\"\" or String");
        base->name = "String"; /* as the word String is read */
        parse_qualifiers(base);
        return parse_type_suffixes(base, ctx);
    }
    if (is_p(peek(), "$")) { /* $[T] is Array<T>, $[[T]] Array<Array<T>> (#64); ${K: V} Dictionary<K, V> (#70) */
        Token *d = advance();
        if (!is_p(peek(), "[") && !is_p(peek(), "{"))
            error_at(d->pos, "'$' before a type: $[T] is Array<T> and ${K: V} Dictionary<K, V>, as $[a, b] and ${k: v} "
                             "are the values; a String is written String");
        Type *t = qualified_owner(base, is_p(peek(), "{") ? parse_dollar_dict(d) : parse_dollar_array(d),
                                  "an Array or a Dictionary");
        type_start = cur;
        return parse_type_suffixes(t, ctx);
    }
    if (is_p(peek(), "[")) {
        /* [T] is an array of T, [T](N) one of N elements (#49); a
           qualifier is the elements', inside the brackets */
        if (base->is_const || base->is_volatile)
            error_at(base->pos, "a qualifier of an array is its elements': write it inside the brackets, as in "
                                "'[const u8]'");
        Token *open = advance();
        Type *elem = parse_type_in(TYPE_DECL);
        expect_p("]");
        Type *a = xcalloc(1, sizeof *a);
        a->kind = T_ARRAY;
        a->pos = open->pos;
        a->elem = elem;
        /* a `(` on the next line starts a statement (#35) */
        if (is_p(peek(), "(") && !newline_before()) {
            advance();
            a->size = parse_assign();
            a->size_local = names_local(a->size);
            { /* a count is an integer (#783), kc's sentence: C's error before, size of array has non-integer type */
                Type *ct = value_type(a->size);
                Type *cu = ct ? unqualified(ct) : NULL;
                const char *lit = literal_type(a->size);
                if (!lit && a->size->kind == E_BINARY)
                    lit = literal_arithmetic(a->size); /* 1.5 + 1.5 */
                bool null = a->size->kind == E_LITERAL && a->size->text && !strcmp(a->size->text, "nowhere");
                bool text = a->size->kind == E_STRING || is_text_expr(a->size);
                bool flt = (lit && (!strcmp(lit, "f64") || !strcmp(lit, "f32"))) ||
                           (cu && cu->kind == T_BASE && is_float_name(cu->name));
                Decl *cr;
                bool other = cu && !text && !flt &&
                             !(cu->kind == T_BASE && (number_kind(cu) || !strcmp(cu->name, "bool") || type_class(cu, &cr) == 'u')) &&
                             cu->kind != T_TYPEOF;
                bare_tags = true;
                if (text || flt || other || null)
                    error_at(a->size->pos, "an array's count is an integer, and this is %s",
                             text ? "text" : null ? "any^" : flt && !cu ? lit : kelvin_type(cu));
                bare_tags = false;
            }
            if (a->size_local && zero_size(elem)) /* (#499) */
                error_at(a->size->pos,
                         "an array of %s, whose elements have no size, takes a constant length: its count is the "
                         "length, which C's sizeof cannot give, and this one names a local",
                         kelvin_type(elem));
            expect_p(")");
        }
        type_start = cur;
        return parse_type_suffixes(a, ctx);
    }
    if (is_p(peek(), "{") || ((is_kw(peek(), "struct") || is_kw(peek(), "union") || is_kw(peek(), "enum")) &&
                              is_p(peek2(), "{"))) {
        /* {x:f64, y:f64}, a struct with no tag (#59); union{i:i32, f:f32} (#60);
           enum{i:i32, f:f32}, an enum with values, a tagged union (#61) */
        Token *kw = is_p(peek(), "{") ? NULL : advance();
        Type *t = parse_anon_record(kw && is_kw(kw, "union") ? D_UNION : D_STRUCT, kw && is_kw(kw, "enum"));
        t->is_const = base->is_const;
        t->is_volatile = base->is_volatile;
        parse_qualifiers(t);
        type_start = cur;
        return parse_type_suffixes(t, ctx);
    }
    int dot = typeof_at(cur);
    if (dot >= 0 || is_kw(peek(), "typeof")) { /* v.type (#34), typeof(v) (#398) */
        Type *t = dot >= 0 ? parse_typeof(dot) : parse_c_typeof();
        Type q = {0};
        q.is_const = base->is_const;
        q.is_volatile = base->is_volatile;
        parse_qualifiers(&q);
        if (q.is_const || q.is_volatile) {
            /* as C has it, a qualifier on an array is on its elements */
            Type *at = t;
            while (at->kind == T_ARRAY) {
                Type *e = xcalloc(1, sizeof *e);
                *e = *at->elem; /* the elements are shared with v's type */
                at->elem = e;
                at = e;
            }
            at->is_const |= q.is_const;
            at->is_volatile |= q.is_volatile;
        }
        if (t->kind == T_FUNC && is_p(peek(), "^")) /* x.type of a function, as (i64):i64 (#403) */
            error_at(peek()->pos, "a pointer to a function type groups the type in parentheses: ((i64):i64)^ (#403)");
        return parse_type_suffixes(t, ctx);
    }
    if (is_base_word(peek()) && is_p(peek2(), ".") && peek_at(2)->kind == TK_IDENT &&
        !strcmp(peek_at(2)->text, "type"))
        error_at(peek()->pos, "'%s' is a type already: write '%s', not '%s.type'", peek()->text, peek()->text,
                 peek()->text);
    if (is_kw(peek(), "struct") || is_kw(peek(), "union") || is_kw(peek(), "enum")) {
        char *kw = advance()->text;
        base->name = strfmt("%s %s", kw, expect_ident("a tag name"));
    } else {
        /* one built-in type name, or a C typedef name such as FILE or
           size_t from an imported header */
        if (peek()->kind == TK_IDENT && !strcmp(peek()->text, "Self") && self_scope && self_spelled) {
            /* Self of a type with no tag (#140): its spelling */
            advance();
            Type *t = xcalloc(1, sizeof *t);
            *t = *self_spelled;
            t->is_const = base->is_const;
            t->is_volatile = base->is_volatile;
            parse_qualifiers(t);
            type_start = cur;
            return parse_type_suffixes(t, ctx);
        }
        self_word(peek()); /* Self is T (#140) */
        reject_c_int_name(peek());
        Token *name = peek();
        Type *fa = name->kind == TK_IDENT ? fn_alias(name->text) : NULL;
        if (fa) { /* an alias of a function type (#403): the type, which ^ and [n] may follow */
            advance();
            Type *t = xcalloc(1, sizeof *t);
            *t = *fa;
            t->pos = name->pos;
            t->is_const |= base->is_const;
            t->is_volatile |= base->is_volatile;
            parse_qualifiers(t);
            return parse_type_suffixes(t, ctx);
        }
        if (name->kind != TK_IDENT && !is_base_word(name))
            error_at(name->pos, "expected a type, found %s", desc(name));
        if (is_kw(name, "IO"))
            require_module("IO", name->pos); /* the type too (#144) */
        reject_kv_name(name); /* _kv_anonN is kelvinc's (#59) */
        advance();
        if (is_kw(name, "cstr")) {
            /* cstr is immutable text (#52): a pointer to const u8;
               qualifiers apply to the pointer */
            Type *p = cstr_type(name->pos);
            p->is_const = base->is_const;
            p->is_volatile = base->is_volatile;
            parse_qualifiers(p);
            return parse_type_suffixes(p, ctx);
        }
        base->name = name->text;
        int end;
        Decl *tag = name->kind == TK_IDENT ? record_path(cur - 1, &end) : NULL;
        if (tag) {
            while (cur < end) /* point.kind, a type nested in point (#389) */
                advance();
            base->name = tag_type_name(tag); /* point is struct point (#29) */
            if (ctx == TYPE_DECL && is_p(peek(), ".") && peek2()->kind == TK_IDENT && strcmp(peek2()->text, "type"))
                error_at(peek2()->pos, "%s has no type '%s' defined in it", record_spelling(tag), peek2()->text);
        } else if (ctx == TYPE_DECL && name->kind == TK_IDENT) {
            Decl *n = nested_anywhere(name->text);
            if (n) /* (#389) */
                error_at(name->pos, "'%s' is defined in %s, and named %s outside it", name->text,
                         record_spelling(n->outer), n->kelvin_name);
            for (int i = 0; i < ended_types.len; i++)
                if (!strcmp(((Decl *)ended_types.data[i])->kelvin_name, name->text)) /* (#391) */
                    error_at(name->pos, "'%s' is defined in a block that has ended: a type defined inside a function "
                                        "is known to the end of its block",
                             name->text);
        }
        parse_qualifiers(base);
        if (is_kw(name, "any") && !is_p(peek(), "^"))
            error_at(name->pos, "'any' exists only as 'any^', C's void *");
    }
    parse_qualifiers(base);
    return parse_type_suffixes(base, ctx);
}

/* the ^, [n] and qualifiers after a base type */
static Type *parse_type_suffixes(Type *t, TypeContext ctx) {
    for (;;) {
        Token *tok = peek();
        if ((is_p(tok, "?") || is_p(tok, "??")) && ctx != TYPE_AS) { /* T? is Optional<T> (#72); T?? twice */
            advance();
            t = optional_type(tok, t);
            if (is_p(tok, "??"))
                t = optional_type(tok, t);
        } else if (accept_p("^")) {
            Type *p = xcalloc(1, sizeof *p);
            p->kind = T_PTR;
            p->pos = tok->pos;
            p->elem = t;
            parse_qualifiers(p);
            t = p;
        } else if (is_p(tok, "*")) {
            if (ctx == TYPE_AS) {
                /* `x as T * y` multiplies; `x as T*` followed by nothing
                   is C's pointer habit */
                if (!starts_operand(&tok[1]))
                    error_at(tok->pos, "pointer types are written with a postfix '^', as in 'i32^'");
                return t;
            }
            if (ctx == TYPE_PAREN)
                error_at(tok->pos, CAST_HINT "; pointer types are written with a postfix '^', as in 'i32^'");
            error_at(tok->pos, "pointer types are written with a postfix '^', as in 'i32^'");
        } else if (is_p(tok, "[")) {
            /* C's T[N] after a type, read as it was (P2) for the hint that
               spells it as [T](N) (#49) */
            int from = type_start;
            char *spelled = source_text(from, cur); /* the type before the brackets */
            List dims = {0};                        /* each count as written */
            while (is_p(peek(), "[")) {
                advance();
                int at = cur;
                if (!is_p(peek(), "]"))
                    parse_assign();
                list_push(&dims, source_text(at, cur));
                expect_p("]");
            }
            for (int i = dims.len - 1; i >= 0; i--)
                spelled = strfmt("[%s]%s%s%s", spelled, *(char *)dims.data[i] ? "(" : "", (char *)dims.data[i],
                                 *(char *)dims.data[i] ? ")" : "");
            int rest = cur;
            while (is_p(peek(), "^") || is_qualifier(peek())) /* T[N]^, a pointer to the array */
                advance();
            error_at(toks[from].pos, "an array type is written '[T]', or '[T](N)' with its count (#49): write '%s%s' for '%s'",
                     spelled, cur > rest ? source_text(rest, cur) : "", source_text(from, cur));
        } else {
            return t;
        }
    }
}

static Type *parse_type(void) { return parse_type_in(TYPE_DECL); }

/* ---------- expressions ---------- */

static Expr *parse_expr(void);
static Expr *parse_cast(void);
static Expr *parse_initializer(void);
static Type *base_type(const char *name, Pos pos);
static const char *literal_type(Expr *e);
static Type *target_type(Expr *e);
static Expr *property(Expr *e, Token *name, char *member);
static Expr *convert(Token *t, const char *name, Expr *v, Expr *base);
static bool converter_is_field(Expr *v, const char *member);
static void require_bool(Expr *e);
static void require_bool_return(Expr *e, Decl *d);
_Noreturn static void reject_step(Token *t);
static bool binding_ahead(int i);
static bool seen_bool(Expr *e);
static char expr_class(Expr *e, Decl **record);
static bool record_has_field(Decl *r, const char *name);
static Expr *parse_anon_fn(Type *ctx);
static bool names_ahead(int i);
static Expr *anon_arg(Type *param, int arity, int k, Expr *call, bool trailing);
static bool lends_param(Expr *f, int k);
static bool signature_ahead(int i);
static Type *call_param_type(Expr *callee, int k);
static int call_arity(Expr *callee);
static Decl *method_named(Expr *recv, const char *name);
static Type *arg_type(Expr *e);
static Expr *parse_dollar(void);
static bool overloadable_op(Token *t);
static bool compound_text(const char *s); /* x op= y a type defines (#518) */
static bool compound_op(Token *t);
static int function_shape(int i);
static bool params_ahead(int i);
static void resolve_call(Expr *call);
static void pick_overload(Expr *v, Type *want);
static Expr *resolve_operator(Expr *e, const char *op, Expr *a, Expr *b);
static bool repeatable(Expr *e);
static void drop_cstr_args(Expr *call, Decl *d);
static void move_args(Expr *call, Decl *d);
static void check_args(Expr *call, Decl *d);
static void reject_unfit_only(Decl *only, Expr **args, int nargs, Pos pos, const char *what);
static void reject_unseen_overloads(void);
static void borrow_temps(Expr *call, Decl *d);
static void reject_owners_to_c(Expr *call);
static List overloads_of(const char *name, const char *op);
static List method_candidates(Expr *recv, const char *name);
static Decl *parse_nested_fn(Pos pos);
static Expr *make_temp(Expr *src, const char *what);
static bool zero_array_ahead(int i);
static Expr *template_value(Expr *v);
static Expr *string_piece(Expr *v);
static Type *shown_type(Expr *e);
static Expr *wrap_temps(Expr *body, List *temps);
static Type *arithmetic_type(Expr *e);
static const char *number_kind(Type *t);
static int call_args_ahead(int i);
static Type *method_param_type(List *cands, Decl *m, int k);
static bool method_takes_none(Expr *recv, const char *name);
static Decl *choose(List *cands, Expr **args, int nargs, List *maybe, Pos pos, const char *what);
static void typed_args(Expr *call, Decl *d);
static char *signature(Decl *d);
static bool user_operator_on(const char *op, Type *t);
static Expr *resolve_operator(Expr *e, const char *op, Expr *a, Expr *b);
static Expr *plus_value(Expr *e);
static Expr *power_of(Expr *a, Expr *b, Pos pos);
static bool ascii_name(const char *s);
static bool name_known(const char *s);
static void reject_unknown_name(Token *t);
static char power_class(Expr *x);
static char *power_operand_text(Expr *x);
static Expr *pow_method(Expr *b, Token *name);
static Expr *bit_method(Expr *e, Token *name, const char *member);
static Expr *int_bits(Expr *e, Token *name);
static Type *promoted_number(Type *t);
static int number_rank(const char *n);
static Expr *int_bit_at(Expr *e, Type *t, Expr *n, Pos pos);
static void check_bit_place(Expr *n, const char *what);
static bool bigint_bits_attr(Expr *e);
static const char *no_place(Expr *e);
static const char *literal_arithmetic(Expr *e);
static void widen_literals(Expr *e);
static bool bigint_callee(Expr *f);
static void bigint_bools_call(Expr *x);
static Expr *bools_literal(const char *who);
static Expr *bigint_bit_at(Expr *recv, Expr *n, Pos pos);
static int int_width(Type *t);
static Expr *int_limit(Token *t, const char *member);
static Expr *random_call(Token *t);
static Expr *float_constant(Token *t, const char *member);
static Type *seen_number_type(Expr *e);
static bool c_literal_ints; /* seen_number_type's integer literal is C's type, not Kelvin's i64 (#669) */
static Decl *plain_enum_of(Type *t);
static Decl *enum_of(const char *name);
static Expr *parse_initializer_for(Type *t);
static void count_items(Type *t, Expr *init);
static void check_print_args(Expr *call);
static void codepoints_call(Expr *call);
static void print_records_as_text(Expr *call);
static bool is_function_designator(Expr *e);

/* set while parsing the head of `for x in ...`, where a `{` ends it too */
static bool brace_in_for;

/* the first token of the statement being parsed, for trailing `{ }` */
static int stmt_start;

/* Is the next token on a new line? */
/* Does token b start on a later line than token a ends? Where an
   imported file begins or ends (#40), it does, whatever the lines' numbers. */
static bool line_break(Token *a, Token *b) {
    return a->kind == TK_IMPORT_K || a->kind == TK_FILE_END || b->kind == TK_FILE_END || a->pos.file != b->pos.file ||
           b->pos.line > a->end_line;
}

static bool newline_before(void) { return cur > 0 && line_break(&toks[cur - 1], peek()); }

/* the tokens from i to the one before end, as written: a space where the
   source has one between two tokens */
static char *source_text(int i, int end) {
    Buf b = {0};
    buf_puts(&b, "");
    for (int k = i; k < end; k++) {
        if (k > i && (toks[k].pos.line != toks[k - 1].pos.line ||
                      toks[k].pos.col > toks[k - 1].pos.col + (int)strlen(toks[k - 1].text)))
            buf_puts(&b, " ");
        buf_puts(&b, toks[k].text);
    }
    return b.buf;
}


static bool at_statement_level(void);

/* Does the [...] at i hold a `..<` or `...` at its top level: a slice (#68)? */
static bool bracket_is_slice(int i) {
    int end = skip_group(i);
    for (int k = i + 1, depth = 0; k < end - 1; k++) {
        if (is_p(&toks[k], "(") || is_p(&toks[k], "[") || is_p(&toks[k], "{"))
            depth++;
        else if (is_p(&toks[k], ")") || is_p(&toks[k], "]") || is_p(&toks[k], "}"))
            depth--;
        else if (depth == 0 && (is_p(&toks[k], "..<") || is_p(&toks[k], "...")))
            return true;
    }
    return false;
}

/* At the top level of a statement, a `(` on a new line starts the next
   statement, as in Swift, rather than calling what went before (#35);
   an operator, `.member` or `[` there goes on with the expression */
static bool self_statement_at(int i);
static bool line_ends_expression(void) {
    return (is_p(peek(), "(") && newline_before() && at_statement_level()) || self_statement_at(cur);
}

/* Does the token at the cursor start the next statement, being on a new
   line at the top level of a statement (#35)? There a `{` starts a block,
   and `(x)` before it is no cast or compound literal */
static bool line_starts_statement(void) { return newline_before() && at_statement_level(); }

/* Is the `{ }` that just ended at token cur at the top level of its
   statement, not inside parentheses, brackets or an initializer list? */
static bool at_statement_level(void) {
    int depth = 0;
    for (int i = stmt_start; i < cur; i++) {
        if (is_p(&toks[i], "(") || is_p(&toks[i], "[") || is_p(&toks[i], "{") || toks[i].kind == TK_TPL_HEAD)
            depth++;
        else if (toks[i].kind == TK_TPL_TAIL)
            depth--;
        else if (is_p(&toks[i], ")") || is_p(&toks[i], "]") || is_p(&toks[i], "}"))
            depth--;
    }
    return depth == 0;
}

static int binary_prec(Token *t);

/* Can token t go on with an expression before it, as an operator, a
   postfix or a separator does? */
static bool continues_expression(Token *t) {
    static const char *ops[] = {"(", "[", ".", "^", "?", ":", ",", ")", "]", "..<", "...", "=", ":=", "+=", "-=",
                                "*=", "/=", "%=", "<<=", ">>=", "&=", "~=", "|=", "??", "!!", "?\?=", "!!=", "**",
                                "**=", NULL};
    for (int i = 0; ops[i]; i++)
        if (is_p(t, ops[i]))
            return true;
    return binary_prec(t) > 0 || is_kw(t, "as");
}

/* Is the `{` at token i the initializer of a compound literal `(T){...}`
   rather than a body? Always outside a condition. In a condition, only
   when the expression goes on after its `}`, as in
   `if p.x == (struct point){1, 2}.x {`: in `if n == sizeof(i32) {} {`
   the first `{}` is the body */
static bool brace_is_compound(int i) {
    if (!brace_ends_condition)
        return true;
    Token *n = &toks[skip_nested(i)];
    if (brace_in_for && (is_p(n, "..<") || is_p(n, "...")))
        return true; /* for i in (i64){1}..<3 { */
    return is_p(n, ".") || is_p(n, "[") || is_p(n, "^") || is_p(n, "?") || is_kw(n, "as") || binary_prec(n) > 0;
}

static Expr *new_expr(ExprKind kind, Pos pos) {
    Expr *e = xcalloc(1, sizeof *e);
    e->kind = kind;
    e->pos = pos;
    return e;
}

/* the token where parse_postfix_ops stops, as before the .type of v.type */
static int postfix_stop = -1;

/* At the top level of a statement, a `{` on the line after a call's `)`
   starts a block (#35); one that writes an anonymous function's
   parameters, or one after a call that lacks a function argument, was
   meant as a trailing function */
static void reject_trailing_on_next_line(Type *missing) {
    if (signature_ahead(cur) || (missing && missing->kind == T_FUNC))
        error_at(peek()->pos, "a trailing function starts on the line of the call's ')': on the next line, '{' "
                              "starts a block");
}

/* An owner an expression gives, held (#187): a hidden let of its type,
   bound here, for the expression to use as a place, and freed once the
   chain around it is done; where none is open, the error what */
static Expr *make_temp(Expr *src, const char *what) {
    if (!chain_temps)
        error_at(src->pos, "%s", what);
    Type *t = unqualified(value_type(src));
    char *name = strfmt("_kv_tmp%d", ++temp_serial);
    declare_binding(name, t, LET_VALUE);
    Expr *tmp = new_expr(E_TEMP, src->pos);
    tmp->a = src;
    tmp->text = name;
    tmp->type = t;
    list_push(chain_temps, tmp);
    Expr *id = new_expr(E_IDENT, src->pos);
    id->text = name;
    return id;
}

/* body, inside the temporaries made for it (#187), the last made innermost;
   an owner that is a place inside one is copied out before it goes. A
   pointer into one keeps it alive until the call or chain around it is
   done, up to the whole statement (#245), as strlen($"abc".cstr): the
   temporaries go to that chain's; with none around, the pointer would
   outlive them, so it is an error. What only C sees may be a pointer,
   strchr(...)'s, so its go to the chain around too, where there is one
   (#437) */
static Expr *wrap_temps(Expr *body, List *temps) {
    if (!temps->len)
        return body;
    Type *rt = value_type(body);
    if ((!rt || rt->kind == T_PTR || rt->kind == T_ARRAY) && body->kind != E_TEMPLATE && chain_temps &&
        chain_temps != temps) {
        for (int i = 0; i < temps->len; i++)
            list_push(chain_temps, temps->data[i]);
        temps->len = 0;
        return body;
    }
    if (rt && (rt->kind == T_PTR || rt->kind == T_ARRAY) && body->kind != E_TEMPLATE) { /* a template's text is the block's */
        Expr *first = temps->data[0];
        error_at(body->pos, "this is %s into a %s that an expression gives, which is freed once the expression is done: "
                            "bind it to a variable first",
                 rt->kind == T_PTR ? "a pointer" : "an array", kelvin_type(first->type));
    }
    bool copy = rt && is_owner(rt) && owner_place(body);
    bool is_bool = body->is_bool; /* s == $"b" is still a bool, held (#248) */
    for (int i = temps->len - 1; i >= 0; i--) {
        Expr *t = temps->data[i];
        t->b = body;
        t->is_bool = is_bool;
        if (copy && i == temps->len - 1) { /* the innermost copies the place out */
            t->op = "copy";
            t->from = unqualified(rt);
        }
        body = t;
    }
    temps->len = 0;
    return body;
}

static Expr *parse_postfix_steps(Expr *e);
static Expr *parse_primary(void);

/* an operand that an expression gives, held in the list of the operator
   it is an operand of (#187), which wraps the operator's result */
static Expr *hold_operand(Expr *x, List *held) {
    List *saved = chain_temps;
    chain_temps = held;
    Expr *r = make_temp(x, "an operand that an expression gives: bind it to a variable first");
    chain_temps = saved;
    return r;
}

/* a copy of v where == wraps it, as some(v) or ok(v), to compare (#500),
   and where an operator's var parameter takes it (#501): an owner
   variable, or a part of one, stays */
static Expr *eq_copy(Expr *v) {
    if (v->kind == E_CALL && v->op && !strcmp(v->op, "word") && v->items.len == 1) {
        v->items.data[0] = eq_copy(v->items.data[0]); /* ok(w), err(w) */
        return v;
    }
    Type *t = value_type(v);
    if (!is_owner(t) || (v->kind != E_IDENT && !owner_place(v)))
        return v;
    Expr *at = new_expr(E_PREFIX, v->pos);
    at->op = "&";
    at->a = v;
    Expr *c = new_expr(E_CALL, v->pos);
    c->op = "element_copy";
    list_push(&c->items, at);
    c->type = unqualified(t);
    return c;
}

/* the postfix steps after e, with the temporaries they hold (#187) */
static Expr *parse_postfix_ops(Expr *e) {
    List temps = {0}, *saved = chain_temps;
    chain_temps = &temps;
    e = parse_postfix_steps(e);
    chain_temps = saved;
    return wrap_temps(e, &temps);
}

/* a primary and its postfix steps, a template's values among them, with
   the temporaries they hold (#187) */
static Expr *parse_postfix_chain(void) {
    List temps = {0}, *saved = chain_temps;
    chain_temps = &temps;
    Expr *e = parse_postfix_steps(parse_primary());
    chain_temps = saved;
    return wrap_temps(e, &temps);
}

/* ---------- d[k] as an Optional, x! and x?.m (#218) ---------- */

/* Does token b follow token a with nothing between them, as x! and x?. do? */
static bool adjacent(Token *a, Token *b) {
    return a->pos.file == b->pos.file && a->end_line == b->pos.line && a->pos.line == a->end_line &&
           b->pos.col == a->pos.col + (int)strlen(a->text);
}

/* Is t an Optional, T? */
static bool is_optional_type(Type *t) {
    Decl *r = t ? variant_record(t) : NULL;
    return r && !strncmp(r->name, "_kv_opt_", 8);
}

/* Does what follows d[k] make it a place, as before #218: an assignment,
   `++`, `--`, a member, an element, or `!`? Else it is read whole, an
   Optional */
static bool place_follows(void) {
    if (line_ends_expression())
        return false;
    static const char *ops[] = {".", "[", "^", "=", ":=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "~=", "<<=",
                                ">>=", "++", "--", "?\?=", "!!=", "**=", NULL}; /* d[k] ?\?= v, d[k] !!= v (#243) */
    for (int i = 0; ops[i]; i++)
        if (is_p(peek(), ops[i]))
            return true;
    return is_p(peek(), "!") && adjacent(&toks[cur - 1], peek());
}

/* d[k] read whole: some of a copy of its value, or none where k is missing */
static Expr *dict_lookup(Expr *x, Token *t) {
    Expr *l = new_expr(E_CALL, t->pos);
    l->op = "dict_lookup";
    l->a = x;
    l->type = optional_type(t, x->type->elem);
    return l;
}

/* x!: an Optional's value, or the end of the program, as x.some; d[k]! is
   the place d[k] was before #218 */
static Expr *unwrapped(Expr *e, Token *t) {
    if (e->kind == E_CALL && e->op && !strcmp(e->op, "dict_lookup"))
        return e->a;
    if (e->kind == E_INDEX && e->op && !strcmp(e->op, "dict"))
        return e; /* d[k]!, kept a place */
    Type *ty = value_type(e);
    if (!is_optional_type(ty))
        error_at(t->pos, "'!' unwraps an Optional, and this is %s: it is a value already", ty ? kelvin_type(ty) : "not one");
    Decl *tr = variant_record(ty);
    Var *c = case_named(tr, "some", NULL);
    if (is_owner(ty) && !owner_place(e)) /* as x.some, held (#187) */
        e = make_temp(e, "'!' of an Optional that an expression gives: bind it to a variable first");
    Expr *x = new_expr(E_FIELD, t->pos);
    x->a = e;
    x->text = "some";
    x->op = "case";
    x->type = c->type;
    x->target = tr;
    return x;
}

/* x?.m, x?.f(...), x?[i]: what follows `?`, of x's value, as an Optional,
   none where x is none, Swift's chaining; the rest of the chain is read
   here, of a hidden binding of x's value, which a Dictionary's entry is
   found for, d[k]?.m; an Optional the rest gives is not wrapped again */
static Expr *chained(Expr *e, Token *t) {
    bool dict = e->kind == E_CALL && e->op && !strcmp(e->op, "dict_lookup");
    Expr *src = dict ? e->a : e;
    Type *st = value_type(e);
    if (!is_optional_type(st))
        error_at(t->pos, "'?.' chains an Optional, and this is %s: write '.'", st ? kelvin_type(st) : "not one");
    Type *inner = dict ? src->type->elem : case_named(variant_record(st), "some", NULL)->type;
    if (!dict && is_owner(st) && !owner_place(src)) /* held (#187) */
        src = make_temp(src, "'?.' of an Optional that an expression gives: bind it to a variable first");
    char *name = strfmt("_kv_chain%d", ++temp_serial);
    declare_binding(name, inner, LET_VALUE);
    Expr *id = new_expr(E_IDENT, t->pos);
    id->text = name;
    Expr *body = parse_postfix_steps(id);
    Type *bt = value_type(body);
    if (!bt) /* a count's size_t, as a variable of it infers */
        bt = inferred_type(body, body->pos);
    if (!bt)
        error_at(t->pos, "what '?.' gives is a type only C sees, which no Optional holds");
    bool flat = is_optional_type(bt);
    if (!flat && is_owner(bt) && owner_place(body)) { /* a member that owns is copied out of the borrowed value */
        Expr *ref = new_expr(E_PREFIX, body->pos);
        ref->op = "&";
        ref->a = body;
        Expr *cp = new_expr(E_CALL, body->pos);
        cp->op = "element_copy";
        list_push(&cp->items, ref);
        cp->type = bt;
        body = cp;
    }
    Expr *c = new_expr(E_CALL, t->pos);
    c->op = dict ? (flat ? "chain_dict_flat" : "chain_dict") : (flat ? "chain_flat" : "chain");
    c->a = body;
    list_push(&c->items, src);
    c->text = name;
    c->from = inner;
    c->type = flat ? unqualified(bt) : optional_type(t, bt);
    return c;
}

/* v(...) of a variable whose type kelvinc sees is no function's (#620):
   a number, a struct, an owner, a pointer to data. Where the variable
   hides a function of its name, `let sqrt = 2.0; sqrt(sqrt)`, it says
   so; C would only say the type is not a function. A function type, an
   alias of one and a C typedef kelvinc does not see into are called as
   they are. */
static void reject_value_call(Expr *callee) {
    if (callee->kind != E_IDENT || binding_index(callee->text) < 0 || is_function_designator(callee))
        return;
    Type *t = value_type(callee);
    while (t && t->kind == T_TYPEOF)
        t = t->elem;
    if (!t || fn_typed(t))
        return;
    Decl *record;
    if (type_class(t, &record) == 'u')
        return;
    if (t->kind == T_PTR && t->elem && type_class(t->elem, &record) == 'u' && !is_cstr(t))
        return; /* a pointer to a C typedef, which may be a function type's */
    bool hides = false;
    for (int j = 0; j < functions.len && !hides; j++) {
        Decl *d = functions.data[j];
        hides = !d->recv && !d->op && !strcmp(d->name, callee->text);
    }
    if (hides)
        error_at(callee->pos, "'%s' is a variable here, of %s, which hides the function of its name: rename one "
                              "of them",
                 callee->text, kelvin_type(t));
    error_at(callee->pos, "'%s' is a variable of %s, not a function: what is called is a function or a variable "
                          "of a function type",
             callee->text, kelvin_type(t));
}

static Expr *parse_postfix_steps(Expr *e) {
    for (;;) {
        reject_valueless_args(e);
        if (line_ends_expression() || cur == postfix_stop)
            return e;
        Token *t = peek();
        if (is_p(t, "!") && cur > 0 && adjacent(&toks[cur - 1], t)) { /* x! (#218) */
            advance();
            e = unwrapped(e, t);
            continue;
        }
        if (is_p(t, "?") && cur > 0 && adjacent(&toks[cur - 1], t) && (is_p(&toks[cur + 1], ".") || is_p(&toks[cur + 1], "[")) &&
            adjacent(t, &toks[cur + 1])) { /* x?.m, x?[i] (#218) */
            advance();
            return chained(e, t);
        }
        /* a String is not indexed, but sliced, by a range written or a Range value (#377), seen once read */
        bool string_index = is_p(peek(), "[") && is_string(value_type(e)) && !bracket_is_slice(cur);
        Pos string_at = peek()->pos;
        if (is_p(peek(), "[") && is_bytes(value_type(e)) && !owner_place(e)) /* held (#187) */
            e = make_temp(e, "indexing a Bytes that an expression gives: bind it to a variable first");
        if (accept_p("[")) {
            bool saved = ident_annotation_ok;
            bool saved_brace = brace_ends_condition;
            ident_annotation_ok = true;
            brace_ends_condition = false;
            Expr *x = new_expr(E_INDEX, t->pos);
            x->a = e;
            bool slice = false, closed = false, by_range = false;
            if (is_p(peek(), "..<") || is_p(peek(), "...")) { /* [..<hi], [...hi] (#68) */
                slice = true;
                closed = is_p(peek(), "...");
                advance();
                x->c = parse_expr();
            } else {
                bool saved_slice = in_slice;
                in_slice = true;
                x->b = parse_expr();
                in_slice = saved_slice;
                Type *it = value_type(e);
                it = it ? unqualified(it) : NULL;
                bool builtin = it && (is_array_owner(it) || is_dict_owner(it) || is_string(it) || is_bytes(it) ||
                                      it->kind == T_ARRAY || it->kind == T_PTR); /* a subscript of the program may take more (#136) */
                if (builtin && x->b->kind == E_BINARY && x->b->op && !strcmp(x->b->op, ",") && !x->b->paren) { /* (#627) */
                    int n = 1;
                    for (Expr *c = x->b; c->kind == E_BINARY && c->op && !strcmp(c->op, ",") && !c->paren; c = c->a)
                        n++;
                    error_at(x->b->pos, "a subscript takes one index, and this gives %d: C's comma is no list of "
                                        "indices; a slice is [lo..<hi]",
                             n);
                }
                unsigned long long count, at;
                bool count_neg, at_neg;
                Type *at_t = value_type(e); /* as written: unqualified() makes an array the pointer C passes */
                while (at_t && at_t->kind == T_TYPEOF)
                    at_t = at_t->elem;
                if (at_t && at_t->kind == T_ARRAY && at_t->size && int_literal_value(at_t->size, &count, &count_neg) &&
                    int_literal_value(x->b, &at, &at_neg) && ((at_neg && at) || at >= count) &&
                    !is_p(peek(), "..<") && !is_p(peek(), "...")) {
                    /* a constant index outside a fixed array, which C only warns of (#661) */
                    bare_tags = true;
                    char *shown = kelvin_type(at_t);
                    bare_tags = false;
                    char *range = count ? strfmt("its indices are 0 to %llu", count - 1) : strfmt("it has none");
                    error_at(x->b->pos, "index %s%llu is %s %s: %s", at_neg ? "-" : "", at,
                             at_neg ? "before the start of" : "past the end of", shown, range);
                }
                if (is_range_literal(x->b) && !x->b->paren) { /* [lo..<hi], [lo...hi], [lo...] (#68), read as a range (#373) */
                    Expr *r = x->b;
                    slice = true;
                    closed = r->b && !strcmp(r->text, "...");
                    x->b = r->a;
                    x->c = r->b;
                } else if (is_range(value_type(x->b))) { /* xs[r] of a Range value (#377): its bounds, read at run time */
                    slice = by_range = true;
                }
                if (is_p(peek(), "..<") || is_p(peek(), "...")) { /* [lo..<hi], [lo...hi], [lo...] (#68) */
                    slice = true;
                    closed = is_p(peek(), "...");
                    advance();
                    if (!is_p(peek(), "]"))
                        x->c = parse_expr();
                    else if (!closed)
                        error_at(peek()->pos, "a slice to the end is written [lo...]; '..<' needs an end");
                    else
                        closed = false; /* [lo...] is lo..<count */
                }
            }
            ident_annotation_ok = saved;
            brace_ends_condition = saved_brace;
            if (string_index && !slice) { /* s[i] (#522): grapheme i, a new String, found by walking s */
                expect_p("]");
                Decl *r;
                char ic = expr_class(x->b, &r);
                if ((ic != 'i' && ic != 'u') || x->b->is_bool || bool_shape(x->b))
                    error_at(string_at, "s[i] is grapheme i of a String, i an integer, and this is %s",
                             value_type(x->b) ? kelvin_type(value_type(x->b)) : "no integer");
                if (!owner_place(e)) /* held (#187) */
                    e = make_temp(e, "indexing a String that an expression gives: bind it to a variable first");
                Expr *c = new_expr(E_CALL, t->pos);
                c->op = "string_grapheme";
                c->a = e;
                list_push(&c->items, x->b);
                c->type = base_type("String", t->pos);
                e = c;
                continue;
            }
            expect_p("]");
            {
                /* v[i], v[r, c] of a type with a subscript (#136): its getter,
                   chosen by the indices' types; it wins over #117's indexing */
                Decl *sr;
                Type *vt0 = value_type(e);
                char *gname = vt0 && type_class(unqualified(vt0), &sr) == 's' && sr && sr->name
                                  ? strfmt("%s.[]", sr->name)
                                  : NULL;
                if (gname && function_named(gname)) {
                    if (slice)
                        error_at(t->pos, "a slice is no subscript of %s: index it with v[i]", sr->name);
                    if (is_owner(vt0) && !owner_place(e)) /* held (#187) */
                        e = make_temp(e, "a subscript of an owner that an expression gives: bind it to a variable first");
                    List args = {0};
                    flatten_commas(x->b, &args);
                    Decl *chosen = choose_subscript(gname, &args, t->pos, sr->name);
                    for (int k = 0; k < args.len; k++) {
                        Var *pv = chosen->params.data[k + 1];
                        Type *pt = pv->type;
                        Expr *a = args.data[k];
                        pick_overload(a, pt);
                        a = optional_of(string_of_literal(a, pt), pt, a->pos);
                        if (pv->lent && is_owner(value_type(a)) && !owner_place(a)) /* lent (#510, #614): held, freed after */
                            a = make_temp(a, "an owner that an expression gives, lent to a subscript: bind it to a "
                                             "variable first");
                        else if (!pv->lent) /* one lent is its caller's */
                            move_argument(a, pt, strfmt("the subscript of %s", sr->name));
                        args.data[k] = a;
                    }
                    Expr *c = new_expr(E_CALL, t->pos);
                    c->a = e;
                    c->op = "subscript_get";
                    c->target = chosen;
                    c->items = args;
                    c->type = chosen->ret;
                    e = c;
                    continue;
                }
            }
            Decl *jr = tagged_record(value_type(e));
            if (jr) {
                /* v[k] of an enum with values (#117): through its case that is a
                   Dictionary for text, or an Array for an integer, as j["key"]
                   and j[i] of a JSON; checked as the case and the index are */
                Var *dc = NULL, *ac = NULL;
                for (int i = 0; i < jr->members.len; i++) {
                    Var *c = jr->members.data[i];
                    if (c->type && is_dict_owner(c->type) && !dc)
                        dc = c;
                    if (c->type && is_array_owner(c->type) && !ac)
                        ac = c;
                }
                Expr *k = x->b ? x->b : x->c;
                bool text = k && !slice && (is_text_expr(k) || is_string(value_type(k)) || is_bytes(value_type(k)));
                Var *c = text ? dc : ac;
                if (!c)
                    error_at(t->pos, "%s is not indexed with %s: %s", record_spelling(jr), text ? "text" : "an integer",
                             dc && !text  ? "its Dictionary case takes text"
                             : ac && text ? "its Array case takes an integer"
                                          : "no case of it is a Dictionary or an Array");
                Expr *f = new_expr(E_FIELD, t->pos);
                f->a = e;
                f->text = c->name;
                f->op = "case";
                f->type = c->type;
                f->target = jr;
                e = f;
                x->a = f;
            }
            if (bigint_bits_attr(e) && !slice) {
                /* b.bits[n] of a BigInt (#531): bit n where it is */
                e = bigint_bit_at(e->a, x->b, t->pos);
                continue;
            }
            if (e->kind == E_METHOD && e->op && !strcmp(e->op, "bit_int_bits") && !slice) {
                /* x.bits[n] (#530): bit n of the integer, a bool, with no Array made */
                e = int_bit_at(e->a, e->from, x->b, t->pos);
                continue;
            }
            if (slice) {
                /* xs[lo..<hi] (#68): a copy of the elements, or of a String's
                   codepoints, or of a Bytes's bytes, of a place */
                Type *st = value_type(e);
                if (!is_array_owner(st) && !is_string(st) && !is_bytes(st))
                    error_at(t->pos, "a slice [lo..<hi] is of an Array, a String or a Bytes, and this is %s",
                             st ? kelvin_type(st) : "not one");
                if (!owner_place(e)) { /* held (#187) */
                    e = make_temp(e, "a slice of an owner that an expression gives: bind it to a variable first");
                    x->a = e;
                }
                for (int k = 0; k < 2 && !by_range; k++) {
                    Expr *bound = k ? x->c : x->b;
                    Decl *r;
                    char c = bound ? expr_class(bound, &r) : 'i';
                    if (c != 'i' && c != 'u')
                        error_at(bound->pos, "a slice's bounds are integers, and this is %s",
                                 value_type(bound)    ? kelvin_type(value_type(bound))
                                 : literal_type(bound) ? literal_type(bound)
                                                       : "not one");
                }
                x->op = "slice";
                x->text = by_range ? "range" : closed ? "closed" : "open";
                x->type = unqualified(st);
                e = x;
                continue;
            }
            if ((is_bytes(value_type(e)) || is_array_owner(value_type(e)) || is_dict_owner(value_type(e))) &&
                !owner_place(e)) { /* held (#187) */
                e = make_temp(e, "'[]' of an owner that an expression gives: bind it to a variable first");
                x->a = e;
            }
            if (is_set_owner(value_type(e)))
                error_at(t->pos, "a Set is not indexed: test an element with '.has(x)', or walk it with 'for x in s'");
            if (is_dict_owner(value_type(e))) { /* d[k] of a Dictionary, checked (#65) */
                x->op = "dict";
                x->type = value_type(e);
                x->b = dict_key(x->b, x->type);
            }
            if (is_bytes(value_type(e)))
                x->op = "bytes"; /* b[i] of a Bytes is checked (#54) */
            if (is_array_owner(value_type(e))) { /* xs[i] of an Array too (#57) */
                x->op = "array";
                x->type = value_type(e);
            }
            e = x;
            if (x->op && !strcmp(x->op, "dict") && !place_follows())
                e = dict_lookup(x, t); /* d[k] read whole: an Optional (#218) */
        } else if (accept_p("(")) {
            bool saved = ident_annotation_ok;
            bool saved_brace = brace_ends_condition;
            ident_annotation_ok = true;
            brace_ends_condition = false;
            Expr *x = new_expr(E_CALL, t->pos);
            x->a = e;
            while (!is_p(peek(), ")")) {
                list_push(&x->items, is_p(peek(), "{") ? anon_arg(call_param_type(e, x->items.len), call_arity(e),
                                                                  x->items.len, e, false)
                                     : is_p(peek(), "[") && !x->items.len && bigint_callee(e)
                                         ? bools_literal("BigInt") /* BigInt([true, false]) (#531) */
                                         : parse_assign());
                if (!accept_p(","))
                    break;
            }
            ident_annotation_ok = saved;
            brace_ends_condition = saved_brace;
            expect_p(")");
            if (x->a->kind == E_IDENT &&
                (!strcmp(x->a->text, "ok") || !strcmp(x->a->text, "err") || !strcmp(x->a->text, "some")) &&
                !function_named(x->a->text) && binding_index(x->a->text) < 0 && x->items.len == 1) {
                /* ok(v), err(e): a Result's case where one is expected (#75); some(v), a word too, that
                   only a pattern takes (#224) */
                x->op = "word";
                e = x;
                continue;
            }
            reject_value_call(x->a);
            /* f(x) { ... }: a trailing anonymous function is the last
               argument (#32), except where `{` starts a body, as it does
               on the next line at the top level of a statement (#35) */
            if (is_p(peek(), "{") && !brace_ends_condition && !line_starts_statement()) {
                list_push(&x->items,
                          anon_arg(call_param_type(e, x->items.len), call_arity(e), x->items.len, e, true));
                if (at_statement_level())
                    trailing_end = cur;
            } else if (is_p(peek(), "{") && brace_ends_condition) {
                body_after_call = cur;
            } else if (is_p(peek(), "{")) {
                reject_trailing_on_next_line(call_param_type(e, x->items.len));
                block_after_call = cur;
            }
            codepoints_call(x);
            bigint_bools_call(x);
            check_print_args(x);
            resolve_call(x);
            for (int k = 0; k < x->items.len; k++) /* an overloaded function passed by name (#41) */
                pick_overload(x->items.data[k], x->target && k < x->target->params.len
                                                    ? ((Var *)x->target->params.data[k])->type
                                                    : call_param_type(e, k));
            e = x;
        } else if (accept_p(".")) {
            Token *name = peek();
            /* cstr is a keyword, but also the .cstr property and possibly
               a field of a C struct */
            char *member = is_kw(name, "cstr") || is_converter(name) || is_kw(name, "case") || is_kw(name, "union")
                               ? advance()->text /* .case of an enum with values (#61), .union of a Set (#71) */
                               : expect_ident("a member or method name");
            /* a `(` on the next line starts the next statement (#35) */
            bool call = is_p(peek(), "(") && !line_ends_expression();
            if (is_range(value_type(e))) { /* a Range's (#373): a Sequence's four, lazy and prefix; count and contains (#374); its bounds (#375) */
                bool fn_next = call || (is_p(peek(), "{") && !brace_ends_condition && !line_starts_statement());
                if (!strcmp(member, "prefix") && fn_next) {
                    e = parse_prefix(e, name, call);
                    continue;
                }
                if (!call && !strcmp(member, "lazy")) {
                    if (!is_p(peek(), ".") || (strcmp(peek2()->text, "map") && strcmp(peek2()->text, "filter")))
                        error_at(name->pos, "'.lazy' makes '.map' or '.filter' after it lazy: write 'r.lazy.map { ... }' "
                                            "or 'r.lazy.filter { ... }'");
                    advance();
                    Token *op = advance();
                    e = parse_iter_lazy(range_iter(e, NULL, name->pos), op, op->text);
                    continue;
                }
                if (!call && !strcmp(member, "isEmpty")) { /* r.isEmpty (#434): no values; one without an end has some */
                    Expr *x = new_expr(E_METHOD, name->pos);
                    x->a = e;
                    x->text = "isEmpty";
                    x->op = "range_empty";
                    x->from = unqualified(value_type(e));
                    x->type = base_type("bool", name->pos);
                    x->is_bool = true;
                    e = x;
                    continue;
                }
                if (!call && !strcmp(member, "count")) { /* r.count (#374): its values, a u64, as an Array's */
                    if (is_range_literal(e) && !e->b)
                        error_at(name->pos, "'.count' counts a Range to its end, and %s has none: take the first few, "
                                            "as in '.prefix(10).count'",
                                 e->a->kind == E_LITERAL ? strfmt("%s...", e->a->text) : "lo...");
                    Expr *x = new_expr(E_METHOD, name->pos);
                    x->a = e;
                    x->text = "count";
                    x->op = "range_count";
                    x->from = unqualified(value_type(e));
                    x->type = base_type("u64", name->pos);
                    e = x;
                    continue;
                }
                if (!call && (!strcmp(member, "lowerBound") || !strcmp(member, "upperBound"))) {
                    /* r.lowerBound, r.upperBound (#375): its bounds as written, of T, as Swift's; lo... has no
                       upper one */
                    bool upper = member[0] == 'u';
                    if (upper && is_range_literal(e) && !e->b)
                        error_at(name->pos, "'.upperBound' is a Range's end, and %s has none: its values go up to its "
                                            "type's largest",
                                 e->a->kind == E_LITERAL ? strfmt("%s...", e->a->text) : "lo...");
                    Expr *x = new_expr(E_METHOD, name->pos);
                    x->a = e;
                    x->text = member;
                    x->op = upper ? "range_upper" : "range_lower";
                    x->from = unqualified(value_type(e));
                    x->type = x->from->elem;
                    e = x;
                    continue;
                }
                if (call && !strcmp(member, "reversed")) { /* r.reversed() (#378): an Iterator<T> from its last value down */
                    advance();
                    if (!is_p(peek(), ")"))
                        error_at(peek()->pos, "'.reversed()' takes nothing");
                    expect_p(")");
                    if (is_range_literal(e) && !e->b)
                        error_at(name->pos, "'.reversed()' walks a Range from its end, and %s has none: take the first "
                                            "few, as in '.prefix(10).reversed()'",
                                 e->a->kind == E_LITERAL ? strfmt("%s...", e->a->text) : "lo...");
                    Expr *x = range_iter(e, NULL, name->pos);
                    x->op = "range_iter_down";
                    x->text = "reversed";
                    x->target->lazy_op = "range_down";
                    e = x;
                    continue;
                }
                if (call && !strcmp(member, "stride")) {
                    /* r.stride(n) (#379): an Iterator<T> of every n-th value, from lo up, or of a negative n,
                       from its last value down; n is a T, as C converts it */
                    advance();
                    bool saved = ident_annotation_ok, saved_brace = brace_ends_condition;
                    ident_annotation_ok = true;
                    brace_ends_condition = false;
                    if (is_p(peek(), ")"))
                        error_at(peek()->pos, "'.stride' takes a step, an integer, as in 'r.stride(2)'");
                    Expr *v = parse_assign();
                    if (is_p(peek(), ":") && v->kind == E_IDENT)
                        error_at(peek()->pos, "'.stride' takes its step alone, as in 'r.stride(2)': Kelvin has no "
                                              "argument labels");
                    if (is_p(peek(), ","))
                        error_at(peek()->pos, "'.stride' takes one integer");
                    ident_annotation_ok = saved;
                    brace_ends_condition = saved_brace;
                    expect_p(")");
                    Decl *r;
                    char c = expr_class(v, &r);
                    bool flag = v->is_bool || bool_shape(v);
                    if (flag || (c != 'i' && c != 'u'))
                        error_at(v->pos, "'.stride' takes an integer, and this is %s",
                                 flag ? "a bool" : c == 'f' ? "a floating-point number" : value_type(v) ? kelvin_type(value_type(v)) : "not one");
                    Type *rt = unqualified(value_type(e));
                    Expr *lit = v->kind == E_PREFIX && !strcmp(v->op, "-") ? v->a : v;
                    bool negative = lit != v && lit->kind == E_LITERAL && isdigit((unsigned char)lit->text[0]);
                    if (lit == v && v->kind == E_LITERAL && !strcmp(v->text, "0"))
                        error_at(v->pos, "'.stride(0)' never moves: step by a number other than 0");
                    if (negative && rt->elem->name[0] == 'u')
                        error_at(v->pos, "a %s steps by a %s, which is never negative: walk it down with '.reversed()'",
                                 kelvin_type(rt), kelvin_type(rt->elem));
                    if (negative && is_range_literal(e) && !e->b)
                        error_at(name->pos, "'.stride(-%s)' walks a Range from its end, and %s has none: take the first "
                                            "few, as in '.prefix(10).stride(-%s)'",
                                 lit->text, e->a->kind == E_LITERAL ? strfmt("%s...", e->a->text) : "lo...", lit->text);
                    Expr *x = range_iter(e, NULL, name->pos);
                    x->op = "range_iter_stride";
                    x->text = "stride";
                    list_push(&x->items, v);
                    x->target->lazy_op = "range_stride";
                    e = x;
                    continue;
                }
                if (call && !strcmp(member, "contains")) { /* r.contains(x) (#374): whether x is one of its values */
                    advance();
                    bool saved = ident_annotation_ok, saved_brace = brace_ends_condition;
                    ident_annotation_ok = true;
                    brace_ends_condition = false;
                    if (is_p(peek(), ")"))
                        error_at(peek()->pos, "'.contains' takes an integer, as in 'r.contains(3)'");
                    Expr *v = parse_assign();
                    if (is_p(peek(), ","))
                        error_at(peek()->pos, "'.contains' takes one integer");
                    ident_annotation_ok = saved;
                    brace_ends_condition = saved_brace;
                    expect_p(")");
                    Decl *r;
                    char c = expr_class(v, &r);
                    bool flag = v->is_bool || bool_shape(v);
                    if (flag || (c != 'i' && c != 'u'))
                        error_at(v->pos, "'.contains' takes an integer, and this is %s",
                                 flag ? "a bool" : c == 'f' ? "a floating-point number" : value_type(v) ? kelvin_type(value_type(v)) : "not one");
                    Expr *x = new_expr(E_METHOD, name->pos);
                    x->a = e;
                    x->text = "contains";
                    x->op = "range_contains";
                    list_push(&x->items, v);
                    x->from = unqualified(value_type(e));
                    x->type = base_type("bool", name->pos);
                    x->is_bool = true;
                    e = x;
                    continue;
                }
                if ((!strcmp(member, "map") || !strcmp(member, "filter") || !strcmp(member, "reduce") ||
                     !strcmp(member, "flatMap")) && fn_next)
                    e = range_iter(e, member, name->pos); /* then the Iterator's, below */
                else if (strcmp(member, "pretty") && strcmp(member, "size"))
                    error_at(name->pos, "a Range has lowerBound, upperBound, count, contains, map, filter, reduce, "
                                        "flatMap, lazy, prefix, reversed and stride, and '.%s' is none of them",
                             member);
            }
            if (call && (!strcmp(member, "flip") || !strcmp(member, "bit"))) {
                Expr *x = bit_method(e, name, member); /* b.flip() (#454), x.bits[n].flip() (#530) */
                if (x) {
                    e = x;
                    continue;
                }
            }
            if (!call && !strcmp(member, "bits")) {
                Expr *x = int_bits(e, name); /* x.bits of an integer (#530) */
                if (x) {
                    e = x;
                    continue;
                }
            }
            if (call && !strcmp(member, "pow") && power_class(e) == 'i' && !e->is_bool) {
                e = pow_method(e, name); /* b.pow(e), b.pow(e, m) of an integer (#380) */
                continue;
            }
            if (call && !strcmp(member, "next") && is_iter(value_type(e))) { /* it.next() of an Iterator (#325) */
                advance();
                expect_p(")");
                reject_var_method_receiver(e, member, name->pos);
                Expr *x = new_expr(E_METHOD, name->pos);
                x->a = e;
                x->text = "next";
                x->op = "iter_next";
                x->type = iter_builtin_next(value_type(e))->ret;
                e = x;
                continue;
            }
            if (!call && !strcmp(member, "lazy") && is_iter(value_type(e))) { /* it.lazy.map(f) of an Iterator (#327) */
                if (!is_p(peek(), ".") || (strcmp(peek2()->text, "map") && strcmp(peek2()->text, "filter")))
                    error_at(name->pos, "'.lazy' makes '.map' or '.filter' after it lazy: write 'it.lazy.map { ... }' "
                                        "or 'it.lazy.filter { ... }'");
                advance();
                Token *op = advance();
                e = parse_iter_lazy(e, op, op->text);
                continue;
            }
            Decl *lazy_rec = NULL;
            if (!call && !strcmp(member, "lazy") && iterator_next(value_type(e)) && !sequence_maker(value_type(e)) &&
                !method_named(e, member) && !(expr_class(e, &lazy_rec) == 's' && record_has_field(lazy_rec, member)))
                error_at(name->pos, "'.lazy' is a Sequence's, whose makeIterator gives a fresh iterator each time, and "
                                    "this is an iterator: give its type a 'let makeIterator()', or walk it with for (#323)");
            if (!call && !strcmp(member, "lazy") && sequence_maker(value_type(e)) && !method_named(e, member) &&
                !(expr_class(e, &lazy_rec) == 's' && record_has_field(lazy_rec, member))) {
                /* s.lazy.map(f), s.lazy.filter(f) (#323): a lazy Sequence */
                if (!is_p(peek(), ".") || (strcmp(peek2()->text, "map") && strcmp(peek2()->text, "filter")))
                    error_at(name->pos, "'.lazy' makes '.map' or '.filter' after it lazy: write 's.lazy.map { ... }' "
                                        "or 's.lazy.filter { ... }'");
                advance();
                Token *op = advance();
                if (is_owner(value_type(e)) && !owner_place(e)) /* held, then moved in (#187) */
                    e = make_temp(e, "a Sequence that an expression gives: bind it to a variable first");
                e = parse_lazy_op(e, op, op->text);
                continue;
            }
            Decl *lazy_of = NULL;
            if (value_type(e) && type_class(value_type(e), &lazy_of) == 's' && lazy_of && lazy_of->lazy && (!strcmp(member, "map") || !strcmp(member, "filter")) &&
                (call || (is_p(peek(), "{") && !brace_ends_condition && !line_starts_statement()))) {
                e = parse_lazy_op(e, name, member); /* a lazy Sequence's own map and filter are lazy (#323) */
                continue;
            }
            if (!strcmp(member, "prefix") && !method_named(e, member) && prefix_receiver(value_type(e)) &&
                (call || (is_p(peek(), "{") && !brace_ends_condition && !line_starts_statement()))) {
                e = parse_prefix(e, name, call); /* xs.prefix(n), xs.prefix { ... } (#372) */
                continue;
            }
            if (!strcmp(member, "pretty")) {
                /* v.pretty (#124): the value's text indented, a line for each
                   item of a [] or {}, as a String; where print shows it, it
                   is printed where it stands. A field of that name wins */
                Decl *record;
                Type *vt = shown_array(shown_value_type(e)) ? shown_value_type(e) : value_type(e); /* (#481) */
                bool field = type_class(vt, &record) == 's' && record_has_field(record, member);
                if (!field) {
                    if (!showable(vt))
                        error_at(name->pos, "'.pretty' is the text, indented, of a struct, an enum with values, an "
                                            "Optional, a Result, an Array, a Dictionary, a Set or a fixed array; this is "
                                            "%s, whose text is '.cstr'",
                                 vt ? kelvin_type(vt) : "a value kelvinc cannot see");
                    if (is_owner(vt) && !owner_place(e)) /* held (#187) */
                        e = make_temp(e, "'.pretty' of an owner that an expression gives: bind it to a variable first");
                    Expr *x = new_expr(E_PROPERTY, name->pos);
                    x->a = e;
                    x->text = "pretty";
                    x->op = "pretty";
                    x->recv_type = shown_array(vt) ? own_unqualified(vt) : unqualified(vt);
                    x->type = base_type("String", name->pos);
                    x->c = shown_array(vt) ? shown_count(e) : NULL; /* (#481) */
                    if (call) {
                        /* x.pretty(n) (#127): n spaces a level, 0 to 10, as JS
                           clamps JSON.stringify's space; a literal is checked */
                        advance();
                        if (is_p(peek(), ")"))
                            error_at(peek()->pos, "'.pretty(n)' takes the spaces a level, an integer from 0 to 10; "
                                                  "two is '.pretty'");
                        Expr *w = parse_assign();
                        expect_p(")");
                        Decl *wr;
                        char wc = expr_class(w, &wr);
                        if ((wc != 'i' && wc != 'u') || is_text_expr(w))
                            error_at(w->pos, "'.pretty(n)' takes the spaces a level, an integer from 0 to 10, and this "
                                             "is %s",
                                     is_text_expr(w) ? "text" : value_type(w) ? kelvin_type(value_type(w)) : "not one");
                        if (w->kind == E_LITERAL && (strtoll(w->text, NULL, 0) < 0 || strtoll(w->text, NULL, 0) > 10))
                            error_at(w->pos, "'.pretty(n)' indents 0 to 10 spaces a level, as JSON.stringify's space "
                                             "does, and this is %s",
                                     w->text);
                        x->b = w;
                    }
                    e = x;
                    continue;
                }
            }
            if (call && is_converter(name) && !converter_is_field(e, member))
                error_at(name->pos, "'.%s' takes no arguments: read text in a base with %s(text, base)", member,
                         member);
            if (call && !is_method_name(member)) { /* a function of the type is called by the type's name (#111) */
                Decl *record;
                if (expr_class(e, &record) == 's' && record && record->name &&
                    function_named(strfmt("%s.%s", record->name, member)))
                    error_at(name->pos, "'%s' is a function of %s, not a method: call it as %s.%s(...)", member,
                             record->name, record->name, member);
            }
            if (call && (!strcmp(member, "toString") || !strcmp(member, "fmt")) && !is_method_name(member)) {
                /* a field of that name that kelvinc can see, or one of a
                   struct it cannot see, is called as in C */
                Decl *record;
                char c = expr_class(e, &record);
                if (c != 'c' && c != 'u' && !(c == 's' && record_has_field(record, member)))
                    error_at(name->pos, "%s() " SHELVED_HINT, member);
            }
            Decl *tr = tagged_record(value_type(e)); /* an enum with values (#61) */
            Decl *vr = variant_record(value_type(e));
            if (vr && (call || (is_p(peek(), "{") && !brace_ends_condition && !line_starts_statement())) &&
                (!strcmp(member, "map") || !strcmp(member, "mapErr") || !strcmp(member, "flatMap")) &&
                !method_named(e, member)) {
                /* x.map(f), x.map { ... } (#80): a U? or a Result<U, E> of f's
                   result, of the value when that is the case; r.mapErr(g) a
                   Result<T, F> of g's, of the err; x.flatMap(f) (#81) f's own
                   U? or Result<U, E>, of the value */
                bool to_err = !strcmp(member, "mapErr"), flat = !strcmp(member, "flatMap");
                Type *vt = unqualified(value_type(e));
                int vc = value_case(vr);
                if (to_err && optional_record(vt))
                    error_at(name->pos, "'.mapErr' is a Result's: an Optional's none carries nothing to map");
                Var *from = vr->members.data[to_err ? 1 - vc : vc];
                Type *ctx = xcalloc(1, sizeof *ctx);
                ctx->kind = T_FUNC;
                ctx->pos = name->pos;
                list_push(&ctx->params, from->type);
                Expr *x = new_expr(E_METHOD, name->pos);
                x->a = e;
                x->text = member;
                Expr *f;
                if (call) {
                    advance();
                    bool saved = ident_annotation_ok, saved_brace = brace_ends_condition;
                    ident_annotation_ok = true;
                    brace_ends_condition = false;
                    if (is_p(peek(), ")"))
                        error_at(peek()->pos, "'.%s' takes a function of the %s: write '.%s(f)' or '.%s { ... }'", member,
                                 from->name, member, member);
                    infer_anon_result = true;
                    f = is_p(peek(), "{") ? anon_arg(ctx, 1, 0, x, false) : parse_assign();
                    infer_anon_result = false;
                    if (is_p(peek(), ","))
                        error_at(peek()->pos, "'.%s' takes one function", member);
                    ident_annotation_ok = saved;
                    brace_ends_condition = saved_brace;
                    expect_p(")");
                    if (is_p(peek(), "{") && !brace_ends_condition && !line_starts_statement())
                        error_at(peek()->pos, "'.%s' takes one function, and this would be a second", member);
                } else {
                    infer_anon_result = true;
                    f = anon_arg(ctx, 1, 0, x, true);
                    infer_anon_result = false;
                    if (at_statement_level())
                        trailing_end = cur;
                }
                Type *ft = value_type(f);
                if (!ft || ft->kind != T_FUNC || ft->params.len != 1 || !ft->elem)
                    error_at(f->pos, "'.%s' takes a function of one parameter, the %s, with a result, and this is %s", member,
                             from->name, ft ? kelvin_type(ft) : "not one");
                if (strcmp(kelvin_type(unqualified(ft->params.data[0])), kelvin_type(from->type)))
                    error_at(f->pos, "'.%s' calls its function with the %s, %s, and this takes %s", member, from->name,
                             kelvin_type(from->type), kelvin_type(ft->params.data[0]));
                if (is_owner(vt) && owner_place(e))
                    error_at(name->pos, "'.%s' would move the %s out of %s, which keeps it: map the call itself, or '%s.copy()'",
                             member, from->name, e->kind == E_IDENT ? strfmt("'%s'", e->text) : "it",
                             e->kind == E_IDENT ? e->text : "...");
                Type *u = unqualified(ft->elem);
                Var *other = vr->members.data[to_err ? vc : 1 - vc];
                if (flat) {
                    /* f gives the new value itself: an Optional's, or a Result's with the same err */
                    Decl *fr = variant_record(u);
                    bool opt = optional_record(vt) != NULL;
                    if (!fr || (optional_record(u) != NULL) != opt ||
                        (!opt && strcmp(kelvin_type(((Var *)fr->members.data[1])->type), kelvin_type(other->type))))
                        error_at(f->pos, "'.flatMap' takes a function that gives %s, and this gives %s",
                                 opt ? "an Optional, a U?" : strfmt("a Result<U, %s>", kelvin_type(other->type)),
                                 kelvin_type(u));
                    x->type = u;
                } else {
                    x->type = optional_record(vt) ? variant_type(name, "opt", u, NULL)
                              : to_err            ? variant_type(name, "res", other->type, u)
                                                  : variant_type(name, "res", u, other->type);
                }
                x->op = flat ? "flat_map" : to_err ? "map_err" : "map";
                list_push(&x->items, f);
                x->from = vt;
                x->target = vr;
                e = x;
                continue;
            }
            bool with_key = !strcmp(member, "mapWithKey") || !strcmp(member, "filterWithKey") ||
                            !strcmp(member, "reduceWithKey") || !strcmp(member, "flatMapWithKey"); /* (#241, #308) */
            if (with_key && value_type(e) &&
                (is_array_owner(unqualified(value_type(e))) || is_set_owner(unqualified(value_type(e))))) /* a Set's (#307) */
                error_at(name->pos, "%s has no '.%s': it is a Dictionary's, whose function takes each key; "
                                    "write '.%.*s'",
                         is_set_owner(unqualified(value_type(e))) ? "a Set" : "an Array", member,
                         (int)(strlen(member) - 7), member);
            bool array_search = !strcmp(member, "firstIndex") || !strcmp(member, "lastIndex");
            bool dict_search = !strcmp(member, "firstKey") || !strcmp(member, "lastKey") ||
                               !strcmp(member, "containsWithKey") || !strcmp(member, "firstKeyWithKey") ||
                               !strcmp(member, "lastKeyWithKey"); /* (#249) */
            if ((array_search || dict_search) && value_type(e) &&
                (array_search ? is_dict_owner(unqualified(value_type(e))) : is_array_owner(unqualified(value_type(e)))))
                error_at(name->pos, array_search ? "a Dictionary has no '.%s': its values are found by key, '.%s'"
                                                 : "an Array has no '.%s': it is a Dictionary's; an Array's is '.%s'",
                         member,
                         !strncmp(member, "contains", 8) ? "contains"
                         : !strncmp(member, "first", 5)  ? (array_search ? "firstKey" : "firstIndex")
                                                         : (array_search ? "lastKey" : "lastIndex"));
            if ((!strcmp(member, "contains") || array_search || dict_search) && value_type(e) &&
                (is_array_owner(unqualified(value_type(e))) || is_dict_owner(unqualified(value_type(e)))) &&
                (call || (is_p(peek(), "{") && !brace_ends_condition && !line_starts_statement()))) {
                /* xs.contains(x), xs.firstIndex(x), xs.lastIndex(x) (#248): is x
                   there, by the elements' ==, and where first or last, an
                   i64?; of a function, xs.contains { $0 > 2 }, the elements
                   it says true for, each lent as filter's are (#244). x is
                   looked at, not moved, and one an expression gives is held;
                   an Array an expression gives is held and freed after.
                   d.contains(v), d.firstKey(v), d.lastKey(v) (#249) the same of
                   a Dictionary's values, in the order added, the key a K?, a
                   copy; containsWithKey and the rest take a function of each
                   key, a String's as its cstr, lent, and its value, as #241's */
                Type *at = unqualified(value_type(e));
                bool dict = is_dict_owner(at), with_key = strstr(member, "WithKey") != NULL;
                Type *kt = with_key ? (!strcmp(at->key->name, "String") ? cstr_type(name->pos) : at->key) : NULL;
                const char *each = dict ? "value" : "element";
                int arity = with_key ? 2 : 1;
                const char *me = strfmt("'.%s'", member);
                bool temporary = !owner_place(e);
                Expr *x = new_expr(E_METHOD, name->pos);
                x->a = e;
                x->text = member;
                Type *ctx = xcalloc(1, sizeof *ctx);
                ctx->kind = T_FUNC;
                ctx->pos = name->pos;
                if (kt)
                    list_push(&ctx->params, kt);
                list_push(&ctx->params, at->elem);
                ctx->elem = base_type("bool", name->pos);
                Expr *f = NULL, *v = NULL;
                List held = {0};
                bool saved = ident_annotation_ok, saved_brace = brace_ends_condition;
                lend_anon_from = 0; /* the elements lent (#244) */
                if (call) {
                    advance();
                    ident_annotation_ok = true;
                    brace_ends_condition = false;
                    if (is_p(peek(), ")"))
                        error_at(peek()->pos,
                                 kt ? "%s takes a function of a key and its value: '.%s { k, v in ... }'"
                                    : "%s takes the %s to look for, '.%s(x)', or a function that says which, "
                                      "'.%s { $0 > 0 }'",
                                 me, kt ? member : each, member, member);
                    if (is_p(peek(), "{")) {
                        bool_anon_result = me;
                        f = anon_arg(ctx, arity, 0, x, false);
                        bool_anon_result = NULL;
                    } else {
                        v = parse_assign();
                        Type *vt = value_type(v);
                        if (kt || (vt && unqualified(vt)->kind == T_FUNC && unqualified(at->elem)->kind != T_FUNC))
                            f = v, v = NULL;
                    }
                    if (is_p(peek(), ","))
                        error_at(peek()->pos, "%s takes one %s to look for, or one function", me, each);
                    ident_annotation_ok = saved;
                    brace_ends_condition = saved_brace;
                    expect_p(")");
                    if (is_p(peek(), "{") && !brace_ends_condition && !line_starts_statement())
                        error_at(peek()->pos, "%s takes one function, and this would be a second", me);
                } else {
                    bool_anon_result = me;
                    f = anon_arg(ctx, arity, 0, x, true);
                    bool_anon_result = NULL;
                    if (at_statement_level())
                        trailing_end = cur;
                }
                lend_anon_from = -1;
                if (f) {
                    Type *ft = value_type(f);
                    if (!ft || ft->kind != T_FUNC || ft->params.len != arity || !ft->elem)
                        error_at(f->pos, "%s takes a function of %s, with a result, and this is %s", me,
                                 kt ? "two parameters, a key and its value" : strfmt("one parameter, a%s %s", dict ? "" : "n", each),
                                 ft ? kelvin_type(ft) : "not one");
                    if (kt && strcmp(kelvin_type(unqualified(ft->params.data[0])), kelvin_type(kt)))
                        error_at(f->pos, "%s calls its function with each key, %s, and this takes %s", me, kelvin_type(kt),
                                 kelvin_type(ft->params.data[0]));
                    if (strcmp(kelvin_type(unqualified(ft->params.data[arity - 1])), kelvin_type(at->elem)))
                        error_at(f->pos, "%s calls its function with each %s, %s, and this takes %s", me, each,
                                 kelvin_type(at->elem), kelvin_type(ft->params.data[arity - 1]));
                    if (strcmp(kelvin_type(unqualified(ft->elem)), "bool"))
                        error_at(f->pos, "%s takes a function that says whether a%s %s is the one, a bool, and "
                                         "this gives %s",
                                 me, dict ? "" : "n", kt ? "key and its value" : each, kelvin_type(ft->elem));
                    list_push(&x->items, f);
                } else {
                    if (!eq_type(at->elem)) {
                        bare_tags = true;
                        char *ak = kelvin_type(at), *ek = kelvin_type(at->elem);
                        bare_tags = false;
                        error_at(v->pos, "%s of %s compares the %ss, and %s has no '==': give a function that "
                                         "says which, '.%s { ... }'",
                                 me, ak, each, ek, member);
                    }
                    pick_overload(v, at->elem);
                    v = optional_of(string_of_literal(drop_cstr(v, at->elem), at->elem), at->elem, v->pos);
                    bare_tags = true;
                    char *lead = strfmt("%s of %s looks for", me, kelvin_type(at));
                    bare_tags = false;
                    check_typed_value(v, at->elem, lead, v->pos);
                    Type *vt = value_type(v);
                    if (vt && is_owner(unqualified(vt)) && !owner_place(v))
                        v = hold_operand(v, &held);
                    list_push(&x->items, v);
                }
                bool contains = !strncmp(member, "contains", 8);
                x->type = contains ? base_type("bool", name->pos)
                                   : optional_type(name, dict ? at->key : base_type("i64", name->pos));
                x->is_bool = contains;
                x->from = at;
                x->op = strfmt("%s_%s%s%s", dict ? "dict" : "array", member, temporary ? "_tmp" : "",
                               f ? lends_param(f, arity - 1) ? "_fn_lent" : "_fn" : "");
                e = wrap_temps(x, &held);
                continue;
            }
            if ((!strcmp(member, "map") || !strcmp(member, "filter") || !strcmp(member, "reduce") ||
                 !strcmp(member, "flatMap")) &&
                (call || (is_p(peek(), "{") && !brace_ends_condition && !line_starts_statement())) &&
                !method_named(e, member) && sequence_maker(value_type(e))) { /* a Sequence's (#321) */
                if (is_owner(value_type(e)) && !owner_place(e)) /* held (#187) */
                    e = make_temp(e, "a Sequence that an expression gives: bind it to a variable first");
                Expr *it = sequence_iterator(e, sequence_maker(value_type(e)), name->pos);
                e = iterator_array(it, iterator_next(value_type(it)), name);
            } else if ((!strcmp(member, "map") || !strcmp(member, "filter") || !strcmp(member, "reduce") ||
                        !strcmp(member, "flatMap")) &&
                       (call || (is_p(peek(), "{") && !brace_ends_condition && !line_starts_statement())) &&
                       !method_named(e, member) && iterator_next(value_type(e)))
                e = iterator_array(e, iterator_next(value_type(e)), name); /* an iterator's (#319) */
            if ((!strcmp(member, "map") || !strcmp(member, "filter") || !strcmp(member, "reduce") ||
                 !strcmp(member, "flatMap") || with_key) &&
                value_type(e) &&
                ((!with_key && (is_array_owner(unqualified(value_type(e))) || is_set_owner(unqualified(value_type(e))))) ||
                 is_dict_owner(unqualified(value_type(e)))) &&
                (call || (is_p(peek(), "{") && !brace_ends_condition && !line_starts_statement()))) {
                /* xs.map(f), xs.map { ... } (#182): an Array<U> of f of each
                   element, U f's result, whatever it is; xs.filter { ... } (#184)
                   an Array<T> of the elements f says true for; xs.reduce(init)
                   { ... } (#184) the value of f of the value so far and each
                   element, from init, of init's type. An element that is an
                   owner is given to f as a copy, which f owns; an Array an
                   expression gives is held and freed after (#183) */
                bool is_map = !strncmp(member, "map", 3), is_filter = !strncmp(member, "filter", 6);
                /* xs.flatMap, d.flatMap, s.flatMap (#308): f gives an Array, a
                   Dictionary or a Set, as the receiver is, for each element,
                   and the results are one: concatenated, merged in the order
                   added, a later entry winning, as d[k] = v, or unioned */
                bool is_flat = !strncmp(member, "flatMap", 7);
                Type *at = unqualified(value_type(e));
                /* d.mapWithKey, d.filterWithKey, d.reduceWithKey (#241): the
                   function takes each key before its value, a String's as
                   its text, a cstr, lent; map's still gives the new value
                   alone, of the same key */
                Type *kt = with_key ? (!strcmp(at->key->name, "String") ? cstr_type(name->pos) : at->key) : NULL;
                const char *me = strfmt("'.%s'", member);
                /* of a Dictionary (#238), the values alone, as a sparse Array's:
                   map keeps the keys, filter drops the entries whose value
                   it says false for, reduce folds the values in the order
                   added */
                bool dict = is_dict_owner(at);
                /* of a Set (#307), its elements in the order added: map makes a
                   Set of what f gives, filter keeps the elements f says true
                   for, reduce folds them */
                bool set = is_set_owner(at);
                const char *each = dict ? "value" : "element";
                bool temporary = !owner_place(e);
                Expr *x = new_expr(E_METHOD, name->pos);
                x->a = e;
                x->text = member;
                Expr *f = NULL, *init = NULL;
                Type *acc = NULL;
                bool saved = ident_annotation_ok, saved_brace = brace_ends_condition;
                if (!is_map && !is_filter && !is_flat) {
                    if (!call)
                        error_at(name->pos, "%s takes the value to start from: write '.%s(init) { ... }' or "
                                            "'.%s(init, f)'",
                                 me, member, member);
                    advance();
                    ident_annotation_ok = true;
                    brace_ends_condition = false;
                    if (is_p(peek(), ")") || is_p(peek(), "{"))
                        error_at(peek()->pos, "%s takes the value to start from first: '.%s(0) { %s }'", me, member,
                                 with_key ? "acc, k, v in acc + v" : "$0 + $1");
                    init = parse_assign();
                    acc = value_type(init) ? unqualified(value_type(init)) : arg_type(init);
                    if (!acc)
                        error_at(init->pos, "%s starts from a value of a type kelvinc sees: write it, as in "
                                            "'0 as int64' or 'x:T'",
                                 me);
                }
                Type *ctx = xcalloc(1, sizeof *ctx);
                ctx->kind = T_FUNC;
                ctx->pos = name->pos;
                if (acc)
                    list_push(&ctx->params, acc);
                if (kt)
                    list_push(&ctx->params, kt);
                list_push(&ctx->params, at->elem);
                ctx->elem = is_filter ? base_type("bool", name->pos) : acc; /* map's is inferred */
                int arity = (acc ? 2 : 1) + (kt ? 1 : 0);
                if (acc) { /* after init: ', f)' or ')' and a trailing function */
                    lend_anon_from = 1; /* the elements lent, the value so far moved in (#244) */
                    if (accept_p(",")) {
                        f = is_p(peek(), "{") ? anon_arg(ctx, arity, 1, x, false) : parse_assign();
                        expect_p(")");
                    } else {
                        expect_p(")");
                        if (!is_p(peek(), "{") || brace_ends_condition || line_starts_statement())
                            error_at(peek()->pos, "'.%s(init)' takes a function after it: '.%s(0) { %s }'", member, member,
                                     with_key ? "acc, k, v in acc + v" : "$0 + $1");
                        f = anon_arg(ctx, arity, 1, x, true);
                        if (at_statement_level())
                            trailing_end = cur;
                    }
                    ident_annotation_ok = saved;
                    brace_ends_condition = saved_brace;
                } else if (call) {
                    advance();
                    ident_annotation_ok = true;
                    brace_ends_condition = false;
                    if (is_p(peek(), ")"))
                        error_at(peek()->pos, "'.%s' takes a function of %s: write '.%s(f)' or '.%s { ... }'", member,
                                 kt ? "a key and a value" : dict ? "a value" : "an element", member, member);
                    infer_anon_result = is_map || is_flat;
                    bool_anon_result = is_filter ? me : NULL; /* (#239) */
                    lend_anon_from = 0; /* the elements lent (#244) */
                    f = is_p(peek(), "{") ? anon_arg(ctx, arity, 0, x, false) : parse_assign();
                    infer_anon_result = false;
                    bool_anon_result = NULL;
                    if (is_p(peek(), ","))
                        error_at(peek()->pos, "'.%s' takes one function", member);
                    ident_annotation_ok = saved;
                    brace_ends_condition = saved_brace;
                    expect_p(")");
                    if (is_p(peek(), "{") && !brace_ends_condition && !line_starts_statement())
                        error_at(peek()->pos, "'.%s' takes one function, and this would be a second", member);
                } else {
                    infer_anon_result = is_map || is_flat;
                    bool_anon_result = is_filter ? me : NULL; /* (#239) */
                    lend_anon_from = 0; /* (#244) */
                    f = anon_arg(ctx, arity, 0, x, true);
                    infer_anon_result = false;
                    bool_anon_result = NULL;
                    if (at_statement_level())
                        trailing_end = cur;
                }
                Type *ft = value_type(f);
                if (!ft || ft->kind != T_FUNC || ft->params.len != arity || !ft->elem)
                    error_at(f->pos, "'.%s' takes a function of %s, with a result, and this is %s", member,
                             acc && kt ? "three parameters, the value so far, a key and its value"
                             : kt      ? "two parameters, a key and its value"
                             : acc     ? strfmt("two parameters, the value so far and %s %s", dict ? "a" : "an", each)
                                       : strfmt("one parameter, %s %s", dict ? "a" : "an", each),
                             ft ? kelvin_type(ft) : "not one");
                if (kt && strcmp(kelvin_type(unqualified(ft->params.data[arity - 2])), kelvin_type(kt)))
                    error_at(f->pos, "'.%s' calls its function with each key, %s, and this takes %s", member,
                             kelvin_type(kt), kelvin_type(ft->params.data[arity - 2]));
                if (strcmp(kelvin_type(unqualified(ft->params.data[arity - 1])), kelvin_type(at->elem)))
                    error_at(f->pos, "'.%s' calls its function with each %s, %s, and this takes %s", member, each,
                             kelvin_type(at->elem), kelvin_type(ft->params.data[arity - 1]));
                if (is_filter && strcmp(kelvin_type(unqualified(ft->elem)), "bool"))
                    error_at(f->pos, "%s takes a function that says whether to keep %s %s, a bool, and this "
                                     "gives %s",
                             me, dict ? "a" : "an", kt ? "an entry" : dict ? "an entry by its value" : each,
                             kelvin_type(ft->elem));
                if (acc && (strcmp(kelvin_type(unqualified(ft->params.data[0])), kelvin_type(acc)) ||
                            strcmp(kelvin_type(unqualified(ft->elem)), kelvin_type(acc))))
                    error_at(f->pos, "%s calls its function with the value so far, %s, and keeps what it gives, "
                                     "and this is %s",
                             me, kelvin_type(acc), kelvin_type(ft));
                if (init)
                    move_argument(init, acc, me); /* an owner to start from moves in (O5) */
                if (is_flat) { /* f gives one of the receiver's kind (#308) */
                    Type *u = unqualified(ft->elem);
                    const char *kind = set ? "a Set" : dict ? "a Dictionary" : "an Array";
                    if (!(set ? is_set_owner(u) : dict ? is_dict_owner(u) : is_array_owner(u)))
                        error_at(f->pos, "'.%s' of %s takes a function that gives %s, and joins them into one; this "
                                         "gives %s, which '.%s' takes",
                                 member, kind, kind, kelvin_type(u), with_key ? "mapWithKey" : "map");
                }
                if (is_map && set) { /* a Set's elements are integers or Strings (#71) */
                    Type *u = unqualified(ft->elem);
                    static const char *ints[] = {"i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", NULL};
                    bool fits = is_string(u);
                    for (int i = 0; !fits && u->kind == T_BASE && ints[i]; i++)
                        fits = !strcmp(u->name, ints[i]);
                    if (!fits)
                        error_at(f->pos, "'.map' of a Set makes a Set, whose elements are integers or Strings, and this "
                                         "gives %s%s",
                                 kelvin_type(u), is_cstr(u) ? ": make it a String" : ": map its elements, 's.elements.map'");
                }
                x->type = is_flat ? unqualified(ft->elem)
                          : is_map ? (set    ? set_type(name, unqualified(ft->elem))
                                    : dict ? dict_type(name, at->key, unqualified(ft->elem))
                                           : array_type(name, unqualified(ft->elem)))
                          : is_filter ? at
                                      : acc;
                lend_anon_from = -1;
                /* an anonymous function is lent each element; a named one owns its parameter, so gets a copy (#244) */
                x->op = strfmt("%s_%s%s%s", set ? "set" : dict ? "dict" : "array", member, temporary ? "_tmp" : "",
                               lends_param(f, arity - 1) ? "_lent" : "");
                x->from = at;
                list_push(&x->items, f);
                if (init)
                    list_push(&x->items, init);
                e = x;
                continue;
            }
            if ((!strcmp(member, "merge") || !strcmp(member, "merging")) && call && value_type(e) &&
                is_dict_owner(unqualified(value_type(e)))) {
                /* d.merge(&e) in place, d.merging(&e) a new Dictionary (#236):
                   e's entries added, copied; where a key is in both, the
                   function, trailing or after a comma, of the value d holds
                   and a copy of e's, which it owns, gives the one kept, else
                   e's wins. e by value moves in and is freed after */
                bool in_place = !strcmp(member, "merge");
                Type *dt = unqualified(value_type(e));
                bool temporary = !owner_place(e);
                if (in_place && temporary)
                    error_at(name->pos, "'.merge' changes a Dictionary in place, and this one an expression gives would "
                                        "be lost: bind it, or write '.merging(...)'");
                if (in_place && let_target(e))
                    error_at(name->pos, "'%s' is a let and cannot change; declare it with var, or write '.merging(...)'",
                             let_target(e));
                if (in_place)
                    reject_const_change(e, name->pos); /* through a read-only borrow (#273) */
                advance();
                bool saved = ident_annotation_ok, saved_brace = brace_ends_condition;
                ident_annotation_ok = true;
                brace_ends_condition = false;
                if (is_p(peek(), ")"))
                    error_at(peek()->pos, "'.%s' takes the Dictionary to merge: '.%s(&e)', and a function where keys "
                                          "meet, '.%s(&e) { a, b in ... }'",
                             member, member, member);
                Expr *other = parse_assign();
                Type *ot = value_type(other);
                bool lent = ot && ot->kind == T_PTR && ot->elem && is_dict_owner(unqualified(ot->elem)) &&
                            !strcmp(unqualified(ot->elem)->name, dt->name);
                if (!lent && !(ot && is_dict_owner(unqualified(ot)) && !strcmp(unqualified(ot)->name, dt->name)))
                    error_at(other->pos, "'.%s' takes a Dictionary of the same key and value types, %s, or a borrow of one, "
                                         "and this is %s",
                             member, kelvin_type(dt), ot ? kelvin_type(ot) : "not one");
                if (!lent)
                    move_argument(other, dt, strfmt("'.%s'", member)); /* by value, it moves in (O5) */
                Type *ctx = xcalloc(1, sizeof *ctx);
                ctx->kind = T_FUNC;
                ctx->pos = name->pos;
                list_push(&ctx->params, dt->elem);
                list_push(&ctx->params, dt->elem);
                ctx->elem = dt->elem;
                Expr *x = new_expr(E_METHOD, name->pos);
                x->a = e;
                x->text = member;
                Expr *f = NULL;
                if (accept_p(","))
                    f = is_p(peek(), "{") ? anon_arg(ctx, 2, 1, x, false) : parse_assign();
                ident_annotation_ok = saved;
                brace_ends_condition = saved_brace;
                expect_p(")");
                if (!f && is_p(peek(), "{") && !brace_ends_condition && !line_starts_statement()) {
                    f = anon_arg(ctx, 2, 1, x, true);
                    if (at_statement_level())
                        trailing_end = cur;
                }
                if (f) {
                    pick_overload(f, ctx);
                    Type *ft = value_type(f);
                    if (!ft || ft->kind != T_FUNC || ft->params.len != 2 || !ft->elem ||
                        strcmp(kelvin_type(unqualified(ft->params.data[0])), kelvin_type(dt->elem)) ||
                        strcmp(kelvin_type(unqualified(ft->params.data[1])), kelvin_type(dt->elem)) ||
                        strcmp(kelvin_type(unqualified(ft->elem)), kelvin_type(dt->elem)))
                        error_at(f->pos, "'.%s' calls its function with the two values of a key in both, %s, and keeps "
                                         "what it gives, and this is %s",
                                 member, kelvin_type(dt->elem), ft ? kelvin_type(ft) : "not one");
                }
                x->type = in_place ? NULL : dt;
                x->from = dt;
                x->op = strfmt("dict_%s%s", member, !in_place && temporary ? "_tmp" : "");
                list_push(&x->items, other);
                if (f)
                    list_push(&x->items, f);
                e = x;
                continue;
            }
            if ((!strcmp(member, "join") || !strcmp(member, "joined")) && !call && value_type(e) &&
                is_array_owner(unqualified(value_type(e))) && !method_named(e, member))
                error_at(name->pos, "'.%s' is a method, which makes a String: call it, as in '.%s(\", \")', or '.%s()' "
                                    "with nothing between",
                         member, member, member);
            if ((!strcmp(member, "join") || !strcmp(member, "joined")) && call && value_type(e) &&
                is_array_owner(unqualified(value_type(e))) && !method_named(e, member)) {
                /* xs.join(sep) and xs.joined(sep), one (#461): a new String
                   of the elements, each as a template shows it, ${x}, with
                   sep between them, "" where none is given; sep is text or
                   a String, or what else a template shows */
                Type *at = unqualified(value_type(e));
                if (!owner_place(e)) /* held (#187) */
                    e = make_temp(e, "'.join' of an Array that an expression gives: bind it to a variable first");
                advance();
                Expr *x = new_expr(E_METHOD, name->pos);
                x->a = e;
                x->from = at;
                x->text = member;
                x->op = "array_join";
                x->type = base_type("String", name->pos);
                Expr *sep = NULL;
                if (!is_p(peek(), ")")) {
                    bool saved = brace_ends_condition;
                    brace_ends_condition = false;
                    sep = parse_assign();
                    brace_ends_condition = saved;
                    if (is_p(peek(), ","))
                        error_at(peek()->pos, "'.%s' takes the text between the elements, or none: '.%s(\", \")'", member,
                                 member);
                    Type *st = value_type(sep);
                    if (!(sep->kind == E_STRING || sep->kind == E_TEMPLATE || is_text_expr(sep) || is_string(st) ||
                          (st && is_cstr(st))))
                        error_at(sep->pos, "'.%s' puts text between the elements: a cstr or a String, and this is %s",
                                 member, st ? kelvin_type(st) : shown_type(sep) ? "a number" : "not one");
                    if (is_string(st) && !owner_place(sep))
                        error_at(sep->pos, "'.%s' takes a String that an expression gives, which nothing would free: bind "
                                           "it to a variable first",
                                 member);
                }
                expect_p(")");
                /* each element, and the separator, a hidden let of its own
                   that the loop sets, appended as $`${x}` appends it */
                open_scope();
                Expr *el = new_expr(E_IDENT, name->pos);
                el->text = "_kv_je";
                declare_binding(el->text, unqualified(at->elem), LET_EACH);
                list_push(&x->items, string_piece(template_value(el)));
                if (sep) {
                    Expr *sp = new_expr(E_IDENT, sep->pos);
                    sp->text = "_kv_jsep";
                    declare_binding(sp->text, value_type(sep) ? unqualified(value_type(sep)) : NULL, LET_VALUE);
                    list_push(&x->items, string_piece(template_value(sp)));
                    list_push(&x->items, sep);
                }
                close_scope();
                e = x;
                continue;
            }
            if (!strcmp(member, "gather") && call && value_type(e) && !method_named(e, member) &&
                (is_array_owner(unqualified(value_type(e))) || is_string(unqualified(value_type(e))))) {
                /* xs.gather(ix), s.gather(ix) (#617): a new Array of the
                   elements at the indices ix, in ix's order, each copied; of a
                   String the String of its graphemes at them. ix, a $[i64], is
                   looked at, not moved, and one an expression gives is held; an
                   index out of range ends the program, as xs[i] does */
                Type *at = unqualified(value_type(e));
                if (!owner_place(e)) /* held (#187) */
                    e = make_temp(e, "'.gather' of an owner that an expression gives: bind it to a variable first");
                advance();
                if (is_p(peek(), ")"))
                    error_at(peek()->pos, "'.gather' takes the indices, a $[i64]: '.gather(ix)'");
                bool saved_brace = brace_ends_condition;
                brace_ends_condition = false;
                Type *ixt = array_type(name, base_type("i64", name->pos));
                Expr *v = is_p(peek(), "$") && is_p(peek2(), "[") /* $[] too, of i64s */
                              ? parse_initializer_for(ixt)
                          : is_p(peek(), "[") && !zero_array_ahead(cur) /* [2, 0] in place, as $[2, 0] (#618) */
                              ? array_of_list(name, ixt, false)
                              : parse_assign();
                brace_ends_condition = saved_brace;
                if (is_p(peek(), ","))
                    error_at(peek()->pos, "'.gather' takes one $[i64] or [i64] of indices");
                expect_p(")");
                Type *ft = value_type(v) ? own_unqualified(value_type(v)) : NULL;
                bool fixed = ft && ft->kind == T_ARRAY && ft->elem &&
                             !strcmp(kelvin_type(unqualified(ft->elem)), "i64"); /* an [i64](N) of a place (#618) */
                Type *vt = value_type(v) ? unqualified(value_type(v)) : NULL;
                if (vt && vt->kind == T_PTR && !fixed && vt->elem && !strcmp(kelvin_type(unqualified(vt->elem)), "i64"))
                    error_at(v->pos, "'.gather' takes the indices as a $[i64] or an [i64](N), and this is %s, a "
                                     "pointer: an array passed to a function is one, with no count",
                             kelvin_type(vt));
                if (!fixed && (!vt || !is_array_owner(vt) || strcmp(kelvin_type(unqualified(vt->elem)), "i64")))
                    error_at(v->pos, "'.gather' takes the indices as a $[i64] or an [i64](N), and this is %s",
                             vt               ? kelvin_type(ft && ft->kind == T_ARRAY ? ft : vt)
                             : literal_type(v) ? literal_type(v)
                                               : "not one");
                List held = {0};
                if (!fixed && !owner_place(v))
                    v = hold_operand(v, &held);
                Expr *x = new_expr(E_METHOD, name->pos);
                x->a = e;
                x->from = at;
                x->text = member;
                x->op = is_string(at) ? (fixed ? "string_gather_fixed" : "string_gather") /* the indices an [i64](N) (#618) */
                                      : (fixed ? "array_gather_fixed" : "array_gather");
                x->type = at;
                list_push(&x->items, v);
                e = wrap_temps(x, &held);
                continue;
            }
            if ((!strcmp(member, "reverse") || !strcmp(member, "reversed")) && call && value_type(e) &&
                is_array_owner(unqualified(value_type(e)))) {
                /* xs.reverse() in place, xs.reversed() a new Array (#186): the
                   elements in the other order, moved as they are */
                bool in_place = !strcmp(member, "reverse");
                Type *at = unqualified(value_type(e));
                bool temporary = !owner_place(e);
                if (in_place && temporary)
                    error_at(name->pos, "'.reverse' reverses an Array in place, and this one an expression gives would "
                                        "be lost: bind it, or write '.reversed()'");
                if (in_place && let_target(e))
                    error_at(name->pos, "'%s' is a let and cannot change; declare it with var, or write '.reversed()'",
                             let_target(e));
                if (in_place)
                    reject_const_change(e, name->pos); /* through a read-only borrow (#273) */
                advance();
                if (!is_p(peek(), ")"))
                    error_at(peek()->pos, "'.%s' takes nothing: '.%s()'", member, member);
                expect_p(")");
                Expr *x = new_expr(E_METHOD, name->pos);
                x->a = e;
                x->from = at;
                x->text = member;
                x->op = in_place ? "array_reverse" : temporary ? "array_reversed_tmp" : "array_reversed";
                x->type = in_place ? NULL : at;
                e = x;
                continue;
            }
            if ((!strcmp(member, "sort") || !strcmp(member, "sorted")) && value_type(e) &&
                is_array_owner(unqualified(value_type(e))) &&
                (call || (is_p(peek(), "{") && !brace_ends_condition && !line_starts_statement()))) {
                /* xs.sort(), xs.sort { ... }, xs.sorted(), xs.sorted { ... } (#185):
                   in place, or a new Array, by f, which says whether its first
                   goes before its second, or by < of the elements: a number's,
                   the bytes of a String, a Bytes or a cstr,
                   or a struct's own operator <; a stable merge sort */
                bool in_place = !strcmp(member, "sort");
                Type *at = unqualified(value_type(e));
                Type *elem = unqualified(at->elem);
                bool temporary = !owner_place(e);
                if (in_place && temporary)
                    error_at(name->pos, "'.sort' sorts an Array in place, and this one an expression gives would be lost: "
                                        "bind it, or write '.sorted()'");
                if (in_place && let_target(e))
                    error_at(name->pos, "'%s' is a let and cannot change; declare it with var, or write '.sorted()'",
                             let_target(e));
                if (in_place)
                    reject_const_change(e, name->pos); /* through a read-only borrow (#273) */
                Expr *x = new_expr(E_METHOD, name->pos);
                x->a = e;
                x->from = at;
                Type *ctx = xcalloc(1, sizeof *ctx);
                ctx->kind = T_FUNC;
                ctx->pos = name->pos;
                list_push(&ctx->params, elem);
                list_push(&ctx->params, elem);
                ctx->elem = base_type("bool", name->pos);
                Expr *f = NULL;
                bool saved = ident_annotation_ok, saved_brace = brace_ends_condition;
                if (call) {
                    advance();
                    ident_annotation_ok = true;
                    brace_ends_condition = false;
                    lend_anon_from = is_p(peek(), "{") ? 0 : -1; /* its elements lent, not copied (#242) */
                    if (!is_p(peek(), ")"))
                        f = is_p(peek(), "{") ? anon_arg(ctx, 2, 0, x, false) : parse_assign();
                    lend_anon_from = -1;
                    if (is_p(peek(), ","))
                        error_at(peek()->pos, "'.%s' takes one function, the comparator, or none", member);
                    ident_annotation_ok = saved;
                    brace_ends_condition = saved_brace;
                    expect_p(")");
                }
                if (!f && is_p(peek(), "{") && !brace_ends_condition && !line_starts_statement()) {
                    lend_anon_from = 0; /* (#242) */
                    f = anon_arg(ctx, 2, 0, x, true);
                    lend_anon_from = -1;
                    if (at_statement_level())
                        trailing_end = cur;
                }
                if (f) {
                    Type *ft = value_type(f);
                    if (!ft || ft->kind != T_FUNC || ft->params.len != 2 || !ft->elem ||
                        strcmp(kelvin_type(unqualified(ft->elem)), "bool") ||
                        strcmp(kelvin_type(unqualified(ft->params.data[0])), kelvin_type(elem)) ||
                        strcmp(kelvin_type(unqualified(ft->params.data[1])), kelvin_type(elem)))
                        error_at(f->pos, "'.%s' takes a comparator of two elements, (%s, %s):bool, true where the first "
                                         "goes before the second, and this is %s",
                                 member, kelvin_type(elem), kelvin_type(elem), ft ? kelvin_type(ft) : "not one");
                    /* an anonymous comparator is lent the elements; a named one
                       owns its parameters, so it is given copies (#242) */
                    x->text = f->kind == E_FUNC ? strfmt("fn_%c%c", lends_param(f, 0) ? 'l' : 'c', lends_param(f, 1) ? 'l' : 'c')
                                                : "fn";
                    list_push(&x->items, f);
                } else if (is_string(elem) || is_bytes(elem)) {
                    x->text = is_string(elem) ? "string" : "bytes";
                } else if (is_cstr(elem)) {
                    x->text = "cstr";
                } else if (elem->kind == T_BASE && number_kind(elem)) {
                    x->text = "num";
                } else {
                    List cands = overloads_of(NULL, "<");
                    Decl *lt = NULL;
                    char *want = kelvin_type(elem);
                    for (int i = 0; i < cands.len && !lt; i++) {
                        Decl *d = cands.data[i];
                        if (d->params.len == 2 && !strcmp(kelvin_type(unqualified(((Var *)d->params.data[0])->type)), want) &&
                            !strcmp(kelvin_type(unqualified(((Var *)d->params.data[1])->type)), want))
                            lt = d;
                    }
                    if (!lt) {
                        bare_tags = true;
                        char *shown = kelvin_type(elem);
                        bare_tags = false;
                        error_at(name->pos, "'.%s' compares the elements with <, and %s has none: give a comparator, "
                                            "'.%s { $0.x < $1.x }', or define one, as in 'let <(a:%s, b:%s):bool { ... }'",
                                 member, want, member, shown, shown);
                    }
                    x->text = "op";
                    x->target = lt;
                }
                x->op = in_place ? "array_sort" : temporary ? "array_sorted_tmp" : "array_sorted";
                x->type = in_place ? NULL : at;
                e = x;
                continue;
            }
            if (tr && call && !strcmp(member, "is")) {
                /* v.is(name): is that the current case? Of a place, when
                   the record owns: a value an expression gives would be
                   lost with what it holds (#99) */
                if (is_owner(value_type(e)) && !owner_place(e)) /* held (#187) */
                    e = make_temp(e, "'.is' of an owner that an expression gives: bind it to a variable first");
                advance();
                Token *cn = peek();
                char *cname = expect_ident("a case name");
                if (!case_named(tr, cname, NULL))
                    error_at(cn->pos, "%s has no case '%s': the cases are %s", record_spelling(tr), cname, case_list(tr));
                expect_p(")");
                Expr *x = new_expr(E_METHOD, t->pos);
                x->a = e;
                x->text = cname;
                x->op = "case_is";
                x->target = tr;
                x->is_bool = true;
                e = x;
                continue;
            }
            {
                /* s.copy() of a struct, or an enum with values, that owns (#61) */
                Type *vt = value_type(e);
                Decl *cr;
                if (call && !strcmp(member, "copy") && vt && type_class(vt, &cr) == 's' && cr && is_owner(vt) &&
                    !method_named(e, member)) {
                    advance();
                    expect_p(")");
                    Expr *x = new_expr(E_METHOD, t->pos);
                    x->a = e;
                    x->text = "copy";
                    x->op = "record_copy";
                    x->type = unqualified(vt);
                    e = x;
                    continue;
                }
            }
            /* a method of the program on a String or a Bytes, extend String { } (#156), before the built-in
               ones, but for a call with no argument where every one of the program's takes some (#164) */
            const char *okind = call && (!method_named(e, member) || (is_p(peek2(), ")") && !method_takes_none(e, member)))
                                    ? builtin_owner(value_type(e))
                                    : NULL;
            if (okind) {
                char ok = owner_letter(okind);
                /* a Bytes method (#54): append, insert, remove, clear,
                   reserve, compact, copy, string; a String's (#55): append,
                   clear, reserve, compact, copy; on a place; those that
                   change it, not on a let or through a read-only borrow */
                static const struct { const char *name; int arity; bool changes; const char *of; } methods[] = {
                    {"append", 1, true, "bsa"}, {"insert", 2, true, "ba"}, {"remove", 2, true, "ba"},
                    {"clear", 0, true, "bsa"}, {"reserve", 1, true, "bsa"}, {"compact", 0, true, "bsa"},
                    {"copy", 0, false, "bsadt"}, {"string", 0, false, "b"}, {"pop", 0, true, "a"},
                    {"escape", 0, false, "bs"}, {"unescape", 0, false, "s"},
                    {"starts", 1, false, "s"}, {"ends", 1, false, "s"}, {"trim", 0, false, "s"}, /* (#177) */
                    {"toBase64", -1, false, "b"},
                    {"has", 1, false, "dts"}, {"find", 1, false, "ds"}, {"get", 2, false, "d"},
                    {"remove", 1, true, "dt"}, {"clear", 0, true, "dt"}, {"reserve", 1, true, "dt"},
                    {"insert", 1, true, "t"}, {"union", 1, false, "t"}, {"intersection", 1, false, "t"},
                    {"difference", 1, false, "t"}, {"write", 1, false, "i"}, {"flush", 0, false, "i"},
                    {"close", 0, true, "i"}, {"read", 1, false, "i"},
                    {"print", -1, false, "i"}, {"println", -1, false, "i"}, {"seek", 1, false, "i"},
                    {"rewind", 0, false, "i"}, {"kill", 1, false, "i"},   {"glob", 1, false, "i"},
                    {"chmod", 1, false, "i"},  {"chown", 2, false, "i"},  {"truncate", 1, false, "i"},
                    {"remove", 0, false, "i"}, {"rename", 1, true, "i"},  {"utime", 2, false, "i"},
                    {"touch", 0, false, "i"},  {"join", 1, false, "i"}};
                int which = -1;
                for (size_t k = 0; k < sizeof methods / sizeof methods[0]; k++)
                    if (!strcmp(member, methods[k].name) && strchr(methods[k].of, ok))
                        which = (int)k;
                if (which < 0 && ok != 'i' && !strcmp(member, "isEmpty")) /* (#434) */
                    error_at(name->pos, "'.isEmpty' is a property: read it with no parentheses, as 'x.isEmpty'");
                if (which < 0)
                    error_at(name->pos, ok == 'b'
                                            ? "a Bytes has no method '%s': append, insert, remove, clear, reserve, escape, "
                                              "compact, copy, string and toBase64, and the properties count, isEmpty, "
                                              "capacity, at, cstr and isUTF8"
                                        : ok == 's'
                                            ? "a String has no method '%s': append, clear, reserve, compact, copy, escape, unescape, "
                                              "find, has, starts, ends, trim and gather, and the properties count, isEmpty, bytes "
                                              "and cstr"
                                        : ok == 'd'
                                            ? "a Dictionary has no method '%s': has, find, get, remove, clear, reserve "
                                              "and copy, and the properties count and isEmpty"
                                        : ok == 't'
                                            ? "a Set has no method '%s': insert, has, remove, clear, reserve, copy, "
                                              "union, intersection and difference, and the properties count, isEmpty and "
                                              "elements"
                                        : ok == 'i'
                                            ? "an IO has no method '%s': see documents/io.md for write, print, println, "
                                              "flush, close, read(n), seek(n), rewind, kill, glob, chmod, chown, truncate, "
                                              "remove, rename, utime, touch and join, and its properties; it is not copied"
                                            : "an Array has no method '%s': append, insert, remove, pop, clear, "
                                              "reserve, compact, copy, join, joined and gather, and the properties count, "
                                              "isEmpty, capacity and at",
                             member);
                if (!owner_place(e) && !is_io_std(e)) {
                    if (methods[which].changes) /* a change to what is freed at once would be lost */
                        error_at(name->pos, "'.%s' changes a%s %s, and this one an expression gives would be lost: bind it "
                                            "to a variable first",
                                 member, ok == 'i' || ok == 'a' ? "n" : "",
                                 ok == 'b' ? "Bytes" : ok == 's' ? "String" : ok == 'd' ? "Dictionary" : ok == 't' ? "Set" : ok == 'i' ? "IO" : "Array");
                    e = make_temp(e, "a method of an owner that an expression gives: bind it to a variable first"); /* held (#187) */
                }
                if (methods[which].changes && let_target(e))
                    error_at(name->pos, "'%s' is a let and cannot change; declare it with var", let_target(e));
                if (methods[which].changes && !(e->kind == E_DEREF && is_bytes(unqualified(value_type(e)))))
                    reject_const_change(e, name->pos); /* through a read-only borrow (#273) */
                Type *through = e->kind == E_DEREF ? value_type(e->a) : NULL;
                if (methods[which].changes && through && through->kind == T_PTR && through->elem->is_const)
                    error_at(name->pos, "'.%s' through a read-only borrow: a String's bytes change only as a String",
                             member);
                advance();
                Expr *x = new_expr(E_METHOD, name->pos);
                x->a = e;
                x->text = member;
                x->op = (char *)okind;
                x->type = value_type(e); /* an Array's own type names its C functions (#57) */
                bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
                brace_ends_condition = brace_in_for = false;
                /* xs.append({ $0 + 1 }) and xs.insert(0, { $0 + 1 }) of an Array of functions (#764): the anonymous
                   function is of the element's type, as in a literal's, where its $0 had none */
                Type *own = x->type ? unqualified(x->type) : NULL;
                Type *fe = own && is_array_owner(own) && own->elem && unqualified(own->elem)->kind == T_FUNC
                               ? unqualified(own->elem)
                               : NULL;
                while (!is_p(peek(), ")")) {
                    if (fe && is_p(peek(), "{") &&
                        ((!strcmp(member, "append") && !x->items.len) || (!strcmp(member, "insert") && x->items.len == 1))) {
                        fn_at = cur;
                        fn_type = fe;
                    }
                    list_push(&x->items, parse_assign());
                    if (!accept_p(","))
                        break;
                }
                brace_ends_condition = saved_brace;
                brace_in_for = saved_for;
                expect_p(")");
                if (methods[which].arity >= 0 && x->items.len != methods[which].arity)
                    error_at(name->pos, "'.%s' takes %d argument%s", member, methods[which].arity,
                             methods[which].arity == 1 ? "" : "s");
                if (ok == 'i' && (!strcmp(member, "seek") || !strcmp(member, "kill"))) /* a bool: whether it could (#84, #91) */
                    x->is_bool = true;
                if (ok == 'b' && !strcmp(member, "string")) /* b.string() (#405): the String, or where the UTF-8 breaks */
                    x->recv_type = variant_type(name, "res", base_type("String", name->pos), base_type("i64", name->pos));
                if (ok == 's' && x->items.len == 1 &&
                    (!strcmp(member, "find") || !strcmp(member, "has") || !strcmp(member, "starts") || !strcmp(member, "ends"))) {
                    /* s.find(text), s.has(&t) (#177): text, a cstr, or a String borrowed */
                    Expr *a = x->items.data[0];
                    Type *at = value_type(a);
                    bool borrow = a->kind == E_PREFIX && !strcmp(a->op, "&") && is_string(value_type(a->a));
                    if (!borrow && !is_text_expr(a) && !(at && is_cstr(at)))
                        error_at(a->pos, "'.%s' takes text, a cstr, or a String borrowed, '&t', and this is %s", member,
                                 at && is_string(at) ? "a String: write '&'" : at ? kelvin_type(at) : "not text");
                    x->is_bool = strcmp(member, "find") != 0;
                }
                if (ok == 'b' && !strcmp(member, "toBase64")) {
                    /* b.toBase64(url, nopad) (#155): the words, in either order */
                    if (x->items.len > 2)
                        error_at(name->pos, "'.toBase64' takes the words url and nopad, in either order, or nothing");
                    for (int i = 0; i < x->items.len; i++) {
                        Expr *w = x->items.data[i];
                        if (w->kind != E_IDENT || (strcmp(w->text, "url") && strcmp(w->text, "nopad")) ||
                            (i == 1 && !strcmp(w->text, ((Expr *)x->items.data[0])->text)))
                            error_at(w->pos, "'.toBase64' takes the words url and nopad, in either order, or nothing: "
                                             "url for the URL-safe alphabet, nopad for no '=' at the end");
                    }
                    x->type = base_type("String", name->pos);
                }
                if (ok == 'i') { /* the OS's work on its path (#101): the arguments by kind, and what each gives */
                    static const struct { const char *name, *args, *gives; } ops[] = {
                        {"glob", "t", "listdir"}, {"chmod", "i", "bool"},   {"chown", "ii", "bool"}, {"truncate", "i", "bool"},
                        {"remove", "", "bool"},   {"rename", "t", "bool"},  {"utime", "ff", "bool"}, {"touch", "", "bool"},
                        {"join", "t", "string"},
                    };
                    for (size_t k = 0; k < sizeof ops / sizeof ops[0]; k++) {
                        if (strcmp(member, ops[k].name))
                            continue;
                        for (int i = 0; i < x->items.len; i++) {
                            Expr *a = x->items.data[i];
                            Type *at = value_type(a);
                            Decl *ar;
                            char ac = at ? type_class(at, &ar) : 0;
                            char want = ops[k].args[i];
                            if (want == 'i' || want == 'f') { /* a number, or a name only C sees */
                                bool fine = !at || (want == 'f' ? (ac == 'i' || ac == 'f' || number_expr(a))
                                                                : ac == 'i' || number_expr(a));
                                if (!fine || is_text_expr(a))
                                    error_at(a->pos, "argument %d of '.%s' is %s, and this is %s", i + 1, member,
                                             want == 'f' ? "a number" : "an integer", at ? kelvin_type(at) : "not one");
                            } else if (is_string(at) || is_bytes(at)) {
                                if (!owner_place(a)) /* held (#187) */
                                    a = make_temp(a, "an argument that an expression gives: bind it to a variable first");
                                x->items.data[i] = property(a, &(Token){.kind = TK_IDENT, .pos = a->pos, .text = "cstr"}, "cstr");
                            } else if ((at && !is_text_expr(a)) || number_expr(a)) {
                                error_at(a->pos, "an argument of '.%s' is text, a String or a Bytes, and this is %s", member,
                                         at ? kelvin_type(at) : "a number");
                            }
                        }
                        if (!strcmp(ops[k].gives, "bool")) /* the operations: true when done (#108) */
                            x->type = base_type("bool", name->pos), x->is_bool = true;
                        else if (!strcmp(ops[k].gives, "string"))
                            x->type = base_type("String", name->pos);
                        else /* glob: an Array straight, as listdir (#106) */
                            x->type = array_type(name, base_type("String", name->pos));
                    }
                }
                if (ok == 'i' && (!strcmp(member, "print") || !strcmp(member, "println"))) {
                    /* f.print(...), f.println(...) (#83): as print, to the IO */
                    for (int i = 0; i < x->items.len; i++) {
                        Expr *v = x->items.data[i];
                        Type *vt = value_type(v);
                        if (vt && vt->kind == T_FUNC)
                            error_at(v->pos, "'.%s' cannot show a function: a function has no text", member);
                        reject_lazy_text(v, strfmt("'.%s'", member)); /* (#323) */
                    }
                    print_records_as_text(x);
                    if (x->items.len > 16)
                        error_at(((Expr *)x->items.data[16])->pos,
                                 "'.%s' takes up to 16 values, and this has %d: write two calls", member, x->items.len);
                }
                Expr *given = which == 0 ? x->items.data[0] : which == 1 ? x->items.data[1] : NULL;
                if (given)
                    check_appended(given, okind, member);
                if (given && ok == 'a' && (!strcmp(member, "append") || !strcmp(member, "insert"))) {
                    given = element_copy(given, x->type); /* one element's borrow, copied (#206) */
                    x->items.data[!strcmp(member, "insert")] = given;
                }
                if (given && which == 0 && ok == 'a')
                    x->text = (char *)array_append_kind(given, x->type);
                if (given && ok == 'a' && (!strcmp(member, "append") || !strcmp(member, "insert")) &&
                    !strcmp(array_append_kind(given, x->type), "append")) { /* one element (#256) */
                    /* text into a String, a T into a T? element (#70, #72) */
                    given = optional_of(string_of_literal(given, x->type->elem), x->type->elem, given->pos);
                    x->items.data[!strcmp(member, "insert")] = given;
                    check_element_value(given, x->type, given->pos);
                }
                if (ok == 't' && (!strcmp(member, "union") || !strcmp(member, "intersection") ||
                                        !strcmp(member, "difference"))) {
                    /* the set algebra takes a borrow of a Set of the same elements (#71) */
                    Expr *o = x->items.data[0];
                    Type *ot = value_type(o);
                    if (!(ot && ot->kind == T_PTR && is_set_owner(ot->elem) && !strcmp(ot->elem->name, x->type->name)))
                        error_at(o->pos, "'.%s' takes a borrow of another %s, '&other'", member, kelvin_type(x->type));
                }
                if (ok == 'i' && !strcmp(member, "write")) {
                    /* f.write(x) (#82): text, a borrow of a String or a Bytes,
                       or one an expression gives, written and freed */
                    Expr *a = x->items.data[0];
                    Type *at = value_type(a);
                    Type *bt = a->kind == E_PREFIX && !strcmp(a->op, "&") ? value_type(a->a)
                               : at && at->kind == T_PTR                    ? at->elem /* a String^ held (#82) */
                                                                            : NULL;
                    if (bt && (is_bytes(bt) || is_string(bt)))
                        x->text = is_bytes(bt) ? "write_bytes" : "write_string";
                    else if ((is_bytes(at) || is_string(at)) && !owner_place(a))
                        x->text = is_bytes(at) ? "write_owned_bytes" : "write_owned_string";
                    else if (is_bytes(at) || is_string(at))
                        error_at(a->pos, "'.write' takes a borrow of a %s, '&%s'", is_bytes(at) ? "Bytes" : "String",
                                 a->kind == E_IDENT ? a->text : "...");
                    else if (!at || is_text_expr(a))
                        x->text = "write_text";
                    else
                        error_at(a->pos, "'.write' takes text, a borrow of a String or a Bytes ('&s'), or one an "
                                         "expression gives, and this is %s",
                                 kelvin_type(at));
                }
                if ((ok == 'd' || ok == 't') && (!strcmp(member, "has") || !strcmp(member, "find") ||
                                                           !strcmp(member, "get") || !strcmp(member, "remove") ||
                                                           !strcmp(member, "insert"))) {
                    x->items.data[0] = dict_key(x->items.data[0], x->type); /* the key, by its kind (#65) */
                    x->is_bool = !strcmp(member, "has") || !strcmp(member, "remove") || !strcmp(member, "insert");
                    if (!strcmp(member, "get") && is_owner(x->type->elem))
                        error_at(name->pos, "'.get' copies the value, and %s owns: borrow it with '.find(k)', a %s^ "
                                            "or nowhere",
                                 kelvin_type(x->type->elem), kelvin_type(x->type->elem));
                    if (!strcmp(member, "get")) {
                        Expr *dv = x->items.data[1];
                        reject_record_mismatch(dv, x->type->elem, dv->pos);
                    }
                }
                e = x;
                continue;
            }
            if (call && is_method_name(member)) {
                /* v.method(args) */
                advance();
                bool saved = ident_annotation_ok;
                bool saved_brace = brace_ends_condition;
                ident_annotation_ok = true;
                brace_ends_condition = false;
                Expr *x = new_expr(E_METHOD, name->pos);
                x->a = e;
                x->text = member;
                Decl *m = method_named(e, member);
                if (literal_arithmetic(e) && !strcmp(literal_arithmetic(e), "i64")) {
                    /* 1.over(3), (-7).over(2), (1 << 40).over(3) (#538): a literal, or arithmetic of
                       literals, is an i64, as its type is; bare, C takes it for an int or a long,
                       which no method of an i64 is of, and reckons 1 << 40 in an int. So where an
                       i64 has the method, the receiver is made one */
                    Expr *c = new_expr(E_CAST, e->pos);
                    c->op = "converter";
                    c->type = base_type("i64", e->pos);
                    c->a = e;
                    Decl *mi = method_named(c, member);
                    if (mi && mi->recv && !strcmp(mi->recv->name, "i64")) {
                        widen_literals(e);
                        m = mi;
                        e = c;
                        x->a = e;
                    }
                }
                Decl *mrec;
                Type *mrt = value_type(e) ? unqualified(value_type(e)) : NULL;
                char mcls = mrt && mrt->kind == T_BASE && strncmp(mrt->name, "enum ", 5) ? type_class(mrt, &mrec) : 'u';
                if (!m && (mcls == 'i' || mcls == 'f' || (mcls == 's' && !record_has_field(mrec, member))) &&
                    !method_candidates(e, member).len) {
                    /* n.over(3) of a u8 (#539): a type kelvinc sees, which has no method of the name
                       that another has, is Kelvin's error, where C's _Generic refused it */
                    Buf has = {0};
                    buf_puts(&has, "");
                    int owners = 0;
                    for (int i = 0; i < functions.len; i++) {
                        Decl *d = functions.data[i];
                        if (!d->recv || d->setter || d->attribute || d->type_fn || strcmp(d->name, member))
                            continue;
                        const char *rn = d->recv_name ? d->recv_name : d->recv->name;
                        if (strstr(has.buf, strfmt("'%s'", rn)))
                            continue;
                        buf_printf(&has, "%s'%s'", owners++ ? ", " : "", rn);
                    }
                    bare_tags = true;
                    char *tn = kelvin_type(mrt);
                    bare_tags = false;
                    if (owners) /* none where its method is written after this call and has no prototype (#543) */
                        error_at(name->pos, "%s has no method '%s': it is a method of %s", tn, member, has.buf);
                }
                if (m && is_owner(value_type(e)) && !owner_place(e) && !is_io_std(e)) { /* the receiver, held (#156, #187) */
                    e = make_temp(e, "a method of an owner that an expression gives: bind it to a variable first");
                    x->a = e;
                }
                /* methods of one name on the receiver, overloaded by their
                   parameter types (#158): an anonymous argument takes the
                   type of the one that has a function there */
                List mcands = method_candidates(e, member);
                int arity = m && !m->variadic && mcands.len < 2 ? m->params.len : -1;
                while (!is_p(peek(), ")")) {
                    int k = x->items.len;
                    list_push(&x->items, is_p(peek(), "{") ? anon_arg(method_param_type(&mcands, m, k), arity, k, x, false)
                                                           : parse_assign());
                    if (!accept_p(","))
                        break;
                }
                ident_annotation_ok = saved;
                brace_ends_condition = saved_brace;
                expect_p(")");
                if (is_p(peek(), "{") && !brace_ends_condition && !line_starts_statement()) {
                    int k = x->items.len;
                    list_push(&x->items, anon_arg(method_param_type(&mcands, m, k), arity, k, x, true));
                    if (at_statement_level())
                        trailing_end = cur;
                } else if (is_p(peek(), "{") && brace_ends_condition) {
                    body_after_call = cur;
                } else if (is_p(peek(), "{")) {
                    int k = x->items.len;
                    reject_trailing_on_next_line(method_param_type(&mcands, m, k));
                    block_after_call = cur;
                }
                Decl *chosen = mcands.len == 1 ? mcands.data[0] : NULL;
                if (chosen) { /* (#492) */
                    bare_tags = true;
                    const char *what = value_type(e) ? strfmt("'.%s' of %s", member, kelvin_type(value_type(e)))
                                                     : strfmt("'.%s'", member);
                    bare_tags = false;
                    reject_unfit_only(chosen, (Expr **)x->items.data, x->items.len, name->pos, what);
                }
                if (mcands.len > 1) { /* the overload the arguments fit (#158), as a function's (#41) */
                    List maybe;
                    const char *what = strfmt("'.%s' of %s", member, kelvin_type(value_type(e)));
                    chosen = choose(&mcands, (Expr **)x->items.data, x->items.len, &maybe, name->pos, what);
                    if (!chosen && maybe.len == 1)
                        chosen = maybe.data[0];
                    if (!chosen)
                        error_at(name->pos, "%s takes no such arguments: it has %d overloads, and these fit %s", what,
                                 mcands.len, maybe.len ? "more than one of them: convert an argument, as in 'x as f64'" : "none");
                }
                if (chosen && chosen->var_method) /* the caller's var (#318) */
                    reject_var_method_receiver(x->a, member, name->pos);
                if (chosen) { /* an owner given by value moves into the method (O5), as into a function */
                    x->method = chosen;
                    typed_args(x, chosen); /* p.m("x") of a String (#223), p.m(none) of an i64? (#222) */
                    borrow_temps(x, chosen); /* an owner an expression gives, lent where a borrow is taken (#187) */
                    check_args(x, chosen); /* (#257) */
                    for (int k = 0; k < x->items.len && k < chosen->params.len; k++)
                        if (!((Var *)chosen->params.data[k])->lent) /* one lent is its caller's (#510) */
                            move_argument(x->items.data[k], param_type(((Var *)chosen->params.data[k])->type),
                                          strfmt("'.%s'", member));
                }
                e = x;
                continue;
            }
            if (tr && !call && !strcmp(member, "case")) { /* v.case: the tag, a u8 (#61) */
                if (is_owner(value_type(e)) && !owner_place(e)) /* held (#187) */
                    e = make_temp(e, "'.case' of an owner that an expression gives: bind it to a variable first");
                Expr *x = new_expr(E_PROPERTY, t->pos);
                x->a = e;
                x->text = "case";
                x->op = "tagged";
                e = x;
                continue;
            }
            {
                /* v.x, a computed attribute (#131): its getter, as v.x() of a
                   method would be, with no parentheses; a field wins */
                Decl *g = method_named(e, member);
                Decl *record;
                if (literal_arithmetic(e) && !strcmp(literal_arithmetic(e), "i64")) {
                    /* 7.half, (1 << 40).half (#548): a literal, or arithmetic of literals, is an i64,
                       as its type is, and an i64's attribute is read of it as its method is
                       called (#538); bare, C took it for an int, which no attribute of an i64 is of */
                    Expr *c = new_expr(E_CAST, e->pos);
                    c->op = "converter";
                    c->type = base_type("i64", e->pos);
                    c->a = e;
                    Decl *gi = method_named(c, member);
                    if (gi && gi->attribute && gi->recv && !strcmp(gi->recv->name, "i64")) {
                        widen_literals(e);
                        g = gi;
                        e = c;
                    }
                }
                Type *grt = value_type(e); /* an attribute of another type is not this value's (#168): p.count of a cstr */
                if (g && g->attribute && grt && (grt->kind != T_BASE || strcmp(grt->name, g->recv->name)))
                    g = NULL;
                if (g && g->attribute && !grt && is_converter(name) && (number_expr(e) || is_text_expr(e)))
                    g = NULL; /* "2.5".f64 is f64("2.5") (#36), no struct's attribute of that name, a BigInt's (#512, #533) */
                if (g && g->attribute && !(expr_class(e, &record) == 's' && record_has_field(record, member))) {
                    if (call)
                        error_at(name->pos, "'%s' is an attribute of %s: read it as '.%s', with no parentheses", member,
                                 g->recv_name, member);
                    if (is_owner(value_type(e)) && !owner_place(e)) /* the receiver, held (#152, #187) */
                        e = make_temp(e, "an attribute of an owner that an expression gives: bind it to a variable first");
                    Expr *x = new_expr(E_METHOD, name->pos);
                    x->a = e;
                    x->text = member;
                    x->attr = true;
                    e = x;
                    continue;
                }
            }
            if (!call) {
                Expr *x = property(e, name, member);
                if (x) {
                    e = x;
                    continue;
                }
            }
            if (tr && !call) {
                /* v.n: the value of case n, checked at run time (#61) */
                Var *c = case_named(tr, member, NULL);
                if (!c)
                    error_at(name->pos, "%s has no case '%s': the cases are %s", record_spelling(tr), member, case_list(tr));
                if (!c->type)
                    error_at(name->pos, "case '%s' of %s carries no value: test it with '.is(%s)', or set it with {.%s}",
                             member, record_spelling(tr), member, member);
                if (is_owner(value_type(e)) && !owner_place(e)) /* as .is (#99), held (#152, #187) */
                    e = make_temp(e, "a case of an owner that an expression gives: bind it to a variable first");
                Expr *x = new_expr(E_FIELD, t->pos);
                x->a = e;
                x->text = member;
                x->op = "case";
                x->type = c->type;
                x->target = tr;
                e = x;
                continue;
            }
            if (e->kind == E_LITERAL && !e->paren && isdigit((unsigned char)e->text[0]))
                error_at(e->pos, "'%s.%s': literals have no suffixes in Kelvin, and '%s' is not a method", e->text,
                         member, member);
            reject_unknown_member(e, name, member); /* (#497) */
            if (is_owner(value_type(e)) && !owner_place(e)) /* make().name: the struct held, the field copied out (#187) */
                e = make_temp(e, "a member of an owner that an expression gives: bind it to a variable first");
            Expr *x = new_expr(E_FIELD, t->pos);
            x->a = e;
            x->text = member;
            e = x;
        } else if (accept_p("^")) {
            Type *pt = value_type(e);
            pt = pt ? unqualified(pt) : NULL;
            Decl *pr;
            char pc = pt && pt->kind == T_BASE && !pt->cname ? type_class(pt, &pr) : 0;
            if (pc == 'i' || pc == 'f' || pc == 's' || pc == 'c' || (pt && pt->kind == T_BASE && !strcmp(pt->name, "bool"))) {
                bare_tags = true;
                char *w = kelvin_type(pt);
                bare_tags = false;
                error_at(t->pos, "'^' reads what a pointer points at, and %s is %s %s", /* where C's were (#627) */
                         e->kind == E_IDENT ? strfmt("'%s'", e->text) : "this", article(w), w);
            }
            Expr *x = new_expr(E_DEREF, t->pos);
            x->a = e;
            e = x;
        } else if (is_p(t, "++") || is_p(t, "--")) {
            return e; /* p++ is a statement (#51): parse_assign takes it */
        } else if (is_p(t, "->")) {
            error_at(t->pos, "write 'p^.member' instead of 'p->member'");
        } else {
            return e;
        }
    }
}

static Type *value_type(Expr *e);

static bool is_comparison(const char *op);

/* the kind of number of type t, as C's arithmetic makes it: "i64" (any
   integer up to 64 bits, a bool), "i128" (also an enum, which gcc may
   make one) or "f64" (f32 or f64); NULL for anything else */
static const char *number_kind(Type *t) {
    if (!t || t->kind != T_BASE)
        return NULL;
    static const char *ints[] = {"i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", "bool", NULL};
    for (int i = 0; ints[i]; i++)
        if (!strcmp(t->name, ints[i]))
            return "i64";
    if (!strncmp(t->name, "enum ", 5))
        return "i128";
    if (!strcmp(t->name, "i128") || !strcmp(t->name, "u128"))
        return "i128";
    if (is_float_name(t->name))
        return "f64";
    return NULL;
}

/* A type of the same longest text as a template's value (#39): the type
   kelvinc sees, or for arithmetic on numbers whose kinds it sees, i64
   (any integer up to 64 bits), i128 or f64 (f32 and f64); bool for
   comparisons, ! and the logic operators. NULL otherwise: C's own
   functions, macros and typedefs, pointer arithmetic */
static Type *shown_type(Expr *e) {
    if (e && e->kind == E_TEMP) /* (#187) what its body is */
        return e->b ? shown_type(e->b) : NULL;
    Type *t = e->kind == E_TERNARY ? NULL : value_type(e); /* C promotes the arms of ?: */
    if (t)
        return t->kind == T_TYPEOF ? NULL : t;
    const char *kind = NULL;
    switch (e->kind) {
    case E_LITERAL: {
        const char *s = e->text;
        if (!strcmp(s, "true") || !strcmp(s, "false"))
            kind = "bool";
        else if (s[0] == '\'')
            kind = "i64";
        else if (!strcmp(s, "nan") || !strcmp(s, "inf")) /* (#261) */
            kind = "f64";
        else if ((s[0] >= '0' && s[0] <= '9') || s[0] == '.') {
            bool hex = s[0] == '0' && (s[1] == 'x' || s[1] == 'X');
            bool flt = strchr(s, '.') || (!hex && strpbrk(s, "eE")) || (hex && strpbrk(s, "pP"));
            kind = flt ? "f64" : "i64";
        }
        break;
    }
    case E_TERNARY:   /* C converts both arms of c ? a : b, as it does a + b */
    case E_BINARY: {
        if (e->kind == E_BINARY && (is_comparison(e->op) || !strcmp(e->op, "&&") || !strcmp(e->op, "||"))) {
            kind = "bool";
            break;
        }
        if (e->kind == E_BINARY && !strcmp(e->op, ","))
            return shown_type(e->b);
        Type *a = shown_type(e->kind == E_TERNARY ? e->b : e->a), *b = shown_type(e->kind == E_TERNARY ? e->c : e->b);
        kind = "i64";
        for (int i = 0; i < 2 && kind; i++) {
            const char *k = number_kind(i ? b : a);
            if (!k)
                return NULL;
            if (!strcmp(k, "f64") || (!strcmp(k, "i128") && strcmp(kind, "f64")))
                kind = k;
        }
        if ((a && a->kind == T_BASE && !strcmp(a->name, "clongdouble")) ||
            (b && b->kind == T_BASE && !strcmp(b->name, "clongdouble")))
            kind = "clongdouble"; /* C's long double, where either is one (#810) */
        break;
    }
    case E_PREFIX:
        if (!strcmp(e->op, "!"))
            kind = "bool";
        else if (!strcmp(e->op, "-") || !strcmp(e->op, "+") || !strcmp(e->op, "~")) {
            /* -x of a u8 is C's int, and may be -255 */
            Type *a = shown_type(e->a);
            kind = number_kind(a);
            if (kind && !strcmp(kind, "f64"))
                return a;
        }
        break;
    case E_SIZEOF_TYPE:
    case E_SIZEOF_EXPR:
        kind = "u64";
        break;
    default:
        break;
    }
    return kind ? base_type(kind, e->pos) : NULL;
}

/* set while parsing a static local's initializer, which C needs constant */
static bool static_init;

/* v as a template shows it (#39): a struct by its .cstr text, an Array,
   a Dictionary or a Set by kelvinc's printer, an owner an expression
   gives held; and a.join(sep)'s each element and separator (#461) */
/* the attribute T.string of t, its own text as a String (#506), or NULL */
static Decl *string_text_of(Type *t) {
    t = t ? unqualified(t) : NULL;
    if (!t || t->kind != T_BASE)
        return NULL;
    for (int i = 0; i < functions.len; i++) {
        Decl *d = functions.data[i];
        if (d->string_text && d->recv && !strcmp(kelvin_type(unqualified(d->recv)), kelvin_type(t)))
            return d;
    }
    return NULL;
}

static Expr *template_value(Expr *v) {
    Type *vt = value_type(v);
    if ((vt && vt->kind == T_FUNC) || is_function_designator(v))
        error_at(v->pos, "a template cannot show a function: a function has no text");
    if (is_owner(vt) && !owner_place(v) && !(v->kind == E_PROPERTY && v->op && !strcmp(v->op, "pretty")))
        v = make_temp(v, "a value that an expression gives in a template: bind it to a variable first"); /* held (#187) */
    Decl *record;
    if (type_class(value_type(v), &record) == 's' && string_text_of(value_type(v))) {
        /* T.string (#506): the type's text by the printer, whole in $`...`, cut in `...` */
        Expr *s = new_expr(E_PROPERTY, v->pos);
        s->a = v;
        s->text = "text";
        s->op = "tpl_show";
        s->recv_type = unqualified(value_type(v));
        s->type = base_type("String", v->pos);
        s->shown = shown_type(s);
        return s;
    }
    if (type_class(value_type(v), &record) == 's')
        v = property(v, &(Token){.kind = TK_IDENT, .pos = v->pos, .text = "cstr"}, "cstr");
    Type *ct = shown_array(shown_value_type(v)) ? shown_value_type(v) : value_type(v); /* (#481) */
    if ((is_string(ct) || is_bytes(ct)) && !owner_place(v) &&
        !(v->kind == E_PROPERTY && v->op && !strcmp(v->op, "pretty"))) /* ${$"x"} (#175): nothing would free it */
        error_at(v->pos, "a %s that an expression gives in a template, which nothing would free: bind it to a "
                         "variable first",
                 is_string(ct) ? "String" : "Bytes");
    if (v->kind == E_PROPERTY && v->op && !strcmp(v->op, "pretty")) {
        /* ${v.pretty} (#126): the text indented, by the printer, not a
           String the template would have to free */
        v->op = "tpl_show";
    } else if (is_array_owner(ct) || is_dict_owner(ct) || is_set_owner(ct) || is_range(ct) || shown_array(ct)) {
        /* ${xs} (#125): an Array's, a Dictionary's or a Set's text, by
           kelvinc's printer of it (#123), cut as a string value is in a
           template's room, and whole in $`...` */
        if (!owner_place(v) && !is_range(ct) && !shown_array(ct)) /* a Range owns nothing (#373), nor a fixed array */
            error_at(v->pos, "%s that an expression gives in a template, which nothing would free: bind it to a "
                             "variable first",
                     is_dict_owner(ct) ? "a Dictionary" : is_set_owner(ct) ? "a Set" : "an Array");
        Expr *s = new_expr(E_PROPERTY, v->pos);
        s->a = v;
        s->text = "text";
        s->op = "tpl_show";
        s->recv_type = shown_array(ct) ? own_unqualified(ct) : unqualified(ct);
        s->type = base_type("String", v->pos);
        s->c = shown_array(ct) ? shown_count(v) : NULL; /* (#481) */
        v = s;
    }
    v->shown = shown_type(v);
    return v;
}

/* `a${x}b` (#39): the template's literal parts and its values in turn.
   A value is any expression, shown as print shows it; a struct kelvinc
   sees shows its .cstr text. The text is made at run time, in storage of
   the enclosing block, so a global cannot be initialized with one. */
static Expr *parse_template(void) {
    Token *head = advance();
    if (!parsing_fn || static_init)
        error_at(head->pos, "a template literal with ${...} is made at run time, and a %s initializer must be "
                            "constant: make it in a function",
                 parsing_fn ? "static's" : "global's");
    Expr *e = new_expr(E_TEMPLATE, head->pos);
    Token *part = head;
    for (;;) {
        Expr *lit = new_expr(E_STRING, part->pos);
        list_push(&lit->items, part->text);
        list_push(&e->items, lit);
        if (part->kind == TK_TPL_TAIL)
            return e;
        bool saved_brace = brace_ends_condition, saved_for = brace_in_for, saved_annotation = ident_annotation_ok;
        brace_ends_condition = brace_in_for = false;
        ident_annotation_ok = true;
        if (peek()->kind == TK_TPL_MIDDLE || peek()->kind == TK_TPL_TAIL)
            error_at(peek()->pos, "${} is empty: write an expression in it, as in ${x}");
        Expr *v = parse_expr();
        brace_ends_condition = saved_brace;
        brace_in_for = saved_for;
        ident_annotation_ok = saved_annotation;
        v = template_value(v);
        list_push(&e->items, v);
        part = peek();
        if (part->kind != TK_TPL_MIDDLE && part->kind != TK_TPL_TAIL)
            error_at(part->pos, "expected '}' to end ${...} in the template literal, found %s", desc(part));
        advance();
    }
}

/* Does [T](n), an array of n zero-filled elements (#49), start at i? */
static bool zero_array_ahead(int i) {
    if (!is_p(&toks[i], "["))
        return false;
    int e = type_shape_end(i + 1);
    return e >= 0 && is_p(&toks[e], "]") && is_p(&toks[e + 1], "(");
}

/* nan, inf and infinity, in any case (#261): $/nan/i and $/inf(inity)?/i */
static bool float_word(const char *s) {
    static const char *words[] = {"nan", "inf", "infinity", NULL};
    for (int i = 0; words[i]; i++) {
        size_t k = 0;
        while (s[k] && tolower((unsigned char)s[k]) == words[i][k])
            k++;
        if (!s[k] && !words[i][k])
            return true;
    }
    return false;
}

/* v, a template's value (#39), as $`...` appends it to its String (#67):
   a String by reference, an Array's text by the
   printer, else as text; a.join(sep)'s pieces too (#461) */
static Expr *string_piece(Expr *v) {
    Type *vt = value_type(v);
    Expr *w = new_expr(E_CAST, v->pos);
    w->a = v;
    if (v->kind == E_PROPERTY && v->op && !strcmp(v->op, "tpl_show")) {
        w->a = v->a; /* ${xs} (#125): the printer appends to the String */
        w->op = "tplstr_show";
        w->text = v->text; /* "pretty" for ${v.pretty} (#126) */
        w->b = v->b;       /* the width of ${v.pretty(n)} (#127) */
        w->c = v->c;       /* a fixed array's count (#481) */
        w->recv_type = v->recv_type;
    } else if (is_string(vt) || is_bytes(vt)) {
        if (!owner_place(v))
            error_at(v->pos, "a %s that an expression gives in a template, which nothing would free: bind it "
                             "to a variable first",
                     is_string(vt) ? "String" : "Bytes");
        if (is_bytes(vt))
            w->a = property(v, &(Token){.kind = TK_IDENT, .pos = v->pos, .text = "cstr"}, "cstr");
        w->op = is_string(vt) ? "tplstr_ref" : "tplstr_text";
    } else if (v->kind == E_STRING || v->kind == E_TEMPLATE || is_text_expr(v)) {
        w->op = "tplstr_text";
    } else {
        w->a = property(v, &(Token){.kind = TK_IDENT, .pos = v->pos, .text = "cstr"}, "cstr");
        w->op = "tplstr_text";
    }
    return w;
}

static void kelvin_name(Token *t);
static void ns_mark(Expr *e, const char *text);

static Expr *parse_primary(void) {
    Token *t = peek();
    if (t->kind == TK_IDENT && !strncmp(t->text, KV_NS, strlen(KV_NS))) /* Kelvin.f (#600) */
        kelvin_name(t);
    if (t->kind == TK_IDENT && !strcmp(t->text, "asm") && is_p(peek2(), "(") && binding_index("asm") < 0 &&
        !function_named("asm")) /* GNU C's asm(...), left out on purpose (#399) */
        error_at(t->pos, "assembly is C's, a GNU extension, left out on purpose: write it in #inline C { __asm__ "
                         "__volatile__(\"...\"); }");
    if (t->kind == TK_IDENT && !strcmp(t->text, "C") && is_p(peek2(), ".") && peek_at(2)->kind == TK_IDENT &&
        binding_index("C") < 0 && !function_named("C") && !record_named("C"))
        /* C.f(...) (#416): `as C` names no namespace; a header's names are bare */
        error_at(t->pos, "'C.%s' names nothing: '#import <x.h> as C' brings a header's names in bare, so write '%s'",
                 peek_at(2)->text, peek_at(2)->text);
    if (is_kw(t, "_Generic")) /* left out on purpose (#397) */
        error_at(t->pos, "'_Generic' is C11's, left out on purpose: a function of one name takes several types by "
                         "overloads, 'let f(x:i64)' and 'let f(x:f64)', and kelvinc chooses, or has C choose (#41)");
    if (t->regexp && !record_named("RegExp")) /* $/.../ (#157) is RegExp.compile(...), of the module */
        error_at(t->pos, "a $/.../ literal is the prelude's RegExp, which a type of this program named RegExp hides: "
                         "rename that type (#504)");
    self_word(t); /* Self.f(), Self.x, Self(v) (#140) */
    if (self_member_ahead(cur)) {
        /* .x is self.x where self is (#139): self, and the postfix reads .x */
        int si = binding_index("self");
        int locals = scope_marks.len ? (int)(intptr_t)scope_marks.data[0] : scope_names.len;
        if (anon_start >= 0 && si >= locals && si < anon_start)
            error_at(t->pos, "'.%s' is self.%s, and %s cannot use 'self' of the function around it: C has no "
                             "closures, so pass it as an argument",
                     peek2()->text, peek2()->text,
                     parsing_fn && parsing_fn->nested_in ? "a function defined inside a function" : "an anonymous function");
        Expr *e = new_expr(E_IDENT, t->pos);
        e->text = "self";
        implicit_self_at = cur;
        return e;
    }
    if (is_p(t, ".") && member_name_token(peek2()) && parsing_fn) /* .x with no self (#139) */
        error_at(t->pos, "'.%s' is self.%s in a method, an attribute or a subscript, and %s has no self",
                 peek2()->text, peek2()->text,
                 parsing_fn->type_fn ? "a function of a type, called as T.name(...)," : "a function");
    if (zero_array_ahead(cur)) {
        Expr *e = new_expr(E_COMPOUND, t->pos);
        e->type = parse_type_in(TYPE_DECL);
        if (!e->type->size)
            error_at(t->pos, "'[T](n)' makes an array of n zero-filled elements: write the count");
        return e; /* a NULL initializer: zero-filled */
    }
    if (t->kind == TK_IDENT && !strcmp(t->text, "_Pragma") && !pragma_statement)
        error_at(t->pos, "_Pragma(\"...\") is only allowed as a statement of its own");
    if (t->kind == TK_PUNCT && !strcmp(t->text, "$") && peek2()->kind == TK_TPL_HEAD) {
        /* $`a${x}b` (#67): a String built on the heap from the parts and the
           values' text, with no bound; each value is appended as text, a
           String's by reference */
        advance();
        Expr *e = parse_template();
        e->op = "string";
        for (int i = 1; i < e->items.len; i += 2)
            e->items.data[i] = string_piece(e->items.data[i]);
        return e;
    }
    if (t->kind == TK_PUNCT && !strcmp(t->text, "$") && is_p(peek2(), "{")) {
        /* ${k: v, ...} is a Dictionary of the entries, ${:} an empty one (#65, #69) */
        advance();
        return dict_of_list(t, NULL, NULL, NULL, true);
    }
    if (t->kind == TK_PUNCT && !strcmp(t->text, "$") && peek2()->kind == TK_STRING) {
        /* $"text" is String("text") (#62) */
        advance();
        Expr *e = new_expr(E_CALL, t->pos);
        e->a = new_expr(E_IDENT, t->pos);
        e->a->text = "String";
        e->op = "string";
        list_push(&e->items, parse_primary());
        return e;
    }
    if (t->kind == TK_PUNCT && !strcmp(t->text, "$") && is_p(peek2(), "[") &&
        !(anon_start >= 0 && !is_p(peek_at(2), "]") && is_p(peek_at(3), "]"))) {
        /* $[a, b, c] is Array([a, b, c]) (#62); in an anonymous function,
           $[k] of one token is still its parameter k */
        advance();
        return array_of_list(t, NULL, true);
    }
    if (t->kind == TK_PUNCT && !strcmp(t->text, "$") && is_p(peek2(), "(")) {
        /* $(...) (#181): a call of the function being written, itself, as
           JS's arguments.callee: a function at the top level, one inside a
           function, an anonymous one, or a function of a type */
        if (!parsing_fn)
            error_at(t->pos, "'$(...)' calls the function around it, and here there is none");
        if (parsing_fn->recv)
            error_at(t->pos, "'$(...)' calls the function around it, and this is %s of %s: write 'self.%s(...)'",
                     parsing_fn->attribute ? "an attribute" : "a method", parsing_fn->recv_name, parsing_fn->name);
        advance();
        Expr *e = new_expr(E_IDENT, t->pos);
        e->text = parsing_fn->name;
        e->target = parsing_fn;
        e->op = "callee";
        return e;
    }
    if (t->kind == TK_PUNCT && t->text[0] == '$')
        return parse_dollar();
    if (t->kind == TK_IDENT && anon_start >= 0) {
        /* a local of the function around an anonymous function (#32), or
           around a function defined inside it (#180); a function so
           defined is itself in scope */
        int i = binding_index(t->text);
        int locals = scope_marks.len ? (int)(intptr_t)scope_marks.data[0] : scope_names.len;
        if (i >= locals && i < anon_start && !function_named(t->text))
            error_at(t->pos, "%s cannot use '%s' of the function around it: C has no closures, so pass it as an "
                             "argument, or make it a global",
                     parsing_fn && parsing_fn->nested_in ? "a function defined inside a function" : "an anonymous function",
                     t->text);
    }
    if (t->kind == TK_IDENT && float_word(t->text) && binding_index(t->text) < 0 && !is_p(peek2(), "(") &&
        !function_named(t->text)) {
        /* nan, inf, infinity in any case (#261): literals of f64, as their
           text, so that what print shows reads back; a name the program
           declares is its own, and nan(...) C's function */
        advance();
        Expr *e = new_expr(E_LITERAL, t->pos);
        e->text = (t->text[0] == 'n' || t->text[0] == 'N') ? "nan" : "inf";
        return e;
    }
    if (t->kind == TK_IDENT && binding_index(t->text) < 0 && !function_named(t->text) && !is_p(peek2(), ".")) {
        /* red, rgb({1, 2, 3}): a case of a top-level enum with values that
           has no tag makes a value, as a word of the program (#120) */
        Decl *r;
        int k;
        Var *c = anon_word(t->text, &r, &k);
        if (c) {
            advance();
            return case_maker(t, t, r, c);
        }
    }
    if (t->kind == TK_IDENT && is_p(peek2(), ".") && peek_at(2)->kind == TK_IDENT &&
        (binding_index(t->text) < 0 || (function_named(t->text) && record_spelled(t->text)))) {
        /* T.n(x) and T.none make a value of an enum with values (#61); T.name
           and T.x also where a function is named as the type is, RegExp(...) (#162);
           T a path of nested types too, point.kind.none (#389) */
        int end;
        Decl *r = record_path(cur, &end);
        int path = r && is_p(&toks[end], ".") && toks[end + 1].kind == TK_IDENT ? end - cur - 1 : 0;
        if (r && !path && end > cur + 1)
            r = NULL; /* point.kind alone: a type, not a value */
        int k;
        Var *c = r && r->tagged ? case_named(r, peek_at(path + 2)->text, &k) : NULL;
        if (c) {
            for (int i = 0; i < path + 2; i++)
                advance();
            Token *cn = advance();
            return case_maker(t, cn, r, c);
        }
        if (r && r->name) { /* T.x, a type attribute (#133): the global T__x */
            char *cn = strfmt("%s__%s", r->name, peek_at(path + 2)->text);
            for (int i = 0; i < type_attrs.len; i++)
                if (!strcmp(type_attrs.data[i], cn) && binding_index(cn) >= 0) {
                    for (int j = 0; j < path + 3; j++)
                        advance();
                    Expr *e = new_expr(E_IDENT, t->pos);
                    e->text = cn;
                    return e;
                }
        }
        if (r && r->name) { /* T.name(...): a function of the type (#111), a name that overloads may share */
            char *full = strfmt("%s.%s", r->name, peek_at(path + 2)->text);
            if (function_named(full)) {
                for (int j = 0; j < path + 3; j++)
                    advance();
                Expr *e = new_expr(E_IDENT, t->pos);
                e->text = full;
                List cands = overloads_of(full, NULL);
                if (cands.len == 1)
                    e->target = cands.data[0];
                else
                    e->cands = cands;
                if (e->target && e->target->static_attr) {
                    /* T.x, a computed attribute of the type (#595): each
                       read calls it, with no parentheses */
                    if (is_p(peek(), "(") && !line_ends_expression())
                        error_at(peek()->pos, "'%s' is an attribute of the type: read it as '%s', with no parentheses",
                                 full, full);
                    if (is_p(peek(), "=") || is_p(peek(), ":=") || compound_op(peek()))
                        error_at(peek()->pos, "'%s' is computed, and never set: a stored attribute, 'static var %s = "
                                              "v', is",
                                 full, full);
                    Expr *x = new_expr(E_CALL, t->pos);
                    x->a = e;
                    resolve_call(x);
                    return x;
                }
                return e;
            }
        }
    }
    if (t->kind == TK_IDENT || t->kind == TK_NUMBER || t->kind == TK_CHAR || is_kw(t, "true") ||
        is_kw(t, "false")) {
        advance();
        Expr *e = new_expr(t->kind == TK_IDENT ? E_IDENT : E_LITERAL, t->pos);
        e->text = t->text;
        if (t->kind == TK_IDENT && !strcmp(t->text, "self") && parsing_fn && parsing_fn->static_attr)
            error_at(t->pos, "an attribute of a type has no self: '%s' is read by the type's name, with no value "
                             "before it; an attribute of a value, 'let %s.name:R { ... }', has one",
                     parsing_fn->name, parsing_fn->recv_name);
        if (t->kind == TK_IDENT && !strcmp(t->text, "self") && parsing_fn && parsing_fn->type_fn &&
            !parsing_fn->subscript) /* a subscript has self (#136) */
            error_at(t->pos, "a function of a type has no self: '%s' is called as %s(...), with no value before it; "
                             "a method, 'let %s.name()', has one",
                     parsing_fn->name, parsing_fn->name, parsing_fn->recv_name);
        if (t->kind == TK_IDENT && !strcmp(t->text, "self") && binding_index("self") < 0) /* (#621) */
            error_at(t->pos, "'self' is the value of a method, an attribute or a subscript, and a function has no "
                             "self");
        if (t->kind == TK_IDENT && !ascii_name(t->text))
            reject_unknown_name(t); /* (#385) */
        if (t->kind == TK_IDENT && local_enums.len) { /* an enumerator of the block's enum (#391): its C name */
            int b = binding_index(t->text);
            for (int i = local_enums.len - 1; i >= 0; i--)
                if ((int)(intptr_t)local_enum_at.data[i] == b)
                    e->text = ((Var *)local_enums.data[i])->cname;
        }
        if (t->kind == TK_IDENT && !strncmp(t->text, "_kv_", 4) &&
            strncmp(t->text, KV_OWN, strlen(KV_OWN))) /* as an unnamed parameter's (#388); not the program's own type (#600) */
            error_at(t->pos, "names starting with _kv_ are kelvinc's own, in the C it writes: '%s' is none of the "
                             "program's",
                     t->text);
        if (t->kind == TK_IDENT && !strcmp(t->text, "_") && binding_index("_") < 0 && !function_named("_"))
            error_at(t->pos, "'_' names nothing to read: it leaves out a name, as of an unnamed parameter or of "
                             "'for _ in'"); /* (#388) */
        /* an owner moved out is dead until assigned anew (#54) */
        if (t->kind == TK_IDENT && is_moved(t->text) && !is_p(peek(), "="))
            error_at(t->pos, "'%s' was moved out and holds nothing now: assign it anew before using it", t->text);
        /* a global, which no local hides (#493): one given its value at first
           use is read by its accessor, and one that owns is assigned as an
           owner is, what it held freed */
        if (t->kind == TK_IDENT) {
            int b = binding_index(t->text);
            int global_end = scope_marks.len ? (int)(intptr_t)scope_marks.data[0] : scope_names.len;
            e->global = b >= 0 && b < global_end;
            e->first_use = e->global && is_first_use_global(t->text);
        }
        /* a Kelvin function's name, which overloads may share (#41) */
        if (t->kind == TK_IDENT && !lookup_type(t->text) && function_named(t->text)) {
            List cands = overloads_of(t->text, NULL);
            if (cands.len == 1)
                e->target = cands.data[0];
            else
                e->cands = cands;
            ns_mark(e, t->text);
        }
        return e;
    }
    if (t->kind == TK_TPL_HEAD)
        return parse_template();
    if (t->kind == TK_STRING) {
        Expr *e = new_expr(E_STRING, t->pos);
        while (peek()->kind == TK_STRING)
            list_push(&e->items, advance()->text);
        return e;
    }
    reject_c_int_name(t);
    if ((is_kw(t, "Optional") || is_kw(t, "Result")) && is_p(peek2(), "<")) {
        /* Optional<T>(v), Optional<T>(), Optional<T>.some(v), Optional<T>.none (#72);
           Result<T, U>(v), Result<T, U>.ok(v), Result<T, U>.err(e) (#75) */
        advance();
        Type *vt = is_kw(t, "Optional") ? parse_optional_type(t) : parse_result_type(t);
        return variant_constructor(t, vt);
    }
    if (is_kw(t, "Set") && is_p(peek2(), "<")) {
        /* Set<T>(), Set<T>({a, b, c}), Set<T>(&other) (#71) */
        advance();
        Type *st = parse_set_type(t);
        if (!is_p(peek(), "("))
            error_at(peek()->pos, "%s is a type: make one with %s(), or write it after ':'", kelvin_type(st),
                     kelvin_type(st));
        advance();
        bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
        brace_ends_condition = brace_in_for = false;
        Expr *e;
        if (is_p(peek(), "{") || (is_p(peek(), "$") && is_p(peek2(), "{"))) {
            if (is_p(peek(), "$"))
                advance();
            e = set_of_list(t, st, NULL, NULL);
        } else {
            e = new_expr(E_CALL, t->pos);
            e->a = new_expr(E_IDENT, t->pos);
            e->a->text = "Set";
            e->op = "set";
            e->text = "";
            e->type = st;
            if (!is_p(peek(), ")")) {
                if (is_p(peek(), "[")) /* Set<i64>([1, 2]) (#768): its own sentence, where the [ was an array that is no value here */
                    error_at(peek()->pos, "%s takes nothing, the elements in {a, b, c}, or a borrow of another, '&s'",
                             kelvin_type(st));
                Expr *x = parse_assign();
                Type *xt = value_type(x);
                if (!(xt && xt->kind == T_PTR && is_set_owner(xt->elem) && !strcmp(xt->elem->name, st->name)))
                    error_at(x->pos, "%s takes nothing, the elements in {a, b, c}, or a borrow of another, '&s'",
                             kelvin_type(st));
                e->text = "copy";
                list_push(&e->items, x);
            }
        }
        brace_ends_condition = saved_brace;
        brace_in_for = saved_for;
        expect_p(")");
        return e;
    }
    if (is_kw(t, "Dictionary") && is_p(peek2(), "<")) {
        /* Dictionary<K, V>(), Dictionary<K, V>([k: v, ...]), Dictionary<K, V>(&other) (#65) */
        advance();
        Type *dt = parse_dict_types(t);
        if (!is_p(peek(), "("))
            error_at(peek()->pos, "%s is a type: make one with %s(), or write it after ':'", kelvin_type(dt),
                     kelvin_type(dt));
        advance();
        bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
        brace_ends_condition = brace_in_for = false;
        Expr *e;
        if (is_p(peek(), "{") || (is_p(peek(), "$") && is_p(peek2(), "{"))) {
            if (is_p(peek(), "$"))
                advance();
            e = dict_of_list(t, dt, NULL, NULL, false);
        } else {
            e = new_expr(E_CALL, t->pos);
            e->a = new_expr(E_IDENT, t->pos);
            e->a->text = "Dictionary";
            e->op = "dict";
            e->text = "";
            e->type = dt;
            if (!is_p(peek(), ")")) {
                if (is_p(peek(), "[")) /* Dictionary<K, V>([1, 2]) (#768) */
                    error_at(peek()->pos, "%s takes nothing, the entries in {k: v, ...}, or a borrow of another, '&d'",
                             kelvin_type(dt));
                Expr *x = parse_assign();
                Type *xt = value_type(x);
                if (!(xt && xt->kind == T_PTR && is_dict_owner(xt->elem) && !strcmp(xt->elem->name, dt->name)))
                    error_at(x->pos, "%s takes nothing, the entries in {k: v, ...}, or a borrow of another, '&d'",
                             kelvin_type(dt));
                e->text = "copy";
                list_push(&e->items, x);
            }
        }
        brace_ends_condition = saved_brace;
        brace_in_for = saved_for;
        expect_p(")");
        return e;
    }
    if (is_kw(t, "Array") && (is_p(peek2(), "<") || is_p(peek2(), "("))) {
        /* Array<T>(), Array<T>(n) of n zero elements, Array<T>(a) of a
           fixed array of T, Array<T>(&other) a copy (#57); Array<T>([...])
           of the elements written, and Array([...]), Array(a) and
           Array(&other), with T inferred from the argument (#58) */
        advance();
        Type *at = is_p(peek(), "<") ? array_type(t, parse_array_elem()) : NULL;
        if (!is_p(peek(), "("))
            error_at(peek()->pos, "Array<%s> is a type: make one with Array<%s>(), or write it after ':'",
                     kelvin_type(at->elem), kelvin_type(at->elem));
        advance();
        Expr *e = new_expr(E_CALL, t->pos);
        e->a = new_expr(E_IDENT, t->pos);
        e->a->text = "Array";
        e->op = "array";
        e->type = at;
        bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
        brace_ends_condition = brace_in_for = false;
        if (is_p(peek(), "[")) { /* the elements (#58) */
            e = array_of_list(t, at, false);
            brace_ends_condition = saved_brace;
            brace_in_for = saved_for;
            if (!is_p(peek(), ")"))
                error_at(peek()->pos, "Array([...]) takes the elements alone: expected ')'");
            advance();
            return e;
        }
        while (!is_p(peek(), ")")) {
            list_push(&e->items, parse_assign());
            if (!accept_p(","))
                break;
        }
        brace_ends_condition = saved_brace;
        brace_in_for = saved_for;
        expect_p(")");
        if (e->items.len > 1)
            error_at(t->pos, "Array%s takes nothing, a count, the elements in [...], a fixed array, or a borrow of "
                             "an Array",
                     at ? "<T>" : "");
        Expr *x = e->items.len ? e->items.data[0] : NULL;
        if (!at) {
            Type *xt = x ? value_type(x) : NULL;
            if (xt && xt->kind == T_ARRAY && xt->elem) {
                value_type_at = &x->pos; /* Array(b) of rows: at b (#780) */
                check_array_elem(xt->elem);
                value_type_at = NULL;
                at = e->type = array_type(t, xt->elem);
            } else if (xt && xt->kind == T_PTR && is_array_owner(xt->elem)) {
                at = e->type = xt->elem;
            } else {
                error_at(t->pos, "Array(%s) has no element type: write Array<T>(%s), or the elements, Array([...])",
                         x ? "x" : "", x ? "x" : "");
            }
        }
        if (x) {
            Type *xt = value_type(x);
            if (owner_place(x))
                error_at(x->pos, "Array<T>(a) would copy an owner: write a.copy(), or Array<T>(&a)");
            /* Array<T>(x) of an x that is no count, no fixed array and no borrow of an Array of T (#771), in kc's
               sentences: C's error before, and a cstr's and an &x's were built */
            Type *ut = xt ? unqualified(xt) : NULL;
            if (ut && ut->kind == T_TYPEOF)
                ut = ut->elem ? unqualified(ut->elem) : NULL;
            Decl *xr;
            bool null = x->kind == E_LITERAL && x->text && !strcmp(x->text, "nowhere");
            bool count = ut && ut->kind == T_BASE && (number_kind(ut) || !strcmp(ut->name, "bool") || type_class(ut, &xr) == 'u');
            bare_tags = true;
            char *w = kelvin_type(at);
            if (xt && xt->kind == T_ARRAY) {
                /* a fixed array, copied in: of T's elements, where one of another's was copied as it lay */
                if (xt->elem && at->elem && strcmp(kelvin_type(own_unqualified(xt->elem)), kelvin_type(own_unqualified(at->elem))))
                    error_at(x->pos, "%s(a) takes a fixed array of %s, and this is %s", w, kelvin_type(at->elem),
                             kelvin_type(xt));
            } else if (ut && ut->kind == T_PTR && !is_cstr(ut)) {
                if (!(ut->elem && is_array_owner(unqualified(ut->elem)) && !strcmp(kelvin_type(unqualified(ut->elem)), w))) {
                    if (x->kind == E_PREFIX && x->op && !strcmp(x->op, "&"))
                        error_at(x->pos, "%s(&a) copies %s %s, and this lends %s", w, article(w), w,
                                 ut->elem ? kelvin_type(unqualified(ut->elem)) : "not one");
                    error_at(x->pos, "%s(n) takes a count, and this is %s", w, kelvin_type(ut));
                }
            } else if (x->kind == E_STRING || null || (ut && ut->kind != T_ARRAY && !count)) {
                error_at(x->pos, "%s(n) takes a count, and this is %s", w,
                         x->kind == E_STRING ? "text" : null ? "any^" : kelvin_type(ut));
            }
            bare_tags = false;
            e->text = xt && xt->kind == T_ARRAY ? "fixed" : xt && xt->kind == T_PTR ? "copy" : "zeros";
            if (xt && xt->kind == T_ARRAY && !xt->size)
                error_at(x->pos, "the fixed array's count is not known here");
            if (xt && xt->kind == T_ARRAY && zero_size(xt->elem)) /* its declared length (#499) */
                e->c = xt->size;
        }
        return e;
    }
    if (is_kw(t, "Iterator") && (is_p(peek2(), "(") || is_p(peek2(), "<")))
        return parse_iterator(t); /* Iterator(state) { ... } (#325) */
    if (is_kw(t, "IO") && is_p(peek2(), "("))
        require_module("IO", t->pos);
    if (is_kw(t, "IO") && is_p(peek2(), "(")) {
        /* IO(path, mode) (#82): the IO, straight (#109), with f.error the
           errno when it did not open; path and mode text, a String or a
           Bytes */
        advance();
        advance();
        Expr *e = new_expr(E_CALL, t->pos);
        e->a = new_expr(E_IDENT, t->pos);
        e->a->text = "IO";
        e->op = "io";
        bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
        brace_ends_condition = brace_in_for = false;
        while (!is_p(peek(), ")")) {
            list_push(&e->items, parse_assign());
            if (!accept_p(","))
                break;
        }
        brace_ends_condition = saved_brace;
        brace_in_for = saved_for;
        expect_p(")");
        if (e->items.len < 1 || e->items.len > 2)
            error_at(t->pos, "IO takes a path and a mode, as in IO(\"log.txt\", \"w\"): text, a String or a Bytes; "
                             "a path alone opens for reading (#101); or a file descriptor and a mode, IO(fd, \"r\")");
        Expr *first = e->items.data[0];
        Type *ft = value_type(first);
        Decl *fr;
        if (is_io(ft))
            error_at(first->pos, "IO takes a descriptor number here: an IO's is 'f.fd'");
        if (number_expr(first) || (ft && type_class(ft, &fr) == 'i'))
            e->text = "fd"; /* IO(fd, mode) (#86): a descriptor's, as fdopen gives it */
        if (e->text && e->items.len < 2)
            error_at(t->pos, "IO of a descriptor takes a mode too, as in IO(fd, \"r\")");
        for (int i = e->text ? 1 : 0; i < e->items.len; i++) {
            Expr *a = e->items.data[i];
            Type *at = value_type(a);
            if (is_string(at) || is_bytes(at)) {
                if (!owner_place(a))
                    error_at(a->pos, "the %s of IO is a %s that an expression gives: bind it to a variable first",
                             i ? "mode" : "path", is_string(at) ? "String" : "Bytes");
                e->items.data[i] = property(a, &(Token){.kind = TK_IDENT, .pos = a->pos, .text = "cstr"}, "cstr");
            } else if (at && !is_text_expr(a)) {
                error_at(a->pos, "the %s of IO is text, a String or a Bytes, and this is %s", i ? "mode" : "path",
                         kelvin_type(at));
            }
        }
        e->type = base_type("IO", t->pos);
        return e;
    }
    if (is_kw(t, "OS") && is_p(peek2(), "."))
        require_module("OS", t->pos);
    if (is_kw(t, "SYS") && is_p(peek2(), "."))
        uses_sys = true;
    if (is_kw(t, "OS") && is_p(peek2(), ".") && peek_at(2)->kind == TK_IDENT && !strcmp(peek_at(2)->text, "mkstemp") &&
        !module_imported("IO"))
        error_at(t->pos, "OS.mkstemp gives an IO, a module: write '#import <IO>' at the top of the file");
    if ((is_kw(t, "OS") || is_kw(t, "SYS")) && is_p(peek2(), ".")) {
        /* OS.name(args) and SYS.name (#94): the system around the program,
           and the program itself, as the prelude's namespaces */
        /* args: NULL a property; else one letter per argument, t text (a
           String or a Bytes too), i an integer, f a number */
        static const struct { const char *ns, *name, *args, *gives; } members[] = {
            {"SYS", "argv", NULL, "argv"},      {"SYS", "exit", "i", "void"},      {"SYS", "platform", NULL, "cstr"},
            {"OS", "cwd", NULL, "res_string"},  {"OS", "chdir", "t", "i32"},       {"OS", "env", "t", "opt_cstr"},
            {"OS", "setenv", "tt", "i32"},      {"OS", "unsetenv", "t", "i32"},    {"OS", "exists", "t", "bool"},
            {"OS", "isdir", "t", "bool"},       {"OS", "isfile", "t", "bool"},     {"OS", "islink", "t", "bool"},
            {"OS", "remove", "t", "i32"},       {"OS", "unlink", "t", "i32"},      {"OS", "rename", "tt", "i32"},
            {"OS", "mkdir", "t", "i32"},        {"OS", "makedirs", "t", "i32"},    {"OS", "rmdir", "t", "i32"},
            {"OS", "listdir", "t", "listdir"},  {"OS", "stat", "t", "stat"},       {"OS", "lstat", "t", "stat"},
            {"OS", "symlink", "tt", "i32"},     {"OS", "readlink", "t", "res_string"}, {"OS", "link", "tt", "i32"},
            {"OS", "chmod", "ti", "i32"},       {"OS", "truncate", "ti", "i32"},   {"OS", "realpath", "t", "res_string"},
            {"OS", "basename", "t", "string"},  {"OS", "dirname", "t", "string"},  {"OS", "join", "tt", "string"},
            {"OS", "system", "t", "i32"},       {"OS", "kill", "ii", "i32"},       {"OS", "umask", "i", "i32"},
            {"OS", "pid", NULL, "i32"},         {"OS", "ppid", NULL, "i32"},       {"OS", "uid", NULL, "i32"},
            {"OS", "gid", NULL, "i32"},         {"OS", "user", NULL, "opt_string"}, {"OS", "host", NULL, "res_string"},
            {"OS", "time", NULL, "f64"},        {"OS", "sleep", "f", "void"},      {"OS", "tmpdir", NULL, "cstr"},
            {"OS", "walk", "t", "listdir"},     {"OS", "glob", "t", "listdir"},    {"OS", "mkstemp", "t", "temp"},
            {"OS", "mkdtemp", "t", "res_string"}, {"OS", "utime", "tff", "i32"}, {"OS", "touch", "t", "i32"},
            {"OS", "chown", "tii", "i32"},      {"OS", "lchown", "tii", "i32"},    {"OS", "username", "i", "opt_string"},
            {"OS", "groupname", "i", "opt_string"},
            {"OS", "strerror", "i", "string"},   {"OS", "environ", NULL, "listdir"},  {"OS", "euid", NULL, "i32"},
            {"OS", "egid", NULL, "i32"},         {"OS", "groups", NULL, "ints"},      {"OS", "uname", NULL, "uname"},
            {"OS", "readable", "t", "bool"},     {"OS", "writable", "t", "bool"},     {"OS", "executable", "t", "bool"},
            {"OS", "isabs", "t", "bool"},        {"OS", "splitext", "t", "splitext"}, {"OS", "normpath", "t", "string"},
            {"OS", "relpath", "tt", "string"},   {"OS", "expanduser", "t", "string"}, {"OS", "samefile", "tt", "bool"},
            {"OS", "mkfifo", "t", "i32"},        {"OS", "sync", "", "void"},          {"OS", "cpus", NULL, "i32"},
            {"OS", "loadavg", NULL, "loadavg"},  {"OS", "urandom", "i", "res_bytes"}, {"OS", "isatty", "i", "bool"},
            {"OS", "sep", NULL, "cstr"},         {"OS", "linesep", NULL, "cstr"},     {"OS", "devnull", NULL, "cstr"},
            {"OS", "name", NULL, "cstr"},        {"OS", "terminalsize", NULL, "terminalsize"},
            {"OS", "diskusage", "t", "diskusage"},
        };
        bool sys = is_kw(t, "SYS");
        advance();
        advance();
        Token *n = peek();
        char *name = expect_ident(sys ? "argv, exit or platform" : "a name, as in OS.cwd");
        int which = -1;
        for (size_t k = 0; k < sizeof members / sizeof members[0]; k++)
            if (!strcmp(members[k].ns, sys ? "SYS" : "OS") && !strcmp(members[k].name, name))
                which = (int)k;
        if (which < 0)
            error_at(n->pos,
                     sys ? "SYS has argv, exit(code) and platform, not '%s'"
                         : "OS has no '%s': see documents/os.md for cwd, chdir, env, setenv, unsetenv, exists, isdir, "
                           "isfile, islink, remove, unlink, rename, mkdir, makedirs, rmdir, listdir, stat, lstat, "
                           "symlink, readlink, link, chmod, truncate, realpath, basename, dirname, join, system, kill, "
                           "umask, pid, ppid, uid, gid, user, host, time, sleep, tmpdir, walk, glob, mkstemp, mkdtemp, utime, "
                           "touch, chown, lchown, username, groupname, strerror, environ, euid, egid, groups, uname, "
                           "readable, writable, executable, isabs, splitext, normpath, relpath, expanduser, samefile, "
                           "mkfifo, sync, cpus, loadavg, urandom, isatty, sep, linesep, devnull, name, terminalsize and "
                           "diskusage",
                     name);
        Expr *e = new_expr(E_CALL, t->pos);
        e->op = sys ? "sys" : "os";
        e->text = name;
        const char *args = members[which].args;
        int arity = args ? (int)strlen(args) : -1;
        if (!args) { /* a property, also written with () */
            if (accept_p("("))
                expect_p(")");
        } else {
            if (!accept_p("("))
                error_at(peek()->pos, "%s.%s takes %d argument%s: write %s.%s(...)", sys ? "SYS" : "OS", name, arity,
                         arity == 1 ? "" : "s", sys ? "SYS" : "OS", name);
            bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
            brace_ends_condition = brace_in_for = false;
            while (!is_p(peek(), ")")) {
                list_push(&e->items, parse_assign());
                if (!accept_p(","))
                    break;
            }
            brace_ends_condition = saved_brace;
            brace_in_for = saved_for;
            expect_p(")");
            if (e->items.len != arity)
                error_at(t->pos, "%s.%s takes %d argument%s", sys ? "SYS" : "OS", name, arity, arity == 1 ? "" : "s");
            for (int i = 0; i < e->items.len; i++) {
                Expr *a = e->items.data[i];
                Type *at = value_type(a);
                Decl *ar;
                char ac = at ? type_class(at, &ar) : 0;
                if (args[i] == 'i' || args[i] == 'f') { /* a number, or a name only C sees, as ENOENT is */
                    bool ok = !at || (args[i] == 'f' ? (ac == 'i' || ac == 'f' || number_expr(a)) : ac == 'i' || number_expr(a));
                    if (!ok || is_text_expr(a))
                        error_at(a->pos, "argument %d of %s.%s is %s, and this is %s", i + 1, sys ? "SYS" : "OS", name,
                                 args[i] == 'f' ? "a number" : "an integer", at ? kelvin_type(at) : "not one");
                    continue;
                }
                if (is_string(at) || is_bytes(at)) {
                    if (!owner_place(a))
                        error_at(a->pos, "an argument of %s.%s is a %s that an expression gives: bind it to a variable first",
                                 sys ? "SYS" : "OS", name, is_string(at) ? "String" : "Bytes");
                    e->items.data[i] = property(a, &(Token){.kind = TK_IDENT, .pos = a->pos, .text = "cstr"}, "cstr");
                } else if ((at && !is_text_expr(a)) || number_expr(a)) {
                    error_at(a->pos, "an argument of %s.%s is text, a String or a Bytes, and this is %s", sys ? "SYS" : "OS",
                             name, at ? kelvin_type(at) : "a number");
                }
            }
        }
        const char *gives = members[which].gives;
        e->a = new_expr(E_IDENT, t->pos); /* what it gives, for the codegen */
        e->a->text = (char *)gives;
        if (!strcmp(gives, "i32"))
            e->type = base_type("i32", t->pos);
        else if (!strcmp(gives, "f64"))
            e->type = base_type("f64", t->pos);
        else if (!strcmp(gives, "bool"))
            e->type = base_type("bool", t->pos), e->is_bool = true;
        else if (!strcmp(gives, "cstr"))
            e->type = cstr_type(t->pos);
        else if (!strcmp(gives, "string"))
            e->type = base_type("String", t->pos);
        else if (!strcmp(gives, "argv"))
            e->type = array_type(t, cstr_type(t->pos));
        else if (!strcmp(gives, "res_string"))
            e->type = variant_type(t, "res", base_type("String", t->pos), base_type("i32", t->pos));
        else if (!strcmp(gives, "opt_cstr"))
            e->type = optional_type(t, cstr_type(t->pos));
        else if (!strcmp(gives, "opt_string"))
            e->type = optional_type(t, base_type("String", t->pos));
        else if (!strcmp(gives, "listdir"))
            e->type = variant_type(t, "res", array_type(t, base_type("String", t->pos)), base_type("i32", t->pos));
        else if (struct_spec(gives)) /* stat, uname, splitext, loadavg, terminalsize, diskusage */
            e->type = variant_type(t, "res", anon_struct(t, struct_spec(gives)), base_type("i32", t->pos));
        else if (!strcmp(gives, "temp"))
            e->type = variant_type(t, "res", temp_type(t), base_type("i32", t->pos));
        else if (!strcmp(gives, "ints"))
            e->type = variant_type(t, "res", array_type(t, base_type("i32", t->pos)), base_type("i32", t->pos));
        else if (!strcmp(gives, "res_bytes"))
            e->type = variant_type(t, "res", base_type("Bytes", t->pos), base_type("i32", t->pos));
        return e; /* "void": SYS.exit, OS.sleep and OS.sync have no value */
    }
    if (is_kw(t, "IO") && is_p(peek2(), "."))
        require_module("IO", t->pos);
    if (is_kw(t, "IO") && is_p(peek2(), ".")) {
        /* IO.stdin, IO.stdout, IO.stderr (#82), also written with ();
           IO.popen(command, mode), IO.pipe() (#87) */
        advance();
        advance();
        Token *n = peek();
        char *which = expect_ident("stdin, stdout, stderr, popen, exec, pipe or strerror");
        if (!strcmp(which, "strerror")) {
            /* IO.strerror(code) (#103): the message for an err, as OS.strerror is */
            expect_p("(");
            Expr *e = new_expr(E_CALL, t->pos);
            e->op = "os";
            e->text = "strerror";
            e->a = new_expr(E_IDENT, t->pos);
            e->a->text = "string";
            Expr *code = parse_assign();
            Type *ct = value_type(code);
            Decl *cr;
            if ((ct && type_class(ct, &cr) != 'i') || is_text_expr(code))
                error_at(code->pos, "IO.strerror takes an err, an integer, as in IO.strerror(r.err)");
            list_push(&e->items, code);
            expect_p(")");
            e->type = base_type("String", t->pos);
            return e;
        }
        if (!strcmp(which, "exec")) {
            /* IO.exec(args, mode) (#90): a program, no shell; args a list of
               text, ["ls", "-l"], or an Array of cstr or of String in a
               variable */
            expect_p("(");
            Expr *e = new_expr(E_CALL, t->pos);
            e->op = "io_exec"; /* e->a is the directory, when one is given (#92) */
            bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
            brace_ends_condition = brace_in_for = false;
            if (accept_p("[")) {
                e->text = "list";
                while (!is_p(peek(), "]")) {
                    Expr *a = parse_assign();
                    Type *at = value_type(a);
                    if (is_string(at) || is_bytes(at)) {
                        if (!owner_place(a))
                            error_at(a->pos, "an argument of IO.exec is a %s that an expression gives: bind it to a "
                                             "variable first",
                                     is_string(at) ? "String" : "Bytes");
                        a = property(a, &(Token){.kind = TK_IDENT, .pos = a->pos, .text = "cstr"}, "cstr");
                    } else if ((at && !is_text_expr(a)) || number_expr(a)) {
                        error_at(a->pos, "an argument of IO.exec is text, a String or a Bytes, and this is %s",
                                 at ? kelvin_type(at) : "a number");
                    }
                    list_push(&e->items, a);
                    if (!accept_p(","))
                        break;
                }
                expect_p("]");
                if (!e->items.len)
                    error_at(t->pos, "IO.exec takes the program and its arguments, as in IO.exec([\"ls\", \"-l\"], \"r\")");
            } else {
                Expr *a = parse_assign();
                Type *at = value_type(a);
                if (!is_array_owner(at) || !(is_cstr(at->elem) || is_string(at->elem)))
                    error_at(a->pos, "IO.exec takes a list of arguments, [\"ls\", \"-l\"], or an Array of cstr or of String "
                                     "in a variable, and this is %s",
                             at                ? kelvin_type(at)
                             : is_text_expr(a) ? "one text: write the program and each argument apart, with no shell "
                                                 "to split them"
                                               : "not one");
                if (!owner_place(a))
                    error_at(a->pos, "the arguments of IO.exec are an Array that an expression gives: bind it to a variable "
                                     "first");
                e->text = is_string(at->elem) ? "strings" : "cstrs";
                e->b = a;
            }
            if (!accept_p(","))
                error_at(peek()->pos, "IO.exec takes the arguments and then a mode, \"r\" or \"w\", then a directory and an "
                                      "environment if wanted");
            Expr *m = parse_assign();
            Type *mt = value_type(m);
            if (is_string(mt) || is_bytes(mt)) {
                if (!owner_place(m))
                    error_at(m->pos, "the mode of IO.exec is a %s that an expression gives: bind it to a variable first",
                             is_string(mt) ? "String" : "Bytes");
                m = property(m, &(Token){.kind = TK_IDENT, .pos = m->pos, .text = "cstr"}, "cstr");
            } else if (mt && !is_text_expr(m)) {
                error_at(m->pos, "the mode of IO.exec is text, \"r\" or \"w\", and this is %s", kelvin_type(mt));
            }
            e->c = m;
            if (accept_p(",")) {
                /* IO.exec(args, mode, dir) and IO.exec(args, mode, dir, env) (#92):
                   the directory, text or a String, "" for the current; the
                   environment's "NAME=value" entries, a list or an Array */
                Expr *d = parse_assign();
                Type *dt = value_type(d);
                if (is_string(dt) || is_bytes(dt)) {
                    if (!owner_place(d))
                        error_at(d->pos, "the directory of IO.exec is a %s that an expression gives: bind it to a variable "
                                         "first",
                                 is_string(dt) ? "String" : "Bytes");
                    d = property(d, &(Token){.kind = TK_IDENT, .pos = d->pos, .text = "cstr"}, "cstr");
                } else if ((dt && !is_text_expr(d)) || number_expr(d)) {
                    error_at(d->pos, "the directory of IO.exec is text or a String, \"\" for the current one, and this is %s",
                             dt ? kelvin_type(dt) : "a number");
                }
                e->a = d;
                if (accept_p(",")) {
                    if (accept_p("[")) {
                        Expr *env = new_expr(E_INIT, t->pos);
                        env->bracket = true;
                        while (!is_p(peek(), "]")) {
                            Expr *a = parse_assign();
                            Type *at = value_type(a);
                            if (is_string(at) || is_bytes(at)) {
                                if (!owner_place(a))
                                    error_at(a->pos, "an entry of IO.exec's environment is a %s that an expression gives: "
                                                     "bind it to a variable first",
                                             is_string(at) ? "String" : "Bytes");
                                a = property(a, &(Token){.kind = TK_IDENT, .pos = a->pos, .text = "cstr"}, "cstr");
                            } else if ((at && !is_text_expr(a)) || number_expr(a)) {
                                error_at(a->pos, "an entry of IO.exec's environment is text, \"NAME=value\", a String or a "
                                                 "Bytes, and this is %s",
                                         at ? kelvin_type(at) : "a number");
                            }
                            list_push(&env->items, a);
                            if (!accept_p(","))
                                break;
                        }
                        expect_p("]");
                        e->d = env;
                    } else {
                        Expr *a = parse_assign();
                        Type *at = value_type(a);
                        if (!is_array_owner(at) || !(is_cstr(at->elem) || is_string(at->elem)))
                            error_at(a->pos, "the environment of IO.exec is a list of \"NAME=value\" entries, or an Array of "
                                             "cstr or of String in a variable, and this is %s",
                                     at ? kelvin_type(at) : "not one");
                        if (!owner_place(a))
                            error_at(a->pos, "the environment of IO.exec is an Array that an expression gives: bind it to a "
                                             "variable first");
                        e->d = a;
                        e->recv_type = at; /* cstr or String entries, for the codegen */
                    }
                    if (accept_p(",")) {
                        /* IO.exec(args, mode, dir, env, fresh) (#93): true for an
                           environment of the entries alone */
                        Expr *f = parse_assign();
                        if (!seen_bool(f))
                            error_at(f->pos, "the fifth argument of IO.exec is a bool: true for an environment made from "
                                             "nothing but the entries, false for them added to this program's");
                        e->fresh = f;
                    }
                }
            }
            brace_ends_condition = saved_brace;
            brace_in_for = saved_for;
            expect_p(")");
            e->type = base_type("IO", t->pos); /* straight (#110): f.error when the program could not start */
            return e;
        }
        if (!strcmp(which, "popen") || !strcmp(which, "pipe")) {
            bool process = !strcmp(which, "popen");
            expect_p("(");
            Expr *e = new_expr(E_CALL, t->pos);
            e->a = new_expr(E_IDENT, t->pos);
            e->a->text = "IO";
            bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
            brace_ends_condition = brace_in_for = false;
            while (!is_p(peek(), ")")) {
                list_push(&e->items, parse_assign());
                if (!accept_p(","))
                    break;
            }
            brace_ends_condition = saved_brace;
            brace_in_for = saved_for;
            expect_p(")");
            if (process) {
                if (e->items.len != 2)
                    error_at(t->pos, "IO.popen takes a command and a mode, as in IO.popen(\"ls -l\", \"r\")");
                for (int i = 0; i < 2; i++) {
                    Expr *a = e->items.data[i];
                    Type *at = value_type(a);
                    if (is_string(at) || is_bytes(at)) {
                        if (!owner_place(a))
                            error_at(a->pos, "the %s of IO.popen is a %s that an expression gives: bind it to a "
                                             "variable first",
                                     i ? "mode" : "command", is_string(at) ? "String" : "Bytes");
                        e->items.data[i] = property(a, &(Token){.kind = TK_IDENT, .pos = a->pos, .text = "cstr"}, "cstr");
                    } else if (at && !is_text_expr(a)) {
                        error_at(a->pos, "the %s of IO.popen is text, a String or a Bytes, and this is %s",
                                 i ? "mode" : "command", kelvin_type(at));
                    }
                }
                e->op = "io";
                e->text = "popen";
                e->type = base_type("IO", t->pos); /* straight (#110): f.error when it could not start */
            } else {
                if (e->items.len)
                    error_at(t->pos, "IO.pipe takes nothing, and gives {reader: IO, writer: IO}");
                e->op = "io_pipe";
                e->type = pipe_type(t); /* straight (#110): both ends carry the error of a pipe not made */
            }
            return e;
        }
        if (strcmp(which, "stdin") && strcmp(which, "stdout") && strcmp(which, "stderr"))
            error_at(n->pos, "IO has stdin, stdout, stderr, popen(command, mode), exec(args, mode), pipe() and "
                             "strerror(err), not '%s'; a file is IO(path, mode)",
                     which);
        if (accept_p("("))
            expect_p(")");
        Expr *e = new_expr(E_CALL, t->pos);
        e->a = new_expr(E_IDENT, t->pos);
        e->a->text = "IO";
        e->op = "io_std";
        e->text = which;
        e->type = base_type("IO", t->pos);
        return e;
    }
    if ((is_kw(t, "Bytes") || is_kw(t, "String")) && is_p(peek2(), ".") && peek_at(2)->kind == TK_IDENT &&
        is_p(peek_at(3), "(")) {
        /* Bytes.name(...), String.name(...): a function of the type the
           program declares (#168), unless it is the built-in one-argument
           Bytes.fromBase64 or Bytes.unescape (#155, #167) */
        char *full = strfmt("%s.%s", t->text, peek_at(2)->text);
        bool builtin_one = is_kw(t, "Bytes") &&
                           (!strcmp(peek_at(2)->text, "fromBase64") || !strcmp(peek_at(2)->text, "unescape")) &&
                           call_args_ahead(cur + 3) == 1;
        if (function_named(full) && !builtin_one) {
            advance();
            advance();
            advance();
            Expr *e = new_expr(E_IDENT, t->pos);
            e->text = full;
            List cands = overloads_of(full, NULL);
            if (cands.len == 1)
                e->target = cands.data[0];
            else
                e->cands = cands;
            return e;
        }
    }
    if (is_kw(t, "Bytes") && is_p(peek2(), ".") && peek_at(2)->kind == TK_IDENT &&
        (!strcmp(peek_at(2)->text, "fromBase64") || !strcmp(peek_at(2)->text, "unescape")) && is_p(peek_at(3), "(")) {
        /* Bytes.fromBase64(text) (#155): of a cstr, or of a String borrowed,
           &s; either alphabet, the padding optional. Bytes.unescape(text)
           (#167): the bytes the escapes of text stand for, the same way */
        bool b64 = !strcmp(peek_at(2)->text, "fromBase64");
        const char *what = b64 ? "Bytes.fromBase64" : "Bytes.unescape";
        advance();
        advance();
        advance();
        advance();
        Expr *e = new_expr(E_CALL, t->pos);
        e->a = new_expr(E_IDENT, t->pos);
        e->a->text = (char *)what;
        e->op = b64 ? "bytes_from_base64" : "bytes_unescape";
        bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
        brace_ends_condition = brace_in_for = false;
        if (is_p(peek(), ")"))
            error_at(peek()->pos, "%s takes text, a cstr, or a String borrowed, '&s'", what);
        Expr *arg = parse_assign();
        brace_ends_condition = saved_brace;
        brace_in_for = saved_for;
        expect_p(")");
        Type *at = value_type(arg);
        bool borrow = arg->kind == E_PREFIX && !strcmp(arg->op, "&") && is_string(value_type(arg->a));
        if (borrow)
            e->text = "string";
        else if (is_text_expr(arg) || (at && is_cstr(at)))
            e->text = "text";
        else if (at && is_string(at))
            error_at(arg->pos, "%s of a String takes a borrow: write '&%s'", what, arg->kind == E_IDENT ? arg->text : "s");
        else
            error_at(arg->pos, "%s takes text, a cstr, or a String borrowed, '&s', and this is %s", what,
                     at ? kelvin_type(at) : "no text");
        list_push(&e->items, arg);
        return e;
    }
    if ((is_kw(t, "Bytes") || is_kw(t, "String")) && is_p(peek2(), "(")) {
        /* Bytes(), Bytes(n), Bytes(text), Bytes(&b), Bytes(p, n) (#54);
           String(), String(text), String(&b) of a Bytes, validated (#55) */
        bool string = is_kw(t, "String");
        advance();
        advance();
        Expr *e = new_expr(E_CALL, t->pos);
        e->a = new_expr(E_IDENT, t->pos);
        e->a->text = t->text;
        e->op = string ? "string" : "bytes";
        bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
        brace_ends_condition = brace_in_for = false;
        if (!string && is_p(peek(), "[")) {
            /* Bytes([0, 1, 255]) (#172): the bytes written out, each a byte's value */
            Token *open = advance();
            Expr *list = new_expr(E_INIT, open->pos);
            list->bracket = true;
            while (!is_p(peek(), "]")) {
                Expr *x = parse_assign();
                Expr *lit = x->kind == E_PREFIX && !strcmp(x->op, "-") ? x->a : x;
                if (lit->kind == E_LITERAL && isdigit((unsigned char)lit->text[0]) &&
                    (lit != x || strtoull(lit->text, NULL, 0) > 255))
                    error_at(x->pos, "a byte of Bytes([...]) is 0 to 255, and this is %s%s", lit != x ? "-" : "", lit->text);
                list_push(&list->items, x);
                list_push(&list->designators, NULL);
                if (!accept_p(","))
                    break;
            }
            expect_p("]");
            list_push(&e->items, list);
            e->text = "list";
        }
        while (!e->text && !is_p(peek(), ")")) {
            list_push(&e->items, parse_assign());
            if (!accept_p(","))
                break;
        }
        brace_ends_condition = saved_brace;
        brace_in_for = saved_for;
        expect_p(")");
        if (e->items.len > (string ? 1 : 2))
            error_at(t->pos, string ? "String takes nothing, text, or a borrow of a Bytes, '&b'"
                                    : "Bytes takes nothing, a count, text, a borrow of a Bytes or of a String, bytes in "
                                      "brackets, or bytes and their count");
        if (e->items.len == 1 && owner_place(e->items.data[0]) && !string && is_string(value_type(e->items.data[0])))
            error_at(t->pos, "Bytes(s) of a String is written Bytes(&s), a copy of its bytes (#291)");
        if (e->items.len == 1 && owner_place(e->items.data[0]))
            error_at(t->pos, "%s(x) would copy an owner: write x.copy(), %s", t->text,
                     string ? "String(&b) of a Bytes, or b.string() for a Result" : "or Bytes(&b)");
        Type *xt = e->items.len == 1 ? value_type(e->items.data[0]) : NULL;
        if (xt && is_owner(unqualified(xt))) { /* an owner an expression gives, which C took for text (#412) */
            xt = unqualified(xt);
            if (string ? is_string(xt) : is_bytes(xt))
                error_at(t->pos, "%s(x) of a %s is one already: leave out %s(...)", t->text, t->text, t->text);
            if (string && is_bytes(xt))
                error_at(t->pos, "String(b) of a Bytes is written String(&b), checked, or b.string() for a Result");
            if (!string && is_string(xt))
                error_at(t->pos, "Bytes(s) of a String is written Bytes(&s), a copy of its bytes (#291)");
            bare_tags = true;
            char *w = kelvin_type(xt);
            bare_tags = false;
            error_at(t->pos, "%s, and this is %s", string ? "String takes nothing, text, or a borrow of a Bytes, '&b'"
                                                          : "Bytes takes nothing, a count, text, a borrow of a Bytes or "
                                                            "of a String, bytes in brackets, or bytes and their count",
                     w);
        }
        return e;
    }
    if (is_converter(t) && is_p(peek2(), ".") && peek_at(2)->kind == TK_IDENT) {
        /* f64.pi (#148): a type attribute of a number type, the global f64__pi */
        char *cn = strfmt("%s__%s", t->text, peek_at(2)->text);
        for (int i = 0; i < type_attrs.len; i++)
            if (!strcmp(type_attrs.data[i], cn) && binding_index(cn) >= 0) {
                advance();
                advance();
                advance();
                Expr *e = new_expr(E_IDENT, t->pos);
                e->text = cn;
                return e;
            }
        char *full = strfmt("%s.%s", t->text, peek_at(2)->text);
        List own = int_width(base_type(t->text, t->pos)) ? overloads_of(full, NULL) : (List){0};
        if (own.len == 1 && ((Decl *)own.data[0])->static_attr) {
            /* i64.primes, an integer type's computed attribute (#668): each
               read calls it, as a struct's T.x (#595) */
            advance();
            advance();
            advance();
            if (is_p(peek(), "(") && !line_ends_expression())
                error_at(peek()->pos, "'%s' is an attribute of the type: read it as '%s', with no parentheses", full,
                         full);
            if (is_p(peek(), "=") || is_p(peek(), ":=") || compound_op(peek()))
                error_at(peek()->pos, "'%s' is computed, and never set: a stored attribute, 'static var %s = v', is",
                         full, full);
            Expr *e = new_expr(E_IDENT, t->pos);
            e->text = full;
            e->target = own.data[0];
            Expr *x = new_expr(E_CALL, t->pos);
            x->a = e;
            resolve_call(x);
            return x;
        }
        if (!strcmp(peek_at(2)->text, "random") && is_p(peek_at(3), "("))
            return random_call(t); /* i64.random(), f64.random(lim), bool.random() (#547) */
        Expr *lim = int_limit(t, peek_at(2)->text); /* i64.max, u8.min (#545), where the program has none of its own */
        if (!lim)
            lim = float_constant(t, peek_at(2)->text); /* f64.infinity, f32.ulpOfOne (#546) */
        if (lim) {
            advance();
            advance();
            advance();
            return lim;
        }
    }
    if (is_converter(t)) {
        /* T(v): a converter for a built-in type. codegen emits ((T)(v)),
           grouping v even when it is a header macro such as 1.5 + 2.5 */
        if (!is_p(peek2(), "(")) {
            if (cur > 0 && is_kw(&toks[cur - 1], "sizeof")) {
                Buf type = {0};
                buf_puts(&type, t->text);
                for (int i = cur + 1;;) {
                    if (is_qualifier(&toks[i])) {
                        buf_printf(&type, " %s", toks[i++].text);
                    } else if (is_p(&toks[i], "^")) {
                        buf_puts(&type, toks[i++].text);
                    } else if (is_p(&toks[i], "[")) {
                        for (int end = skip_group(i); i < end; i++)
                            buf_puts(&type, toks[i].text);
                    } else {
                        break;
                    }
                }
                error_at(t->pos, "sizeof a type needs parentheses: sizeof(%s)", type.buf);
            }
            if (is_p(peek2(), "^") || is_p(peek2(), "["))
                error_at(t->pos, "converters are only for built-in types like %s(v); for other types write 'v as T'",
                         t->text);
            error_at(t->pos, "'%s' is a type; convert a value with %s(v) or v as %s", t->text, t->text, t->text);
        }
        advance();
        advance();
        bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
        brace_ends_condition = brace_in_for = false;
        Expr *v, *base = NULL;
        if (is_p(peek(), "[") && int_width(base_type(t->text, t->pos))) { /* u8([true, false]), of a [bool] (#530) */
            v = bools_literal(t->text);
        } else {
            v = parse_assign();
        }
        if (accept_p(","))
            base = parse_assign(); /* i32("755", 8) (#36) */
        if (base && is_p(peek(), ",") && (!strcmp(base_type(t->text, t->pos)->name, "f64") ||
                                          !strcmp(base_type(t->text, t->pos)->name, "f32"))) {
            /* F(sign, exponent, significand) (#598): the number nearest sign *
               significand * 2^exponent, of three integers, by kelvin_prelude.h's
               kv_f64_make: what x.sign, x.exponent and x.significand read gives
               x back */
            advance();
            Expr *parts[3] = {v, base, parse_assign()};
            brace_ends_condition = saved_brace;
            brace_in_for = saved_for;
            expect_p(")");
            Type *ty = base_type(t->text, t->pos);
            static const char *names[] = {"sign", "exponent", "significand"};
            Expr *call = new_expr(E_CALL, t->pos);
            call->a = new_expr(E_IDENT, t->pos);
            call->a->text = strfmt("kv_%s_make", ty->name);
            call->a->op = "c";
            for (int k = 0; k < 3; k++) {
                if (parts[k]->is_bool || seen_bool(parts[k]) || bool_shape(parts[k]) || power_class(parts[k]) != 'i')
                    error_at(parts[k]->pos, "%s(sign, exponent, significand) is of three integers (#598), and its %s "
                                            "is %s",
                             t->text, names[k],
                             power_class(parts[k]) == 'f' ? "a floating-point number" : power_operand_text(parts[k]));
                Expr *as = new_expr(E_CAST, parts[k]->pos);
                as->op = "as";
                as->type = base_type("i64", t->pos);
                as->a = parts[k];
                as->paren = true;
                list_push(&call->items, as);
            }
            Expr *c = new_expr(E_CAST, t->pos);
            c->op = "as";
            c->type = ty;
            c->a = call;
            c->paren = true;
            return c;
        }
        brace_ends_condition = saved_brace;
        brace_in_for = saved_for;
        if (is_p(peek(), ","))
            error_at(peek()->pos, "a converter takes one value, and an integer type a base for text after it: "
                                  "%s(v) or %s(text, base)",
                     t->text, t->text);
        expect_p(")");
        return convert(t, t->text, v, base);
    }
    if (is_kw(t, "nullptr")) /* renamed (#446) */
        error_at(t->pos, "'nullptr' is 'nowhere' in Kelvin (#446), a pointer to nothing, as 'none' is an Optional "
                         "with nothing: write 'nowhere'");
    if (accept_kw("nowhere")) {
        /* C's (void *)0, typed any^ */
        Expr *e = new_expr(E_LITERAL, t->pos);
        e->text = "nowhere";
        return e;
    }
    if (is_p(t, "(")) {
        /* `(...)` followed by `{` is a compound literal; its type may be a C
           typedef with suffixes, e.g. (size_t[2]){1, 2}, because an
           expression is never followed by `{` */
        Token *after = after_matching_paren(cur);
        /* in `for x in (i32[3]){1, 2, 3} {`, an array's or a pointer's
           type cannot be a parenthesized name, as in `for c in (s) {` */
        /* (v.type){...} is a compound literal also where .type could be a
           field, since a field is never followed by `{` (#34); in a for
           head, it must be an array's or a pointer's type */
        int dot = typeof_at(cur + 1);
        bool typeof_paren = dot >= 0 && is_p(&toks[type_suffix_end(dot + 2)], ")");
        Type *chain = typeof_paren ? chain_type(cur + 1, dot) : NULL;
        /* on the next line at the top level of a statement, `{` starts a
           block (#35) */
        bool next_line = after && line_break(after - 1, after) && at_statement_level();
        bool compound = after && is_p(after, "{") && !next_line && (paren_holds_type(cur) || typeof_paren) &&
                        (brace_is_compound((int)(after - toks)) ||
                         (brace_in_for && (is_p(after - 2, "]") || is_p(after - 2, "^"))) ||
                         (brace_in_for && chain && (chain->kind == T_ARRAY || chain->kind == T_PTR)) ||
                         (typeof_paren && !brace_ends_condition));
        /* ([i32])[1, 2, 3], an array's compound literal (#48, #49): the type
           starts with `[`, or is a v.type kelvinc sees as an array, or is
           C-order (i32[3]) for the hint; (p)[0] and (m[1])[0] index */
        compound = compound || (after && is_p(after, "[") &&
                                ((paren_holds_type(cur) &&
                                  (is_p(peek2(), "[") || (is_p(after - 2, "]") && peek2()->kind != TK_IDENT))) ||
                                 (typeof_paren && chain && chain->kind == T_ARRAY)));
        Token *inner = peek2();
        bool converter_call = is_maker(inner) && is_p(peek_at(2), "(");
        if (!compound && is_kw(inner, "void") && is_p(peek_at(2), ")"))
            error_at(t->pos, "C casts are not Kelvin: to discard a value, write it as a statement of its own");
        if (kelvin_for_c_word(inner)) {
            if (compound)
                reject_c_int_name(inner);
            error_at(t->pos, CAST_HINT "; '%s' is not a Kelvin type, use %s", inner->text, kelvin_for_c_word(inner));
        }
        if (compound && !converter_call &&
            (starts_type(inner) || inner->kind == TK_IDENT || typeof_paren || is_p(inner, "{") ||
             is_p(inner, "$"))) { /* ({x:f64}){...} (#59), ($[i64]){...} (#64) */
            advance();
            Type *type = parse_type_in(TYPE_DECL);
            expect_p(")");
            Expr *e = new_expr(E_COMPOUND, t->pos);
            e->type = type;
            e->a = parse_initializer_for(type);
            count_items(type, e->a);
            return e;
        }
        {
            /* (T *)p, (FILE **)p, (T const *)p, (T * const)p, (T *){...} */
            int i = 1;
            while (is_qualifier(peek_at(i)))
                i++;
            if (peek_at(i)->kind == TK_IDENT || is_base_word(peek_at(i))) {
                i++;
                while (is_qualifier(peek_at(i)))
                    i++;
                bool star = false;
                while (is_p(peek_at(i), "*") || (star && is_qualifier(peek_at(i)))) {
                    star = true;
                    i++;
                }
                if (star && is_p(peek_at(i), ")")) {
                    if (is_p(peek_at(i + 1), "{"))
                        error_at(t->pos, "pointer types are written with a postfix '^', as in '(i32^){0}'");
                    error_at(t->pos, CAST_HINT "; pointer types are written with a postfix '^', as in 'i32^'");
                }
            }
        }
        int tdot = typeof_at(cur + 1);
        if (tdot >= 0 && is_p(&toks[type_suffix_end(tdot + 2)], ")") && !starts_operand(&toks[type_suffix_end(tdot + 2) + 1]) &&
            paren_type_ahead(false))
            error_at(t->pos, "'.type' is a type, not a value: use it where a type goes, as in 'var w:v.type' or "
                             "'x as v.type'");
        if (paren_type_ahead(false)) {
            /* (T)v is C's cast, not Kelvin's; (T) before a `{` on the next
               line was a compound literal before #35 */
            if (next_line && is_p(after, "{"))
                error_at(after->pos, "a compound literal's '{' starts on the line of its '(type)': on the next line, "
                                     "'{' starts a block");
            advance();
            parse_type_in(TYPE_PAREN);
            error_at(t->pos, CAST_HINT);
        }
    }
    if (accept_p("(")) {
        bool saved = ident_annotation_ok;
        bool saved_brace = brace_ends_condition;
        ident_annotation_ok = true;
        brace_ends_condition = false;
        Expr *e = parse_expr();
        ident_annotation_ok = saved;
        brace_ends_condition = saved_brace;
        expect_p(")");
        e->paren = true;
        /* `(x) y` is never Kelvin; it is a C cast to a typedef, e.g.
           (size_t)n, unless y starts the next statement on a new line (#35) */
        Token *n = peek();
        if (!line_starts_statement() && (n->kind == TK_IDENT || n->kind == TK_NUMBER || n->kind == TK_CHAR || n->kind == TK_STRING ||
            n->kind == TK_TPL_HEAD ||
            (n->kind == TK_PUNCT && n->text[0] == '$') || is_p(n, "!") || is_kw(n, "sizeof") || is_kw(n, "true") || is_kw(n, "false") || is_kw(n, "nowhere") ||
            is_converter(n) ||
            ((is_p(n, "++") || is_p(n, "--")) &&
             (peek2()->kind == TK_IDENT || peek2()->kind == TK_NUMBER || peek2()->kind == TK_CHAR))))
            error_at(t->pos, CAST_HINT);
        /* (size_t)(n + 1), (int32_t)*p, (size_t)-1: a name of C's typedefs,
           ending in _t, before an operand that a value would not take, as
           kc says it (#689) */
        if (!line_starts_statement() && e->kind == E_IDENT && strlen(e->text) > 2 &&
            !strcmp(e->text + strlen(e->text) - 2, "_t") && n->pos.line == t->pos.line &&
            (is_p(n, "(") || is_p(n, "*") || is_p(n, "&") || is_p(n, "-") || is_p(n, "~")))
            error_at(t->pos, CAST_HINT);
        return e;
    }
    if (is_kw(t, "cstr") && is_p(peek2(), "("))
        error_at(t->pos, "cstr is u8^: convert with 'v as cstr'");
    if (is_p(t, "{")) {
        if (cur == fn_at) { /* an argument, an initializer, a value assigned or returned (#32) */
            fn_at = -1;
            return parse_anon_fn(fn_type);
        }
        if (signature_ahead(cur) || names_ahead(cur))
            return parse_anon_fn(NULL); /* c ? { (a:i64) in ... } : ... (#32); { a in ... } of no type, its error (#236) */
        error_at(t->pos, "a list is not a value here: write a compound literal, as in '(point){1, 2}' or "
                         "'([i32])[1, 2, 3]'; an anonymous function here writes its parameters, as in "
                         "'{ (a:i64):i64 in a + 1 }'");
    }
    if (is_p(t, "["))
        error_at(t->pos, "an array is not a value here: write a compound literal, as in '([i32])[1, 2, 3]' (#48)");
    error_at(t->pos, "expected an expression, found %s", desc(t));
}

/* Kelvin has no ++ and -- (#26) */
_Noreturn static void reject_step(Token *t) {
    error_at(t->pos, "Kelvin has no prefix '%s': a pointer steps with 'p%s' as a statement (#51), and a number with "
                     "'x %s= 1'",
             t->text, t->text, t->text[0] == '+' ? "+" : "-");
}

static Expr *parse_unary(void) {
    Token *t = peek();
    if (is_p(t, "++") || is_p(t, "--"))
        reject_step(t);
    if (is_p(t, "!!")) {
        /* !!n (#387): the bool of an integer 0 or 1, a bit, false or true;
           any other value ends the program, and a literal is checked. It
           is no two nots, which are written '! !b' */
        advance();
        Expr *x = parse_unary();
        Decl *r;
        char c = expr_class(x, &r);
        if (x->is_bool || seen_bool(x) || bool_shape(x))
            error_at(t->pos, "'!!' makes a bool of an integer 0 or 1, and this is a bool already: write it as it is, "
                             "or '! !b' for two nots");
        if (c != 'i' && c != 'u')
            error_at(x->pos, "'!!' makes a bool of an integer 0 or 1, and this is %s",
                     value_type(x) ? kelvin_type(value_type(x)) : literal_type(x) ? literal_type(x) : "no integer");
        unsigned long long mag;
        bool neg;
        if (int_literal_value(x, &mag, &neg) && ((neg && mag) || mag > 1))
            error_at(x->pos, "'!!' takes an integer 0 or 1, and this is %s%s", neg ? "-" : "",
                     x->kind == E_PREFIX ? x->a->text : x->text);
        Expr *e = new_expr(E_METHOD, t->pos);
        e->op = "bit_of";
        e->text = "!!";
        e->a = x;
        e->type = base_type("bool", t->pos);
        e->is_bool = true;
        return e;
    }
    if (is_p(t, "&") || is_p(t, "-") || is_p(t, "+") || is_p(t, "!") || is_p(t, "~")) {
        advance();
        Expr *e = new_expr(E_PREFIX, t->pos);
        e->op = t->text;
        e->a = parse_unary();
        if (!strcmp(e->op, "!"))
            require_bool(e->a);
        if (!strcmp(e->op, "&") && e->a->kind == E_CALL && e->a->op && !strcmp(e->a->op, "dict_lookup"))
            e->a = e->a->a; /* &d[k] borrows the entry, a place, as before #218 */
        if (!strcmp(e->op, "&") && is_owner(value_type(e->a)) && !owner_place(e->a)) /* &$/x/ (#157), held (#187) */
            e->a = make_temp(e->a, strfmt("a borrow of a %s that an expression gives, which nothing would free: bind it "
                                          "to a variable first",
                                          kelvin_type(value_type(e->a))));
        /* &x.i64, &f(), &5 (#535): a value has no address, Kelvin's error
           where it was C's; a function's name has one, and text C's */
        const char *value = !strcmp(e->op, "&") && e->a->kind != E_IDENT && e->a->kind != E_STRING ? no_place(e->a) : NULL;
        if (value)
            error_at(e->a->pos, "%s is a value, and has no address: '&' takes a variable, a member, an element or "
                                "'p^'; bind the value to a variable first",
                     value);
        if (!strcmp(e->op, "+"))
            return plus_value(e); /* +z (#563) */
        return !strcmp(e->op, "-") || !strcmp(e->op, "~") ? resolve_operator(e, e->op, e->a, NULL) : e; /* -z (#42), ~z (#502) */
    }
    if (is_p(t, "*") || is_p(t, "**"))
        error_at(t->pos, "dereference is a postfix '^' in Kelvin: write 'p^' instead of '*p'");
    if (is_kw(t, "async"))
        return parse_async(advance());
    if (is_kw(t, "await"))
        return parse_await(advance());
    if (accept_kw("try")) {
        /* try x (#76): x's value when it is ok (some); else the function
           returns x's err (none), passed up as it is */
        Expr *x = parse_unary();
        Type *xt = value_type(x);
        Decl *r = xt ? variant_record(xt) : NULL;
        if (!r)
            error_at(x->pos, "'try' takes a Result or an Optional, and this is %s", xt ? kelvin_type(xt) : "not one");
        Var *some = r->members.data[value_case(r)];
        Var *other = r->members.data[1 - value_case(r)];
        if (!parsing_fn || !parsing_fn->ret)
            error_at(t->pos, "'try' passes the '%s' up, and this function has no result: give it %s", other->name,
                     kelvin_type(xt));
        Decl *fr = variant_record(parsing_fn->ret);
        Var *fother = fr ? fr->members.data[1 - value_case(fr)] : NULL;
        if (!fother || strcmp(fother->name, other->name))
            error_at(t->pos, "'try' passes the '%s' up, and this function returns %s, not %s: switch on it, or 'if let'",
                     other->name, kelvin_type(parsing_fn->ret),
                     !strcmp(other->name, "err") ? "a Result" : "an Optional");
        if (other->type && strcmp(kelvin_type(other->type), kelvin_type(fother->type)))
            error_at(t->pos, "'try' passes the 'err' up as it is, and it is %s where this function's is %s",
                     kelvin_type(other->type), kelvin_type(fother->type));
        if (is_owner(some->type) && owner_place(x))
            error_at(x->pos, "'try' would move the %s out of %s, which keeps it: try the call itself, 'try %s.copy()', "
                             "or 'if let'",
                     kelvin_type(some->type), x->kind == E_IDENT ? strfmt("'%s'", x->text) : "it",
                     x->kind == E_IDENT ? x->text : "...");
        Expr *e = new_expr(E_CAST, t->pos);
        e->op = "try";
        e->a = x;
        e->type = unqualified(some->type);
        e->target = r;
        e->from = unqualified(xt);
        e->recv_type = parsing_fn->ret;
        return e;
    }
    if (is_kw(peek(), "_Alignof"))
        error_at(peek()->pos, "'_Alignof' is C11's spelling: Kelvin writes alignof(T), and a value's is x.align");
    if (is_kw(peek(), "alignof")) { /* alignof(T) (#395), C23's name: C's _Alignof */
        Token *a = advance();
        if (!paren_type_ahead(true))
            error_at(a->pos, "alignof takes a type, as C's does: alignof(T); a value's alignment is x.align");
        advance();
        Expr *e = new_expr(E_SIZEOF_TYPE, a->pos);
        e->type = parse_type();
        e->op = "alignof";
        expect_p(")");
        return e;
    }
    if (accept_kw("sizeof")) {
        if (tag_name_ahead(peek(), true))
            error_at(peek()->pos, "sizeof a type needs parentheses: sizeof(%s)", peek()->text);
        if (paren_type_ahead(true)) {
            Token *open = advance();
            Type *type = parse_type();
            expect_p(")");
            if ((is_p(peek(), "{") && brace_is_compound(cur) && !line_starts_statement()) ||
                (is_p(peek(), "[") && type->kind == T_ARRAY)) {
                /* sizeof (T){...} or (T[])[...] is the size of a compound literal */
                Expr *c = new_expr(E_COMPOUND, open->pos);
                c->type = type;
                c->a = parse_initializer_for(type);
                count_items(type, c->a);
                Expr *e = new_expr(E_SIZEOF_EXPR, t->pos);
                e->a = parse_postfix_ops(c);
                return e;
            }
            Expr *e = new_expr(E_SIZEOF_TYPE, t->pos);
            e->type = type;
            return e;
        }
        Expr *e = new_expr(E_SIZEOF_EXPR, t->pos);
        e->a = parse_unary();
        if (is_function_designator(e->a)) {
            /* a function's name is a function value (#31): its size is a
               pointer's, not C's sizeof of a function */
            Expr *a = new_expr(E_PREFIX, e->a->pos);
            a->op = "&";
            a->a = e->a;
            e->a = a;
        }
        return e;
    }
    Expr *base = parse_postfix_chain();
    if (!is_p(peek(), "**"))
        return base;
    /* b ** e (#380): tighter than a prefix on its left, -2 ** 2 being -4,
       and right to left, its exponent a prefix's operand, 2 ** -x */
    Token *op = advance();
    return power_of(base, parse_unary(), op->pos);
}

/* cast := unary { ('as' | ':') type }

   `as` binds tighter than every binary operator and looser than the
   prefix ones, which is where C's cast sits: `-x as u8` is `(-x) as u8`,
   and `a * b as i64` is `a * (b as i64)`. Any identifier after `as` is a
   type name, so C typedefs work: `n as size_t`, `p as FILE^`. */
/* Is the `:` at the cursor a type annotation, as in `0xdead:u16`? */
static bool annotation_ahead(void) {
    Token *n = peek2();
    if (is_maker(n) && is_p(peek_at(2), "(") && !(line_break(n, peek_at(2)) && at_statement_level()))
        return false; /* c ? x : u8(y), but not 7:i64 before a `(` line (#35) */
    if (!ident_annotation_ok && (is_base_word(n) || is_kw(n, "String")) && (is_p(peek_at(2), "<") || is_p(peek_at(2), "(")))
        return false; /* c ? x : Optional<i64>(y), c ? x : Bytes(s): the else arm makes a value (#116) */
    if (!ident_annotation_ok && (is_base_word(n) || is_kw(n, "String")) && is_p(peek_at(2), "."))
        return false; /* c ? x : f64.infinity, c ? x : i64.max: the else arm is the type's attribute (#578) */
    if (is_base_word(n) || is_qualifier(n) || kelvin_for_c_word(n) || is_kw(n, "struct") || is_kw(n, "union") ||
        is_kw(n, "enum") || is_kw(n, "String"))
        return true;
    if (n->kind == TK_PUNCT && n->text[0] == '$' && typeof_at(cur + 1) >= 0)
        return ident_annotation_ok; /* 5:$0.type (#34) */
    return n->kind == TK_IDENT && ident_annotation_ok;
}

static Expr *parse_cast(void) {
    Expr *e = parse_unary();
    while (is_kw(peek(), "as") || (is_p(peek(), ":") && annotation_ahead())) {
        Token *t = advance();
        Expr *c = new_expr(E_CAST, t->pos);
        c->a = e;
        c->type = parse_type_in(TYPE_AS);
        e = c;
        if (is_p(peek(), "**")) /* (#380) */
            error_at(peek()->pos, "'**' binds tighter than '%s': write '(x%sT) ** y'", t->text, is_kw(t, "as") ? " as " : ":");
    }
    return e;
}

/* C's binary precedence levels; `~` takes XOR's place. */
static int binary_prec(Token *t) {
    if (t->kind != TK_PUNCT)
        return -1;
    static const struct { const char *op; int prec; } table[] = {
        {"||", 1}, {"&&", 2}, {"|", 3}, {"~", 4}, {"&", 5},
        {"==", 6}, {"!=", 6}, {"<", 7}, {">", 7}, {"<=", 7}, {">=", 7},
        {"<<", 9}, {">>", 9}, {"+", 10}, {"-", 10}, {"*", 11}, {"/", 11}, {"%", 11},
    }; /* 8 is a range's, ..< and ... (#373) */
    for (size_t i = 0; i < sizeof table / sizeof table[0]; i++)
        if (!strcmp(t->text, table[i].op))
            return table[i].prec;
    return -1;
}

static bool assigned_after(int j);

/* the precedence of a range's ..< and ... (#373): below the shifts, above
   the comparisons, as Swift's; a bound is an expression down to the shifts */
#define RANGE_PREC 8

/* Does the range whose ... is the token before t end there, as lo... does
   (#373): t starts no operand, or starts the next line? */
static bool range_ends(Token *t) {
    bool member = is_p(t, ".") && t[1].kind == TK_IDENT; /* .at, self's member (#139) */
    return (!starts_operand(t) && !member) || line_break(t - 1, t);
}

static int expr_begin(void);
static Expr *expr_end(Expr *e, int mark);
static Expr *parse_binary_ops(int min_prec);

/* x / 0, x % 0 of an integer, the divisor a literal 0: C's undefined
   behavior, which it only warns of; a float's is IEEE 754's infinity (#662) */
static List literal_shifts; /* a literal's shifts by 32 or more: its value, the count and the operator, in turn (#665) */

/* each of them whose literal is C's int still, none making it an i64:
   past its width, an error, as of any other (#665) */
static void reject_literal_shifts(void) {
    for (int i = 0; i + 2 < literal_shifts.len; i += 3) {
        Expr *a = literal_shifts.data[i], *b = literal_shifts.data[i + 1];
        const char *op = literal_shifts.data[i + 2];
        unsigned long long am, n;
        bool an, neg;
        if (b->kind == E_CAST && b->a) /* widened too, as the literal is (#548) */
            b = b->a;
        if (!int_literal_value(b, &n, &neg))
            continue;
        if (a->kind == E_CAST) { /* made an i64 (#548) */
            if (n >= 64)
                error_at(b->pos, "'%s %llu' shifts an i64 by %llu, its width or more, which C leaves undefined", op, n, n);
            continue;
        }
        if (!int_literal_value(a, &am, &an))
            continue;
        int width = am <= 2147483647ULL ? 32 : 64; /* C's int, or a long where it does not fit one */
        if (n >= (unsigned long long)width)
            error_at(b->pos, "'%s %llu' shifts an %s, a literal and so C's int here, by %llu, its width or more, which C "
                             "leaves undefined: write '%s%llu:i64 %s %llu'",
                     op, n, width == 32 ? "i32" : "i64", n, an ? "-" : "", am, op, n);
    }
}

/* a << n, a >> n of a constant n at or past the width of a's type as C
   shifts it, a literal C's int and a narrower integer made one, or of a
   negative n: C's undefined behavior, which it only warns of (#665) */
static void reject_wide_shift(Expr *a, Expr *b, const char *op, Pos pos) {
    unsigned long long n;
    bool neg;
    if (!int_literal_value(b, &n, &neg))
        return;
    if (neg && n) {
        error_at(pos, "'%s -%llu' shifts by a negative count, which C leaves undefined", op, n);
        return;
    }
    unsigned long long am;
    bool an;
    const char *name = NULL, *shifted = NULL;
    int width = 0;
    if (int_literal_value(a, &am, &an)) { /* C's int, unless what holds it makes it an i64 (#548): seen once all is read */
        if (n >= 32) {
            list_push(&literal_shifts, a);
            list_push(&literal_shifts, b);
            list_push(&literal_shifts, (void *)op);
        }
        return;
    } else {
        Type *t = value_type(a);
        t = t ? unqualified(t) : NULL;
        if (!t || t->kind != T_BASE)
            return;
        static const struct { const char *name; int width; const char *as; } ints[] = {
            {"i8", 32, "i32"}, {"u8", 32, "i32"}, {"i16", 32, "i32"}, {"u16", 32, "i32"},
            {"i32", 32, NULL}, {"u32", 32, NULL}, {"i64", 64, NULL}, {"u64", 64, NULL}};
        for (int i = 0; i < (int)(sizeof ints / sizeof ints[0]); i++)
            if (!strcmp(t->name, ints[i].name)) {
                name = ints[i].name;
                width = ints[i].width;
                shifted = ints[i].as;
            }
        if (!name)
            return;
    }
    if (n < (unsigned long long)width)
        return;
    const char *art = name[0] == 'i' ? "an" : "a";
    if (shifted)
        error_at(pos, "'%s %llu' shifts %s %s by %llu, the width or more of the %s C makes of it, which C leaves "
                      "undefined",
                 op, n, art, name, n, shifted);
    else
        error_at(pos, "'%s %llu' shifts %s %s by %llu, its width or more, which C leaves undefined", op, n, art, name, n);
}

static bool divides_by_zero(Expr *a, Expr *b) {
    unsigned long long m;
    bool neg;
    Decl *r;
    return int_literal_value(b, &m, &neg) && m == 0 && expr_class(a, &r) == 'i';
}

static Expr *parse_binary(int min_prec) {
    int mark = expr_begin();
    return expr_end(parse_binary_ops(min_prec), mark);
}

static Expr *parse_binary_ops(int min_prec) {
    Expr *lhs;
    if (min_prec <= RANGE_PREC && (is_p(peek(), "..<") || is_p(peek(), "..."))) { /* ..<hi, ...hi from 0 (#373) */
        Token *op = advance();
        if (range_ends(peek()))
            error_at(op->pos, "'%s' before a value is a range from 0, as in '%s10', and this has no end", op->text, op->text);
        lhs = make_range(NULL, parse_binary(RANGE_PREC + 1), is_p(op, "..."), op->pos);
    } else {
        lhs = parse_cast();
    }
    for (;;) {
        Token *t = peek();
        if (min_prec <= RANGE_PREC && (is_p(t, "..<") || is_p(t, "..."))) { /* lo..<hi, lo...hi, lo... (#373) */
            if (is_range_literal(lhs) && !lhs->paren)
                error_at(t->pos, "a range's bounds are integers, and this would be a range of a range");
            advance();
            bool closed = is_p(t, "...");
            if (range_ends(peek())) {
                if (!closed && in_slice && is_p(peek(), "]"))
                    error_at(peek()->pos, "a slice to the end is written [lo...]; '..<' needs an end");
                if (!closed)
                    error_at(t->pos, "'..<' needs an end, as in '0..<10'; a range without one is 'lo...'");
                lhs = make_range(lhs, NULL, 2, t->pos);
            } else {
                lhs = make_range(lhs, parse_binary(RANGE_PREC + 1), closed, t->pos);
            }
            continue;
        }
        int prec = binary_prec(t);
        if (prec < min_prec)
            return lhs;
        /* `*p = 1` on a line of its own is C's dereference, not a product
           going on from the line above, which could not be assigned (#35) */
        if (is_p(t, "*") && newline_before() && at_statement_level() && !line_break(t, &toks[cur + 1]) &&
            toks[cur + 1].pos.col == t->pos.col + 1 && (toks[cur + 1].kind == TK_IDENT || is_p(&toks[cur + 1], "(")) &&
            assigned_after(cur + 1))
            error_at(t->pos, "dereference is a postfix '^' in Kelvin: write 'p^' instead of '*p'");
        advance();
        Expr *e = new_expr(E_BINARY, t->pos);
        e->op = t->text;
        e->a = lhs;
        /* the right of && and ||, not always evaluated, keeps its
           temporaries (#437): a pointer into one is an error, not a value
           made before the left is tested */
        List *saved_chain = chain_temps;
        if (!strcmp(e->op, "&&") || !strcmp(e->op, "||"))
            chain_temps = NULL;
        e->b = parse_binary(prec + 1);
        chain_temps = saved_chain;
        if (!strcmp(e->op, "<<") || !strcmp(e->op, ">>")) /* (#665) */
            reject_wide_shift(e->a, e->b, e->op, e->b->pos);
        if ((!strcmp(e->op, "/") || !strcmp(e->op, "%")) && divides_by_zero(e->a, e->b)) /* (#662) */
            error_at(e->b->pos, "'%s 0' divides an integer by zero, which has no value: C leaves it undefined", e->op);
        if (!strcmp(e->op, "/") && e->b->kind == E_LITERAL && e->b->text && !strcmp(e->b->text, "0")) {
            Decl *r; /* f / 0 of a float, IEEE's infinity: a 0.0 in C, of which gcc does not warn as of an int 0 */
            if (expr_class(e->a, &r) == 'f')
                e->b->text = "0.0";
        }
        if (!strcmp(e->op, "&&") || !strcmp(e->op, "||")) {
            require_bool(e->a);
            require_bool(e->b);
        }
        if ((!strcmp(e->op, "+") || !strcmp(e->op, "-")) &&
            !(!strcmp(e->op, "+") && (is_string(value_type(e->a)) || is_string(value_type(e->b)) ||
                                      is_bytes(value_type(e->a)) || is_bytes(value_type(e->b))))) { /* s + "x" (#183, #188) */
            /* a cstr, a literal too, neither joins nor steps (#282): "a" + "b",
               "a" + 1, x - y */
            bool ta = e->a->kind == E_STRING || is_cstr(value_type(e->a));
            bool tb = e->b->kind == E_STRING || is_cstr(value_type(e->b));
            if (!strcmp(e->op, "+") && ta && tb)
                error_at(t->pos, "'+' joins Strings, and a cstr is not one (#282): make one a String, as in "
                                 "'$\"a\" + \"b\"'");
            if (ta || (!strcmp(e->op, "+") && tb))
                error_at(t->pos, "a cstr is text, not a cursor (#52): walk it with 'for c in s', index it, or step "
                                 "a 'var p:u8^ := s'");
        }
        Type *range_other = is_range(value_type(e->a)) ? value_type(e->b) : value_type(e->a);
        if ((is_range(value_type(e->a)) || is_range(value_type(e->b))) &&
            !(range_other && variant_record(range_other))) { /* (#373); a Range? compares as an Optional (#376) */
            bool eq = !strcmp(e->op, "==") || !strcmp(e->op, "!=");
            if (!eq)
                error_at(t->pos, "a Range has no operator '%s', but == and !=: walk it, or gather its values, as in "
                                 "'.map { $0 }'",
                         e->op);
            Expr *other = is_range(value_type(e->a)) ? e->b : e->a;
            if (!is_range(value_type(other)))
                error_at(other->pos, "a Range compares with a Range, and this is %s",
                         value_type(other) ? kelvin_type(value_type(other)) : literal_type(other) ? literal_type(other) : "not one");
            /* r == s, r != s (#376): of the same kind and bounds, as printed, compared by value */
            Expr *x = new_expr(E_METHOD, t->pos);
            x->a = e->a;
            x->b = e->b;
            x->text = (char *)e->op;
            x->op = "range_eq";
            x->type = base_type("bool", t->pos);
            x->is_bool = true;
            lhs = x;
            continue;
        }
        Type *ta = value_type(e->a), *tb = value_type(e->b);
        Decl *ra = ta ? tagged_record(ta) : NULL, *rb = tb ? tagged_record(tb) : NULL;
        if ((ra || rb) && overloadable_op(t) && user_operator_on(e->op, ra ? ta : tb)) {
            /* an operator of an enum with values that the program defines
               (#121): +, -, <, ..., and == or != when one is written for it */
            lhs = resolve_operator(e, e->op, e->a, e->b);
            continue;
        }
        if (ra || rb) {
            /* a Result, an Optional or an enum with values compares with ==
               and != (#79): the same case, and equal values. On the other
               side, a value, none, ok(v) or err(e) is wrapped, as where
               one is expected; an owner that an expression gives, which
               nothing would free, is not taken */
            Decl *r = ra ? ra : rb;
            Type *rt = ra ? ta : tb;
            if (strcmp(e->op, "==") && strcmp(e->op, "!="))
                error_at(t->pos, "%s has no operator '%s': compare with == and !=%s", kelvin_type(rt), e->op,
                         variant_record(rt) ? ""
                                            : strfmt(", or define one, as in 'let %s(a:T, b:T):T { ... }' (#121)", e->op));
            if (!ra)
                e->a = optional_of(eq_copy(e->a), rt, e->a->pos);
            if (!rb)
                e->b = optional_of(eq_copy(e->b), rt, e->b->pos);
            if (r->no_eq) {
                Var *c = case_named(r, r->no_eq, NULL);
                bare_tags = true;
                char *held = kelvin_type(c->type);
                bare_tags = false;
                error_at(t->pos, "'%s' of %s compares the values, and case '%s' holds %s, which has no '=='", e->op,
                         kelvin_type(rt), c->name, held);
            }
            Type *ta2 = value_type(e->a), *tb2 = value_type(e->b);
            if (!ta2 || !tb2 || ta2->kind != T_BASE || tb2->kind != T_BASE || strcmp(ta2->name, tb2->name))
                error_at(t->pos, "'%s' compares two %s, and this is %s", e->op, kelvin_type(rt),
                         ra && tb2 ? kelvin_type(tb2) : ta2 && !ra ? kelvin_type(ta2) : "not one");
            List held = {0}; /* an operand an expression gives, held (#187) */
            if (is_owner(rt) && !eq_operand_ok(e->a))
                e->a = hold_operand(e->a, &held);
            if (is_owner(rt) && !eq_operand_ok(e->b))
                e->b = hold_operand(e->b, &held);
            Expr *eq = new_expr(E_CALL, t->pos);
            eq->a = new_expr(E_IDENT, t->pos);
            eq->a->text = strfmt("_kv_%s_eq", r->name);
            eq->op = "c";
            list_push(&eq->items, e->a);
            list_push(&eq->items, e->b);
            eq->is_bool = true;
            if (!strcmp(e->op, "!=")) {
                Expr *not = new_expr(E_PREFIX, t->pos);
                not->op = "!";
                not->a = eq;
                not->is_bool = true;
                eq = not;
            }
            lhs = wrap_temps(eq, &held);
            continue;
        }
        const char *ka = builtin_owner(value_type(e->a)), *kb = builtin_owner(value_type(e->b));
        if (ka || kb) {
            /* a Bytes or a String compares with == and != by its bytes
               (#54, #55), with another of its type, both places */
            char kl = owner_letter(ka ? ka : kb);
            const char *tn = kl == 'b' ? "Bytes" : kl == 's' ? "String" : kl == 'd' ? "Dictionary" : kl == 't' ? "Set" : "Array";
            if (kl == 't' && (!strcmp(e->op, "|") || !strcmp(e->op, "&") || !strcmp(e->op, "~"))) {
                /* s | t, s & t, s ~ t (#73): a new Set, of two in variables */
                if (!ka || !kb || strcmp(value_type(e->a)->name, value_type(e->b)->name) || !owner_place(e->a) ||
                    !owner_place(e->b))
                    error_at(t->pos, "'%s' takes two Sets of the same elements, both in variables", e->op);
                Expr *m = new_expr(E_METHOD, t->pos);
                m->a = e->a;
                m->text = e->op[0] == '|' ? "union" : e->op[0] == '&' ? "intersection" : "symdiff";
                m->op = "set";
                m->type = value_type(e->a);
                Expr *pb = new_expr(E_PREFIX, t->pos);
                pb->op = "&";
                pb->a = e->b;
                list_push(&m->items, pb);
                lhs = m;
                continue;
            }
            if (kl == 'b' && !strcmp(e->op, "+")) {
                /* b + c (#188): a new Bytes of the two, b's bytes and then c's;
                   b a Bytes or text, c a Bytes, text or a byte, one a Bytes; a
                   Bytes in a variable is copied, one an expression gives taken */
                Type *la = value_type(e->a), *lb = value_type(e->b);
                if (is_string(la) || is_string(lb))
                    error_at(t->pos, "'+' joins two Bytes or two Strings: a String's bytes are 's.bytes^', and a Bytes "
                                     "of text is 'Bytes(&s)'");
                if (!is_bytes(la) && !is_text_expr(e->a) && !(la && is_cstr(la)))
                    error_at(e->a->pos, "'+' of a Bytes starts with a Bytes or text, and this is %s; a byte first is "
                                        "'Bytes([n]) + b'",
                             la ? kelvin_type(la) : number_expr(e->a) ? "a number" : "not one");
                Expr *lit = e->b->kind == E_PREFIX && !strcmp(e->b->op, "-") ? e->b->a : e->b;
                bool byte = !is_bytes(lb) && (number_expr(e->b) || (lb && lb->kind == T_BASE && number_kind(lb) &&
                                                                   strcmp(number_kind(lb), "f64")));
                if (byte && lit->kind == E_LITERAL && isdigit((unsigned char)lit->text[0]) &&
                    (lit != e->b || strtoull(lit->text, NULL, 0) > 255))
                    error_at(e->b->pos, "a byte of '+' is 0 to 255, and this is %s%s", lit != e->b ? "-" : "", lit->text);
                if (!is_bytes(lb) && !byte && !is_text_expr(e->b) && !(lb && is_cstr(lb)))
                    error_at(e->b->pos, "'+' of a Bytes joins a Bytes, text or a byte, and this is %s",
                             lb ? kelvin_type(lb) : "not one");
                Expr *c = new_expr(E_CALL, t->pos);
                c->a = new_expr(E_IDENT, t->pos);
                c->a->text = "Bytes";
                c->op = "bytes_concat";
                c->text = is_bytes(la) ? (owner_place(e->a) ? "copy" : "take") : "text";
                Expr *b = e->b;
                if (is_bytes(lb) && owner_place(b)) { /* a borrow: its bytes appended, it stays */
                    Expr *pb = new_expr(E_PREFIX, t->pos);
                    pb->op = "&";
                    pb->a = b;
                    b = pb;
                }
                list_push(&c->items, e->a);
                list_push(&c->items, b);
                lhs = c;
                continue;
            }
            if (kl == 's' && !strcmp(e->op, "+")) {
                /* s + t (#183): a new String of the two, s's text and then t's;
                   either may be a String or text, one a String; a
                   String in a variable is copied, one an expression gives is
                   taken, so that s + t + u frees what it made */
                Expr *sides[2] = {e->a, e->b};
                for (int k = 0; k < 2; k++) {
                    Type *st = value_type(sides[k]);
                    if (!is_string(st) && !is_text_expr(sides[k]) && !(st && is_cstr(st)))
                        error_at(sides[k]->pos, "'+' of a String joins text: a String or a cstr, and this is %s; "
                                                "show a number with a template, $`${n}`, or String(n)",
                                 st ? kelvin_type(st) : number_expr(sides[k]) ? "a number" : "not text");
                }
                Expr *c = new_expr(E_CALL, t->pos);
                c->a = new_expr(E_IDENT, t->pos);
                c->a->text = "String";
                c->op = "string_concat";
                c->text = is_string(value_type(e->a)) ? (owner_place(e->a) ? "copy" : "take") : "text";
                Expr *b = e->b;
                if (is_string(value_type(b)) && owner_place(b)) { /* a borrow: its text appended, it stays */
                    Expr *pb = new_expr(E_PREFIX, t->pos);
                    pb->op = "&";
                    pb->a = b;
                    b = pb;
                }
                list_push(&c->items, e->a);
                list_push(&c->items, b);
                lhs = c;
                continue;
            }
            if ((tn[0] == 'D' || tn[0] == 'A') && (!strcmp(e->op, "==") || !strcmp(e->op, "!="))) {
                /* d0 == d1 (#235): two Dictionaries of one key type and one
                   value type, of the same entries, each value by its ==;
                   a0 == a1 (#247): two Arrays of one element type, of as
                   many elements, each by its == in order */
                Type *da = value_type(e->a), *db = value_type(e->b);
                if (!ka || !kb || strcmp(da->name, db->name))
                    error_at(t->pos, "'%s' compares two %s of the same %s, and these are %s and %s", e->op,
                             tn[0] == 'D' ? "Dictionaries" : "Arrays", tn[0] == 'D' ? "key and value types" : "element type",
                             da ? kelvin_type(da) : "not one", db ? kelvin_type(db) : "not one");
                if (!eq_type(da->elem)) {
                    bare_tags = true;
                    char *dt = kelvin_type(da), *vt = kelvin_type(da->elem);
                    bare_tags = false;
                    error_at(t->pos, "'%s' of %s compares the %s, and %s has no '=='", e->op, dt,
                             tn[0] == 'D' ? "values" : "elements", vt);
                }
                List held = {0}; /* an operand an expression gives, held (#187) */
                if (!owner_place(e->a))
                    e->a = hold_operand(e->a, &held);
                if (!owner_place(e->b))
                    e->b = hold_operand(e->b, &held);
                Expr *eq = new_expr(E_CALL, t->pos);
                eq->a = new_expr(E_IDENT, t->pos);
                eq->a->text = strfmt("%s_eq", da->cname);
                eq->op = "c";
                Expr *pa = new_expr(E_PREFIX, t->pos), *pb = new_expr(E_PREFIX, t->pos);
                pa->op = pb->op = "&";
                pa->a = e->a;
                pb->a = e->b;
                list_push(&eq->items, pa);
                list_push(&eq->items, pb);
                eq->is_bool = true;
                if (!strcmp(e->op, "!=")) {
                    Expr *not = new_expr(E_PREFIX, t->pos);
                    not->op = "!";
                    not->a = eq;
                    not->is_bool = true;
                    eq = not;
                }
                lhs = wrap_temps(eq, &held);
                continue;
            }
            if (tn[0] == 'A' || tn[0] == 'D' || (tn[0] == 'S' && tn[1] == 'e'))
                error_at(t->pos, "%s has no operator '%s': compare its %s",
                         tn[0] == 'A' ? "an Array" : tn[0] == 'D' ? "a Dictionary" : "a Set", e->op,
                         tn[0] == 'D' ? "entries" : "elements");
            if ((kl == 's' || kl == 'b') && is_comparison(e->op) && strcmp(e->op, "==") && strcmp(e->op, "!=")) {
                /* s < t, <=, >, >= (#185): by the bytes, which for a String is
                   codepoint order, two of a type in variables */
                if (!ka || !kb || strcmp(ka, kb))
                    error_at(t->pos, "a %s compares with another %s", tn, tn);
                List held = {0}; /* an operand an expression gives, held (#187) */
                if (!owner_place(e->a))
                    e->a = hold_operand(e->a, &held);
                if (!owner_place(e->b))
                    e->b = hold_operand(e->b, &held);
                Expr *cmp = new_expr(E_CALL, t->pos);
                cmp->a = new_expr(E_IDENT, t->pos);
                cmp->a->text = kl == 'b' ? "kv_bytes_cmp" : "kv_string_cmp";
                cmp->op = "c";
                Expr *pa = new_expr(E_PREFIX, t->pos), *pb = new_expr(E_PREFIX, t->pos);
                pa->op = pb->op = "&";
                pa->a = e->a;
                pb->a = e->b;
                list_push(&cmp->items, pa);
                list_push(&cmp->items, pb);
                Expr *zero = new_expr(E_LITERAL, t->pos);
                zero->text = "0";
                Expr *rel = new_expr(E_BINARY, t->pos);
                rel->op = e->op;
                rel->a = cmp;
                rel->b = zero;
                rel->is_bool = true;
                lhs = wrap_temps(rel, &held);
                continue;
            }
            if (strcmp(e->op, "==") && strcmp(e->op, "!="))
                error_at(t->pos, "a %s has no operator '%s': compare with == and !=, append with .append or +=%s", tn,
                         e->op, kl == 's' ? ", join with +" : "");
            if (kl == 's' && (!ka || !kb)) {
                /* s == "x", c != ' ', s == u (#522): a String and text, a
                   cstr or a literal, or a character, by the bytes, a
                   grapheme of for c in s among them */
                Expr *sx = ka ? e->a : e->b, *ox = ka ? e->b : e->a;
                Type *ot = value_type(ox);
                bool text = (ot && is_cstr(ot)) || ox->kind == E_STRING;
                bool cp = ox->kind == E_LITERAL && ox->text[0] == '\'';
                if (text || cp) {
                    List held = {0};
                    if (!owner_place(sx))
                        sx = hold_operand(sx, &held);
                    Expr *eq = new_expr(E_CALL, t->pos);
                    eq->a = new_expr(E_IDENT, t->pos);
                    eq->a->text = text ? "kv_string_eq_text" : "kv_string_eq_cp";
                    eq->op = "c";
                    Expr *ps = new_expr(E_PREFIX, t->pos);
                    ps->op = "&";
                    ps->a = sx;
                    list_push(&eq->items, ps);
                    list_push(&eq->items, ox);
                    eq->is_bool = true;
                    if (!strcmp(e->op, "!=")) {
                        Expr *not = new_expr(E_PREFIX, t->pos);
                        not->op = "!";
                        not->a = eq;
                        not->is_bool = true;
                        eq = not;
                    }
                    lhs = wrap_temps(eq, &held);
                    continue;
                }
            }
            if (!ka || !kb || strcmp(ka, kb))
                error_at(t->pos, "a %s compares with another %s, text or a character", tn, tn);
            List held = {0}; /* an operand an expression gives, held (#187) */
            if (!owner_place(e->a))
                e->a = hold_operand(e->a, &held);
            if (!owner_place(e->b))
                e->b = hold_operand(e->b, &held);
            Expr *eq = new_expr(E_CALL, t->pos);
            eq->a = new_expr(E_IDENT, t->pos);
            eq->a->text = ka[0] == 'b' ? "kv_bytes_eq" : "kv_string_eq";
            eq->op = "c";
            Expr *pa = new_expr(E_PREFIX, t->pos), *pb = new_expr(E_PREFIX, t->pos);
            pa->op = pb->op = "&";
            pa->a = e->a;
            pb->a = e->b;
            list_push(&eq->items, pa);
            list_push(&eq->items, pb);
            eq->is_bool = true;
            if (!strcmp(e->op, "!=")) {
                Expr *not = new_expr(E_PREFIX, t->pos);
                not->op = "!";
                not->a = eq;
                not->is_bool = true;
                eq = not;
            }
            lhs = wrap_temps(eq, &held);
            continue;
        }
        lhs = overloadable_op(t) ? resolve_operator(e, e->op, e->a, e->b) : e; /* (#42) */
    }
}

/* d0 ?? d1 and d0 !! d1, d0 ?\?= d1 and d0 !!= d1 (#237): d1's entries
   merged into a copy of d0, or into d0 in place, keeping d0's values
   (??) or taking d1's (!!), as swiftalk's; a place is lent, and one an
   expression gives is taken and freed */
static Expr *dict_fill(Token *q, Expr *a, Expr *b, bool in_place, bool keep) {
    Type *at = value_type(a) ? unqualified(value_type(a)) : NULL, *bt = value_type(b) ? unqualified(value_type(b)) : NULL;
    if (!at || !is_dict_owner(at))
        error_at(q->pos, "'%s' takes %sDictionaries, and this is %s", q->text,
                 in_place || q->text[0] == '!' ? "" : "an Optional, a Result or ", at ? kelvin_type(at) : "not one");
    if (!bt || !is_dict_owner(bt) || strcmp(at->name, bt->name))
        error_at(q->pos, "'%s' takes two Dictionaries of the same key and value types, and these are %s and %s", q->text,
                 kelvin_type(at), bt ? kelvin_type(bt) : "not one");
    if (in_place && !owner_place(a))
        error_at(q->pos, "'%s' changes a Dictionary in place, so its left is a variable", q->text);
    if (in_place && let_target(a))
        error_at(q->pos, "'%s' is a let and cannot change; declare it with var", let_target(a));
    if (in_place)
        reject_const_change(a, q->pos); /* through a read-only borrow (#273) */
    Expr *x = new_expr(E_METHOD, q->pos);
    x->a = a;
    x->text = in_place ? "merge" : "merging";
    x->from = at;
    x->type = in_place ? NULL : at;
    x->op = strfmt("dict_merg%s%s%s", in_place ? "e" : "ing", !in_place && !owner_place(a) ? "_tmp" : "",
                   keep ? "_keep" : "");
    if (owner_place(b)) { /* lent: its entries copied */
        Expr *lend = new_expr(E_PREFIX, b->pos);
        lend->op = "&";
        lend->a = b;
        b = lend;
    }
    list_push(&x->items, b);
    return x;
}

/* x ?? y (#72): x's value if some, else y; d0 !! d1 (#237). Both bind
   right to left (#251), as Swift's ??: p ?? o ?? z is p ?? (o ?? z), so
   each y is what follows, its own ?? and !! in it */
static Expr *parse_coalescing(void) {
    Expr *c = parse_binary(1);
    if (is_p(peek(), "??") || is_p(peek(), "!!")) {
        Token *q = advance();
        List *saved_chain = chain_temps; /* y, made only where x has none, keeps its temporaries (#437) */
        if (is_p(q, "??"))
            chain_temps = NULL;
        Expr *y = parse_coalescing();
        chain_temps = saved_chain;
        Type *ct = value_type(c);
        if (is_p(q, "!!") || (ct && is_dict_owner(unqualified(ct)))) /* of Dictionaries (#237) */
            return dict_fill(q, c, y, false, is_p(q, "??"));
        Decl *r = ct ? variant_record(ct) : NULL;
        if (!r)
            error_at(q->pos, "'?\?' takes an Optional or a Result on its left, and this is %s",
                     ct ? kelvin_type(ct) : "not one");
        Var *some = r->members.data[value_case(r)];
        /* of a value that owns (#250): x read once, its value a copy where
           x is a place, else taken out of it, the rest of it freed; y a
           copy where it is a place, else taken, and made only where x has
           no value */
        bool own = is_owner(some->type), copy_x = own && owner_place(c);
        List held = {0}; /* the left side read twice, held once (#187) */
        /* a ?? b of two Optionals of a type (#252): a T?, a where it has a
           value, else b, as Swift's; so is a ?? none. A y of the value's
           type still gives the value, a T?? ?? T? among them. r ?? r2 of
           two Results of a type (#253) the same: r where it is ok, else r2 */
        Type *y0 = value_type(y);
        bool none_word = y->kind == E_IDENT && !strcmp(y->text, "none") && binding_index("none") < 0;
        /* r ?? ok(v), r ?? err(e) (#254): the words make a Result of r's type */
        bool case_word = !optional_record(ct) && y->kind == E_CALL && y->op && !strcmp(y->op, "word") &&
                         (!strcmp(y->a->text, "ok") || !strcmp(y->a->text, "err"));
        bare_tags = true;
        bool whole = ((y0 && !strcmp(kelvin_type(unqualified(y0)), kelvin_type(unqualified(ct))) &&
                       strcmp(kelvin_type(unqualified(y0)), kelvin_type(unqualified(some->type)))) ||
                      ((none_word || case_word) && !variant_record(some->type)));
        bare_tags = false;
        if (whole) {
            /* the whole x owns where its value does, or a Result's err does */
            own = is_owner(unqualified(ct));
            copy_x = own && owner_place(c);
            if (!own && c->kind != E_IDENT && c->kind != E_FIELD && c->kind != E_INDEX && c->kind != E_DEREF)
                c = hold_operand(c, &held);
            y = optional_of(y, ct, y->pos);
            Expr *is = new_expr(E_METHOD, q->pos);
            is->a = c;
            is->text = some->name;
            is->op = "case_is";
            is->target = r;
            is->is_bool = true;
            Expr *e = new_expr(E_TERNARY, q->pos);
            e->a = is;
            e->b = c;
            e->c = y;
            e->paren = true;
            e->op = "coalesce";
            e->type = unqualified(ct);
            if (own) {
                Type *yt2 = value_type(y);
                bool copy_y = yt2 && is_owner(unqualified(yt2)) && owner_place(y);
                e->text = strfmt("whole_%s_%s", copy_x ? "copy" : "take", copy_y ? "copy" : "take");
                e->target = r;
                e->from = unqualified(ct);
            }
            return wrap_temps(e, &held);
        }
        if (!own && c->kind != E_IDENT && c->kind != E_FIELD && c->kind != E_INDEX && c->kind != E_DEREF)
            c = hold_operand(c, &held);
        pick_overload(y, some->type);
        y = string_of_literal(drop_cstr(y, some->type), some->type);
        /* C's ?: of a const uint8_t * and a char * is no text (gcc refuses,
           clang makes it an address): a string literal, or text of another
           spelling, on the right of a cstr?, u8^? or i8^? is cast to the
           value's type, as a declaration would cast it */
        Type *yt = value_type(y);
        if (some->type->kind == T_PTR && is_text_type(some->type) && y->kind != E_CAST && is_text_expr(y) &&
            (!yt || yt->kind != T_PTR || strcmp(yt->elem->name, some->type->elem->name))) {
            Expr *cast = new_expr(E_CAST, y->pos);
            cast->op = "as";
            cast->a = y;
            cast->type = some->type;
            y = cast;
        }
        y = optional_of(y, some->type, y->pos); /* x ?? 0 of an i64??: the 0 an i64? (#218) */
        Expr *is = new_expr(E_METHOD, q->pos);
        is->a = c;
        is->text = some->name;
        is->op = "case_is";
        is->target = r;
        is->is_bool = true;
        Expr *val = new_expr(E_FIELD, q->pos);
        val->a = c;
        val->text = some->name;
        val->op = "case";
        val->type = some->type;
        val->target = r;
        Expr *e = new_expr(E_TERNARY, q->pos);
        e->a = is;
        e->b = val;
        e->c = y;
        e->paren = true;
        e->op = "coalesce"; /* its type is the value's, for inference */
        e->type = some->type;
        e->is_bool = some->type->kind == T_BASE && !strcmp(some->type->name, "bool"); /* b ?? false prints true (#383) */
        bare_tags = true;
        char *ck = kelvin_type(unqualified(ct));
        char *lead = r /* a T? too (#252), a Result (#253) */
                         ? strfmt("'?\?' of %s falls back to %s %s or", ck, article(ck), ck)
                         : strfmt("'?\?' of %s falls back to", ck);
        bare_tags = false;
        check_typed_value(y, some->type, lead, y->pos); /* in Kelvin's words, not C's (#250, #251) */
        if (own) {
            Type *yt2 = value_type(y);
            bool copy_y = yt2 && is_owner(unqualified(yt2)) && owner_place(y);
            e->text = strfmt("own_%s_%s", copy_x ? "copy" : "take", copy_y ? "copy" : "take");
            e->target = r;
            e->from = unqualified(ct);
        }
        c = wrap_temps(e, &held);
    }
    return c;
}

static Expr *parse_choice(void);

static Expr *parse_conditional(void) {
    int mark = expr_begin();
    return expr_end(parse_choice(), mark);
}

static Expr *parse_choice(void) {
    Expr *c = parse_coalescing();
    Token *t = peek();
    if (!accept_p("?"))
        return c;
    Expr *e = new_expr(E_TERNARY, t->pos);
    require_bool(c);
    e->a = c;
    bool saved = ident_annotation_ok;
    ident_annotation_ok = false;
    List *saved_chain = chain_temps; /* an arm keeps its temporaries, as the right of && (#437) */
    chain_temps = NULL;
    e->b = parse_expr();
    ident_annotation_ok = saved;
    expect_p(":");
    e->c = parse_conditional();
    chain_temps = saved_chain;
    if (is_f128(value_type(e->b))) /* c ? x : 0.5 (#813): the literal arm beside an f128 is one */
        literal_to_f128(e->c, value_type(e->b));
    else if (is_f128(value_type(e->c)))
        literal_to_f128(e->b, value_type(e->c));
    e->is_bool = seen_bool(e); /* C would promote two bools to int */
    if (is_owner(value_type(e->b)) && owner_place(e->b) != owner_place(e->c)) { /* an error unless it is returned (#203) */
        Expr *place = owner_place(e->b) ? e->b : e->c;
        list_push(&mixed_choices, e);
        list_push(&mixed_choices, place->kind == E_IDENT ? strfmt("'%s'", place->text) : "a part of an owner");
    }
    {
        /* c ? Optional<i64>(v) : none (#116): an arm beside a T? or a Result
           is wrapped as where one is expected, as == wraps it (#79) */
        Type *tb = value_type(e->b), *tc = value_type(e->c);
        Decl *vb = tb ? variant_record(tb) : NULL, *vc = tc ? variant_record(tc) : NULL;
        if (vb && !vc)
            e->c = optional_of(e->c, tb, e->c->pos);
        else if (vc && !vb)
            e->b = optional_of(e->b, tc, e->b->pos);
    }
    return e;
}

/* ---------- references (`:=`) and values (`=`) ---------- */

/* A parameter declared as an array is a pointer to its element, as C
   adjusts it, so reassigning it is a reference assignment. */
static Type *param_type(Type *t) {
    if (t->kind != T_ARRAY)
        return t;
    Type *p = xcalloc(1, sizeof *p);
    p->kind = T_PTR;
    p->pos = t->pos;
    p->elem = t->elem;
    return p;
}

/* while set, kelvin_type writes Kelvin tags by their bare names */
static bool bare_tags;

/* the Kelvin spelling of a type, for messages */
static char *kelvin_type(Type *t) {
    const char *q = t->is_const && t->is_volatile ? "const volatile" : t->is_const ? "const" : t->is_volatile ? "volatile" : "";
    if (t->is_restrict) /* u8^ restrict (#393) */
        q = *q ? strfmt("%s restrict", q) : "restrict";
    switch (t->kind) {
    case T_BASE: {
        Decl *ar = anon_record_of(t); /* a struct with no tag, by its members (#59) */
        if (ar)
            return strfmt("%s%s%s", q, *q ? " " : "", ar->spelling);
        if (t->elem && (is_array_owner(t) || is_dict_owner(t) || is_set_owner(t))) {
            /* an Array, a Dictionary and a Set of structs are named by the structs' bare names, Array<point>, as a
               point? is and as they are written (#758), where the name made with the type said Array<struct point> */
            bool saved = bare_tags;
            bare_tags = true;
            char *n = is_dict_owner(t) ? strfmt("Dictionary<%s, %s>", kelvin_type(t->key), kelvin_type(t->elem))
                                       : strfmt("%s<%s>", is_array_owner(t) ? "Array" : "Set", kelvin_type(t->elem));
            bare_tags = saved;
            return strfmt("%s%s%s", q, *q ? " " : "", n);
        }
        /* .typename (#34) spells a Kelvin tag by its bare name (#29) */
        const char *n = t->name;
        for (int k = 0; k < 3; k++) {
            const char *kw = k == 0 ? "struct " : k == 1 ? "union " : "enum ";
            Decl *r = strncmp(n, kw, strlen(kw)) ? NULL : record_named(n + strlen(kw));
            if (r && r->kelvin_name) /* point.kind, not point__kind, a path, which reads back (#389) */
                n = r->kelvin_name;
            else if (r && bare_tags)
                n += strlen(kw);
        }
        return strfmt("%s%s%s", q, *q ? " " : "", n);
    }
    case T_TYPEOF: /* v.type, or typeof(v) as written (#398) */
        return strfmt(strncmp(t->name, "typeof(", 7) ? "%s%s%s.type" : "%s%s%s", q, *q ? " " : "", t->name);
    case T_PTR: /* a function type under ^ in parentheses, as its result takes the ^ */
        if (t->cstr) /* immutable text (#52) */
            return strfmt("cstr%s%s", *q ? " " : "", q);
        return strfmt(t->elem->kind == T_FUNC ? "(%s)^%s%s" : "%s^%s%s", kelvin_type(t->elem), *q ? " " : "", q);
    case T_ARRAY: /* [T], or [T](N) with its count (#49) */
        return strfmt("[%s]%s%s%s", kelvin_type(t->elem),
                      !t->size ? "" : strfmt("(%s)", t->size->kind == E_LITERAL || t->size->kind == E_IDENT ? t->size->text : "..."),
                      *q ? " " : "", q);
    case T_FUNC: {
        Buf b = {0};
        buf_puts(&b, "(");
        for (int i = 0; i < t->params.len; i++)
            buf_printf(&b, "%s%s", i ? ", " : "", kelvin_type(t->params.data[i]));
        if (t->variadic)
            buf_puts(&b, ", ...");
        buf_puts(&b, ")");
        if (t->elem)
            buf_printf(&b, ":%s", kelvin_type(t->elem));
        return b.buf;
    }
    }
    return "?";
}

/* 1 for a reference (a pointer), 0 for a value, -1 when kelvinc cannot
   tell (a C typedef name, or an unknown type) */
static int ref_kind(Type *t) {
    if (!t)
        return -1;
    if (t->kind == T_PTR || t->kind == T_FUNC)
        return 1; /* a function is C's pointer to one (#31) */
    if (t->kind == T_ARRAY)
        return 0;
    if (t->kind == T_TYPEOF)
        return ref_kind(t->elem);
    if (is_array_owner(t) || is_dict_owner(t) || is_set_owner(t))
        return 0; /* an Array, a Dictionary and a Set are values, as a String is (#755): kelvinc could not tell, and
                     'a := b' of two built, and freed one twice */
    const char *n = t->name;
    if (!strncmp(n, "struct ", 7) || !strncmp(n, "union ", 6) || !strncmp(n, "enum ", 5))
        return 0;
    for (int i = 0; base_words[i]; i++)
        if (!strcmp(n, base_words[i]))
            return 0;
    return -1;
}

/* The type of names, p^, a[i] and fields of Kelvin structs, as far as
   kelvinc can see it, where `base` gives the type of the operand of ^, []
   and `.`. NULL otherwise. */
static Type *type_through(Expr *e, Type *(*base)(Expr *)) {
    switch (e->kind) {
    case E_IDENT:
        return lookup_type(e->text);
    case E_DEREF: {
        Type *t = base(e->a);
        return t && (t->kind == T_PTR || t->kind == T_ARRAY) ? t->elem : NULL;
    }
    case E_INDEX: {
        if (e->op && !strcmp(e->op, "slice")) /* xs[lo..<hi] (#68): a copy of the same type */
            return e->type;
        Type *t = base(e->a);
        if (is_bytes(t)) { /* b[i] (#54): a u8, const for a let */
            Type *u = base_type("u8", e->pos);
            u->is_const = let_target(e->a) != NULL;
            return u;
        }
        if (is_array_owner(t) || is_dict_owner(t)) { /* xs[i] (#57), d[k] (#65): a T, const for a let */
            Type *u = xcalloc(1, sizeof *u);
            *u = *t->elem;
            u->is_const = u->is_const || let_target(e->a) != NULL;
            return u;
        }
        return t && (t->kind == T_PTR || t->kind == T_ARRAY) ? t->elem : NULL;
    }
    case E_FIELD: {
        Type *t = e->a ? base(e->a) : NULL;
        if (!t || t->kind != T_BASE)
            return NULL;
        for (int i = records.len - 1; i >= 0; i--) {
            Decl *r = records.data[i];
            const char *kw = r->kind == D_STRUCT ? "struct" : r->kind == D_UNION ? "union" : "enum";
            if (!r->name || !r->has_body || strcmp(t->name, strfmt("%s %s", kw, r->name)))
                continue; /* `struct T;` declares no fields */
            for (int j = 0; j < r->members.len; j++) {
                Var *m = r->members.data[j];
                if (!strcmp(m->name, e->text))
                    return m->type;
            }
            return NULL;
        }
        return NULL;
    }
    default:
        return NULL;
    }
}

/* The type of an assignment target: names, p^, a[i] and fields, down to
   a name (#19 checks `=` and `:=` only there) */
static Type *target_type(Expr *e) { return type_through(e, target_type); }

/* ---------- properties: .size, .dec, .hex, .oct, .bin (#21) ---------- */

/* What kelvinc can see of an expression's type, for properties:
   'i' integer, 'f' f32/f64, 's' Kelvin struct or union, 'c' C struct or
   union, 'n' something else it knows (pointer, array, bool, complex),
   'u' unknown (a C typedef, a call result, an expression). */
static char type_class(Type *t, Decl **record) {
    *record = NULL;
    if (t && t->kind == T_TYPEOF)
        return type_class(t->elem, record);
    if (!t)
        return 'u';
    if (t->kind != T_BASE || t->cname) /* an Array<T> is known (#57) */
        return 'n';
    const char *n = t->name;
    static const char *ints[] = {"i8", "i16", "i32", "i64", "i128", "u8", "u16", "u32", "u64", "u128", NULL};
    for (int i = 0; ints[i]; i++)
        if (!strcmp(n, ints[i]))
            return 'i';
    if (is_float_name(n))
        return 'f';
    if (!strncmp(n, "enum ", 5))
        return 'i';
    if (!strncmp(n, "struct ", 7) || !strncmp(n, "union ", 6)) {
        for (int i = records.len - 1; i >= 0; i--) {
            Decl *r = records.data[i];
            const char *kw = r->kind == D_STRUCT ? "struct" : "union";
            if (r->kind != D_ENUM && r->name && r->has_body && !strcmp(n, strfmt("%s %s", kw, r->name))) {
                *record = r;
                return 's';
            }
        }
        return 'c';
    }
    if (is_base_word(&(Token){.kind = TK_KEYWORD, .text = (char *)n}))
        return 'n'; /* bool, complex */
    return 'u';     /* a C typedef name */
}

/* The type of an expression's value, as far as kelvinc can see it: names,
   `v as T`, compound literals and the results of Kelvin functions and
   methods (the method of the receiver's type where kelvinc sees it,
   otherwise when every method of that name returns the same type), and
   p^, a[i] and fields of all these. NULL otherwise. */
/* Does e designate a function itself, a Kelvin function's name or an
   anonymous function, rather than a value of a function type? (#31) */
static bool is_function_designator(Expr *e) {
    return e->kind == E_FUNC || (e->kind == E_IDENT && !lookup_type(e->text) && function_named(e->text));
}

static Type *value_type(Expr *e);

/* v.type (#34), with the `.` of its .type at token dot: the type that
   kelvinc sees v has (a let's own const is not part of it), or else C's
   __typeof__(v) */
/* Does t have a .type that kelvinc cannot see and that names a local or
   a parameter? */
static bool typeof_names_local(Type *t) {
    if (!t)
        return false;
    switch (t->kind) {
    case T_TYPEOF:
        return t->size_local;
    case T_ARRAY:
    case T_PTR:
        return typeof_names_local(t->elem);
    case T_FUNC:
        for (int i = 0; i < t->params.len; i++)
            if (typeof_names_local(t->params.data[i]))
                return true;
        return typeof_names_local(t->elem);
    default:
        return false;
    }
}

/* Does t hold an expression that C would evaluate again where the type
   is written: a length that is not a number, or a .type kelvinc could
   not see? */
static bool type_has_expr(Type *t) {
    if (!t)
        return false;
    switch (t->kind) {
    case T_TYPEOF:
        return true;
    case T_ARRAY:
        return (t->size && t->size->kind != E_LITERAL) || type_has_expr(t->elem);
    case T_PTR:
        return type_has_expr(t->elem);
    case T_FUNC:
        for (int i = 0; i < t->params.len; i++)
            if (type_has_expr(t->params.data[i]))
                return true;
        return type_has_expr(t->elem);
    default:
        return false;
    }
}

/* whether t holds a v.type, which only C sees through: an array's count
   that C computes is written, [i64](n), and is none (#747) */
static bool type_has_typeof(Type *t) {
    if (!t)
        return false;
    switch (t->kind) {
    case T_TYPEOF:
        return true;
    case T_ARRAY:
    case T_PTR:
        return type_has_typeof(t->elem);
    case T_FUNC:
        for (int i = 0; i < t->params.len; i++)
            if (type_has_typeof(t->params.data[i]))
                return true;
        return type_has_typeof(t->elem);
    default:
        return false;
    }
}

static Type *parse_typeof(int dot) {
    Token *head = peek();
    Decl *tag = head->kind == TK_IDENT ? record_spelled(head->text) : NULL;
    if (tag && tag->has_body && !in_scope(head->text) && dot == cur + 1)
        error_at(head->pos, "'%s' is a type already: write '%s', not '%s.type'", head->text, head->text,
                 head->text);
    Buf text = {0};
    for (int i = cur; i < dot; i++)
        buf_puts(&text, toks[i].text);
    int saved_stop = postfix_stop;
    postfix_stop = dot;
    Expr *v = parse_postfix_chain();
    postfix_stop = saved_stop;
    if (cur != dot)
        error_at(peek()->pos, "expected '.type', as in 'var w:v.type'");
    advance();
    advance();
    Type *seen = value_type(v);
    /* A parameter whose declared type kelvinc cannot see may be an array,
       which C makes a pointer: C knows its type (jmp_buf) */
    Var *param = v->kind == E_IDENT ? param_named(v->text) : NULL;
    Decl *r;
    bool unseen_param = param && (param->type->kind == T_TYPEOF ||
                                  (param->type->kind == T_BASE && type_class(param->type, &r) == 'u'));
    Type *t = xcalloc(1, sizeof *t);
    if (seen && !type_has_expr(seen) && !unseen_param) {
        *t = *seen; /* a copy, which qualifiers and suffixes may change */
        t->pos = head->pos;
        if (t->kind == T_BASE && !strcmp(t->name, "any") && !is_p(peek(), "^"))
            error_at(head->pos, "'%s.type' is any, which exists only as 'any^', C's void *", text.buf);
        return t;
    }
    /* C's own __typeof__, which keeps what it saw: a variable length, the
       value a .type had, and a let's const. A function is a value. */
    if (is_function_designator(v)) {
        Expr *a = new_expr(E_PREFIX, v->pos);
        a->op = "&";
        a->a = v;
        v = a;
    }
    t->kind = T_TYPEOF;
    t->pos = head->pos;
    t->name = text.buf;
    t->of = v;
    t->elem = seen; /* for kelvinc's own checks */
    t->size_local = names_local(v);
    return t;
}

/* typeof(x) or typeof(T) (#398), C23's, as C has it: x's type with its own
   qualifiers, a let's const too, which v.type leaves; T itself */
static Type *parse_c_typeof(void) {
    Token *kw = advance();
    if (paren_type_ahead(true)) {
        advance();
        Type *t = parse_type();
        expect_p(")");
        return t;
    }
    if (!is_p(peek(), "("))
        error_at(kw->pos, "typeof takes a value or a type in parentheses, as C23's: typeof(x)");
    advance();
    int start = cur;
    Expr *v = parse_conditional();
    int end = cur;
    expect_p(")");
    Type *seen = value_type(v);
    Type *t = xcalloc(1, sizeof *t);
    if (seen && !type_has_expr(seen)) {
        *t = *seen; /* a copy, which qualifiers and suffixes may change */
        t->pos = kw->pos;
        /* a let is const in C, but an owner's, whose free takes it (#54) */
        bool let = v->kind == E_IDENT && let_kind(v->text) != LET_NONE && !is_owner(seen);
        Type *at = t;
        while (let && at->kind == T_ARRAY) { /* as C has it, a const array is of const elements */
            Type *e = xcalloc(1, sizeof *e);
            *e = *at->elem;
            at->elem = e;
            at = e;
        }
        if (let)
            at->is_const = true;
        return t;
    }
    if (is_function_designator(v)) { /* a function is a value */
        Expr *a = new_expr(E_PREFIX, v->pos);
        a->op = "&";
        a->a = v;
        v = a;
    }
    t->kind = T_TYPEOF;
    t->pos = kw->pos;
    t->name = strfmt("typeof(%s)", raw_text(start, end));
    t->of = v;
    t->elem = seen;
    t->size_local = names_local(v);
    return t;
}

/* the function type of a function or an anonymous function (#31) */
static Type *fn_type_of(Decl *d) {
    Type *t = xcalloc(1, sizeof *t);
    t->kind = T_FUNC;
    t->pos = d->pos;
    for (int k = 0; k < d->params.len; k++) {
        /* a length that names a parameter is lost with the names: the
           array is the pointer C makes of it */
        Type *pt = ((Var *)d->params.data[k])->type;
        list_push(&t->params, pt->kind == T_ARRAY && pt->size_local ? param_type(pt) : pt);
    }
    t->elem = d->ret;
    t->variadic = d->variadic;
    return t;
}

static Type *value_type_of(Expr *e);

/* The type of e as far as kelvinc can see it, or NULL. A v.type that
   C writes as __typeof__(v) is the type kelvinc saw for v (#34). */
static Type *value_type(Expr *e) {
    Type *t = value_type_of(e);
    return t && t->kind == T_TYPEOF && t->elem ? t->elem : t;
}

static Type *value_type_of(Expr *e) {
    switch (e->kind) {
    case E_TEMP: /* (#187) what its body gives */
        return e->b ? value_type(e->b) : NULL;
    case E_IDENT: { /* a Kelvin function's name is a function value (#31) */
        if (e->op && !strcmp(e->op, "c")) /* C's own function of the name (#41) */
            return NULL;
        Decl *f = lookup_type(e->text) ? NULL : function_named(e->text);
        if (f && (e->target || e->cands.len)) /* one overload, or several (#41) */
            return e->target ? fn_type_of(e->target) : NULL;
        return f ? fn_type_of(f) : type_through(e, value_type);
    }
    case E_CAST:
    case E_COMPOUND:
        return e->type;
    case E_CALL: {
        if (e->op && (!strcmp(e->op, "bytes") || !strcmp(e->op, "bytes_from_base64") || !strcmp(e->op, "bytes_unescape") ||
                      !strcmp(e->op, "bytes_concat"))) /* Bytes(...) (#54, #155, #167), b + c (#188) */
            return base_type("Bytes", e->pos);
        if (e->op && (!strcmp(e->op, "string") || !strcmp(e->op, "string_concat"))) /* String(...) (#55), s + t (#183) */
            return base_type("String", e->pos);
        if (e->op && (!strcmp(e->op, "case_make") || !strcmp(e->op, "element_copy") || !strcmp(e->op, "dict_lookup") ||
                      !strncmp(e->op, "chain", 5) || !strcmp(e->op, "string_grapheme"))) /* T.n(x) (#61); a copy of &x (#206); d[k], x?.m (#218); s[i] (#522) */
            return e->type;
        if (e->op && (!strcmp(e->op, "async") || !strcmp(e->op, "await"))) /* its Task, and the Task's value (#312) */
            return e->type;
        if (e->op && (!strcmp(e->op, "io") || !strcmp(e->op, "io_std") || !strcmp(e->op, "io_pipe") ||
                      !strcmp(e->op, "io_exec") || !strcmp(e->op, "os") || !strcmp(e->op, "sys")))
            return e->type; /* IO(path, mode), IO.stdout (#82), IO.pipe() (#87), IO.exec (#90), OS, SYS (#94) */
        if (e->op && !strcmp(e->op, "dict")) /* Dictionary<K, V>(...) (#65) */
            return e->type;
        if (e->op && !strcmp(e->op, "set")) /* Set<T>(...) (#71) */
            return e->type;
        if (e->op && !strcmp(e->op, "array")) /* Array<T>(...) (#57) */
            return e->type;
        /* the overload chosen, or the result all that C may choose have,
           or C's own function's (unseen) (#41, #42); C's is never among
           Kelvin's (#223) */
        if (e->target)
            return e->target->ret;
        if (e->op && !strcmp(e->op, "c"))
            return NULL;
        if (e->cands.len) {
            Type *ret = ((Decl *)e->cands.data[0])->ret;
            for (int i = 1; i < e->cands.len && ret; i++) {
                Type *r = ((Decl *)e->cands.data[i])->ret;
                ret = r && !strcmp(kelvin_type(r), kelvin_type(ret)) ? ret : NULL;
            }
            if (ret || !e->unseen)
                return ret;
            /* x / xs.count (#832): what only C sees, a count, is no struct of
               Kelvin's, so the overloads that take one there are not what C
               chooses: the result is the others', where they agree. An f128
               over a count was no type once cf128's operators stood beside
               f128's, and a BigInt times one none with <BigNum>'s CBR */
            bool any = false;
            for (int i = 0; i < e->cands.len; i++) {
                Decl *d = e->cands.data[i], *rec = NULL;
                bool record = false;
                for (int k = 0; k < e->items.len && k < d->params.len; k++)
                    record = record || (e->unseen[k] && type_class(param_type(((Var *)d->params.data[k])->type), &rec) == 's');
                if (record)
                    continue;
                if (!any)
                    ret = d->ret;
                else if (!ret || !d->ret || strcmp(kelvin_type(d->ret), kelvin_type(ret)))
                    return NULL;
                any = true;
            }
            return any ? ret : NULL;
        }
        Decl *f = e->a->kind == E_IDENT ? function_named(e->a->text) : NULL;
        if (f)
            return f->ret;
        Type *t = value_type(e->a); /* a function value (#31) */
        return t && t->kind == T_FUNC ? t->elem : NULL;
    }
    case E_FUNC:
        return e->type;
    case E_TERNARY: { /* a choice between functions is a function (#31) */
        if (e->op && !strcmp(e->op, "coalesce")) /* x ?? y is a T (#72) */
            return e->type;
        Type *b = value_type(e->b), *c = value_type(e->c);
        if (b && b->kind == T_FUNC)
            return b;
        if (c && c->kind == T_FUNC)
            return c;
        /* a choice between two values of one type kelvinc sees (#34) */
        return b && c && b->kind == T_BASE && c->kind == T_BASE && !strcmp(kelvin_type(b), kelvin_type(c)) ? b : NULL;
    }
    case E_METHOD: {
        if (e->op && !strcmp(e->op, "bytes")) /* a Bytes method (#54): copy gives a Bytes, string a Result (#405) */
            return !strcmp(e->text, "copy")                               ? base_type("Bytes", e->pos)
                   : !strcmp(e->text, "string")                           ? e->recv_type
                   : !strcmp(e->text, "toBase64") || !strcmp(e->text, "escape") ? base_type("String", e->pos)
                                                                          : NULL;
        if (e->op && !strcmp(e->op, "string")) { /* a String method (#55): copy, escape, unescape and trim give a String */
            if (!strcmp(e->text, "copy") || !strcmp(e->text, "escape") || !strcmp(e->text, "unescape") || !strcmp(e->text, "trim"))
                return base_type("String", e->pos);
            if (!strcmp(e->text, "find")) /* (#177) */
                return base_type("i64", e->pos);
            if (!strcmp(e->text, "has") || !strcmp(e->text, "starts") || !strcmp(e->text, "ends"))
                return base_type("bool", e->pos);
            return NULL;
        }
        if (e->op && !strcmp(e->op, "case_is")) /* v.is(n) (#61) */
            return base_type("bool", e->pos);
        if (e->op && !strcmp(e->op, "case_set"))
            return NULL;
        if (e->op && !strcmp(e->op, "record_copy")) /* s.copy() of a struct that owns (#61) */
            return e->type;
        if (e->op && (!strncmp(e->op, "iter_array", 10) || !strncmp(e->op, "lazy_make", 9) ||
                      !strcmp(e->op, "iter_make") || !strcmp(e->op, "iter_next") || !strcmp(e->op, "iter_prefix") ||
                      !strncmp(e->op, "array_prefix", 12) || !strncmp(e->op, "dict_prefix", 11) ||
                      !strncmp(e->op, "set_prefix", 10) || !strncmp(e->op, "string_prefix", 13) ||
                      !strncmp(e->op, "range", 5) || !strncmp(e->op, "pow_", 4) || !strncmp(e->op, "num_", 4) ||
                      !strncmp(e->op, "bit_", 4) || !strncmp(e->op, "empty_", 6))) /* (#319, #323, #325, #372, #373, #380, #381, #382, #387, #434, #454) */
            return e->type;
        if (e->op && (!strcmp(e->op, "map") || !strcmp(e->op, "map_err") || !strcmp(e->op, "flat_map") ||
                      !strncmp(e->op, "array_map", 9) || !strncmp(e->op, "array_filter", 12) ||
                      !strncmp(e->op, "array_reduce", 12) || !strncmp(e->op, "array_sort", 10) ||
                      !strncmp(e->op, "array_revers", 12) || !strncmp(e->op, "dict_merg", 9) ||
                      !strncmp(e->op, "dict_map", 8) || !strncmp(e->op, "dict_filter", 11) || !strncmp(e->op, "dict_reduce", 11) ||
                      !strncmp(e->op, "set_map", 7) || !strncmp(e->op, "set_filter", 10) || !strncmp(e->op, "set_reduce", 10) ||
                      !strncmp(e->op, "array_flatMap", 13) || !strncmp(e->op, "dict_flatMap", 12) ||
                      !strncmp(e->op, "set_flatMap", 11) ||
                      !strncmp(e->op, "array_contains", 14) || !strncmp(e->op, "array_firstIndex", 16) ||
                      !strncmp(e->op, "array_lastIndex", 15) || !strncmp(e->op, "dict_contains", 13) ||
                      !strncmp(e->op, "dict_firstKey", 13) || !strncmp(e->op, "dict_lastKey", 12) ||
                      !strcmp(e->op, "array_join") || !strncmp(e->op, "array_gather", 12) || !strncmp(e->op, "string_gather", 13)))
            return e->type; /* x.map(f) (#80), x.flatMap(f) (#81), xs.map(f) (#182), d.merging(&e) (#236), xs.contains(x) (#248), xs.join(sep) (#461) */
        if (e->op && !strcmp(e->op, "io")) { /* an IO method (#82): seek and kill give a bool (#84, #91); the path's as typed (#101) */
            static const char *typed[] = {"glob", "chmod", "chown", "truncate", "remove", "rename", "utime", "touch", "join", NULL};
            for (int i = 0; typed[i]; i++)
                if (!strcmp(e->text, typed[i]))
                    return e->type;
            return !strcmp(e->text, "seek") || !strcmp(e->text, "kill") ? base_type("bool", e->pos) : NULL;
        }
        if (e->op && !strcmp(e->op, "set")) { /* a Set method (#71) */
            if (!strcmp(e->text, "has") || !strcmp(e->text, "insert") || !strcmp(e->text, "remove"))
                return base_type("bool", e->pos);
            if (!strcmp(e->text, "copy") || !strcmp(e->text, "union") || !strcmp(e->text, "intersection") ||
                !strcmp(e->text, "difference") || !strcmp(e->text, "symdiff"))
                return value_type(e->a);
            return NULL;
        }
        if (e->op && !strcmp(e->op, "dict")) { /* a Dictionary method (#65) */
            Type *dt = value_type(e->a);
            if (!strcmp(e->text, "has") || !strcmp(e->text, "remove"))
                return base_type("bool", e->pos);
            if (!strcmp(e->text, "copy"))
                return dt;
            if (!strcmp(e->text, "get"))
                return dt->elem;
            if (!strcmp(e->text, "find")) { /* V^, const for a let */
                Type *p = xcalloc(1, sizeof *p);
                p->kind = T_PTR;
                p->pos = e->pos;
                p->elem = xcalloc(1, sizeof *p->elem);
                *p->elem = *dt->elem;
                p->elem->is_const = p->elem->is_const || let_target(e->a) != NULL;
                return p;
            }
            return NULL;
        }
        if (e->op && !strcmp(e->op, "array")) { /* an Array method (#57): copy gives one, pop an element */
            Type *at = value_type(e->a);
            return !strcmp(e->text, "copy") ? at : !strcmp(e->text, "pop") ? at->elem : NULL;
        }
        Type *rt = value_type(e->a);
        if (!rt)
            rt = arg_type(e->a); /* 1.0.i, (-1.0).i (#148): a literal's own type */
        Decl *m = e->method ? e->method : rt && rt->kind == T_BASE ? method_named(e->a, e->text) : NULL;
        if (m) /* the method of the receiver's type, or the overload chosen (#158) */
            return m->ret;
        Type *ret = NULL;
        for (int i = 0; i < functions.len; i++) {
            Decl *d = functions.data[i];
            if (!d->recv || strcmp(d->name, e->text))
                continue;
            if (!d->ret || (ret && strcmp(kelvin_type(ret), kelvin_type(d->ret))))
                return NULL;
            ret = d->ret;
        }
        return ret;
    }
    case E_TEMPLATE: /* its text is a cstr (#39, #52); $`...` a String (#67) */
        return e->op && !strcmp(e->op, "string") ? base_type("String", e->pos) : cstr_type(e->pos);
    case E_PROPERTY: { /* p.next and p.prev have p's type; a text is a cstr */
        if (e->op && (!strcmp(e->op, "pretty") || !strcmp(e->op, "show") || !strcmp(e->op, "tpl_show")))
            return e->type; /* v.pretty, a String (#124); ${xs}'s text (#125) */
        if (e->op && !strcmp(e->op, "bytes") && !strcmp(e->text, "at")) { /* b.at (#54) */
            Type *p = xcalloc(1, sizeof *p);
            p->kind = T_PTR;
            p->pos = e->pos;
            p->elem = base_type("u8", e->pos);
            p->elem->is_const = let_target(e->a) != NULL;
            return p;
        }
        if (e->op && !strcmp(e->op, "io")) /* f.bytes, f.string: Results (#82); f.lines: for only */
            return e->type;
        if (e->op && !strcmp(e->op, "tagged")) /* v.case, the tag (#61) */
            return base_type("u8", e->pos);
        if (e->op && (!strcmp(e->op, "dict") || !strcmp(e->op, "set")) && e->type) /* d.keys, d.values, s.elements: Arrays (#66, #71) */
            return e->type;
        if (e->op && !strcmp(e->op, "array") && !strcmp(e->text, "at")) { /* xs.at, a T^ (#57) */
            Type *p = xcalloc(1, sizeof *p);
            p->kind = T_PTR;
            p->pos = e->pos;
            p->elem = xcalloc(1, sizeof *p->elem);
            *p->elem = *value_type(e->a)->elem;
            p->elem->is_const = let_target(e->a) != NULL;
            return p;
        }
        if (e->op && !strcmp(e->op, "string") && !strcmp(e->text, "bytes")) { /* s.bytes, a read-only borrow (#55) */
            Type *p = xcalloc(1, sizeof *p);
            p->kind = T_PTR;
            p->pos = e->pos;
            p->elem = base_type("Bytes", e->pos);
            p->elem->is_const = true;
            return p;
        }
        if (!strcmp(e->text, "next") || !strcmp(e->text, "prev"))
            return value_type(e->a);
        if (strcmp(e->text, "cstr") && strcmp(e->text, "dec") && strcmp(e->text, "hex") && strcmp(e->text, "oct") &&
            strcmp(e->text, "bin") && strcmp(e->text, "typename"))
            return NULL; /* .size, .count and .addr are C's size_t and uintptr_t */
        return cstr_type(e->pos);
    }
    case E_PREFIX: { /* &x is a pointer to x's type */
        Type *t = !strcmp(e->op, "&") ? value_type(e->a) : NULL;
        if (!t)
            return NULL;
        if (e->a->kind == E_INDEX && is_cstr(value_type(e->a->a)))
            return cstr_type(e->pos); /* &s[i] is the rest of the text (#52) */
        if (t->kind == T_FUNC && is_function_designator(e->a))
            return t; /* &f is the function f, as in C */
        Type *p = xcalloc(1, sizeof *p);
        p->kind = T_PTR;
        p->pos = e->pos;
        p->elem = t;
        if (!t->is_const && t->kind != T_ARRAY && let_target(e->a)) {
            /* &x of a let (#273): a const borrow, a number's as C's const has
               it, an owner's though no C const, which its cleanup frees */
            p->elem = xcalloc(1, sizeof *p->elem);
            *p->elem = *t;
            p->elem->is_const = true;
        }
        return p;
    }
    default:
        return type_through(e, value_type);
    }
}

/* ---------- conditions are bool (#23) ---------- */

static bool is_comparison(const char *op) {
    return !strcmp(op, "==") || !strcmp(op, "!=") || !strcmp(op, "<") || !strcmp(op, ">") || !strcmp(op, "<=") ||
           !strcmp(op, ">=");
}

/* Does e have type bool by its shape: a comparison, &&, ||, !, true,
   false, bool(x), x as bool, or ?: between two bools? */
static bool bool_shape(Expr *e) {
    switch (e->kind) {
    case E_BINARY:
        return is_comparison(e->op) || !strcmp(e->op, "&&") || !strcmp(e->op, "||");
    case E_PREFIX:
        return !strcmp(e->op, "!");
    case E_LITERAL:
        return !strcmp(e->text, "true") || !strcmp(e->text, "false");
    case E_CAST:
        return e->type->kind == T_BASE && !strcmp(e->type->name, "bool");
    case E_TERNARY:
        return seen_bool(e->b) && seen_bool(e->c);
    default:
        return false;
    }
}

/* Is e a bool by its shape, or a bool value kelvinc sees (a variable, a
   field, a Kelvin function's result)? */
static bool seen_bool(Expr *e) {
    if (e && e->kind == E_TEMP) /* (#187) what its body is */
        return e->b && seen_bool(e->b);
    if (e->is_bool || bool_shape(e))
        return true;
    Type *t = value_type(e);
    return t && t->kind == T_BASE && !strcmp(t->name, "bool");
}

/* A condition, and an operand of &&, || or !, is a bool. Where kelvinc
   sees the type it checks it here; elsewhere (a C function, a macro)
   codegen has the C compiler check it. */
/* a value d returns where its result is a bool (#239, #240): a bool, by its
   type or its shape, not a number C would convert; what only C sees, C
   checks. A filter's function says so in filter's words */
static void require_bool_return(Expr *e, Decl *d) {
    if (!d || !d->ret || !(d->ret->kind == T_BASE && !strcmp(d->ret->name, "bool")) || e->is_bool || bool_shape(e))
        return;
    Type *t = value_type(e);
    if (t && t->kind == T_BASE && !strcmp(t->name, "bool"))
        return;
    if (!t && !(e->kind == E_LITERAL || number_expr(e)))
        return;
    const char *lead = d == filter_fn                ? strfmt("%s %s what its function says true for, a bool", filter_name,
                                                              strncmp(filter_name, "'.filter", 8) ? "looks for" : "keeps")
                       : d->anon || !d->name           ? "this function returns a bool"
                       : d->recv_name                  ? strfmt("'%s.%s' returns a bool", d->recv_name, d->name)
                                                       : strfmt("'%s' returns a bool", d->name);
    if (e->kind == E_LITERAL && e->text[0] != '\'' && isdigit((unsigned char)e->text[0]))
        error_at(e->pos, "%s, and this is a number: write 'true' or 'false'", lead);
    error_at(e->pos, "%s, and this gives %s: compare it, as in 'x != 0'", lead, t ? kelvin_type(t) : "a number");
}

/* a value d returns where it has no result (#427): a call kelvinc sees no
   value of (a function without a result, or C's) passes, as C's return of
   a void call does; any other value is refused here, not left to C */
static void reject_void_return(Expr *e, Decl *d) {
    if (!value_type(e) && (e->kind == E_CALL || e->kind == E_METHOD))
        return;
    const char *lead = d->anon || !d->name ? "this function has no result"
                       : d->recv_name      ? strfmt("'%s.%s' has no result", d->recv_name, d->name)
                                           : strfmt("'%s' has no result", d->name);
    const char *like = d->anon || !d->name ? "{ (...):T in ... }"
                       : d->recv_name      ? strfmt("let %s.%s(...):T", d->recv_name, d->name)
                                           : strfmt("let %s(...):T", d->name);
    error_at(e->pos, "%s, so it returns no value: write its result's type, as in '%s', or 'return' alone", lead, like);
}

static void require_bool(Expr *e) {
    if (e->is_bool || bool_shape(e)) {
        e->is_bool = true;
        return;
    }
    const char *hint = NULL, *what = NULL;
    if (e->kind == E_LITERAL && !strcmp(e->text, "nowhere")) {
        what = "any^", hint = "p != nowhere";
    } else if (e->kind == E_LITERAL) {
        if (e->text[0] != '\'' && !strcmp(literal_type(e), "i64"))
            error_at(e->pos, "a condition must be a bool, not a number: write 'true' or 'false'");
        what = "a number", hint = e->text[0] == '\'' ? "c != 0" : "x != 0.0";
    } else if (e->kind == E_STRING) {
        what = "a string", hint = "s != nowhere";
    } else if (e->kind == E_PROPERTY) {
        bool number = !strcmp(e->text, "size") || !strcmp(e->text, "align") || !strcmp(e->text, "addr");
        what = !strcmp(e->text, "size") || !strcmp(e->text, "align") ? "size_t" : number ? "uintptr_t" : "u8^";
        hint = number ? strfmt("x.%s != 0", e->text) : "x != nowhere";
    } else {
        Type *t = value_type(e);
        if (!t)
            return; /* the C compiler checks it */
        what = kelvin_type(t);
        Decl *record;
        char c = type_class(t, &record);
        if (t->kind == T_BASE && !strcmp(t->name, "bool")) {
            e->is_bool = true;
            return;
        }
        if (t->kind == T_PTR || t->kind == T_ARRAY)
            hint = "p != nowhere";
        else if (t->kind == T_FUNC)
            hint = "f != nowhere";
        else if (c == 'i')
            hint = "x != 0";
        else if (c == 'f')
            hint = "x != 0.0";
        else if (c == 'u' || c == 'c')
            return; /* a C typedef or C struct: the C compiler checks it */
    }
    if (hint)
        error_at(e->pos, "a condition must be a bool, not %s: compare it, as in '%s'", what, hint);
    error_at(e->pos, "a condition must be a bool, not %s", what);
}

static char expr_class(Expr *e, Decl **record) {
    *record = NULL;
    switch (e->kind) {
    case E_LITERAL:
        if (!strcmp(e->text, "true") || !strcmp(e->text, "false") || !strcmp(e->text, "nowhere"))
            return 'n';
        if (e->text[0] == '\'')
            return 'i';
        return !strcmp(literal_type(e), "f64") ? 'f' : 'i';
    case E_STRING:
        return 'n';
    case E_PROPERTY: /* .size, .addr, .count, .capacity and .case are integers */
        if ((e->op && !strcmp(e->op, "tagged")) || !strcmp(e->text, "size") || !strcmp(e->text, "align") ||
            !strcmp(e->text, "addr") ||
            !strcmp(e->text, "count") || !strcmp(e->text, "capacity"))
            return 'i';
        /* a property that gives a struct kelvinc sees, f.stat (#104): its
           fields win over .size and the rest, as a variable's do */
        if (e->type && type_class(e->type, record) == 's')
            return 's';
        *record = NULL;
        return 'n';
    case E_IDENT: /* an enum's constant is C's int (#469) */
        if (!value_type(e) && enum_of(e->text))
            return 'i';
        return type_class(value_type(e), record);
    default:
        return type_class(value_type(e), record);
    }
}

static bool record_has_field(Decl *r, const char *name) {
    for (int i = 0; r && i < r->members.len; i++)
        if (!strcmp(((Var *)r->members.data[i])->name, name))
            return true;
    return false;
}

/* r.name of a member kelvinc does not know went to C as a field, C's
   error, and a built-in type's own C fields compiled (#497): of a type
   kelvinc sees, it is an error in words; a C struct's, a C typedef's or
   a value of no type kelvinc sees stays C's to judge */
static void reject_unknown_member(Expr *e, Token *name, const char *member) {
    Type *t = value_type(e);
    if (t && t->kind == T_TYPEOF)
        t = t->elem;
    if (!t) { /* (n + 1).foo of a u8, C's int: an i32's (#669); of literals alone an i64, as #548 has it */
        c_literal_ints = !literal_arithmetic(e);
        t = seen_number_type(e);
        c_literal_ints = false;
    }
    if (!t)
        return;
    const char *what = kelvin_type(t);
    if (t->kind == T_PTR || t->kind == T_ARRAY) {
        Type *el = t->elem && t->elem->kind == T_TYPEOF ? t->elem->elem : t->elem;
        Decl *r;
        bool record = t->kind == T_PTR && !t->cstr && el && el->kind == T_BASE && !is_text_type(t) &&
                      (strchr("sc", type_class(el, &r)) || is_string(el) || is_bytes(el) || is_array_owner(el) ||
                       is_dict_owner(el) || is_set_owner(el) || is_io(el));
        if (record)
            error_at(name->pos, "'.%s' of %s, a pointer: its member is '%s^.%s'", member, what,
                     e->kind == E_IDENT ? e->text : "p", member);
        error_at(name->pos, "%s has no member '%s'", what, member);
    }
    if (t->kind == T_FUNC)
        error_at(name->pos, "%s, a function, has no member '%s'", what, member);
    /* a built-in type's members are its properties and methods; its own C
       fields are the runtime's, and those it documents are its spelling */
    static const struct { const char *field, *spelling; } runtime_fields[] = {
        {"cap", ".capacity"}, {"cp", NULL},     {"b", ".bytes"}, {"len", NULL}, {"head", NULL}, {"hcap", NULL},
        {"job", NULL},        {"state", NULL},  {"drop", NULL},  {"fp", NULL},  {"kind", NULL}, {"named", NULL},
    };
    const char *kind = is_string(t)         ? "a String"
                       : is_bytes(t)        ? "a Bytes"
                       : is_array_owner(t)  ? "an Array"
                       : is_dict_owner(t)   ? "a Dictionary"
                       : is_set_owner(t)    ? "a Set"
                       : is_io(t)           ? "an IO"
                       : is_task(t)         ? "a Task"
                       : is_iter(t)         ? "an Iterator"
                                            : NULL;
    if (kind) {
        bool at = (is_bytes(t) || is_array_owner(t)) && !strcmp(member, "at");          /* documented, a borrow */
        bool io = is_io(t) && (!strcmp(member, "error") || !strcmp(member, "status") || /* documented (#87, #89, #109) */
                               !strcmp(member, "signal") || !strcmp(member, "pid") || !strcmp(member, "path"));
        bool count = !strcmp(member, "count") && !is_io(t) && !is_task(t) && !is_iter(t);
        if (at || io || count)
            return;
        for (size_t i = 0; i < sizeof runtime_fields / sizeof runtime_fields[0]; i++)
            if (!strcmp(member, runtime_fields[i].field)) {
                const char *sp = runtime_fields[i].spelling;
                bool has = sp && (!strcmp(sp, ".bytes") ? is_string(t) : is_bytes(t) || is_array_owner(t)); /* .capacity */
                error_at(name->pos, "'.%s' is the runtime's C field of %s, no member of Kelvin's%s%s%s", member,
                         kind, has ? ": its spelling is '" : "", has ? sp : "", has ? "'" : "");
            }
        error_at(name->pos, "%s has no member '%s': see its properties and methods in %s", kind, member,
                 is_string(t)               ? "documents/strings.md"
                 : is_bytes(t)              ? "documents/bytes.md"
                 : is_array_owner(t)        ? "documents/arrays.md"
                 : is_io(t)                 ? "documents/io.md"
                 : is_task(t)               ? "documents/tasks.md"
                 : is_iter(t)               ? "documents/iterators.md"
                 : is_set_owner(t)          ? "documents/sets.md"
                                            : "documents/dictionaries.md");
    }
    Decl *r;
    char c = type_class(t, &r);
    if (c == 's') {
        if (record_has_field(r, member))
            return;
        for (int i = 0; i < r->members.len; i++) {
            Var *m = r->members.data[i];
            if (!m->name || !*m->name)
                return; /* an anonymous member's are C's to see */
        }
        Buf names = {0};
        for (int i = 0; i < r->members.len; i++)
            buf_printf(&names, "%s%s", i ? (i == r->members.len - 1 ? " and " : ", ") : "",
                       ((Var *)r->members.data[i])->name);
        error_at(name->pos, "%s has no member '%s'%s%s", record_spelling(r), member,
                 r->members.len ? (r->members.len == 1 ? ": its field is " : ": its fields are ") : ": it has no fields",
                 r->members.len ? names.buf : "");
    }
    if (c == 'i' || c == 'f' || (t->kind == T_BASE && !strcmp(t->name, "bool")))
        error_at(name->pos, "%s has no member '%s'", what, member);
}

/* Is t text: u8^ or i8^ (cstr), or an array of u8 or i8? A volatile
   one is not: it converts as before, as C's volatile char * does */
static bool is_text_type(Type *t) {
    return t && (t->kind == T_PTR || t->kind == T_ARRAY) && t->elem && t->elem->kind == T_BASE &&
           !t->elem->is_volatile && (!strcmp(t->elem->name, "u8") || !strcmp(t->elem->name, "i8"));
}

/* Is e text kelvinc can see: a string, a text type, a text property
   (i64(n.hex, 16)), or a ?: of those (c ? argv[1] : "8")? */
static bool is_text_expr(Expr *e) {
    if (e && e->kind == E_TEMP) /* (#187) what its body is */
        return e->b && is_text_expr(e->b);
    static const char *texts[] = {"dec", "hex", "oct", "bin", "cstr", "typename", NULL};
    if (e->kind == E_STRING || is_text_type(value_type(e)))
        return true;
    for (int i = 0; e->kind == E_PROPERTY && texts[i]; i++)
        if (!strcmp(e->text, texts[i]))
            return true;
    if (e->kind == E_TERNARY)
        return (is_text_expr(e->b) || (e->b->kind == E_LITERAL && !strcmp(e->b->text, "nowhere"))) &&
               (is_text_expr(e->c) || (e->c->kind == E_LITERAL && !strcmp(e->c->text, "nowhere")));
    return false;
}

/* Does kelvinc see that e is a number, or a bool: a literal, sizeof,
   arithmetic (+ and - only of numbers, as a pointer steps with them),
   a prefix operator, a comparison, or a ?: of numbers? */
static bool number_expr(Expr *e) {
    if (e && e->kind == E_TEMP) /* (#187) what its body is */
        return e->b && number_expr(e->b);
    Decl *record;
    char c = expr_class(e, &record);
    if (c == 'i' || c == 'f' || seen_bool(e))
        return true;
    switch (e->kind) {
    case E_SIZEOF_TYPE:
    case E_SIZEOF_EXPR:
        return true;
    case E_PREFIX:
        return strcmp(e->op, "&") != 0;
    case E_BINARY:
        if (!strcmp(e->op, "+") || !strcmp(e->op, "-"))
            return number_expr(e->a) && number_expr(e->b);
        return strcmp(e->op, ",") ? binary_prec(&(Token){.kind = TK_PUNCT, .text = (char *)e->op}) > 0 : number_expr(e->b);
    case E_TERNARY:
        return number_expr(e->b) && number_expr(e->c);
    default:
        return false;
    }
}

/* Is e, a written base, outside 2 to 36: a literal of any radix, a
   negated one, or a float? */
static void check_base(Expr *base) {
    Expr *lit = base->kind == E_PREFIX && !strcmp(base->op, "-") ? base->a : base;
    Decl *record;
    if (expr_class(base, &record) == 'f')
        error_at(base->pos, "a base is an integer from 2 to 36");
    if (lit->kind != E_LITERAL || !isdigit((unsigned char)lit->text[0]))
        return;
    const char *t = lit->text;
    bool binary = t[0] == '0' && (t[1] == 'b' || t[1] == 'B');
    unsigned long long v = strtoull(binary ? t + 2 : t, NULL, binary ? 2 : 0);
    if (lit != base || v < 2 || v > 36)
        error_at(base->pos, "a base is 2 to 36, not %s%s", lit != base ? "-" : "", t);
}

/* v, a String or a Bytes by reference, &s or a String^, as the one it
   refers to, s or r^, whose text a converter reads (#494, #495); any
   other v as it is */
static Expr *owner_text_of_ref(Expr *v) {
    Type *vt = value_type(v);
    if (!vt || vt->kind != T_PTR || !(is_string(vt->elem) || is_bytes(vt->elem)))
        return v;
    if (v->kind == E_PREFIX && !strcmp(v->op, "&"))
        return v->a;
    Expr *d = new_expr(E_DEREF, v->pos);
    d->a = v;
    return d;
}

/* Does arithmetic e have a float operand kelvinc sees, x + 1 of an f64 x,
   which makes it a float in C? (#494) */
static bool float_operand(Expr *e) {
    Decl *record;
    if (expr_class(e, &record) == 'f')
        return true;
    switch (e->kind) {
    case E_BINARY: {
        static const char *ops[] = {"+", "-", "*", "/", NULL};
        for (int i = 0; ops[i]; i++)
            if (!strcmp(e->op, ops[i]))
                return float_operand(e->a) || float_operand(e->b);
        return false;
    }
    case E_PREFIX:
        return (!strcmp(e->op, "-") || !strcmp(e->op, "+")) && float_operand(e->a);
    case E_TERNARY:
        return float_operand(e->b) || float_operand(e->c);
    default:
        return false;
    }
}

/* an integer type's sign and bits, Kelvin's names; false of another */
static bool int_kind(const char *n, bool *sign, int *bits) {
    static const struct { const char *name; bool sign; int bits; } kinds[] = {
        {"i8", true, 8},   {"i16", true, 16},  {"i32", true, 32},  {"i64", true, 64},   {"i128", true, 128},
        {"u8", false, 8},  {"u16", false, 16}, {"u32", false, 32}, {"u64", false, 64},  {"u128", false, 128},
        {"bool", false, 1}};
    for (size_t i = 0; i < sizeof kinds / sizeof kinds[0]; i++)
        if (!strcmp(n, kinds[i].name)) {
            *sign = kinds[i].sign;
            *bits = kinds[i].bits;
            return true;
        }
    return false;
}

/* Does the type named to hold every value of from (#513): an integer of
   the same sign and as many bits or more, or a signed one of more bits
   than an unsigned; a float of an integer or of f32? */
static bool widens(Type *from, const char *to) {
    from = from ? unqualified(from) : NULL;
    if (!from || from->kind != T_BASE)
        return false;
    bool fs, ts;
    int fb, tb;
    bool fi = int_kind(from->name, &fs, &fb), ti = int_kind(to, &ts, &tb);
    if (fi && ti)
        return fs == ts ? fb <= tb : (!fs && ts && fb < tb);
    if (fi && is_float_name(to))
        return true;
    if (!strcmp(to, "clongdouble")) /* C's long double holds every f32 and f64 (#810) */
        return is_float_name(from->name);
    return !strcmp(to, "f64") && (!strcmp(from->name, "f32") || !strcmp(from->name, "f64"));
}

/* T(v), T(text, base) and v.T (#36): v converted as C's cast converts
   it, or where v is text, the number read from it as C's strtol and
   strtod read it (op "text"); where kelvinc cannot see whether v is text,
   C's _Generic chooses (op "text?"). bool reads no text. */
static Expr *convert(Token *t, const char *name, Expr *v, Expr *base) {
    Decl *rec;
    if (expr_class(v, &rec) == 's' && rec) {
        /* i64(b) of a struct is its attribute b.i64, as i64(s) and s.i64 of
           text are one (#512): BigInt's .i64, .u64 and .f64 */
        Decl *g = method_named(v, name);
        Type *vt = value_type(v);
        if (g && g->attribute && vt && vt->kind == T_BASE && !strcmp(vt->name, g->recv->name) && !base) {
            if (is_owner(vt) && !owner_place(v)) /* the receiver, held (#187) */
                v = make_temp(v, "an attribute of an owner that an expression gives: bind it to a variable first");
            Expr *x = new_expr(E_METHOD, t->pos);
            x->a = v;
            x->text = (char *)name;
            x->attr = true;
            return x;
        }
        bare_tags = true;
        char *tn = kelvin_type(unqualified(vt ? vt : base_type(rec->name, t->pos)));
        bare_tags = false;
        error_at(t->pos, "%s(v) of %s is its attribute '.%s', which it has not%s", name, tn, name,
                 base ? ", and that takes no base" : strfmt(": define one, as in 'let %s:%s { ... }'", name, name));
    }
    Type *bt = value_type(v);
    bool bool_array = bt && is_array_owner(bt) && bt->elem && !strcmp(unqualified(bt->elem)->name, "bool");
    if (int_width(base_type(name, t->pos)) &&
        (bool_array || (bt && bt->kind == T_ARRAY && bt->size && bt->elem && bt->elem->kind == T_BASE &&
                        !strcmp(unqualified(bt->elem)->name, "bool")))) {
        /* T(bools) of an integer type (#530): a [bool]'s bools its bits,
           place 0 first, so that T(x.bits) is x; more bools than T's
           width end the program */
        if (base)
            error_at(base->pos, "a base is for reading text, as in %s(\"755\", 8); %s of a [bool] is of its bools, place "
                                "0 first",
                     name, name);
        Expr *x = new_expr(E_METHOD, t->pos);
        x->a = v;
        x->op = "bit_int_of_bools";
        x->text = bool_array ? "array" : "bools";
        x->from = base_type(name, t->pos);
        x->type = base_type(name, t->pos);
        return x;
    }
    Expr *e = new_expr(E_CAST, t->pos);
    e->type = base_type(name, t->pos);
    e->paren = true;
    e->a = v;
    e->b = base;
    if (strcmp(name, "bool")) /* i64(&s) reads s's text, as i64(s) does; bool(&s) is the pointer's (#495) */
        e->a = v = owner_text_of_ref(v);
    if (is_string(value_type(v)) || is_bytes(value_type(v))) {
        /* i64(line) of a String or a Bytes reads its text (#88), of one
           in a variable, as the text of one an expression gives would
           be freed under the reader */
        if (!owner_place(v)) /* held while it is read (#187) */
            v = make_temp(v, strfmt("%s(...) of a %s that an expression gives: bind it to a variable first", name,
                                    is_string(value_type(v)) ? "String" : "Bytes"));
        e->a = v = property(v, &(Token){.kind = TK_IDENT, .pos = v->pos, .text = "cstr"}, "cstr");
    }
    bool text = is_text_expr(v);
    bool is_bool = !strcmp(name, "bool");
    bool floating = is_float_name(name);
    if (is_bool && text && !is_text_type(value_type(v)))
        error_at(t->pos, "bool(...) reads no text, and this text is never nowhere, so it would always be true");
    if (base && (floating || is_bool))
        error_at(base->pos, "a base is for reading an integer from text; %s",
                 floating ? strfmt("%s(text) reads decimal, or C's hex floats as in \"0x1.8p1\"", name)
                          : "bool(...) takes one value");
    /* a pointer whose element kelvinc cannot see may be C's char text,
       as xmlChar^ and gchar^ are */
    Type *vt = value_type(v);
    Decl *record;
    bool unseen_elem = vt && (vt->kind == T_PTR || vt->kind == T_ARRAY) && vt->elem &&
                       type_class(vt->elem, &record) == 'u' && !vt->elem->is_volatile;
    char c = expr_class(v, &record);
    e->op = is_bool ? "converter"
            : text  ? "text"
            : (c == 'u' && !number_expr(v)) || unseen_elem ? "text?"
                                                           : "converter";
    if (base && !strcmp(e->op, "converter"))
        error_at(base->pos, "a base is for reading text, as in %s(\"755\", 8); %s converts a number", name, name);
    if (base)
        check_base(base);
    if (!strcmp(e->op, "converter") && !is_bool && vt && (vt->kind == T_PTR || vt->kind == T_FUNC || vt->kind == T_ARRAY)) {
        bare_tags = true;
        char *tn = kelvin_type(vt);
        bare_tags = false;
        error_at(t->pos, "%s(v) converts a number, or reads one from text, and %s is neither: an address is '.addr', "
                         "and 'v as %s' is C's cast (#513)",
                 name, tn, name);
    }
    if (!strcmp(e->op, "converter") && !is_bool && widens(vt, name))
        e->op = "widen"; /* T holds every value of v's type: C's conversion is the converter's (#513) */
    return e;
}

/* Does kelvinc see that e is a pointer or a function (#37): one of
   their types, a function's name, a string, nowhere, &x, a text property
   (u8^), a pointer stepped with + or -, or a ?: or comma of pointers? */
static bool pointer_expr(Expr *e) {
    static const char *texts[] = {"dec", "hex", "oct", "bin", "cstr", "typename", NULL};
    Type *t = value_type(e);
    if ((t && (t->kind == T_PTR || t->kind == T_FUNC)) || e->kind == E_STRING || e->kind == E_FUNC ||
        is_function_designator(e) || (e->kind == E_LITERAL && !strcmp(e->text, "nowhere")))
        return true;
    for (int i = 0; e->kind == E_PROPERTY && texts[i]; i++)
        if (!strcmp(e->text, texts[i]))
            return true;
    switch (e->kind) {
    case E_PREFIX:
        return !strcmp(e->op, "&");
    case E_BINARY:
        if (!strcmp(e->op, ","))
            return pointer_expr(e->b);
        return (!strcmp(e->op, "+") && ((pointer_expr(e->a) && number_expr(e->b)) || (number_expr(e->a) && pointer_expr(e->b)))) ||
               (!strcmp(e->op, "-") && pointer_expr(e->a) && number_expr(e->b));
    case E_TERNARY:
        return pointer_expr(e->b) && pointer_expr(e->c);
    default:
        return false;
    }
}

/* ---------- overloading (#41) and operators (#42) ---------- */

/* the names called as C's own functions, which a Kelvin function of the
   same name then overloads */
static List c_called;

static bool called_as_c(const char *name) {
    for (int i = 0; i < c_called.len; i++)
        if (!strcmp(c_called.data[i], name))
            return true;
    return false;
}

/* A type without its own qualifiers, as an argument's value has it */
static Type *unqualified(Type *t) {
    t = param_type(t);
    if (!t->is_const && !t->is_volatile && !t->is_restrict && !t->is_atomic)
        return t;
    Type *u = xcalloc(1, sizeof *u);
    *u = *t;
    u->is_const = u->is_volatile = u->is_restrict = u->is_atomic = false;
    return u;
}

/* t without its own qualifiers, an array staying an array */
static Type *own_unqualified(Type *t) {
    if (!t->is_const && !t->is_volatile && !t->is_restrict)
        return t;
    Type *u = xcalloc(1, sizeof *u);
    *u = *t;
    u->is_const = u->is_volatile = u->is_restrict = false;
    return u;
}

/* A type as C compares it in a function type: a function type's array
   parameters are pointers, without their own qualifiers */
static char *fn_key(Type *t) {
    if (t->kind != T_FUNC)
        return kelvin_type(t);
    Type *u = xcalloc(1, sizeof *u);
    *u = *t;
    u->params = (List){0};
    for (int i = 0; i < t->params.len; i++)
        list_push(&u->params, unqualified(t->params.data[i]));
    return kelvin_type(u);
}

/* A function's parameter types as Kelvin writes them, without a
   parameter's own qualifiers: "cf64,f64" */
static char *signature(Decl *d) {
    Buf b = {0};
    buf_puts(&b, "");
    bare_tags = true;
    for (int i = 0; i < d->params.len; i++)
        buf_printf(&b, "%s%s", i ? "," : "", kelvin_type(unqualified(((Var *)d->params.data[i])->type)));
    bare_tags = false;
    if (d->variadic)
        buf_puts(&b, ",...");
    return b.buf;
}

/* The Kelvin functions (not methods) named so, or the operators so
   written, one per signature, in the order declared. Where the program
   has a function of the name and types of one of the prelude's (#600), it
   is the program's that the bare name calls, and Kelvin.name the
   prelude's, of which it chooses alone */
static List overloads_of(const char *name, const char *op) {
    List out = {0};
    bool ns = !op && !strncmp(name, KV_NS, strlen(KV_NS));
    if (ns)
        name += strlen(KV_NS);
    if (!op && !ns && bound_in_block(name)) { /* a function defined in a block (#180): the one bound, hiding the top level's */
        Decl *d = function_named(name);
        if (d)
            list_push(&out, d);
        return out;
    }
    for (int i = 0; i < functions.len; i++) {
        Decl *d = functions.data[i];
        if (d->recv || d->nested_in || (op ? !d->op || strcmp(d->op, op) : d->op || strcmp(d->name, name)))
            continue;
        if (ns && !d->prelude)
            continue;
        bool same = false;
        for (int j = 0; j < out.len && !same; j++) {
            same = !strcmp(signature(out.data[j]), signature(d));
            if (same && !op && ((Decl *)out.data[j])->prelude && !d->prelude)
                out.data[j] = d; /* the program's own, in the prelude's place */
        }
        if (!same)
            list_push(&out, d);
    }
    return out;
}

/* The same pointer types but for qualifiers that the target of a gains
   in b, as C converts a pointer implicitly; below that, the same types */
static bool gains_qualifiers(Type *a, Type *b) {
    if (a->kind != T_PTR || b->kind != T_PTR || (a->elem->is_const && !b->elem->is_const) ||
        (a->elem->is_volatile && !b->elem->is_volatile))
        return false;
    bare_tags = true;
    bool same = !strcmp(fn_key(own_unqualified(a->elem)), fn_key(own_unqualified(b->elem)));
    bare_tags = false;
    return same;
}

static bool numeric_type(Type *t) {
    Decl *r;
    char c = type_class(t, &r);
    return c == 'i' || c == 'f' || (t->kind == T_BASE && !strcmp(t->name, "bool"));
}

/* Is t a Kelvin struct or union, also one declared without its body yet */
static bool kelvin_record(Type *t) {
    t = unqualified(t);
    if (t->kind != T_BASE)
        return false;
    for (int i = 0; i < records.len; i++) {
        Decl *r = records.data[i];
        if (r->kind != D_ENUM && r->name &&
            !strcmp(t->name, strfmt("%s %s", r->kind == D_STRUCT ? "struct" : "union", r->name)))
            return true;
    }
    return false;
}

/* The Kelvin enum that declares the enumerator name, or NULL */
static Decl *enum_of(const char *name) {
    Decl *l = local_enum_of(name);
    if (l)
        return l;
    if (!enumerator_named(name))
        return NULL;
    for (int k = 0; k < records.len; k++) {
        Decl *r = records.data[k];
        for (int m = 0; r->kind == D_ENUM && m < r->members.len; m++)
            if (!strcmp(((Var *)r->members.data[m])->name, name))
                return r;
    }
    return NULL;
}

/* C's integer promotion and usual arithmetic conversions, for Kelvin's
   number types (and bool): the type of a op b, or of op a with b NULL */
static const char *arith_result(const char *a, const char *b) {
    static const char *names[] = {"bool", "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64", "i128", "u128",
                                  "f32", "f64", "clongdouble", NULL};
    static const int ranks[] = {1, 8, 8, 16, 16, 32, 32, 64, 64, 128, 128, 1000, 2000, 3000};
    const char *ts[2] = {a, b ? b : a};
    int rank[2];
    for (int i = 0; i < 2; i++) {
        rank[i] = -1;
        for (int k = 0; names[k]; k++)
            if (!strcmp(ts[i], names[k]))
                rank[i] = ranks[k];
        if (rank[i] < 0)
            return NULL;
        if (rank[i] < 32) /* promoted to int */
            ts[i] = "i32", rank[i] = 32;
    }
    if (rank[0] >= 1000 || rank[1] >= 1000)
        return rank[0] > rank[1] ? ts[0] : ts[1];
    bool u0 = ts[0][0] == 'u', u1 = ts[1][0] == 'u';
    if (u0 == u1)
        return rank[0] >= rank[1] ? ts[0] : ts[1];
    const char *un = u0 ? ts[0] : ts[1], *sg = u0 ? ts[1] : ts[0];
    int ru = u0 ? rank[0] : rank[1], rs = u0 ? rank[1] : rank[0];
    return ru >= rs ? un : sg;
}

/* Is e a let's array, which decays to a pointer to its const elements, or
   &x of a let or of a field or element of one, a pointer to const? */
static bool const_target(Expr *e) {
    Expr *x = e;
    bool addr = e->kind == E_PREFIX && !strcmp(e->op, "&");
    if (addr)
        x = e->a;
    while (x->kind == E_FIELD || x->kind == E_INDEX) {
        Type *t = x->a ? value_type(x->a) : NULL;
        if (!x->a || !t || (x->kind == E_INDEX ? t->kind != T_ARRAY : t->kind == T_PTR))
            return false;
        x = x->a;
    }
    if (x->kind != E_IDENT)
        return false;
    int let = let_kind(x->text);
    Type *t = value_type(x);
    if (!t || !(let == LET_VALUE || ((let == LET_PARAM || let == LET_LENT) && t->kind != T_ARRAY && t->kind != T_PTR)))
        return false;
    return addr || (e == x && t->kind == T_ARRAY);
}

/* An operand's type in C's arithmetic: a literal has C's type there, an
   int where it fits, as `small * 4` is an i32; otherwise as arg_type */
static Type *arg_type(Expr *e);
static Type *operand_type(Expr *e) {
    Expr *lit = e->kind == E_PREFIX && (!strcmp(e->op, "-") || !strcmp(e->op, "+")) ? e->a : e;
    if (lit->kind == E_LITERAL && lit->text[0] == '\'')
        return base_type("i32", e->pos);
    const char *t = literal_type(e);
    if (!t)
        return arg_type(e);
    if (!strcmp(t, "f64"))
        return base_type("f64", e->pos);
    bool hex = lit->text[0] == '0' && lit->text[1] && strchr("xXoObB01234567", lit->text[1]);
    unsigned long long v = strtoull(lit->text, NULL, 0);
    const char *c = v <= 2147483647ULL ? "i32" : hex && v <= 4294967295ULL ? "u32" : v <= 9223372036854775807ULL ? "i64" : "u64";
    return base_type(c, e->pos);
}

/* The type of an argument as far as overloading sees it (#41): the type
   of its value, a literal's own, also negated (#24), bool by its shape, an
   enumerator's enum, size_t for sizeof, and the type C's arithmetic gives
   numbers kelvinc sees; NULL otherwise */
static Type *arg_type(Expr *e) {
    if (e && e->kind == E_TEMP) /* (#187) what its body is */
        return e->b ? arg_type(e->b) : NULL;
    Type *t = value_type(e);
    if (t && const_target(e)) {
        /* a let is const in C (#27): its array's elements, and what &x of
           it (or of its field) points to */
        Type *p = xcalloc(1, sizeof *p);
        p->kind = T_PTR;
        p->pos = e->pos;
        p->elem = xcalloc(1, sizeof *p->elem);
        *p->elem = *t->elem;
        p->elem->is_const = true;
        return p;
    }
    if (t || (e->kind == E_LITERAL && !strcmp(e->text, "nowhere")))
        return t;
    if (seen_bool(e))
        return base_type("bool", e->pos);
    const char *lit = literal_type(e);
    if (lit)
        return base_type(lit, e->pos);
    if (e->kind == E_LITERAL && e->text[0] == '\'') /* a character is a u8 (P13) */
        return base_type("u8", e->pos);
    Decl *en = e->kind == E_IDENT ? enum_of(e->text) : NULL;
    if (en && en->name)
        return base_type(strfmt("enum %s", en->name), e->pos);
    const char *r = NULL;
    switch (e->kind) {
    case E_SIZEOF_TYPE:
    case E_SIZEOF_EXPR:
        return base_type("size_t", e->pos);
    case E_PROPERTY: /* .size, .align and .count are C's size_t */
        if (!strcmp(e->text, "size") || !strcmp(e->text, "align") || !strcmp(e->text, "count"))
            return base_type("size_t", e->pos);
        break;
    case E_BINARY: {
        if (!strcmp(e->op, ","))
            return arg_type(e->b);
        static const char *ariths[] = {"+", "-", "*", "/", "%", "&", "|", "~", "<<", ">>", NULL};
        bool arith = false;
        for (int i = 0; ariths[i]; i++)
            arith = arith || !strcmp(e->op, ariths[i]);
        Type *a = arith ? operand_type(e->a) : NULL, *b = arith ? operand_type(e->b) : NULL;
        if (a && b && a->kind == T_BASE && b->kind == T_BASE)
            r = !strcmp(e->op, "<<") || !strcmp(e->op, ">>") ? arith_result(a->name, NULL)
                                                               : arith_result(a->name, b->name);
        break;
    }
    case E_PREFIX: {
        Type *a = !strcmp(e->op, "-") || !strcmp(e->op, "+") || !strcmp(e->op, "~") ? operand_type(e->a) : NULL;
        if (a && a->kind == T_BASE)
            r = arith_result(a->name, NULL);
        break;
    }
    case E_TERNARY: {
        Type *b = operand_type(e->b), *c = operand_type(e->c);
        if (b && c && b->kind == T_BASE && c->kind == T_BASE)
            r = arith_result(b->name, c->name);
        break;
    }
    default:
        break;
    }
    return r ? base_type(r, e->pos) : NULL;
}

/* How an argument meets a parameter: 2 exactly, 1 by C's conversions (a
   number to a number, a pointer to one whose target gains qualifiers, or
   to or from any^, nowhere to a pointer), 0 not at all, -1 only C can
   tell, as kelvinc cannot see the argument's type or the parameter's (a C
   typedef) */
/* while set, a T fits a T? as optional_of wraps it: the second look of
   choose, where no overload takes the arguments as they are (#222) */
static bool fit_wraps;

static int fit(Expr *arg, Type *param) {
    Type *p = unqualified(param);
    Decl *r;
    char pc = type_class(p, &r);
    Decl *vr = variant_record(p);
    /* none fits an Optional, and ok(v) and err(e) a Result whose case
       takes v, alone (#222) */
    if (arg->kind == E_IDENT && !strcmp(arg->text, "none") && binding_index("none") < 0)
        return vr && optional_record(p) ? 1 : 0;
    if (arg->kind == E_CALL && arg->op && !strcmp(arg->op, "word")) {
        Var *c = vr && !optional_record(p) ? case_named(vr, arg->a->text, NULL) : NULL;
        return c && arg->items.len == 1 && fit(arg->items.data[0], c->type) != 0 ? 1 : 0;
    }
    if (fit_wraps && vr && optional_record(p)) {
        Var *some = vr->members.data[value_case(vr)];
        Type *a = arg_type(arg);
        bare_tags = true;
        bool same = a && !strcmp(fn_key(unqualified(a)), fn_key(p));
        bare_tags = false;
        if (!same)
            return fit(arg, some->type) != 0 ? 1 : 0;
    }
    if (arg->kind == E_LITERAL && !strcmp(arg->text, "nowhere"))
        return p->kind == T_PTR || p->kind == T_FUNC ? 1 : pc == 'u' ? -1 : 0;
    if (arg->kind == E_IDENT && arg->cands.len) { /* an overloaded function: the one of that type */
        if (p->kind != T_FUNC)
            return pc == 'u' ? -1 : 0;
        for (int i = 0; i < arg->cands.len; i++)
            if (!strcmp(fn_key(fn_type_of(arg->cands.data[i])), fn_key(p)))
                return 2;
        return 0;
    }
    Type *a = arg_type(arg);
    if (a) {
        a = unqualified(a);
        bare_tags = true;
        bool same = !strcmp(fn_key(a), fn_key(p));
        bool lent = p->kind == T_PTR && p->elem && is_owner(p->elem) && !owner_place(arg) &&
                    !strcmp(fn_key(a), fn_key(unqualified(p->elem))); /* f($"x") to a const String^ (#187) */
        bare_tags = false;
        if (same)
            return 2;
        if (lent)
            return 1;
        if (numeric_type(a) && (numeric_type(p) || (pc == 'u' && p->kind == T_BASE)))
            return 1; /* also to a C typedef, which kelvinc cannot tell from a number */
        if (gains_qualifiers(a, p))
            return 1; /* u8^ to const u8^ */
        if (a->kind == T_PTR && p->kind == T_PTR && !(a->elem->is_const && !p->elem->is_const) &&
            ((p->elem->kind == T_BASE && !strcmp(p->elem->name, "any")) ||
             (a->elem->kind == T_BASE && !strcmp(a->elem->name, "any"))))
            return 1;
        Decl *ar;
        return type_class(a, &ar) == 'u' || pc == 'u' ? -1 : 0;
    }
    if (number_expr(arg))
        return numeric_type(p) || pc == 'u' ? -1 : 0;
    if (arg->kind == E_STRING && is_string(p))
        return 1; /* a String of it (#223) */
    if (arg->kind == E_STRING || is_text_expr(arg))
        return p->kind == T_PTR && p->elem->kind == T_BASE &&
                       (!strcmp(p->elem->name, "u8") || !strcmp(p->elem->name, "i8") || !strcmp(p->elem->name, "any"))
                   ? 1
               : pc == 'u' ? -1
                           : 0;
    return -1;
}

/* Does arg, which is no struct where param is one, show that C's own
   function of the name is meant, as sin(z.real) is in sin(z:cf64)?
   A struct passed where no struct is taken is a mistake C reports. */
static bool record_mismatch(Expr *arg, Type *param) {
    Type *a = arg_type(arg);
    Decl *ra, *rp;
    char pc = type_class(unqualified(param), &rp);
    char ac = a ? type_class(unqualified(a), &ra) : number_expr(arg) ? 'i' : 'u';
    return pc == 's' && ac != 's' && ac != 'u';
}

/* Is e a value of some Kelvin struct, which kelvinc cannot tell: a call
   that C's _Generic chooses among overloads that all give one? */
static bool may_be_record(Expr *e) {
    if (e->kind != E_CALL || !e->cands.len)
        return false;
    for (int i = 0; i < e->cands.len; i++) {
        Decl *d = e->cands.data[i];
        if (!d->ret || !kelvin_record(d->ret))
            return false;
    }
    return true;
}

/* Does overload da, with fit vector a, beat db: as good on every argument
   kelvinc sees for both, better on one, and the same parameter type where
   only C can tell? */
static char *param_key(Decl *d, int k);
static bool dominates(Decl *da, int *a, Decl *db, int *b, int n) {
    bool better = false;
    for (int k = 0; k < n; k++) {
        if (a[k] < 0 || b[k] < 0) { /* where only C can tell, b may fit where a does not */
            if (strcmp(param_key(da, k), param_key(db, k)))
                return false;
            continue;
        }
        if (a[k] < b[k])
            return false;
        better = better || a[k] > b[k];
    }
    return better;
}

/* The overload, among cands, that args call: the one that all of them fit
   exactly, or the one that fits best, as good as every other on each
   argument kelvinc sees and better on one. *maybe lists the overloads
   left where only C's _Generic can tell, as an argument's type is unseen;
   with neither, C's own function of the name is called (NULL, empty). A
   tie is an error at pos. */
static Decl *choose_among(List *cands, Expr **args, int nargs, List *maybe, Pos pos, const char *what);

/* of overloads that fit as well as each other, those whose parameters
   are of each number's own kind, an integer's or a float's, where another
   one's is of the other kind: Q14, answered (#632) */
static int number_kind_of(Expr *arg) {
    Type *a = arg_type(arg);
    Decl *r;
    char c = a ? type_class(unqualified(a), &r) : 0;
    if (c == 'i' || c == 'f')
        return c;
    if (number_expr(arg))
        return power_class(arg);
    return 0;
}

static List same_kind_best(List *best, Expr **args, int nargs) {
    List kept = {0};
    for (int i = 0; i < best->len; i++) {
        Decl *d = best->data[i];
        bool beaten = false;
        for (int j = 0; j < best->len && !beaten; j++) {
            Decl *e = best->data[j];
            if (j == i)
                continue;
            bool better = false, worse = false;
            for (int k = 0; k < nargs && k < d->params.len && k < e->params.len; k++) {
                int ak = number_kind_of(args[k]);
                if (!ak)
                    continue;
                Decl *r;
                char dk = type_class(unqualified(((Var *)d->params.data[k])->type), &r);
                char ek = type_class(unqualified(((Var *)e->params.data[k])->type), &r);
                bool dm = dk == ak, em = ek == ak;
                better = better || (em && !dm);
                worse = worse || (dm && !em);
            }
            beaten = better && !worse;
        }
        if (!beaten)
            list_push(&kept, d);
    }
    return kept;
}

static Decl *choose(List *cands, Expr **args, int nargs, List *maybe, Pos pos, const char *what) {
    Decl *d = choose_among(cands, args, nargs, maybe, pos, what);
    if (d || maybe->len)
        return d;
    /* none takes them as they are: a T where a T? goes, as f(5) of an
       i64? is f(some(5)) (#222) */
    fit_wraps = true;
    d = choose_among(cands, args, nargs, maybe, pos, what);
    fit_wraps = false;
    return d;
}

static Decl *choose_among(List *cands, Expr **args, int nargs, List *maybe, Pos pos, const char *what) {
    *maybe = (List){0};
    List fitting = {0}, fits = {0}, exacts = {0};
    for (int i = 0; i < cands->len; i++) {
        Decl *d = cands->data[i];
        if (nargs < d->params.len || (nargs > d->params.len && !d->variadic))
            continue;
        int *f = xcalloc((size_t)d->params.len + 1, sizeof *f);
        bool ok = true, exact = d->params.len == nargs;
        for (int k = 0; k < d->params.len && ok; k++) {
            f[k] = fit(args[k], ((Var *)d->params.data[k])->type);
            ok = f[k] != 0;
            exact = exact && f[k] == 2;
        }
        if (!ok)
            continue;
        if (exact) {
            list_push(&exacts, d); /* an exact fit is the one, whatever C could tell */
            continue;
        }
        list_push(&fitting, d);
        list_push(&fits, f);
    }
    if (exacts.len > 1)
        error_at(pos, "%s fits more than one of its overloads equally: convert an argument, as in 'x as f64'", what);
    if (exacts.len)
        return exacts.data[0];
    List best = {0};
    bool unknown = false;
    for (int i = 0; i < fitting.len; i++) {
        Decl *d = fitting.data[i];
        bool beaten = false;
        for (int j = 0; j < fitting.len && !beaten; j++) {
            Decl *e = fitting.data[j];
            int n = d->params.len < e->params.len ? d->params.len : e->params.len;
            beaten = j != i && dominates(e, fits.data[j], d, fits.data[i], n);
        }
        if (beaten)
            continue;
        list_push(&best, d);
        for (int k = 0; k < d->params.len; k++)
            unknown = unknown || ((int *)fits.data[i])[k] < 0;
    }
    if (unknown) {
        *maybe = best;
        return NULL;
    }
    if (best.len > 1) /* a number prefers a parameter of its own kind, an integer an integer's (Q14, #632) */
        best = same_kind_best(&best, args, nargs);
    if (best.len > 1) {
        for (int k = 0; k < nargs; k++)
            if (args[k]->kind == E_IDENT && !strcmp(args[k]->text, "none") && binding_index("none") < 0)
                error_at(pos, "%s fits more than one of its overloads equally: say which Optional none is, as in "
                              "'Optional<i64>()' (#222)",
                         what);
        error_at(pos, "%s fits more than one of its overloads equally: convert an argument, as in 'x as f64'", what);
    }
    return best.len ? best.data[0] : NULL;
}

/* A dispatched call's literal arguments, cast to their Kelvin types, so
   that C's choice sees 4 as an i64, as kelvinc does, not as an int */
static void typed_literals(Expr *call) {
    for (int k = 0; k < call->items.len; k++) {
        Expr *x = call->items.data[k];
        const char *t = literal_type(x);
        if (!t && x->kind == E_LITERAL)
            t = x->text[0] == '\'' ? "u8" : !strcmp(x->text, "true") || !strcmp(x->text, "false") ? "bool" : NULL;
        if (!t)
            continue;
        Expr *c = new_expr(E_CAST, x->pos);
        c->op = "converter";
        c->type = base_type(t, x->pos);
        c->a = x;
        call->items.data[k] = c;
    }
}

/* Per argument, whether only C can tell which of cands it fits */
static bool *unseen_args(List *cands, Expr **args, int nargs) {
    bool *unseen = xcalloc((size_t)nargs + 1, sizeof *unseen);
    for (int i = 0; i < cands->len; i++) {
        Decl *d = cands->data[i];
        for (int k = 0; k < nargs && k < d->params.len; k++)
            unseen[k] = unseen[k] || fit(args[k], ((Var *)d->params.data[k])->type) < 0;
    }
    return unseen;
}

/* Parameter k of d as _Generic tells it from another overload's */
static char *param_key(Decl *d, int k) {
    bare_tags = true;
    char *key = kelvin_type(unqualified(((Var *)d->params.data[k])->type));
    bare_tags = false;
    return key;
}

/* whether a parameter of type a of one function type is, in C, one of
   type b of another (#748): an array is the pointer C makes of it, and a
   row of a count C computes, [i64](n), is a row of any count */
static bool fn_types_same(Type *g, Type *want);
static bool fn_param_same(Type *a, Type *b) {
    a = param_type(unqualified(a));
    b = param_type(unqualified(b));
    if (a->kind == T_FUNC && b->kind == T_FUNC) /* a function's parameter that is a function, by its own (#753) */
        return fn_types_same(a, b);
    if (a->kind == T_PTR && b->kind == T_PTR && a->elem && b->elem && a->elem->kind == T_ARRAY &&
        b->elem->kind == T_ARRAY && a->elem->is_const == b->elem->is_const) {
        Expr *n = a->elem->size, *m = b->elem->size;
        bool counted = n && m && n->kind == E_LITERAL && m->kind == E_LITERAL;
        if (counted && strcmp(n->text, m->text))
            return false;
        Type *x = a->elem->elem, *y = b->elem->elem;
        return x && y && !strcmp(fn_key(x), fn_key(y));
    }
    return !strcmp(fn_key(a), fn_key(b));
}

/* whether the function type g is, in C, the function type want (#748) */
static bool fn_types_same(Type *g, Type *want) {
    bool same = g->variadic == want->variadic && g->params.len == want->params.len && !g->elem == !want->elem &&
                (!g->elem || !strcmp(fn_key(own_unqualified(g->elem)), fn_key(own_unqualified(want->elem))));
    for (int i = 0; same && i < g->params.len; i++)
        same = fn_param_same(g->params.data[i], want->params.data[i]);
    return same;
}

/* A function's name used as a value (#41): the overload of the function
   type that want is; with none of that type an error, since C's function
   of the name is not taken where a Kelvin function has it (#223) */
static void pick_overload(Expr *v, Type *want) {
    if (!v || v->kind != E_IDENT || (!v->cands.len && !v->target) || !want || want->kind != T_FUNC)
        return;
    if (v->target && !strcmp(fn_key(fn_type_of(v->target)), fn_key(want)))
        return;
    for (int i = 0; i < v->cands.len; i++) {
        Decl *d = v->cands.data[i];
        if (!strcmp(fn_key(fn_type_of(d)), fn_key(want))) {
            v->target = d;
            v->cands.len = 0;
            return;
        }
    }
    /* none of the very type: one that is the type in C, of rows of three where rows of a count C computes go, as an
       anonymous function of them is taken (#748) */
    if (v->target && fn_types_same(fn_type_of(v->target), want))
        return;
    for (int i = 0; i < v->cands.len; i++) {
        Decl *d = v->cands.data[i];
        if (fn_types_same(fn_type_of(d), want)) {
            v->target = d;
            v->cands.len = 0;
            return;
        }
    }
    error_at(v->pos,
             "no function '%s' is %s: C's function of the name is not taken where a Kelvin function has it (#223); "
             "declare C's beside it, as in 'let %s(x:f64):f64'",
             v->text, kelvin_type(want), v->text);
}

/* v given to an entry of dt, d[k] = v and its ?\?= and !!= (#246): of the
   Dictionary's value type, in Kelvin's words where C would refuse it or
   convert it silently. A number takes any number, as C converts; a String
   a String or text that becomes one; a cstr text; anything else its very
   type. A value only C sees is C's */
/* "a" or "an" before a type's name, as it is read: an i64, a u8, an
   f64 ("eff"), a String (#257) */
static const char *article(const char *w) {
    if (strchr("aeiouAEIOU", w[0]) && w[0] != 'u')
        return "an";
    return w[0] == 'f' && isdigit((unsigned char)w[1]) ? "an" : "a";
}

static void check_entry_value(Expr *v, Type *dt, Pos pos) {
    bare_tags = true;
    char *lead = strfmt("an entry of %s is", kelvin_type(dt));
    bare_tags = false;
    check_typed_value(v, dt->elem, lead, pos);
}

/* a value v where one of the function type want goes (#748): a function
   value of another type, an anonymous function that writes its
   parameters or a variable of a function type, is "this is (f64):i64,
   where (i64):i64 goes", kc's sentence, where it was C's error,
   incompatible function pointer types; and so is a value that is no
   function, a number, a bool, text, a String, a struct or a pointer,
   "this is cstr, where (i64):i64 goes", where C refused a number and
   took text and a pointer with a warning. A function's name is matched
   by its overloads, and nowhere and what only C sees are C's. An
   element's and an entry's are said as any value's there, with lead */
/* what p + n, n + p and p - n are, as C has them (#794): p's type, an
   array's its element's pointer; NULL of anything else, *diff set of
   p - q of two pointers, a number */
static Type *pointer_sum_type(Expr *e, bool *diff) {
    *diff = false;
    if (!e || e->kind != E_BINARY || !e->op || (strcmp(e->op, "+") && strcmp(e->op, "-")))
        return NULL;
    bool d;
    Type *a = value_type(e->a), *b = value_type(e->b);
    if (!a)
        a = pointer_sum_type(e->a, &d); /* p + 1 + 1 */
    Type *ua = a ? unqualified(a) : NULL, *ub = b ? unqualified(b) : NULL;
    bool pa = ua && (ua->kind == T_PTR || ua->kind == T_ARRAY), pb = ub && (ub->kind == T_PTR || ub->kind == T_ARRAY);
    if (pa && pb) {
        *diff = !strcmp(e->op, "-");
        return NULL;
    }
    Type *p = pa ? ua : pb && !strcmp(e->op, "+") ? ub : NULL;
    if (p && p->kind == T_ARRAY) { /* an array read is its first element's address */
        Type *q = xcalloc(1, sizeof *q);
        q->kind = T_PTR;
        q->pos = e->pos;
        q->elem = p->elem;
        p = q;
    }
    return p;
}

static void check_fn_value(Expr *v, Type *want, const char *lead, Pos pos) {
    if (v->kind == E_IDENT && (v->cands.len || v->target))
        return;
    if (v->kind == E_TERNARY && !v->op && v->b && v->c) { /* a choice: each arm is one, as kc asks it (#791), where an arm that is none was C's, or built by its first arm's type; an element's and an entry's where an arm is a function */
        Type *ct = lead ? value_type(v) : NULL;
        if (!lead || (ct && unqualified(ct)->kind == T_FUNC)) {
            check_fn_value(v->b, want, NULL, pos);
            check_fn_value(v->c, want, NULL, pos);
            return;
        }
    }
    Type *g = value_type(v);
    bool pdiff = false;
    if (!g) /* pointer arithmetic is a pointer, p + 1, which kelvinc left to C, a warning's (#794); p - q a number */
        g = pointer_sum_type(v, &pdiff);
    bool seen = g != NULL; /* a literal is "text" or "a number" where an element's or an entry's is said (#752) */
    if (!g && (number_expr(v) || v->kind == E_STRING || is_text_expr(v) || seen_bool(v)))
        g = v->kind == E_STRING || is_text_expr(v) ? base_type("cstr", v->pos) : seen_bool(v) ? base_type("bool", v->pos) : inferred_type(v, v->pos);
    g = g ? unqualified(g) : NULL;
    Decl *rec;
    if (!g && (number_expr(v) || pdiff)) { /* arithmetic kelvinc sees no type of, x + 1, is a number (#791): C's error before */
        bare_tags = true;
        char *w = kelvin_type(want);
        bare_tags = false;
        if (lead)
            error_at(pos, "%s %s %s, and this is a number", lead, article(w), w);
        error_at(v->pos, "this is a number, where %s goes", w);
    }
    if (!g || g->kind == T_TYPEOF || (g->kind == T_BASE && type_class(g, &rec) == 'u'))
        return;
    if (g->kind == T_FUNC && fn_types_same(g, want))
        return;
    bare_tags = true;
    char *given = kelvin_type(g), *wanted = kelvin_type(want);
    bare_tags = false;
    if (lead) /* an element's and an entry's, as any value's there */
        error_at(pos, "%s %s %s, and this is %s", lead, article(wanted), wanted,
                 seen ? given : v->kind == E_STRING || is_text_expr(v) ? "text" : "a number");
    error_at(v->pos, "this is %s, where %s goes", given, wanted);
}

/* whether vt, a value's pointer type, goes where want, a pointer to an
   array, [T](N)^, goes, as kc's fixed_ptr_ok has it (#798): a pointer
   to an array of the same elements, and of the same count where both
   write a number; of no count, or of counts C computes, it is C's */
static bool array_ptr_alike(Type *vt, Type *want) {
    Type *pe = want->elem, *ae = vt->elem; /* not unqualified, which reads an array as its first element's address */
    if (!ae || ae->kind != T_ARRAY || !ae->elem || !pe->elem)
        return false;
    bare_tags = true;
    bool same = !strcmp(kelvin_type(unqualified(ae->elem)), kelvin_type(unqualified(pe->elem)));
    bare_tags = false;
    if (!same)
        return false;
    if (!ae->size || !pe->size)
        return true;
    unsigned long long ma, mb;
    bool na, nb;
    bool la = int_literal_value(ae->size, &ma, &na), lb = int_literal_value(pe->size, &mb, &nb);
    if (la && lb)
        return ma == mb && na == nb;
    return la == lb; /* a count written against one C computes is none of it */
}

/* v where a value of want goes, in Kelvin's words: "<lead> an i64, and
   this is text" (#246, #248) */
static void check_typed_value(Expr *v, Type *want, const char *lead, Pos pos) {
    if (want && want->kind == T_TYPEOF) /* x.type, as x's (#255) */
        want = want->elem;
    if (!want)
        return;
    dollar_retarget(v, want); /* $["a"] where a $[cstr] goes is of cstrs, in place (#616) */
    if (literal_to_f128(v, want)) /* var x:f128 = 0.1 (#813): the literal read as an f128 */
        return;
    bool want_ptr = want->kind == T_PTR; /* as written: unqualified reads an array as its first element's address */
    want = unqualified(want);
    Decl *rec;
    if (want->kind == T_BASE && type_class(want, &rec) == 'u')
        return; /* a C typedef, as size_t, is C's (#251) */
    if (want_ptr && v->kind == E_COMPOUND && !v->a && v->type && v->type->kind == T_ARRAY && counts_var(v->type)) {
        /* zeros of a count computed at run time where a pointer goes (#800), the user's answer: C has no such
           compound literal, and kelvinc's built where a C compiler folded a let's count, an extension */
        bare_tags = true;
        char *zt = kelvin_type(v->type);
        bare_tags = false;
        error_at(v->pos, "%s of a count computed at run time is no value in C: declare the array, 'var a:%s', and give it", zt, zt);
    }
    if (want->kind == T_FUNC) /* a function value of another type (#748) */
        check_fn_value(v, want, lead && (!strncmp(lead, "an element", 10) || !strncmp(lead, "an entry of", 11) || !strncmp(lead, "a value of", 10)) ? lead : NULL, pos);
    if (want->kind == T_FUNC || want->kind == T_TYPEOF)
        return; /* a function is matched by its overloads, and then C (#255) */
    Type *vt = value_type(v);
    bool pdiff = false;
    if (!vt) /* pointer arithmetic is a pointer, p + 1 (#795), which kelvinc saw no type of: a String's element took it for text; p - q a number */
        vt = pointer_sum_type(v, &pdiff);
    vt = vt ? unqualified(vt) : NULL;
    if (!vt && v->kind == E_LITERAL && !strcmp(v->text, "nowhere") && want->kind != T_PTR && !is_cstr(want)) {
        /* nowhere where no pointer goes is an any^ (#764): 'x' is an i64, and this is any^, where it was C's error */
        vt = xcalloc(1, sizeof *vt);
        vt->kind = T_PTR;
        vt->pos = v->pos;
        vt->elem = base_type("any", v->pos);
    }
    if (vt && vt->kind == T_TYPEOF) /* of x.type, as x's, which may be C's */
        vt = vt->elem ? unqualified(vt->elem) : NULL;
    if ((vt && vt->kind == T_BASE && type_class(vt, &rec) == 'u') || (vt && vt->kind == T_TYPEOF))
        return; /* a value of a C typedef too (#255) */
    bool num_want = (want->kind == T_BASE && number_kind(want)) || (want->kind == T_BASE && !strcmp(want->name, "bool"));
    bool text = v->kind == E_STRING || is_text_expr(v) || (vt && (is_cstr(vt) || is_text_type(vt))); /* q + 1 of a u8^ is text as q is (#795) */
    bool number = number_expr(v) || pdiff || (vt && vt->kind == T_BASE && (number_kind(vt) || !strcmp(vt->name, "bool")));
    bool ok, fixed = false, let_array = false;
    if (!vt && !text && !number)
        return; /* what only C sees */
    if (num_want)
        ok = number;
    else if (is_string(want))
        ok = (vt && is_string(vt)) || v->kind == E_STRING;
    else if (is_cstr(want))
        ok = text;
    else if (want->kind == T_PTR) {
        ok = !vt || vt->kind == T_PTR;
        /* a parameter's rows of a count C computes, m:[[i64](n)] of a parameter n, are C's to check, as kc leaves them (#656) */
        bool arg_computed = lead && strstr(lead, "' of '") && want->elem && want->elem->kind == T_ARRAY && want->elem->size &&
                            (want->elem->size_local || count_var(want->elem->size)); /* size_local: the name is the callee's, unbound here */
        if (ok && vt && want->elem && want->elem->kind == T_ARRAY && !arg_computed && !array_ptr_alike(vt, want))
            ok = false; /* a pointer to an array of another element or count (#798), kc's sentence: C's warning before */
        unsigned long long mag;
        bool neg;
        if (!vt && number && !(int_literal_value(v, &mag, &neg) && !mag)) /* a number that is no 0 is no pointer (#760): C's error */
            ok = false;
        /* a let's borrow, a const T^, where a T^ that may change it goes (#273) */
        fixed = ok && vt && vt->elem && want->elem && vt->elem->is_const && !want->elem->is_const &&
                (is_owner(unqualified(vt->elem)) || /* &x of a let of a number too, not a cstr's text */
                 (v->kind == E_PREFIX && !strcmp(v->op, "&") && let_target(v->a)));
        /* &v of a let's array where a [T](N)^ that may change it goes (#798), as kc says it: its elements are the const */
        let_array = vt && vt->kind == T_PTR && vt->elem && vt->elem->kind == T_ARRAY && want->elem &&
                    !(want->elem->is_const || (want->elem->kind == T_ARRAY && want->elem->elem && want->elem->elem->is_const)) &&
                    v->kind == E_PREFIX && !strcmp(v->op, "&") && let_target(v->a); /* before its elements and count are asked, as kc has it */
        fixed = fixed || let_array;
        ok = ok && !fixed;
    }
    else {
        bare_tags = true;
        ok = vt && !strcmp(kelvin_type(vt), kelvin_type(want));
        bare_tags = false;
    }
    if (!ok) {
        bare_tags = true;
        char *w = kelvin_type(want);
        char *got = vt ? kelvin_type(vt) : text ? "text" : "a number";
        bare_tags = false;
        bare_tags = true;
        bool lend = want->kind == T_PTR && want->elem && want->elem->kind != T_ARRAY && vt &&
                    !strcmp(kelvin_type(unqualified(want->elem)), got); /* no &x for a [T](N)^, which is no borrow of its element (#798) */
        bare_tags = false;
        if (let_array || (vt && vt->elem && vt->elem->kind == T_ARRAY && v->kind == E_PREFIX && !strcmp(v->op, "&") && let_target(v->a)))
            got = strfmt("const %s", got); /* &v of a let's array: const [f64](2)^, as kc names it */
        if (fixed) /* (#273) */
            error_at(pos, "%s %s %s, which may change what it borrows, and this is %s, a let's: write const in the type "
                          "taken, or borrow a var",
                     lead, article(w), w, got);
        error_at(pos, "%s %s %s, and this is %s%s", lead, article(w), w, got,
                 lend ? strfmt(": give a borrow, '&%s'", v->kind == E_IDENT ? v->text : "x") : ""); /* (#257) */
    }
}

/* v, zeros [T](n) or a compound literal ([T])[...], where an array of type want goes (#773): of want's elements
   and, where want writes a count, of that count, else the kind's sentence, 'a' is a [i64](2), and this is [i64](3);
   kelvinc took any, the list cut or filled as C has it. Where want writes no count, zeros give theirs */
static void array_shape(Expr *v, Type *want, const char *lead, Pos pos) {
    if (!v || v->kind != E_COMPOUND || !v->type || v->type->kind != T_ARRAY || !want || want->kind != T_ARRAY)
        return;
    unsigned long long wn = 0, gn = 0;
    bool neg, wc = want->size && int_literal_value(want->size, &wn, &neg);
    bool gc = v->type->size && int_literal_value(v->type->size, &gn, &neg);
    if (!gc && !v->type->size && v->a && v->a->kind == E_INIT) { /* ([T])[a, b]: its elements' */
        gn = (unsigned long long)v->a->items.len;
        gc = true;
        for (int i = 0; i < v->a->designators.len; i++)
            if (v->a->designators.data[i])
                gc = false;
    }
    bare_tags = true;
    char *we = kelvin_type(own_unqualified(want->elem)), *ge = kelvin_type(own_unqualified(v->type->elem));
    char *w = kelvin_type(want);
    bare_tags = false;
    if (strcmp(we, ge) || (wc && gc && wn != gn))
        error_at(pos, "%s %s %s, and this is %s", lead, article(w), w, gc ? strfmt("[%s](%llu)", ge, gn) : strfmt("[%s]", ge));
    if (!want->size && !v->a && v->type->size) /* var a:[i64] = [i64](2): two of them, where one was declared */
        want->size = v->type->size;
}

/* v where a struct's member of type want goes (#741), in Kelvin's words,
   as check_typed_value says a declaration's: a number, a bool, text, a
   String and a pointer by it; an array takes [...], zeros, text where
   its elements are bytes, or an array of its type, where C went on
   inside it with a number and refused text; a record and the rest are
   left as they were */
static void member_value(Expr *v, Type *want, const char *lead, Pos pos) {
    Type *w = unqualified(want);
    if (want->kind == T_ARRAY) {
        Type *vt = value_type(v);
        bool bytes = want->elem && want->elem->kind == T_BASE &&
                     (!strcmp(want->elem->name, "u8") || !strcmp(want->elem->name, "i8"));
        bool text = v->kind == E_STRING || is_text_expr(v) || (vt && is_cstr(vt));
        bool number = number_expr(v) || (vt && vt->kind == T_BASE && (number_kind(vt) || !strcmp(vt->name, "bool")));
        if ((text && !(bytes && v->kind == E_STRING)) || (number && !text)) {
            bare_tags = true;
            char *shown = kelvin_type(want);
            bare_tags = false;
            error_at(pos, "%s %s %s, and this is %s", lead, article(shown), shown, text ? "text" : "a number");
        }
        /* another array, a member's, a call's, a pointer or nowhere (#767): an array is not copied, the sentence of
           a = b, where C said an array initializer must be an initializer list */
        Type *ut = vt ? unqualified(vt) : NULL;
        if (ut && ut->kind == T_TYPEOF)
            ut = ut->elem ? unqualified(ut->elem) : NULL;
        bool place = v->kind == E_IDENT || v->kind == E_FIELD || v->kind == E_INDEX || v->kind == E_DEREF ||
                     v->kind == E_CALL || v->kind == E_METHOD || (v->kind == E_PREFIX && v->op && !strcmp(v->op, "&"));
        bool null = v->kind == E_LITERAL && v->text && !strcmp(v->text, "nowhere");
        if (!text && !number && (null || (place && ut && (ut->kind == T_ARRAY || ut->kind == T_PTR))))
            error_at(pos, "an array is not assigned: assign its elements, a[i]");
        /* a struct, a union, an Array, a String and any other value kelvinc sees (#772): the array as it is written,
           'a' is a [i64](2), and this is pt, where check_typed_value named the pointer it is in C, an i64^ */
        Decl *vr;
        if (!text && !number && ut && ((ut->kind == T_BASE && type_class(ut, &vr) != 'u') || ut->kind == T_FUNC)) {
            bare_tags = true;
            char *shown = kelvin_type(want), *got = kelvin_type(ut);
            bare_tags = false;
            error_at(pos, "%s %s %s, and this is %s", lead, article(shown), shown, got);
        }
        return;
    }
    if (w->kind == T_BASE && (number_kind(w) || !strcmp(w->name, "bool") || is_string(w) || is_cstr(w)))
        check_typed_value(v, want, lead, pos);
    else if (w->kind == T_PTR || w->kind == T_FUNC) /* a function type's too (#748) */
        check_typed_value(v, want, lead, pos);
}

/* the arguments of a call of d as it takes them: a String of a text
   literal where it takes a String (#223), and where it takes an Optional
   or a Result, none, ok(v), err(e) and a T wrapped as a return's value is
   (#222) */
static void typed_args(Expr *call, Decl *d) {
    for (int k = 0; k < call->items.len && k < d->params.len; k++) {
        Type *t = ((Var *)d->params.data[k])->type;
        Expr *x = call->items.data[k];
        x = string_of_literal(x, t);
        if (t && variant_record(t))
            x = optional_of(x, t, x->pos);
        call->items.data[k] = x;
    }
}

/* how an argument shows in a message: its type, or what it is */
static const char *arg_text(Expr *x) {
    Type *t = arg_type(x);
    if (t)
        return kelvin_type(t);
    if (number_expr(x))
        return "a number";
    if (x->kind == E_STRING || is_text_expr(x))
        return "text";
    return "a value only C sees";
}

/* f(args) where f names Kelvin functions (#41): the overload chosen, or
   C's _Generic among those that may fit. C's own function of the name is
   called only where no Kelvin function has it (#223): arguments that fit
   no overload are an error. A single function of the program's own keeps
   its C name and is called as C calls it. */
/* Kelvin.f (#600) where a variable of the program's has the name f: C's
   variable of the name would hide C's function, so the call is through
   the function's alias, which codegen.c writes after its declaration */
static void ns_mark(Expr *e, const char *text) {
    if (!text || strncmp(text, KV_NS, strlen(KV_NS)) || !bound_in_block(text + strlen(KV_NS)))
        return;
    e->ns_alias = true;
    if (e->target)
        e->target->ns_alias = true;
    for (int i = 0; i < e->cands.len; i++)
        ((Decl *)e->cands.data[i])->ns_alias = true;
}

/* Kelvin.f where nothing of the program's has the name f, a variable in
   scope or a function, is f: the prelude's is all there is, and what
   kelvinc knows of a function by its name, grapheme(...), stays so */
static void kelvin_name(Token *t) {
    const char *x = t->text + strlen(KV_NS);
    if (bound_in_block(x))
        return;
    for (int j = 0; j < functions.len; j++) {
        Decl *d = functions.data[j];
        if (!d->recv && !d->nested_in && !d->op && !d->prelude && !strcmp(d->name, x))
            return;
    }
    t->text = (char *)x;
}

static void resolve_call_of(Expr *call);

/* is t the prelude's f128 (#811): the struct of modules/f128.k, which a
   program's own type of the name is not */
static bool is_f128(Type *t) {
    Decl *r = NULL;
    t = t ? unqualified(t) : NULL;
    if (!t || t->kind != T_BASE || type_class(t, &r) != 's' || !r || !r->name || strcmp(r->name, "f128"))
        return false;
    const char *slash = r->pos.file ? strrchr(r->pos.file, '/') : NULL;
    const char *base = slash ? slash + 1 : r->pos.file;
    return base && (!strcmp(base, "f128.k") || !strcmp(base, "f128.kh"));
}

/* the type of the parts of the prelude's cf128 (#832), a complex number of
   two f128s, which is the prelude's f128; NULL of any other type */
static Type *cf128_part(Type *t) {
    Decl *r = NULL;
    t = t ? unqualified(t) : NULL;
    if (!t || t->kind != T_BASE || type_class(t, &r) != 's' || !r || !r->name || strcmp(r->name, "cf128") || r->members.len != 2)
        return NULL;
    const char *slash = r->pos.file ? strrchr(r->pos.file, '/') : NULL;
    const char *base = slash ? slash + 1 : r->pos.file;
    if (!base || (strcmp(base, "f128.k") && strcmp(base, "f128.kh")))
        return NULL;
    Type *part = ((Var *)r->members.data[0])->type;
    return is_f128(part) ? part : NULL;
}

/* A number literal where an f128 goes is read as one (#813), exact to
   113 bits, the user's answer: 0.1 is the nearest f128 to a tenth, where
   an f64 first would be the f64's. v, a literal in digits, inf or nan,
   with a sign or none, becomes the f128's bits, (f128){lo, hi}, by
   f128lit.c's f128_literal; false of anything else, which stays */
static bool literal_to_f128(Expr *v, Type *want) {
    if (!v || !is_f128(want))
        return false;
    bool neg = false;
    Expr *lit = v;
    while (lit->kind == E_PREFIX && lit->op && (!strcmp(lit->op, "-") || !strcmp(lit->op, "+")) && lit->a) {
        neg = neg != (lit->op[0] == '-');
        lit = lit->a;
    }
    if (lit->kind != E_LITERAL || !lit->text)
        return false;
    const char *s = lit->text;
    if (!(isdigit((unsigned char)s[0]) || (s[0] == '.' && isdigit((unsigned char)s[1])) || !strcmp(s, "inf") || !strcmp(s, "nan")))
        return false;
    uint64_t hi, lo;
    if (!f128_literal(s, neg, &hi, &lo))
        return false;
    Pos pos = v->pos;
    bool paren = v->paren;
    Expr *init = new_expr(E_INIT, pos);
    Expr *l = new_expr(E_LITERAL, pos), *h = new_expr(E_LITERAL, pos);
    l->text = strfmt("0x%llx", (unsigned long long)lo);
    h->text = strfmt("0x%llx", (unsigned long long)hi);
    list_push(&init->items, l);
    list_push(&init->designators, NULL);
    list_push(&init->items, h);
    list_push(&init->designators, NULL);
    *v = (Expr){0};
    v->kind = E_COMPOUND;
    v->pos = pos;
    v->paren = paren;
    v->type = unqualified(want);
    v->a = init;
    return true;
}

/* whether v is a number literal as literal_to_f128 takes one: digits,
   inf or nan, with a sign or none (#824) */
static bool f128_literal_form(Expr *v) {
    while (v && v->kind == E_PREFIX && v->op && (!strcmp(v->op, "-") || !strcmp(v->op, "+")) && v->a)
        v = v->a;
    if (!v || v->kind != E_LITERAL || !v->text)
        return false;
    const char *s = v->text;
    return isdigit((unsigned char)s[0]) || (s[0] == '.' && isdigit((unsigned char)s[1])) || !strcmp(s, "inf") || !strcmp(s, "nan");
}

/* f128(0.1) and float128(0.1) (#813): the literal read as an f128, not
   the f64 of it made one; an integer's digits are exact either way */
static bool f128_of_literal(Expr *call) {
    if (!call->a || call->a->kind != E_IDENT || !call->a->text || call->items.len != 1 ||
        (strcmp(call->a->text, "f128") && strcmp(call->a->text, "float128")) || names_local(call->a)) /* a local of the name is the program's own */
        return false;
    Type *t = base_type("struct f128", call->pos);
    Expr *arg = call->items.data[0], *lit = arg;
    while (lit->kind == E_PREFIX && lit->a)
        lit = lit->a;
    if (lit->kind != E_LITERAL || !lit->text || !literal_type(lit) || strcmp(literal_type(lit), "f64"))
        return false;
    if (!literal_to_f128(arg, t))
        return false;
    bool paren = call->paren;
    *call = *arg;
    call->paren = paren;
    return true;
}

/* cf128(0.1, 0.2) and complexFloat128(...) (#832): each literal is read as
   an f128, exactly, where every other argument is an f128 and the name is
   the prelude's alone; beside an f64 or an i64 variable a literal is as it
   was, and the maker of two f64s or of two i64s takes them */
static void cf128_literals(Expr *call) {
    if (!call->a || call->a->kind != E_IDENT || !call->a->text || names_local(call->a) ||
        (strcmp(call->a->text, "cf128") && strcmp(call->a->text, "complexFloat128")) || !function_named("cf128"))
        return;
    List cands = overloads_of("cf128", NULL);
    Type *part = NULL;
    for (int c = 0; c < cands.len; c++) {
        Decl *cd = cands.data[c];
        Type *p = cf128_part(cd->ret);
        if (!p)
            return; /* one of the program's own of the name */
        part = p;
    }
    bool literal = false;
    for (int k = 0; k < call->items.len; k++) {
        Expr *x = call->items.data[k];
        if (f128_literal_form(x))
            literal = true;
        else if (!is_f128(value_type(x)))
            return;
    }
    for (int k = 0; part && literal && k < call->items.len; k++)
        literal_to_f128(call->items.data[k], part);
}

static void resolve_call(Expr *call) {
    if (f128_of_literal(call))
        return;
    cf128_literals(call);
    resolve_call_of(call);
    if (call->a && call->a->kind == E_IDENT)
        ns_mark(call, call->a->text);
}

/* a call through a function value of type ft takes as many arguments as
   ft has parameters, or more of a variadic one (#740): C said it */
static void check_fn_count(Expr *call, Type *ft) {
    if (call->items.len >= ft->params.len && (call->items.len == ft->params.len || ft->variadic))
        return;
    bare_tags = true;
    char *shown = kelvin_type(ft);
    bare_tags = false;
    error_at(call->pos, "this function, of type %s, takes %d argument%s%s, and it is given %d", shown, ft->params.len,
             ft->params.len == 1 ? "" : "s", ft->variadic ? " or more" : "", call->items.len);
}

static void resolve_call_of(Expr *call) {
    Expr *callee = call->a;
    if (callee->kind != E_IDENT) {
        Type *ft = callee->kind == E_INDEX || callee->kind == E_FIELD || callee->kind == E_DEREF ? value_type(callee) : NULL;
        if (ft && unqualified(ft)->kind == T_FUNC) /* fs[0](1), o.f(1): an element's or a member's (#740) */
            check_fn_count(call, unqualified(ft));
        return;
    }
    if (callee->op && !strcmp(callee->op, "callee")) { /* $(...) (#181): the function being written */
        Decl *d = callee->target;
        if ((call->items.len != d->params.len && !d->variadic) || call->items.len < d->params.len)
            error_at(call->pos, "'$(...)' calls %s, which takes %d argument%s, and this gives %d",
                     d->anon ? "this anonymous function" : d->name, d->params.len, d->params.len == 1 ? "" : "s",
                     call->items.len);
        call->target = d;
        drop_cstr_args(call, d);
        move_args(call, d);
        return;
    }
    if (lookup_type(callee->text)) {
        /* a call through a function value (#158), a variable or a parameter:
           an owner given by value moves into it (O5) */
        Type *ft = value_type(callee);
        if (ft && unqualified(ft)->kind == T_FUNC) {
            ft = unqualified(ft);
            call->fn_type = ft;
            check_fn_count(call, ft);
            for (int k = 0; k < call->items.len && k < ft->params.len; k++)
                move_argument(call->items.data[k], param_type(ft->params.data[k]), strfmt("'%s'", callee->text));
        }
        return;
    }
    if (!function_named(callee->text)) { /* C's function, which a Kelvin one may overload later */
        list_push(&c_called, callee->text);
        reject_owners_to_c(call);
        return;
    }
    List cands = overloads_of(callee->text, NULL);
    Decl *only = cands.len == 1 ? cands.data[0] : NULL;
    for (int k = 0; k < call->items.len; k++) { /* a literal where each function of the name takes an f128 is one (#813) */
        Type *ft = NULL;
        bool all = cands.len > 0;
        for (int c = 0; c < cands.len && all; c++) {
            Decl *cd = cands.data[c];
            if (k >= cd->params.len)
                continue;
            ft = ((Var *)cd->params.data[k])->type;
            all = is_f128(ft);
        }
        if (all && ft)
            literal_to_f128(call->items.data[k], ft);
    }
    /* pow(x, 0.5) (#824): beside an f128 a literal is one, where each
       function of the name that has as many parameters as the call has
       arguments, and an f128 wherever the call gives one, takes an f128
       there. pow is many functions, and one of them takes two f128s */
    bool some_literal = false;
    for (int k = 0; k < call->items.len; k++)
        some_literal = some_literal || f128_literal_form(call->items.data[k]);
    if (some_literal && cands.len > 1 && call->items.len <= 16) {
        /* and beside a cf128 (#833): pow(z, 2). A literal is an f128 where
           each of those functions takes an f128 or a cf128 there, and one
           of them an f128, which the f128 then fits alone */
        int given[16]; /* 1 an f128, 2 a cf128 */
        bool any = false;
        for (int j = 0; j < call->items.len; j++) {
            Expr *x = call->items.data[j];
            Type *xt = f128_literal_form(x) ? NULL : value_type(x);
            given[j] = is_f128(xt) ? 1 : cf128_part(xt) ? 2 : 0;
            any = any || given[j];
        }
        for (int k = 0; any && k < call->items.len; k++) {
            if (!f128_literal_form(call->items.data[k]))
                continue;
            Type *ft = NULL;
            bool all = true;
            for (int c = 0; c < cands.len && all; c++) {
                Decl *cd = cands.data[c];
                bool fits = cd->params.len == call->items.len;
                for (int j = 0; fits && j < call->items.len; j++) {
                    Type *pt = ((Var *)cd->params.data[j])->type;
                    fits = !given[j] || (given[j] == 1 ? is_f128(pt) : cf128_part(pt) != NULL);
                }
                if (!fits)
                    continue;
                Type *kt = ((Var *)cd->params.data[k])->type;
                if (is_f128(kt))
                    ft = kt;
                else
                    all = cf128_part(kt) != NULL;
            }
            if (all && ft)
                literal_to_f128(call->items.data[k], ft);
        }
    }
    if (only) {
        reject_unfit_only(only, (Expr **)call->items.data, call->items.len, call->pos, strfmt("'%s'", callee->text));
        typed_args(call, only);
        for (int k = 0; k < call->items.len && k < only->params.len; k++) {
            Expr *x = call->items.data[k];
            Type *t = ((Var *)only->params.data[k])->type;
            bare_tags = true;
            if (record_mismatch(x, t) && strchr(callee->text, '.'))
                error_at(x->pos, "%s takes %s here, and this is %s", callee->text, kelvin_type(t), arg_text(x));
            if (record_mismatch(x, t))
                error_at(x->pos,
                         "%s takes %s here, and this is %s: C's function of the name is not called where a Kelvin "
                         "function has it (#223); declare C's beside it, as in 'let %s(x:f64):f64'",
                         callee->text, kelvin_type(t), arg_text(x), callee->text);
            bare_tags = false;
        }
        call->target = only;
    } else {
        call->target = choose(&cands, (Expr **)call->items.data, call->items.len, &call->cands, call->pos,
                              strfmt("%s(...)", callee->text));
        if (call->cands.len) {
            call->unseen = unseen_args(&call->cands, (Expr **)call->items.data, call->items.len);
            typed_literals(call);
            return;
        }
        for (int k = 0; !call->target && k < call->items.len; k++) { /* an owner where one takes a borrow of it */
            Expr *x = call->items.data[k];
            Type *t = value_type(x);
            for (int i = 0; is_owner(t) && i < cands.len; i++) {
                Decl *d = cands.data[i];
                Type *p = k < d->params.len ? unqualified(((Var *)d->params.data[k])->type) : NULL;
                bare_tags = true;
                bool lent = p && p->kind == T_PTR && p->elem && !strcmp(fn_key(unqualified(p->elem)), fn_key(unqualified(t)));
                if (lent)
                    error_at(x->pos, "%s(...) takes a borrow of %s here: pass '&%s'", callee->text, kelvin_type(t),
                             x->kind == E_IDENT ? x->text : "x");
                bare_tags = false;
            }
        }
        if (!call->target && strchr(callee->text, '.')) /* T.f(...) (#111): C has no function of the name */
            error_at(call->pos, "%s(...) fits none of its %d overloads", callee->text, cands.len);
        if (!call->target)
            error_at(call->pos,
                     "%s(...) fits none of its %d overloads: C's function of the name is not called where a Kelvin "
                     "function has it (#223); declare C's beside them, as in 'let %s(x:f64):f64'",
                     callee->text, cands.len, callee->text);
        typed_args(call, call->target);
    }
    drop_cstr_args(call, call->target);
    borrow_temps(call, call->target);
    check_args(call, call->target);
    move_args(call, call->target);
}

/* a call of a function or a method whose one overload declared so far does
   not take its arguments (#492), kept to be weighed once every declaration
   is read: an overload declared after the call is not seen there, as C sees
   no function before its declaration, and kelvinc took the one it saw,
   which C was given the arguments of with a warning alone. Of the right
   count of arguments, which kelvinc says otherwise */
typedef struct {
    Decl *only;
    const char *what, *given;
    Pos pos;
    int count; /* of a count of arguments it does not take, that count, else -1 (#627) */
} unfit_t;
static List unfit_calls;

static void reject_unfit_only(Decl *only, Expr **args, int nargs, Pos pos, const char *what) {
    if (!only)
        return;
    bool count = nargs < only->params.len || (nargs > only->params.len && !only->variadic);
    List one = {0}, maybe;
    list_push(&one, only);
    if (!count && (choose(&one, args, nargs, &maybe, pos, what) || maybe.len))
        return;
    Buf given = {0};
    buf_puts(&given, "");
    bare_tags = true;
    for (int k = 0; k < nargs; k++)
        buf_printf(&given, "%s%s", k ? ", " : "", arg_text(args[k]));
    bare_tags = false;
    unfit_t *u = xcalloc(1, sizeof *u);
    *u = (unfit_t){only, what, given.buf, pos, count ? nargs : -1};
    list_push(&unfit_calls, u);
}

/* the calls kept above whose function or method has an overload declared
   after them: an error that says so, where C would have taken the one seen */
static void reject_unseen_overloads(void) {
    for (int i = 0; i < unfit_calls.len; i++) {
        unfit_t *u = unfit_calls.data[i];
        int same = 0;
        for (int k = 0; k < functions.len; k++) {
            Decl *d = functions.data[k];
            bool alike = d->name && !strcmp(d->name, u->only->name) && !d->op && !d->nested_in &&
                         (u->only->recv ? d->recv && d->recv_name && u->only->recv_name &&
                                              !strcmp(d->recv_name, u->only->recv_name) && !d->attribute
                                        : !d->recv);
            same += alike && strcmp(signature(d), signature(u->only));
        }
        if (same)
            error_at(u->pos,
                     "%s declared before this call takes (%s), and these are (%s): an overload declared after it is "
                     "not seen here, as C sees none; declare the one meant before the call, as a prototype",
                     u->what, signature(u->only), u->given);
        if (u->count >= 0) /* in Kelvin's words, where C counted them (#627) */
            error_at(u->pos, "%s takes %d argument%s%s, and this call gives %d", u->what, u->only->params.len,
                     u->only->params.len == 1 ? "" : "s", u->only->variadic ? " or more" : "", u->count);
    }
}

/* each argument of a Kelvin function or method, as the function takes it
   once converted and lent (#257): of its parameter's type, in Kelvin's
   words, as a declaration's value (#255) */
static void check_args(Expr *call, Decl *d) {
    if (!d)
        return;
    const char *who = d->anon || !d->name ? "this function"
                      : d->recv_name      ? strfmt("'%s.%s'", d->recv_name, d->name)
                                          : strfmt("'%s'", d->name);
    for (int k = 0; k < call->items.len && k < d->params.len; k++) {
        Var *p = d->params.data[k];
        Expr *x = call->items.data[k];
        char *lead = p->name ? strfmt("'%s' of %s is", p->name, who) : strfmt("argument %d of %s is", k + 1, who);
        check_typed_value(x, p->type, lead, x->pos);
    }
}

/* an owner an expression gives, given where a borrow of its type is taken,
   held and lent (#187): f($/\s+/) to a const RegExp^ */
static void borrow_temps(Expr *call, Decl *d) {
    for (int k = 0; k < call->items.len && k < d->params.len; k++) {
        Type *p = unqualified(((Var *)d->params.data[k])->type);
        Expr *a = call->items.data[k];
        Type *at = value_type(a);
        if (((Var *)d->params.data[k])->lent && is_owner(at) && !owner_place(a)) { /* lent (#510): held, freed after */
            call->items.data[k] = make_temp(a, "an owner that an expression gives, lent to a function: bind it to a "
                                               "variable first");
            continue;
        }
        if (!p || p->kind != T_PTR || !p->elem || !is_owner(p->elem) || !at || at->kind != T_BASE || owner_place(a) ||
            strcmp(kelvin_type(unqualified(at)), kelvin_type(unqualified(p->elem))))
            continue;
        Expr *lent = new_expr(E_PREFIX, a->pos);
        lent->op = "&";
        lent->a = make_temp(a, "an owner that an expression gives, lent to a function: bind it to a variable first");
        call->items.data[k] = lent;
    }
}

/* an owner given by value to a Kelvin function moves into it (O5) */
static void move_args(Expr *call, Decl *d) {
    for (int k = 0; k < call->items.len && k < d->params.len; k++)
        if (!((Var *)d->params.data[k])->lent) /* one lent is its caller's (#510) */
            move_argument(call->items.data[k], param_type(((Var *)d->params.data[k])->type), strfmt("'%s'", d->name));
}

/* C sees pointers, not owners (O8); print and println show one in a
   place, since one an expression gives would never be freed */
static void reject_owners_to_c(Expr *call) {
    if (call->a->kind == E_IDENT && (!strcmp(call->a->text, "print") || !strcmp(call->a->text, "println"))) {
        for (int k = 0; k < call->items.len; k++) {
            Expr *x = call->items.data[k];
            if (is_task(value_type(x))) /* (#312) */
                error_at(x->pos, "a Task has no text: print its value, 'await %s'", x->kind == E_IDENT ? x->text : "t");
            if (is_iter(value_type(x))) /* (#325) */
                error_at(x->pos, "an Iterator has no text: walk it with for, or gather it, as in '.map { $0 }'");
            if (is_owner(value_type(x)) && !owner_place(x)) /* held while it prints (#187) */
                call->items.data[k] = make_temp(x, strfmt("%s of an owner that an expression gives, which nothing would "
                                                          "free: bind it to a variable first",
                                                          call->a->text));
        }
        return;
    }
    for (int k = 0; k < call->items.len; k++) {
        Expr *x = call->items.data[k];
        if (is_owner(value_type(x)))
            error_at(x->pos, "an owner cannot be given to a C function, which could not free it: pass '%s.at' and "
                             "'%s.count', or '%s.cstr'",
                     x->kind == E_IDENT ? x->text : "b", x->kind == E_IDENT ? x->text : "b",
                     x->kind == E_IDENT ? x->text : "b");
    }
}

/* a cstr given to a u8^ parameter of the Kelvin function called (#52) */
static void drop_cstr_args(Expr *call, Decl *d) {
    for (int k = 0; k < call->items.len && k < d->params.len; k++)
        call->items.data[k] = drop_cstr(call->items.data[k], param_type(((Var *)d->params.data[k])->type));
}

/* How an operand shows in a message about operators */
static char *operand_text(Expr *x, Type *t) {
    if (x->kind == E_LITERAL && !strcmp(x->text, "nowhere"))
        return "nowhere";
    if (x->kind == E_STRING || is_text_expr(x))
        return "text";
    if (!t)
        return NULL;
    bare_tags = true;
    char *s = kelvin_type(t);
    bare_tags = false;
    return s;
}

/* a op b and op a, with an operator a Kelvin struct defines (#42): a call
   of the operator chosen, or e as C's own operator */
/* Does the program define operator op with a parameter of type t (#121)? */
static bool user_operator_on(const char *op, Type *t) {
    List cands = overloads_of(NULL, op);
    char *want = kelvin_type(unqualified(t));
    for (int i = 0; i < cands.len; i++) {
        Decl *d = cands.data[i];
        for (int k = 0; k < d->params.len; k++)
            if (!strcmp(kelvin_type(unqualified(((Var *)d->params.data[k])->type)), want))
                return true;
    }
    return false;
}

/* the name of a number type of C's that an f128 takes beside it (#843): an integer of any size, an f32 or an f64,
   no enum; "clongdouble" of C's long double, which it does not take; NULL of anything else */
static const char *number_beside_f128(Type *t) {
    Decl *r;
    t = t ? unqualified(t) : NULL;
    if (!t || t->kind != T_BASE || t->cname || !t->name || type_class(t, &r) == 's' || !strncmp(t->name, "enum ", 5))
        return NULL;
    char c = type_class(t, &r);
    return c == 'i' || c == 'f' ? t->name : NULL;
}

/* x, a number, made the prelude's f128 in its place (#843): the call f128(x), chosen of f128's makers by x's type */
static void make_f128(Expr *x) {
    Expr *orig = new_expr(x->kind, x->pos);
    *orig = *x;
    orig->paren = false;
    bool paren = x->paren;
    *x = (Expr){0};
    x->kind = E_CALL;
    x->pos = orig->pos;
    x->paren = paren;
    x->a = new_expr(E_IDENT, orig->pos);
    x->a->text = "f128";
    list_push(&x->items, orig);
    resolve_call(x);
}

/* an f128 or a cf128 beside a number of another type in an operator (#843), the user's order: the number is made
   an f128 first, f128(n), as C makes an int a double beside one, so that x + n of an i32 is x + f128(n) where two
   of f128's operators fitted it equally. A clongdouble, C's long double of the platform's size, is no such number:
   the two do not mix, the user's answer */
static void f128_beside(Expr *e, const char *op, Expr *a, Expr *b, Type **ta, Type **tb) {
    bool fa = is_f128(*ta) || cf128_part(*ta), fb = is_f128(*tb) || cf128_part(*tb);
    if (fa == fb)
        return;
    Expr *x = fa ? b : a;
    Type *mine = fa ? *ta : *tb;
    const char *n = number_beside_f128(fa ? *tb : *ta);
    if (!n)
        return;
    if (!strcmp(n, "clongdouble")) {
        bare_tags = true;
        char *w = kelvin_type(unqualified(mine));
        bare_tags = false;
        error_at(e->pos, "'%s' of %s %s and a clongdouble: the two do not mix, C's long double being of the platform's "
                         "size; convert it, as in 'f128(q)'",
                 op, article(w), w);
    }
    make_f128(x);
    if (fa)
        *tb = arg_type(b);
    else
        *ta = arg_type(a);
}

static Expr *resolve_operator(Expr *e, const char *op, Expr *a, Expr *b) {
    Decl *r;
    Type *ta = arg_type(a), *tb = b ? arg_type(b) : NULL;
    if (b && is_f128(ta) && literal_to_f128(b, ta)) /* x + 0.1 (#813): the literal beside an f128 is one, exactly */
        tb = arg_type(b);
    else if (b && is_f128(tb) && literal_to_f128(a, tb))
        ta = arg_type(a);
    else if (b && cf128_part(ta) && literal_to_f128(b, cf128_part(ta))) /* z * 0.5 (#832): and beside a cf128 */
        tb = arg_type(b);
    else if (b && cf128_part(tb) && literal_to_f128(a, cf128_part(tb)))
        ta = arg_type(a);
    else if (b)
        f128_beside(e, op, a, b, &ta, &tb); /* x + n of an i32 (#843) */
    bool record = (ta && type_class(ta, &r) == 's') || (tb && type_class(tb, &r) == 's') || may_be_record(a) ||
                  (b && may_be_record(b));
    List cands = overloads_of(NULL, op);
    if (!cands.len && !record)
        return e;
    Expr *args[2] = {a, b};
    List maybe = {0};
    Decl *d = cands.len ? choose(&cands, args, b ? 2 : 1, &maybe, e->pos, strfmt("'%s'", op)) : NULL;
    if (!d && (!record || !maybe.len)) {
        if (record) {
            char *sa = operand_text(a, ta), *sb = b ? operand_text(b, tb) : NULL;
            char *pa = sa && strcmp(sa, "text") && strcmp(sa, "nowhere") ? sa : sa ? "u8^" : "T";
            char *pb = sb && strcmp(sb, "text") && strcmp(sb, "nowhere") ? sb : sb ? "u8^" : "T";
            sa = sa ? sa : "a value kelvinc cannot see";
            sb = b && !sb ? "a value kelvinc cannot see" : sb;
            if (b)
                error_at(e->pos, "no operator %s takes %s and %s: define one, as in 'let %s(a:%s, b:%s):... { ... }'", op,
                         sa, sb, op, pa, pb);
            error_at(e->pos, "no operator %s takes %s: define one, as in 'let %s(a:%s):... { ... }'", op, sa, op, pa);
        }
        return e; /* C's own operator */
    }
    Expr *call = new_expr(E_CALL, e->pos);
    call->a = new_expr(E_IDENT, e->pos);
    call->a->text = (char *)op;
    call->target = d;
    call->paren = e->paren;
    list_push(&call->items, a);
    if (b)
        list_push(&call->items, b);
    if (!d) { /* a struct and a value only C sees: C's _Generic chooses */
        call->cands = maybe;
        call->unseen = unseen_args(&maybe, args, b ? 2 : 1);
        typed_literals(call);
    }
    /* an operator is lent an owner operand, which its caller keeps: one an
       expression gives is held, and freed after; a var parameter is given
       a copy of a place, and takes what an expression gives (#471, #501) */
    List held = {0};
    for (int k = 0; d && k < call->items.len && k < d->params.len; k++) {
        Var *p = d->params.data[k];
        Expr *x = call->items.data[k];
        if (!is_owner(param_type(p->type)) || !is_owner(value_type(x)))
            continue;
        if (p->lent && !owner_place(x))
            call->items.data[k] = hold_operand(x, &held);
        else if (!p->lent && owner_place(x))
            call->items.data[k] = eq_copy(x);
    }
    return wrap_temps(call, &held);
}

/* +x of a Kelvin struct or union (#563): x's value, where its type has a
   unary -, as BigInt, cf64 and a rational have: a value and no place, so of
   a variable a copy, an owner's a new one as -x's is, and what an
   expression gives, +1n, is itself. e, C's own +, of a number and of what
   only C sees */
static Expr *plus_value(Expr *e) {
    Expr *a = e->a;
    Decl *r;
    Type *t = arg_type(a);
    if (!t || type_class(t, &r) != 's')
        return e;
    List cands = overloads_of(NULL, "-"), maybe = {0};
    if (!cands.len || !choose(&cands, &a, 1, &maybe, e->pos, "'-'")) {
        char *name = operand_text(a, t);
        name = name ? name : kelvin_type(t);
        error_at(e->pos, "'+' gives the value of a number, or of a type with a unary '-', and no operator - takes %s: "
                         "define one, as in 'let -(a:%s):... { ... }'",
                 name, name);
    }
    if (a->kind != E_IDENT && a->kind != E_FIELD && a->kind != E_INDEX && a->kind != E_DEREF)
        return a; /* what an expression gives is a value already */
    if (is_owner(t) && !owner_place(a))
        return a;
    Expr *at = new_expr(E_PREFIX, a->pos);
    at->op = "&";
    at->a = a;
    Expr *c = new_expr(E_CALL, e->pos);
    c->op = "element_copy";
    c->text = "+";
    list_push(&c->items, at);
    c->type = unqualified(t);
    return c;
}

/* x op= y with the op= that x's type defines (#518): a call of it with &x
   and y, which changes x in place; NULL where none takes them, and x op= y
   is x = x op y */
static Expr *resolve_compound(Expr *e, Expr *lhs) {
    List cands = overloads_of(NULL, e->op);
    Decl *r;
    Type *lt = value_type(lhs);
    if (!cands.len || !lt || type_class(lt, &r) != 's')
        return NULL;
    if ((lhs->kind != E_IDENT && lhs->kind != E_FIELD && lhs->kind != E_INDEX && lhs->kind != E_DEREF) ||
        (lhs->kind == E_INDEX && lhs->op && !strcmp(lhs->op, "dict")))
        return NULL; /* a place it can point to; a Dictionary's entry is x = x op y */
    Expr *amp = new_expr(E_PREFIX, lhs->pos);
    amp->op = "&";
    amp->a = lhs;
    Expr *args[2] = {amp, e->b};
    List maybe = {0};
    Decl *d = choose(&cands, args, 2, &maybe, e->pos, strfmt("'%s'", e->op));
    if (!d)
        return NULL;
    Expr *call = new_expr(E_CALL, e->pos);
    call->a = new_expr(E_IDENT, e->pos);
    call->a->text = (char *)e->op;
    call->target = d;
    list_push(&call->items, amp);
    list_push(&call->items, e->b);
    /* y is lent, as an operator's operand is (#501) */
    List held = {0};
    Var *p = d->params.data[1];
    Expr *x = e->b;
    if (is_owner(param_type(p->type)) && is_owner(value_type(x))) {
        if (p->lent && !owner_place(x))
            call->items.data[1] = hold_operand(x, &held);
        else if (!p->lent && owner_place(x))
            call->items.data[1] = eq_copy(x);
    }
    return wrap_temps(call, &held);
}

/* ---------- b ** e and b.pow(e, m) (#380) ---------- */

/* a literal integer written in digits, possibly negated: its magnitude in
   *mag and its sign in *neg; false of anything else */
static bool int_literal_value(Expr *e, unsigned long long *mag, bool *neg) {
    *neg = false;
    if (e->kind == E_PREFIX && (!strcmp(e->op, "-") || !strcmp(e->op, "+"))) {
        *neg = e->op[0] == '-';
        e = e->a;
    }
    if (e->kind != E_LITERAL || !isdigit((unsigned char)e->text[0]) || !literal_type(e) || strcmp(literal_type(e), "i64"))
        return false;
    const char *t = e->text;
    bool binary = t[0] == '0' && (t[1] == 'b' || t[1] == 'B');
    *mag = strtoull(binary ? t + 2 : t, NULL, binary ? 2 : 0);
    return true;
}

/* an operand's type as kelvinc sees it, unqualified, or NULL */
static Type *power_type(Expr *x) {
    Type *t = value_type(x);
    return t ? unqualified(t) : NULL;
}

/* what kelvinc sees of an operand of '**', as expr_class: 'i' an integer,
   'f' a floating-point number, also through a prefix -, + or ~ and
   arithmetic, whose operands it sees */
static char power_class(Expr *x) {
    Decl *r;
    char c = expr_class(x, &r);
    if (c != 'u' || power_type(x))
        return c;
    if (x->kind == E_PREFIX && (!strcmp(x->op, "-") || !strcmp(x->op, "+") || !strcmp(x->op, "~")))
        return power_class(x->a);
    if (x->kind == E_BINARY && strchr("+-*/%&|~", x->op[0]) && (!x->op[1] || !strcmp(x->op, "<<") || !strcmp(x->op, ">>"))) {
        char a = power_class(x->a), b = x->op[0] == '<' || x->op[0] == '>' ? 'i' : power_class(x->b);
        return a == 'f' || b == 'f' ? (a == 'u' || b == 'u' ? 'u' : 'f') : a == 'i' && b == 'i' ? 'i' : 'u';
    }
    return c;
}

/* the bits of the integer type t, 8 to 128, or 0 where t is no integer
   Kelvin sees (#454) */
/* T.min and T.max of the integer type whose word is t (#545), as Swift's:
   the least and the greatest value a T holds, a T, C's limit of the type,
   and of a 128-bit one kelvin_prelude.h's; NULL of another type or member */
static Expr *int_limit(Token *t, const char *member) {
    bool max = !strcmp(member, "max");
    if (!max && strcmp(member, "min"))
        return NULL;
    Type *ty = base_type(t->text, t->pos);
    int w = int_width(ty);
    if (!w)
        return NULL;
    bool uns = ty->name[0] == 'u';
    Expr *v = new_expr(!max && uns ? E_LITERAL : E_IDENT, t->pos);
    v->text = !max && uns ? "0"
              : w == 128  ? strfmt("KV_%s128_%s", uns ? "U" : "I", max ? "MAX" : "MIN")
                          : strfmt("%sINT%d_%s", uns ? "U" : "", w, max ? "MAX" : "MIN");
    Expr *c = new_expr(E_CAST, t->pos);
    c->op = "as";
    c->type = ty;
    c->a = v;
    c->paren = true;
    return c;
}

/* T.random(...) (#547), at T: a value of T by the system's random bits,
   which no seed repeats, as Swift's T.random(in:). Of an integer type any
   of its values, or with a Range<T> one of the range's; of a
   floating-point type a number from 0.0 up to 1.0, from 0.0 up to a limit
   or from a start up to a limit, without the limit; of bool, true or
   false. The runtime's, runtime/random.k; an empty range ends the program */
static Expr *random_call(Token *t) {
    Type *ty = base_type(t->text, t->pos);
    const char *tn = kelvin_type(ty);
    int w = int_width(ty);
    bool flt = !strcmp(ty->name, "f64") || !strcmp(ty->name, "f32"), is_b = !strcmp(ty->name, "bool");
    if (!strcmp(ty->name, "clongdouble")) /* (#810) */
        error_at(t->pos, "'.random()' is of an integer's type, of f32, f64 or of bool, and clongdouble is C's long double: "
                         "convert one, as in 'clongdouble(f64.random())'");
    if (!w && !flt && !is_b)
        error_at(t->pos, "'.random()' is of a number's type or of bool, and %s is neither", tn);
    advance();
    advance();
    advance();
    expect_p("(");
    bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
    brace_ends_condition = brace_in_for = false;
    Expr *x = new_expr(E_METHOD, t->pos);
    x->text = "random";
    x->op = "random";
    x->a = new_expr(E_LITERAL, t->pos); /* no receiver: a method's node has one, which nothing writes */
    x->a->text = "0";
    x->type = ty;
    x->paren = true;
    x->is_bool = is_b;
    while (!is_p(peek(), ")")) {
        list_push(&x->items, parse_assign());
        if (!accept_p(","))
            break;
    }
    expect_p(")");
    brace_ends_condition = saved_brace;
    brace_in_for = saved_for;
    int n = x->items.len;
    if (is_b && n)
        error_at(t->pos, "bool.random() takes nothing: it is true or false, each as likely");
    if (w && n > 1)
        error_at(t->pos, "%s.random takes nothing, for any %s, or a range, as in '%s.random(1...6)'", tn, tn, tn);
    if (w && n == 1) {
        Expr *r = x->items.data[0];
        if (w > 64)
            error_at(r->pos, "%s.random() takes no range: a Range is of integers of 64 bits or fewer", tn);
        r = string_of_ranged(r, range_type(r->pos, ty));
        x->items.data[0] = r;
        Type *rt = value_type(r) ? unqualified(value_type(r)) : NULL;
        if (!rt || !is_range(rt) || strcmp(rt->elem->name, ty->name))
            error_at(r->pos, "%s.random(r) takes a Range<%s>, as in '%s.random(1...6)', and this is %s", tn, tn, tn,
                     rt ? kelvin_type(rt) : "not one");
    }
    if (flt && n > 2)
        error_at(t->pos, "%s.random takes nothing, a limit, or a start and a limit, as in '%s.random(1.0, 2.0)'", tn, tn);
    for (int i = 0; flt && i < n; i++) {
        Expr *a = x->items.data[i];
        Type *at = value_type(a) ? unqualified(value_type(a)) : NULL;
        Decl *rec = NULL;
        char cls = at ? type_class(at, &rec) : 'u';
        if (a->kind == E_STRING || a->is_bool || seen_bool(a) || (at && cls != 'i' && cls != 'f'))
            error_at(a->pos, "%s.random(start, lim) takes numbers, and this is %s", tn,
                     at ? kelvin_type(at) : a->kind == E_STRING ? "text" : "a bool");
    }
    Expr *c = new_expr(E_CAST, t->pos); /* a T, as 'x as T' is, which a declaration infers */
    c->op = "as";
    c->type = ty;
    c->a = x;
    c->paren = true;
    c->is_bool = is_b;
    return c;
}

/* a constant of the floating-point type whose word is t (#546), Swift's
   FloatingPoint's: radix, an i64, and nan, signalingNaN, infinity, zero
   (#596), greatestFiniteMagnitude, pi, ulpOfOne, leastNormalMagnitude and
   leastNonzeroMagnitude, each a T: C's of float.h, or kelvin_prelude.h's
   KV_F64_NAN and its kin, constants all; NULL of another type or member */
static Expr *float_constant(Token *t, const char *member) {
    Type *ty = base_type(t->text, t->pos);
    bool wide = ty->kind == T_BASE && !strcmp(ty->name, "f64");
    if (!wide && !(ty->kind == T_BASE && !strcmp(ty->name, "f32")))
        return NULL;
    static const struct {
        const char *name, *c; /* c: after KV_F64_ or KV_F32_; with a leading '_', after DBL or FLT */
    } all[] = {{"nan", "NAN"},
               {"signalingNaN", "SNAN"},
               {"infinity", "INFINITY"},
               {"pi", "PI"},
               {"zero", "ZERO"}, /* (#596) */
               {"leastNonzeroMagnitude", "LEAST_NONZERO"},
               {"greatestFiniteMagnitude", "_MAX"},
               {"ulpOfOne", "_EPSILON"},
               {"leastNormalMagnitude", "_MIN"},
               {NULL, NULL}};
    Expr *v = NULL;
    if (!strcmp(member, "radix")) { /* 2, an integer, as Swift's Int */
        v = new_expr(E_LITERAL, t->pos);
        v->text = "2";
        ty = base_type("i64", t->pos);
    }
    for (int i = 0; !v && all[i].name; i++)
        if (!strcmp(member, all[i].name)) {
            v = new_expr(E_IDENT, t->pos);
            v->text = all[i].c[0] == '_' ? strfmt("%s%s", wide ? "DBL" : "FLT", all[i].c)
                                         : strfmt("KV_F%s_%s", wide ? "64" : "32", all[i].c);
        }
    if (!v)
        return NULL;
    Expr *c = new_expr(E_CAST, t->pos);
    c->op = "as";
    c->type = ty;
    c->a = v;
    c->paren = true;
    return c;
}

static int int_width(Type *t) {
    static const char *names[] = {"i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64", "i128", "u128", NULL};
    static const int widths[] = {8, 8, 16, 16, 32, 32, 64, 64, 128, 128};
    for (int i = 0; t && t->kind == T_BASE && names[i]; i++)
        if (!strcmp(t->name, names[i]))
            return widths[i];
    return 0;
}

/* x.bits[n] of an integer of type t (#530): its bit n, a bool, 0 the
   lowest, set with =, |=, &= and ~= of a bool, in the var that holds x;
   n is 0 to the width less 1, a literal checked, a value past it ending
   the program */
static Expr *int_bit_at(Expr *e, Type *t, Expr *n, Pos pos) {
    int width = int_width(t);
    check_bit_number(n, "a bit's place in an integer");
    unsigned long long mag;
    bool neg;
    if (int_literal_value(n, &mag, &neg) && ((neg && mag) || mag >= (unsigned long long)width))
        error_at(n->pos, "a bit's place in %s is 0 to %d, and this is %s%s", kelvin_type(t), width - 1, neg ? "-" : "",
                 n->kind == E_PREFIX ? n->a->text : n->text);
    Expr *x = new_expr(E_METHOD, pos);
    x->text = "bits";
    x->a = e;
    x->op = "bit_int_at";
    x->from = base_type(t->name, pos);
    list_push(&x->items, n);
    x->type = base_type("bool", pos);
    x->is_bool = true;
    return x;
}

/* the type C gives the number e, whose width its bits have (#530): as
   seen_number_type's, but an integer literal in arithmetic takes the
   other side's type, promoted, as C's int does and as kc's arith_type
   has it, so that (x + 1).bits of a u8 is 32 bools, x + 1's size */
static Type *bits_number_type(Expr *e) {
    if (value_type(e) || e->kind == E_LITERAL)
        return seen_number_type(e);
    if (e->kind == E_PREFIX && (!strcmp(e->op, "-") || !strcmp(e->op, "+") || !strcmp(e->op, "~")))
        return promoted_number(bits_number_type(e->a));
    if (e->kind == E_BINARY && (!strcmp(e->op, "<<") || !strcmp(e->op, ">>")))
        return promoted_number(bits_number_type(e->a));
    if (e->kind != E_BINARY || !strchr("+-*/%&|~", e->op[0]) || e->op[1])
        return seen_number_type(e);
    bool la = e->a->kind == E_LITERAL && number_rank(literal_type(e->a) ? literal_type(e->a) : "i32");
    bool lb = e->b->kind == E_LITERAL && number_rank(literal_type(e->b) ? literal_type(e->b) : "i32");
    if (la && lb)
        return seen_number_type(e);
    Type *a = promoted_number(bits_number_type(e->a)), *b = promoted_number(bits_number_type(e->b));
    if (!a || !b)
        return NULL;
    if (!strcmp(a->name, "clongdouble") || !strcmp(b->name, "clongdouble"))
        return base_type("clongdouble", e->pos); /* C's long double, the widest (#810) */
    if (!strcmp(a->name, "f64") || !strcmp(b->name, "f64"))
        return base_type("f64", e->pos);
    if (!strcmp(a->name, "f32") || !strcmp(b->name, "f32"))
        return base_type("f32", e->pos);
    int ra = number_rank(a->name), rb = number_rank(b->name);
    if (!ra || !rb)
        return NULL;
    if (la || lb)
        return la ? b : a;
    if (ra != rb)
        return ra > rb ? a : b;
    return a->name[0] == 'u' ? a : b;
}

/* x.bits of an integer Kelvin sees (#530): its width of bools, an
   Array<bool>, place 0 first; x.bits[n] is its bit n with no Array made,
   int_bit_at's. NULL where e is a struct or what only C sees, whose
   member it then is */
static Expr *int_bits(Expr *e, Token *name) {
    Decl *r;
    char c = expr_class(e, &r);
    if (c == 's' || c == 'c')
        return NULL;
    Type *t = bits_number_type(e);
    bool flag = e->is_bool || seen_bool(e) || bool_shape(e) || (t && !strcmp(t->name, "bool"));
    if (flag || (t && is_float_name(t->name)))
        error_at(name->pos, "'.bits' is an integer's bits, each a bool, and this is %s", flag ? "a bool" : kelvin_type(t));
    if (!int_width(t))
        return NULL;
    Expr *x = new_expr(E_METHOD, name->pos);
    x->a = e;
    x->text = "bits";
    x->op = "bit_int_bits";
    x->from = base_type(t->name, name->pos);
    x->type = array_type(name, base_type("bool", name->pos));
    return x;
}

/* [b, ...] where who([b, ...]) reads a [bool] (#530, #531): the bools as
   a [bool] of their count, a compound literal */
static Expr *bools_literal(const char *who) {
    Type *at = xcalloc(1, sizeof *at);
    at->kind = T_ARRAY;
    at->pos = peek()->pos;
    at->elem = base_type("bool", peek()->pos);
    Expr *v = new_expr(E_COMPOUND, peek()->pos);
    v->type = at;
    v->a = parse_initializer_for(at);
    count_items(at, v->a);
    for (int i = 0; v->a->kind == E_INIT && i < v->a->items.len; i++) {
        Expr *b = v->a->items.data[i];
        if (!(b->is_bool || seen_bool(b) || bool_shape(b)))
            error_at(b->pos, "%s([b, ...]) is of bools, place 0 first, and this is %s", who,
                     value_type(b) ? kelvin_type(value_type(b)) : literal_type(b) ? literal_type(b) : "none");
    }
    return v;
}

/* the prelude's BigInt's function of the name (#531), kv_bi_bit and its
   kin, which read and set a bit where the BigInt is; NULL where the
   program has no BigInt of the prelude's */
static Decl *bigint_helper(const char *name) {
    List c = overloads_of(name, NULL);
    if (c.len != 1)
        return NULL;
    Decl *d = c.data[0];
    const char *slash = d->pos.file ? strrchr(d->pos.file, '/') : NULL;
    const char *base = slash ? slash + 1 : d->pos.file;
    return base && (!strcmp(base, "BigInt.k") || !strcmp(base, "BigInt.kh")) ? d : NULL;
}

/* is e b.bits of the prelude's BigInt (#531), its attribute, an
   Array<bool> made of its bits? */
static bool bigint_bits_attr(Expr *e) {
    if (e->kind != E_METHOD || !e->attr || !e->text || strcmp(e->text, "bits"))
        return false;
    Type *t = value_type(e->a);
    if (t && t->kind == T_TYPEOF)
        t = t->elem;
    Decl *r = NULL;
    return t && type_class(unqualified(t), &r) == 's' && r && r->name && !strcmp(r->name, "BigInt") &&
           bigint_helper("kv_bi_bit");
}

/* b.bits[n] of a BigInt (#531), each read kept with its BigInt and its
   place, of which '=' and '.flip()' make their own call */
typedef struct {
    Expr *call, *recv, *n;
} bigbit_t;
static List bigint_bit_reads;

static bigbit_t *bigint_bit_read(Expr *e) {
    for (int i = bigint_bit_reads.len - 1; e->kind == E_CALL && i >= 0; i--)
        if (((bigbit_t *)bigint_bit_reads.data[i])->call == e)
            return bigint_bit_reads.data[i];
    return NULL;
}

/* fn(&b.limbs, n) of BigInt's fn, to which the caller adds what else it
   takes; resolve_call then sees it as a call written */
static Expr *bigint_bit_call(const char *fn, Expr *recv, Expr *n, Pos pos) {
    Expr *f = new_expr(E_FIELD, pos);
    f->a = recv;
    f->text = "limbs";
    Expr *at = new_expr(E_PREFIX, pos);
    at->op = "&";
    at->a = f;
    Expr *g = new_expr(E_IDENT, pos);
    g->text = (char *)fn;
    g->target = bigint_helper(fn);
    Expr *x = new_expr(E_CALL, pos);
    x->a = g;
    list_push(&x->items, at);
    list_push(&x->items, n);
    return x;
}

/* b.bits[n] of a BigInt (#531): its bit n, a bool, 0 the lowest, with no
   Array made; past its top the sign, as a two's complement number of any
   width has it. n is 0 or more, a literal checked, a value below ending
   the program */
static Expr *bigint_bit_at(Expr *recv, Expr *n, Pos pos) {
    check_bit_place(n, "a bit's place in a BigInt");
    Expr *x = bigint_bit_call("kv_bi_bit", recv, n, pos);
    resolve_call(x);
    x->is_bool = true;
    bigbit_t *r = xcalloc(1, sizeof *r);
    *r = (bigbit_t){x, recv, n};
    list_push(&bigint_bit_reads, r);
    return x;
}

/* is f the BigInt of BigInt(...), the prelude's (#531)? Its '[' then
   starts a [bool], as an integer type's does */
static bool bigint_callee(Expr *f) {
    return f->kind == E_IDENT && f->text && !strcmp(f->text, "BigInt") && bigint_helper("kv_bi_from_bools");
}

/* BigInt(bools) of a [bool] of a fixed count (#531), written or a
   variable's: BigInt's kv_bi_from_bools of it and its count, as an
   Array<bool>'s is the BigInt(bools) BigInt.k has */
static void bigint_bools_call(Expr *x) {
    if (!bigint_callee(x->a) || x->items.len != 1)
        return;
    Type *bt = value_type(x->items.data[0]);
    if (!(bt && bt->kind == T_ARRAY && bt->size && bt->elem && bt->elem->kind == T_BASE &&
          !strcmp(unqualified(bt->elem)->name, "bool")))
        return;
    Expr *g = new_expr(E_IDENT, x->a->pos);
    g->text = "kv_bi_from_bools";
    g->target = bigint_helper(g->text);
    x->a = g;
    list_push(&x->items, bt->size);
}

/* b.flip() of a bool, b = !b (#454); of a bit, x.bits[n].flip() (#530)
   and bv[n].flip(), that bit flipped in the var that holds the value.
   x.bit(n) and x.flip(n) of an integer, #454's, are x.bits[n] and
   x.bits[n].flip() (#530), and errors that say so. NULL where e is
   neither a bool nor an integer Kelvin sees */
static Expr *bit_method(Expr *e, Token *name, const char *member) {
    Decl *r;
    char c = expr_class(e, &r);
    if (c == 's' || c == 'c')
        return NULL;
    Type *t = seen_number_type(e);
    bool flag = e->is_bool || seen_bool(e) || bool_shape(e) || (t && !strcmp(t->name, "bool"));
    int width = flag ? 0 : int_width(t);
    if (!flag && t && is_float_name(t->name))
        error_at(name->pos, "'.%s' is %s, and this is %s", member,
                 !strcmp(member, "bit") ? "no more (#530): an integer's bit is 'x.bits[n]'"
                                        : "a bool's, '.flip()', as an integer's bit is, 'x.bits[n].flip()'",
                 kelvin_type(t));
    if (!flag && !width)
        return NULL;
    if (!flag && !strcmp(member, "bit"))
        error_at(name->pos, "'.bit(n)' is no more (#530): an integer's bit is 'x.bits[n]', a bool, set with '=', '|=', "
                            "'&=' and '~='");
    if (!flag)
        error_at(name->pos, "'.flip(n)' of an integer is no more (#530): 'x.bits[n].flip()' flips its bit n");
    advance();
    bool saved = ident_annotation_ok, saved_brace = brace_ends_condition;
    ident_annotation_ok = true;
    brace_ends_condition = false;
    List args = {0};
    while (!is_p(peek(), ")")) {
        list_push(&args, parse_assign());
        if (!accept_p(","))
            break;
    }
    ident_annotation_ok = saved;
    brace_ends_condition = saved_brace;
    expect_p(")");
    Expr *x = new_expr(E_METHOD, name->pos);
    x->text = (char *)member;
    if (!strcmp(member, "bit"))
        error_at(name->pos, "'.bit(n)' is no more (#530), and this is a bool: a bool flips with '.flip()'");
    if (args.len)
        error_at(name->pos, "'.flip()' of a bool takes nothing: it is b = !b");
    if (bigint_bit_read(e)) { /* b.bits[n].flip() of a BigInt (#531) */
        bigbit_t *r = bigint_bit_read(e);
        if (r->recv->kind == E_IDENT && !strncmp(r->recv->text, "_kv_tmp", 7))
            error_at(name->pos, "flipping a bit of a BigInt changes it, so that BigInt is a variable");
        reject_var_method_receiver(r->recv, member, name->pos);
        Expr *c = bigint_bit_call("kv_bi_bit_flip", r->recv, r->n, name->pos);
        resolve_call(c);
        return c;
    }
    if (e->kind == E_METHOD && e->op && !strcmp(e->op, "bit_int_at")) { /* x.bits[n].flip() (#530) */
        reject_var_method_receiver(e->a, member, name->pos);
        x->a = e->a;
        x->op = "bit_int_flip";
        x->from = e->from;
        list_push(&x->items, e->items.data[0]);
        return x;
    }
    reject_var_method_receiver(e, member, name->pos);
    x->a = e;
    x->op = "bit_flip";
    return x;
}

/* a bit's place in a BigInt (#531; a Bits's, #455, before #532): an
   integer of 64 bits or fewer, or an enum's value, a literal 0 or more */
static void check_bit_place(Expr *n, const char *what) {
    check_bit_number(n, what);
    unsigned long long mag;
    bool neg;
    if (int_literal_value(n, &mag, &neg) && neg && mag)
        error_at(n->pos, "%s is 0 or more, and this is -%s", what, n->kind == E_PREFIX ? n->a->text : n->text);
}

/* Is e a floating-point literal in digits, possibly negated? */
static bool power_float_literal(Expr *e) {
    Expr *lit = e->kind == E_PREFIX && (!strcmp(e->op, "-") || !strcmp(e->op, "+")) ? e->a : e;
    return lit->kind == E_LITERAL && (isdigit((unsigned char)lit->text[0]) || lit->text[0] == '.') &&
           literal_type(lit) && !strcmp(literal_type(lit), "f64");
}

/* a numeric literal's value, possibly negated, as a double */
static double power_literal_double(Expr *e) {
    bool neg = e->kind == E_PREFIX && !strcmp(e->op, "-");
    Expr *lit = e->kind == E_PREFIX ? e->a : e;
    unsigned long long m;
    bool n;
    double v = power_float_literal(lit) ? strtod(lit->text, NULL) : int_literal_value(lit, &m, &n) ? (double)m : 0.0;
    return neg ? -v : v;
}

/* x * y, or 2^63 + 1 where it is more than 2^63, past every i64 */
static unsigned long long power_product(unsigned long long x, unsigned long long y) {
    unsigned long long cap = (unsigned long long)INT64_MAX + 2;
    if (!x || !y)
        return 0;
    if (x >= cap || y >= cap || x > cap / y)
        return cap;
    return x * y;
}

/* an integer operand's type in C's arithmetic, promoted, as a shift's
   left one is: i8 to u16 and an enum an i32; a literal in digits an
   i64, as a let infers one; NULL where only C sees it */
static Type *promoted_int(Expr *x, Pos pos) {
    if (literal_type(x))
        return base_type("i64", pos);
    if (x->kind == E_LITERAL && x->text[0] == '\'')
        return base_type("i32", pos);
    Type *t = power_type(x);
    while (t && t->kind == T_TYPEOF)
        t = t->elem;
    if (!t || t->kind != T_BASE)
        return NULL;
    const char *n = t->name;
    if (!strcmp(n, "i8") || !strcmp(n, "i16") || !strcmp(n, "u8") || !strcmp(n, "u16") || !strncmp(n, "enum ", 5))
        return base_type("i32", pos);
    static const char *ints[] = {"i32", "i64", "i128", "u32", "u64", "u128", NULL};
    for (int i = 0; ints[i]; i++)
        if (!strcmp(n, ints[i]))
            return base_type(n, pos);
    return NULL;
}

/* How an operand of '**' shows in a message */
static char *power_operand_text(Expr *x) {
    Type *t = value_type(x);
    if (x->kind == E_STRING || is_text_expr(x))
        return "text";
    if (x->is_bool || seen_bool(x) || bool_shape(x))
        return "a bool";
    return t ? kelvin_type(t) : "a value kelvinc cannot see";
}

/* b ** e (#380): a number to a power, Python's, grouping right to left
   and binding tighter than a prefix on its left. Of two integers, an
   integer of the base's promoted type, as C's << gives, by multiplying,
   which wraps as '*' does; a negative exponent ends the program, and two
   literals are worked out here, exactly, an i64 as a literal is, so
   2 ** 40 is 1099511627776. Of
   a floating-point number, C's pow of the operands converted as '*'
   converts them, two literals worked out here too; of a struct, the operator it
   defines, as cf64's of <math> */
static Expr *power_of(Expr *a, Expr *b, Pos pos) {
    Expr *e = new_expr(E_BINARY, pos);
    e->op = "**";
    e->a = a;
    e->b = b;
    Type *ta = value_type(a), *tb = value_type(b);
    char ca = power_class(a), cb = power_class(b);
    if (ca == 's' || cb == 's' || (ta && tagged_record(ta)) || (tb && tagged_record(tb)) || may_be_record(a) ||
        may_be_record(b))
        return resolve_operator(e, "**", a, b);
    Expr *sides[2] = {a, b};
    char cls[2] = {ca, cb};
    for (int k = 0; k < 2; k++) {
        Type *t = power_type(sides[k]);
        bool flag = sides[k]->is_bool || seen_bool(sides[k]) || bool_shape(sides[k]);
        if (flag || (cls[k] != 'i' && cls[k] != 'f')) {
            if (!flag && cls[k] == 'u' && !t)
                error_at(sides[k]->pos, "'**' takes numbers, and kelvinc cannot see this one's type: convert it, as "
                                        "in 'x as i64' or 'x as f64'");
            error_at(sides[k]->pos, "'**' takes numbers, and this is %s", power_operand_text(sides[k]));
        }
    }
    Expr *x = new_expr(E_METHOD, pos);
    x->text = "**";
    x->paren = true;
    x->a = a; /* the base, and the exponent its one argument */
    list_push(&x->items, b);
    unsigned long long im;
    bool ineg;
    if ((ca == 'f' || cb == 'f') && (power_float_literal(a) || int_literal_value(a, &im, &ineg)) &&
        (power_float_literal(b) || int_literal_value(b, &im, &ineg))) {
        /* two literals, one floating-point: worked out here, by C's pow, so a global's value may be one */
        double v = pow(power_literal_double(a), power_literal_double(b));
        Expr *lit = new_expr(E_LITERAL, pos);
        lit->text = isnan(v) ? "nan" : isinf(v) ? "inf" : strfmt("%.17g", fabs(v));
        if (!isnan(v) && !isinf(v) && !strpbrk(lit->text, ".eEn"))
            lit->text = strfmt("%s.0", lit->text);
        if (isnan(v) || !signbit(v))
            return lit;
        Expr *n = new_expr(E_PREFIX, pos);
        n->op = "-";
        n->a = lit;
        n->paren = true;
        return n;
    }
    if (ca == 'f' || cb == 'f') { /* pow or powf: an f32 where neither is an f64, nor a literal one */
        bool f32 = true, ld = false; /* powl where either is C's long double (#810) */
        for (int k = 0; k < 2; k++) {
            Type *t = power_type(sides[k]);
            ld = ld || (t && t->kind == T_BASE && !strcmp(t->name, "clongdouble"));
            if (cls[k] != 'f')
                continue;
            f32 = f32 && !literal_type(sides[k]) && t && t->kind == T_BASE && !strcmp(t->name, "f32");
        }
        x->op = "pow_float";
        x->type = base_type(ld ? "clongdouble" : f32 ? "f32" : "f64", pos);
        return x;
    }
    unsigned long long bm, em;
    bool bneg, eneg;
    bool blit = int_literal_value(a, &bm, &bneg), elit = int_literal_value(b, &em, &eneg);
    if (elit && eneg && em)
        error_at(b->pos, "'**' of integers takes an exponent of 0 or more, and this is -%s: a power of an integer "
                         "less than 0 is no integer, but a floating-point one's is, as in '2.0 ** -1'",
                 b->a->text);
    if (blit && elit) { /* both literals: worked out here, as written */
        unsigned long long r = 1, base = bm;
        for (unsigned long long k = em; k; k >>= 1) {
            if (k & 1)
                r = power_product(r, base);
            if (k > 1)
                base = power_product(base, base);
        }
        bool over = r > (unsigned long long)INT64_MAX + 1;
        bool neg = bneg && (em & 1) && r;
        if (over || (!neg && r > INT64_MAX))
            error_at(pos, "'**' of two literals is an i64, as a literal is, and this is past its %s: raise a "
                          "floating-point number, as in '2.0 ** 64', or convert, as in 'u64(2) ** 63'",
                     neg ? "least" : "largest");
        Expr *lit = new_expr(E_LITERAL, pos);
        unsigned long long v = (unsigned long long)r;
        lit->text = strfmt("%llu", v);
        if (neg && v > INT64_MAX) { /* (-2) ** 63, i64's least */
            lit->text = strfmt("0x%llx", v);
            Expr *c = new_expr(E_CAST, pos);
            c->type = base_type("i64", pos);
            c->a = lit;
            c->paren = true;
            return c;
        }
        if (!neg)
            return lit;
        Expr *n = new_expr(E_PREFIX, pos);
        n->op = "-";
        n->a = lit;
        n->paren = true;
        return n;
    }
    x->op = "pow_int";
    x->type = promoted_int(a, pos);
    x->from = elit ? NULL : promoted_int(b, pos); /* the exponent's type, NULL of a literal, or of what C alone sees */
    x->target = NULL;
    return x;
}

/* b.pow(e) of an integer (#380), b ** e; b.pow(e, m), Python's
   pow(b, e, m): b to the e, mod m, worked out without overflow, the sign
   of m's, a negative e taking the inverse of b mod m. Its type is what C
   gives b % m; b, e and m are integers of 64 bits or fewer */
static Expr *pow_method(Expr *b, Token *name) {
    advance();
    bool saved = ident_annotation_ok, saved_brace = brace_ends_condition;
    ident_annotation_ok = true;
    brace_ends_condition = false;
    List args = {0};
    while (!is_p(peek(), ")")) {
        list_push(&args, parse_assign());
        if (!accept_p(","))
            break;
    }
    ident_annotation_ok = saved;
    brace_ends_condition = saved_brace;
    expect_p(")");
    if (args.len < 1 || args.len > 2)
        error_at(name->pos, "'.pow' of an integer takes an exponent, '.pow(e)', or an exponent and a modulus, "
                            "'.pow(e, m)'");
    if (args.len == 1)
        return power_of(b, args.data[0], name->pos);
    Expr *e = args.data[0], *m = args.data[1];
    Expr *sides[3] = {b, e, m};
    Type *types[3];
    for (int k = 0; k < 3; k++) {
        Expr *v = sides[k];
        bool flag = v->is_bool || seen_bool(v) || bool_shape(v);
        if (flag || power_class(v) != 'i')
            error_at(v->pos, "'.pow(e, m)' takes integers, and this is %s",
                     power_class(v) == 'f' ? "a floating-point number" : power_operand_text(v));
        types[k] = promoted_int(v, v->pos);
        if (types[k] && strstr(types[k]->name, "128"))
            error_at(v->pos, "'.pow(e, m)' takes integers of 64 bits or fewer, and this is %s", kelvin_type(types[k]));
    }
    unsigned long long mm;
    bool mneg;
    if (int_literal_value(m, &mm, &mneg) && mm == 0)
        error_at(m->pos, "'.pow(e, m)' takes a modulus other than 0");
    Expr *x = new_expr(E_METHOD, name->pos);
    x->text = "pow";
    x->op = "pow_mod";
    x->paren = true;
    x->a = b;
    list_push(&x->items, e);
    list_push(&x->items, m);
    if (types[0] && types[2]) { /* C's arithmetic conversions of b and m, as b % m */
        const char *n0 = types[0]->name, *n2 = types[2]->name;
        const char *n = !strcmp(n0, "u64") || !strcmp(n2, "u64")   ? "u64"
                        : !strcmp(n0, "i64") || !strcmp(n2, "i64") ? "i64"
                        : !strcmp(n0, "u32") || !strcmp(n2, "u32") ? "u32"
                                                                   : "i32";
        x->type = base_type(n, name->pos);
    }
    return x;
}

/* A C name made from a type, as cf64, u8p for u8^, a3 for [3], and
   F...E around a function type's parameters, its result after the E */
static char *mangled_type(Type *t) {
    if (is_iter(t)) /* Iterator<T> is Iterator_<T> (#325) */
        return strfmt("Iterator_%s", mangled_type(t->elem));
    if (is_range(t)) /* Range<T> is Range_<T> (#373) */
        return strfmt("Range_%s", mangled_type(t->elem));
    if (is_task(t)) /* Task<R> is Task_<R>, Task of none Task (#313) */
        return t->elem ? strfmt("Task_%s", mangled_type(t->elem)) : "Task";
    if (is_set_owner(t)) /* Set<T> is Set_<T> (#71) */
        return strfmt("Set_%s", mangled_type(t->elem));
    if (is_dict_owner(t)) /* Dictionary<K, V> is Dictionary_<K>_<V> (#65) */
        return strfmt("Dictionary_%s_%s", mangled_type(t->key), mangled_type(t->elem));
    if (is_array_owner(t)) /* Array<T> is Array_<T> (#57) */
        return strfmt("Array_%s", mangled_type(t->elem));
    if (anon_record_of(t)) /* a struct with no tag is anonN (#59) */
        return anon_record_of(t)->name + 4;
    bare_tags = true;
    char *k = kelvin_type(unqualified(t));
    bare_tags = false;
    Buf b = {0};
    buf_puts(&b, "");
    for (const char *c = k; *c; c++) {
        if (isalnum((unsigned char)*c) || *c == '_')
            buf_putn(&b, c, 1);
        else if (*c == '^')
            buf_puts(&b, "p");
        else if (*c == '[')
            buf_puts(&b, "a");
        else if (*c == '(')
            buf_puts(&b, "F");
        else if (*c == ')')
            buf_puts(&b, "E");
        else if (*c == ',' || (*c == ' ' && c[-1] != ','))
            buf_puts(&b, "_");
    }
    return b.buf;
}

/* The C names of functions and operators (#41, #42): an overloaded
   function, one an imported Kelvin file defines, and one that shares its
   name with a C function the program calls, is named by its parameter
   types, as sin__complexFloat64 (f__void with none); a function the program
   declares but never defines is C's, and keeps its name; an operator is
   _kv_add_op__... Two that would get the same C name are an error. */
static void name_functions(void) {
    static const struct { const char *op, *word; } words[] = {
        {"+", "add"}, {"-", "sub"}, {"*", "mul"}, {"/", "div"}, {"%", "mod"}, {"==", "eq"}, {"!=", "ne"}, {"**", "pow"},
        {"<", "lt"}, {"<=", "le"}, {">", "gt"}, {">=", "ge"}, {"&", "and"}, {"|", "or"}, {"~", "xor"}, {"<<", "shl"},
        {">>", "shr"}, /* (#502) */
        {"+=", "add_assign"}, {"-=", "sub_assign"}, {"*=", "mul_assign"}, {"/=", "div_assign"}, {"%=", "mod_assign"},
        {"**=", "pow_assign"}, {"&=", "and_assign"}, {"|=", "or_assign"}, {"~=", "xor_assign"},
        {"<<=", "shl_assign"}, {">>=", "shr_assign"}}; /* x op= y (#518) */
    for (int i = 0; i < functions.len; i++) {
        Decl *d = functions.data[i];
        Buf types = {0};
        buf_puts(&types, "");
        for (int k = d->subscript ? 1 : 0; k < d->params.len; k++) /* a subscript's self is in its name (#136) */
            buf_printf(&types, "__%s", mangled_type(((Var *)d->params.data[k])->type));
        if (d->variadic)
            buf_puts(&types, "__va");
        if (d->nested_in) {
            /* a function defined inside a function (#180): _kv_outer_name, and
               _kv_outer_name1, 2, ... for another of the name in the same outer
               function, a block's own or an overload */
            int k = 0;
            for (int j = 0; j < i; j++) {
                Decl *e = functions.data[j];
                if (e->nested_in == d->nested_in && !strcmp(e->name, d->name))
                    k++;
            }
            const char *outer = d->nested_in->cname ? d->nested_in->cname : d->nested_in->name;
            d->cname = k ? strfmt("_kv_%s_%s%d", outer, d->name, k) : strfmt("_kv_%s_%s", outer, d->name);
            continue;
        }
        if (d->recv) {
            /* a method is T__name, or T__name by its types where methods of
               its name on its receiver differ in their parameters (#158) */
            if (d->setter || d->attribute)
                continue;
            bool over = false;
            for (int k = 0; k < functions.len && !over; k++) {
                Decl *e = functions.data[k];
                over = e != d && e->recv && !e->setter && !e->attribute && !strcmp(e->recv_name, d->recv_name) &&
                       !strcmp(e->name, d->name) && strcmp(signature(e), signature(d)) != 0;
            }
            if (over)
                d->cname = strfmt("%s__%s%s", d->recv_name, d->name, types.buf);
            continue;
        }
        if (!types.len)
            buf_puts(&types, "__void");
        if (d->op) {
            const char *w = d->params.len == 1 && !strcmp(d->op, "-")   ? "neg"
                            : d->params.len == 1 && !strcmp(d->op, "~") ? "compl" /* ~a (#502) */
                                                                        : "op";
            for (size_t k = 0; k < sizeof words / sizeof words[0]; k++)
                if (!strcmp(words[k].op, d->op) && strcmp(w, "neg") && strcmp(w, "compl"))
                    w = words[k].word;
            d->cname = strfmt("_kv_%s_op%s", w, types.buf);
            continue;
        }
        bool defined = false, imported = false;
        /* the program's own function of the name and types of one of the
           prelude's is another function (#600), and not that one's
           definition: where the prelude's is Kelvin's, abs(n:i64), in
           libkelvin by the name of its types, the program's is
           _kv_own_abs__i64 */
        bool hides = false;
        for (int k = 0; k < functions.len; k++) {
            Decl *e = functions.data[k];
            if (e->recv || e->op || strcmp(e->name, d->name))
                continue;
            imported = imported || e->imported;
            bool same = !strcmp(signature(e), signature(d));
            if (same && e->prelude != d->prelude) {
                hides = hides || (!d->prelude && (e->kelvin_proto || e->body));
                continue;
            }
            defined = defined || ((e->kelvin_proto || e->body) && same);
        }
        bool by_types = overloads_of(d->name, NULL).len > 1 || imported || called_as_c(d->name);
        if (!defined || !strcmp(d->name, "main"))
            by_types = false;
        const char *base = d->name;
        if (d->type_fn) /* T.name is T__name in C (#111) */
            base = strfmt("%s__%s", d->recv_name,
                          !strcmp(d->name + strlen(d->recv_name) + 1, "[]")    ? "subscript"
                          : !strcmp(d->name + strlen(d->recv_name) + 1, "[]=") ? "subscript_set" /* (#136) */
                                                                                : d->name + strlen(d->recv_name) + 1);
        d->cname = by_types ? strfmt("%s%s", base, types.buf) : (char *)base;
        if (hides && defined && strcmp(d->name, "main"))
            d->cname = strfmt(KV_OWN "%s%s", base, types.buf);
    }
    /* A function named by its types as a member of a type is named, T(x:f64)
       and T's f64, each T__f64: the function is _kv_fn_T__f64 (#575), so that
       both are. It is where the function is defined here, or declared in the
       file that declares the member, a module's header: a library and what
       imports it then name it alike; a prototype of it has its name. */
    for (int i = 0; i < functions.len; i++) {
        Decl *d = functions.data[i];
        if (d->recv || d->op || d->nested_in || d->type_fn || !d->cname || !strcmp(d->cname, d->name))
            continue;
        bool member = false;
        for (int j = 0; j < functions.len && !member; j++) {
            Decl *e = functions.data[j];
            if (e->recv) {
                size_t n = strlen(e->recv_name);
                const char *rest = d->cname + n + 2 + (e->setter ? 4 : 0);
                member = !strncmp(d->cname, e->recv_name, n) && !strncmp(d->cname + n, e->setter ? "__set_" : "__", e->setter ? 6 : 2) &&
                         !strcmp(rest, e->name);
            } else if (e->type_fn && e->cname) {
                member = !strcmp(d->cname, e->cname);
            }
            member = member && (d->body || !strcmp(d->pos.file, e->pos.file));
        }
        if (!member)
            continue;
        const char *was = d->cname;
        for (int j = 0; j < functions.len; j++) {
            Decl *e = functions.data[j];
            if (!e->recv && !e->op && !e->nested_in && !e->type_fn && e->cname && !strcmp(e->cname, was))
                e->cname = strfmt("_kv_fn_%s", was);
        }
    }
    for (int i = 0; i + 1 < proto_copies.len; i += 2) /* the hoisted prototypes take their originals' names (#180) */
        ((Decl *)proto_copies.data[i])->cname = ((Decl *)proto_copies.data[i + 1])->cname;
    for (int i = 0; i < functions.len; i++) {
        Decl *d = functions.data[i];
        char *name = d->recv ? strfmt(d->setter ? "%s__set_%s" : "%s__%s", d->recv_name, d->name) : d->cname;
        for (int j = 0; j < i; j++) {
            Decl *e = functions.data[j];
            char *other = e->recv ? strfmt("%s__%s", e->recv_name, e->name) : e->cname;
            bool same_fn = !d->recv == !e->recv && (d->recv ? !strcmp(d->recv_name, e->recv_name) : 1) &&
                           !strcmp(d->name, e->name) && !strcmp(signature(d), signature(e));
            if (!same_fn && !(d->recv && e->recv) && !strcmp(name, other)) /* methods are checked as declared (P26) */
                error_at(d->pos, "this function and the one at %s%sline %d would both be named %s in C: rename one",
                         strcmp(e->pos.file, d->pos.file) ? e->pos.file : "",
                         strcmp(e->pos.file, d->pos.file) ? ", " : "", e->pos.line, name);
        }
    }
}

/* Is v.i64 (any converter name) a field of v: one of a Kelvin struct
   that has it, of a C struct, or of what kelvinc cannot see is no struct?
   (#36) */
static bool converter_is_field(Expr *v, const char *member) {
    Decl *record;
    char c = expr_class(v, &record);
    return c == 'c' || (c == 's' && record_has_field(record, member)) || (c == 'u' && !number_expr(v) && !is_text_expr(v));
}

/* `x.size` is sizeof(x); `x.cstr` is its text (#22), and `x.dec`, `.hex`,
   `.oct`, `.bin` the text of a number. Returns NULL when `.name` is a
   field access instead: always when a Kelvin struct has that field, and
   for `.size` whenever kelvinc cannot see that the receiver is not a C
   struct (the field wins when unsure). */
/* Does kelvinc see that e is an integer: one by its type, integer
   arithmetic, a prefix -, + or ~ of one, or a ?: of two (#297)? */
static bool int_expr(Expr *e) {
    if (e && e->kind == E_TEMP)
        return e->b && int_expr(e->b);
    Decl *record;
    char c = expr_class(e, &record);
    if (c == 'i')
        return true;
    if (c == 'f')
        return false;
    switch (e->kind) {
    case E_BINARY: {
        static const char *ops[] = {"+", "-", "*", "/", "%", "&", "|", "^", "~", "<<", ">>", NULL};
        for (int i = 0; ops[i]; i++)
            if (!strcmp(e->op, ops[i]))
                return int_expr(e->a) && int_expr(e->b);
        return false;
    }
    case E_PREFIX:
        return (!strcmp(e->op, "-") || !strcmp(e->op, "+") || !strcmp(e->op, "~")) && int_expr(e->a);
    case E_TERNARY:
        return int_expr(e->b) && int_expr(e->c);
    default:
        return false;
    }
}

/* a number's type in C's arithmetic, promoted, as an operand of `-`
   gives: i8 to u16 an i32 */
static Type *promoted_number(Type *t) {
    if (!t)
        return NULL;
    const char *n = t->name;
    if (!strcmp(n, "i8") || !strcmp(n, "i16") || !strcmp(n, "u8") || !strcmp(n, "u16"))
        return base_type("i32", t->pos);
    return t;
}

/* an integer type's rank in C's conversions, 0 of none */
static int number_rank(const char *n) {
    static const char *ranks[] = {"i32", "u32", "i64", "u64", "i128", "u128", NULL};
    for (int i = 0; ranks[i]; i++)
        if (!strcmp(n, ranks[i]))
            return i / 2 + 1;
    return 0;
}

/* the number type kelvinc sees an expression has (#381): its own, a
   literal's, an i64 or an f64, and of a prefix and arithmetic C's
   promotions and conversions of the operands it sees; NULL otherwise */
static Type *seen_number_type(Expr *e) {
    Type *t = value_type(e);
    while (t && t->kind == T_TYPEOF)
        t = t->elem;
    if (plain_enum_of(t) || (!t && e->kind == E_IDENT && enum_of(e->text)))
        return base_type("i32", e->pos); /* an enum's value is C's int (#469) */
    if (t)
        return t->kind == T_BASE ? unqualified(t) : NULL;
    const char *lit = literal_type(e);
    unsigned long long mag;
    bool neg;
    if (lit && c_literal_ints && e->kind == E_LITERAL && int_literal_value(e, &mag, &neg)) {
        /* C's: an int where one holds it, an unsigned int of hex, octal or
           binary where that does, else a long */
        bool decimal = e->text[0] != '0' || !e->text[1];
        return base_type(mag <= 0x7fffffffULL ? "i32" : !decimal && mag <= 0xffffffffULL ? "u32" : "i64", e->pos);
    }
    if (lit)
        return base_type(lit, e->pos);
    if (e->kind == E_LITERAL && e->text[0] == '\'')
        return base_type("i32", e->pos);
    if (e->kind == E_PREFIX && (!strcmp(e->op, "-") || !strcmp(e->op, "+") || !strcmp(e->op, "~")))
        return promoted_number(seen_number_type(e->a));
    if (e->kind == E_BINARY && (!strcmp(e->op, "<<") || !strcmp(e->op, ">>")))
        return promoted_number(seen_number_type(e->a));
    if (e->kind != E_BINARY || !strchr("+-*/%&|~", e->op[0]) || e->op[1])
        return NULL;
    Type *a = promoted_number(seen_number_type(e->a)), *b = promoted_number(seen_number_type(e->b));
    if (!a || !b)
        return NULL;
    if (!strcmp(a->name, "clongdouble") || !strcmp(b->name, "clongdouble"))
        return base_type("clongdouble", e->pos); /* C's long double, the widest (#810) */
    if (!strcmp(a->name, "f64") || !strcmp(b->name, "f64"))
        return base_type("f64", e->pos);
    if (!strcmp(a->name, "f32") || !strcmp(b->name, "f32"))
        return base_type("f32", e->pos);
    int ra = number_rank(a->name), rb = number_rank(b->name);
    if (!ra || !rb)
        return NULL;
    if (ra != rb)
        return ra > rb ? a : b;
    return a->name[0] == 'u' ? a : b;
}

/* x.isEmpty (#434): whether a collection has no element, a bool, its
   count 0: a Bytes's, a String's, an Array's, a Dictionary's, a Set's, an
   array's, a cstr's, whose first byte is its NUL; an iterator and a
   Sequence, lazy ones too, have no count, and theirs is false, even where
   they would give nothing. A field of the name wins; NULL of any other */
static Expr *empty_property(Expr *e, Token *name) {
    Decl *record;
    char c = expr_class(e, &record);
    if ((c == 's' && record_has_field(record, "isEmpty")) || c == 'c' || c == 'u')
        return NULL;
    Type *t = value_type(e);
    const char *kind = builtin_owner(t), *op = NULL;
    if (kind && strcmp(kind, "io"))
        op = "empty_count";
    else if (is_cstr(t))
        op = "empty_cstr";
    else if (t && t->kind == T_ARRAY)
        op = "empty_array";
    else if (t && !kind && (iterator_next(t) || sequence_maker(t)))
        op = "empty_never";
    if (!op && t && t->kind == T_PTR)
        error_at(name->pos, "'.isEmpty' is a property of collections and iterators, and this is %s, a pointer: write "
                            "'p^.isEmpty' of what it points to",
                 kelvin_type(t));
    if (!op && (e->is_bool || seen_number_type(e) || (t && t->kind == T_BASE && !strcmp(t->name, "bool"))))
        error_at(name->pos, "'.isEmpty' is a property of collections and iterators, and this is %s",
                 t ? kelvin_type(t) : "a number");
    if (!op)
        return NULL;
    if (is_owner(t) && !owner_place(e)) /* held (#187) */
        e = make_temp(e, "'.isEmpty' of an owner that an expression gives: bind it to a variable first");
    Expr *x = new_expr(E_METHOD, name->pos);
    x->a = e;
    x->text = "isEmpty";
    x->op = (char *)op;
    x->type = base_type("bool", name->pos);
    x->is_bool = true;
    return x;
}

static Expr *property(Expr *e, Token *name, char *member) {
    if (!strcmp(member, "isEmpty")) {
        Expr *x = empty_property(e, name);
        if (x)
            return x;
    }
    if (!strcmp(member, "abs") || !strcmp(member, "sign") || !strcmp(member, "isNaN") || !strcmp(member, "exponent") ||
        !strcmp(member, "significand") || !strcmp(member, "isInfinite") || !strcmp(member, "isFinite")) {
        /* x.abs (#381): the magnitude of a signed integer or a floating-point
           number, of its type; a signed integer's least stays as it is, as
           two's complement negates it. x.sign (#382): -1, 0 or 1 of its
           type; of a floating-point number an i64 (#597), 1 by its sign
           bit's 0 and -1 by its 1, zeros and NaN too. x.isNaN (#382),
           x.isInfinite and x.isFinite (#384), Swift's,
           x.exponent and x.significand, i64s (#598): x is its sign times
           its significand, an odd integer, times 2 to its exponent, as a
           BigFloat is; they were IEEE 754's raw fields (#383). An unsigned
           integer has none,
           nor a complex number, nor what kelvinc cannot see, which C is
           left to; a field wins */
        Decl *record;
        char c = expr_class(e, &record);
        Type *t = c == 's' || c == 'c' ? NULL : seen_number_type(e);
        static const char *signed_numbers[] = {"i8", "i16", "i32", "i64", "i128", "f32", "f64", NULL};
        bool fits = false;
        bool test = !strcmp(member, "isNaN") || !strcmp(member, "isInfinite") || !strcmp(member, "isFinite");
        bool floating = test || !strcmp(member, "exponent") || !strcmp(member, "significand");
        for (int i = floating ? 5 : 0; t && signed_numbers[i]; i++)
            fits = fits || !strcmp(t->name, signed_numbers[i]);
        if (!fits || e->is_bool)
            return NULL;
        Expr *x = new_expr(E_METHOD, name->pos);
        x->a = e;
        x->text = member;
        x->from = base_type(t->name, name->pos);
        x->op = !strcmp(member, "abs")        ? "num_abs"
                : !strcmp(member, "sign")     ? "num_sign"
                : !strcmp(member, "exponent") ? "num_exponent"
                : member[0] == 's'            ? "num_significand"
                : !strcmp(member, "isInfinite") ? "num_isinf"
                : !strcmp(member, "isFinite") ? "num_isfinite"
                                              : "num_isnan";
        if (test)
            x->type = base_type("bool", name->pos);
        else if (!strcmp(member, "exponent") || !strcmp(member, "significand"))
            x->type = base_type("i64", name->pos);
        else if (!strcmp(member, "sign") && t->name[0] == 'f')
            x->type = base_type("i64", name->pos); /* -1 or 1, by its sign bit (#597): it was a bool? */
        else
            x->type = base_type(t->name, name->pos);
        x->is_bool = test;
        return x;
    }
    if ((!strcmp(member, "utf32") || !strcmp(member, "codepoint")) && number_expr(e))
        error_at(name->pos, "'.%s' was a uchr's codepoint, and uchr is no more (#528): a codepoint is a u32, the "
                            "number itself",
                 member);
    const char *kind = builtin_owner(value_type(e));
    char kk = owner_letter(kind);
    if (kind && ((!strcmp(kind, "bytes") && (!strcmp(member, "count") || !strcmp(member, "capacity") ||
                                             !strcmp(member, "at") || !strcmp(member, "cstr") ||
                                             !strcmp(member, "isUTF8"))) ||
                 (!strcmp(kind, "string") && (!strcmp(member, "count") || !strcmp(member, "bytes") ||
                                              !strcmp(member, "cstr"))) ||
                 (!strcmp(kind, "array") && (!strcmp(member, "count") || !strcmp(member, "capacity") ||
                                             !strcmp(member, "at"))) ||
                 (!strcmp(kind, "dict") && (!strcmp(member, "count") || !strcmp(member, "keys") ||
                                            !strcmp(member, "values"))) ||
                 (!strcmp(kind, "set") && (!strcmp(member, "count") || !strcmp(member, "elements"))) ||
                 (!strcmp(kind, "io") && (!strcmp(member, "bytes") || !strcmp(member, "string") ||
                                          !strcmp(member, "lines") || !strcmp(member, "eof") ||
                                          !strcmp(member, "position") || !strcmp(member, "count") ||
                                          !strcmp(member, "byte") || !strcmp(member, "fd") ||
                                          !strcmp(member, "status") || !strcmp(member, "signal") ||
                                          !strcmp(member, "error") ||
                                          !strcmp(member, "pid") || !strcmp(member, "path") ||
                                          !strcmp(member, "abspath") || !strcmp(member, "listdir") ||
                                          !strcmp(member, "walk") || !strcmp(member, "stat") ||
                                          !strcmp(member, "lstat") || !strcmp(member, "isdir") ||
                                          !strcmp(member, "isfile") || !strcmp(member, "islink") ||
                                          !strcmp(member, "exists") || !strcmp(member, "basename") ||
                                          !strcmp(member, "dirname") || !strcmp(member, "isatty"))))) {
        /* a Bytes (#54): its count and capacity, its bytes, its text as a
           cstr, a borrow, and whether it is UTF-8; a String (#55): its
           codepoints, its bytes, a read-only borrow, and its text; of a
           place, since a value an expression gives would be lost */
        if (!owner_place(e) && !is_io_std(e)) /* held (#187) */
            e = make_temp(e, strfmt("'.%s' of a%s %s that an expression gives: bind it to a variable first, which frees "
                                    "it when its block ends",
                                    member, kk == 'i' || kk == 'a' ? "n" : "",
                                    kk == 'b' ? "Bytes" : kk == 's' ? "String" : kk == 'd' ? "Dictionary" : kk == 't' ? "Set" : kk == 'i' ? "IO" : "Array"));
        Expr *x = new_expr(E_PROPERTY, name->pos);
        x->a = e;
        x->text = member;
        x->op = (char *)kind;
        x->is_bool = !strcmp(member, "isUTF8") || (kk == 'i' && !strcmp(member, "eof"));
        if (kk == 'i' && !strcmp(member, "bytes")) /* the whole file, straight (#82, #107) */
            x->type = base_type("Bytes", name->pos);
        else if (kk == 'i' && !strcmp(member, "string")) /* the whole file as text, or where its UTF-8 breaks (#406) */
            x->type = variant_type(name, "res", base_type("String", name->pos), base_type("i64", name->pos));
        else if (kk == 'i' && !strcmp(member, "eof")) /* (#84) */
            x->type = base_type("bool", name->pos);
        else if (kk == 'i' && (!strcmp(member, "position") || !strcmp(member, "count")))
            x->type = base_type("i64", name->pos);
        else if (kk == 'i' && (!strcmp(member, "fd") || !strcmp(member, "status") || !strcmp(member, "signal") ||
                               !strcmp(member, "pid") || !strcmp(member, "error")))
            x->type = base_type("i32", name->pos); /* (#86, #87, #89, #91, #109) */
        else if (kk == 'i' && !strcmp(member, "byte")) /* the next byte, or none at the end (#85) */
            x->type = optional_type(name, base_type("u8", name->pos));
        else if (kk == 'i' && !strcmp(member, "path")) /* its path, and the OS's work on it (#101) */
            x->type = cstr_type(name->pos);
        else if (kk == 'i' && !strcmp(member, "abspath")) /* a String, "" with no path (#104) */
            x->type = base_type("String", name->pos);
        else if (kk == 'i' && (!strcmp(member, "listdir") || !strcmp(member, "walk"))) /* an Array straight (#106) */
            x->type = array_type(name, base_type("String", name->pos));
        else if (kk == 'i' && (!strcmp(member, "stat") || !strcmp(member, "lstat")))
            x->type = stat_type(name); /* of the open file, which always answers: no Result (#104) */
        else if (kk == 'i' && (!strcmp(member, "isdir") || !strcmp(member, "isfile") || !strcmp(member, "islink") ||
                               !strcmp(member, "exists") || !strcmp(member, "isatty")))
            x->type = base_type("bool", name->pos), x->is_bool = true; /* isatty (#103) */
        else if (kk == 'i' && (!strcmp(member, "basename") || !strcmp(member, "dirname")))
            x->type = base_type("String", name->pos);
        if ((kk == 'd' && (!strcmp(member, "keys") || !strcmp(member, "values"))) ||
            (kk == 't' && !strcmp(member, "elements"))) {
            /* d.keys and d.values (#66): Arrays of copies, made by a function
               the codegen writes after the Dictionary's and the Array's C */
            Type *dt = value_type(e);
            bool keys = strcmp(member, "values") != 0;
            x->recv_type = dt;
            x->type = array_type(name, keys ? dt->key : dt->elem);
            bool seen = false;
            for (int i = 0; !seen && i < program->views.len; i++) {
                DictView *v = program->views.data[i];
                seen = v->keys == keys && !strcmp(v->dict->name, dt->name);
            }
            if (!seen) {
                DictView *v = xcalloc(1, sizeof *v);
                v->dict = dt;
                v->arr = x->type;
                v->keys = keys;
                v->decl = program->decls.len;
                list_push(&program->views, v);
            }
        }
        return x;
    }
    if (is_converter(&(Token){.kind = TK_KEYWORD, .text = member}) && is_io(value_type(e)))
        error_at(name->pos, "an IO reads a byte with '.byte', and text with '.lines', '.read(n)' or '.string': read a "
                            "number from the text, as %s(line) does (#88)",
                 member);
    if (is_converter(&(Token){.kind = TK_KEYWORD, .text = member})) {
        /* v.i64 is i64(v), so "42".i64 reads text (#36). A field of that
           name wins: a Kelvin struct's, a C struct's, and, as for .size,
           whenever kelvinc cannot see that v is no struct (o.via.i64) */
        if (converter_is_field(e, member))
            return NULL;
        Decl *record;
        if (expr_class(e, &record) == 's') {
            bare_tags = true;
            char *type = kelvin_type(value_type(e));
            bare_tags = false;
            error_at(name->pos, "'.%s' converts a number or reads text, and %s is a %s with no field '%s'", member,
                     type, record->kind == D_UNION ? "union" : "struct", member);
        }
        return convert(name, member, e, NULL);
    }
    if (!strcmp(member, "next") || !strcmp(member, "prev")) {
        /* p.next is p + 1 and p.prev is p - 1, on a pointer kelvinc can
           see (#26); on anything else `.next` is a field, as in n^.next */
        Type *t = value_type(e);
        if (is_cstr(t))
            error_at(name->pos, "a cstr is text, not a cursor (#52): walk it with 'for c in s', index it, or step a "
                                "'var p:u8^ := s'");
        if (t && t->kind == T_ARRAY)
            error_at(name->pos, "'.%s' is a property of pointers: for an array, write '&a[%s]'", member,
                     member[0] == 'n' ? "1" : "-1");
        if (t && t->kind == T_FUNC)
            error_at(name->pos, "'.%s' is a property of pointers to data, and %s is a function", member,
                     kelvin_type(t));
        if (!t || t->kind != T_PTR)
            return NULL;
        if (t->elem->kind == T_BASE && !strcmp(t->elem->name, "any"))
            error_at(name->pos, "an any^ has no '.%s': its element has no size", member);
        Expr *x = new_expr(E_PROPERTY, name->pos);
        x->a = e;
        x->text = member;
        return x;
    }
    if (!strcmp(member, "count")) {
        /* a.count is an array's number of elements (#49), sizeof(a) /
           sizeof a[0], also of a VLA; a field wins where kelvinc is unsure */
        Decl *record;
        char c = expr_class(e, &record);
        if ((c == 's' && record_has_field(record, member)) || c == 'c' || c == 'u')
            return NULL;
        Type *t = value_type(e);
        if (is_cstr(t)) { /* strlen, kept once measured (#52) */
            Expr *x = new_expr(E_PROPERTY, name->pos);
            x->a = e;
            x->text = member;
            x->op = "cstr";
            return x;
        }
        if (!t || t->kind != T_ARRAY) {
            if (t && t->kind == T_PTR)
                error_at(name->pos, "'.count' is a property of arrays, and this is %s, a pointer: an array passed to "
                                    "a function is one, so its count is passed beside it",
                         kelvin_type(t));
            error_at(name->pos, "'.count' is a property of arrays%s%s", t ? ", and this is " : "", t ? kelvin_type(t) : "");
        }
        Expr *x = new_expr(E_PROPERTY, name->pos);
        x->a = e;
        x->text = member;
        if (t->size && zero_size(t->elem)) /* its declared length (#499) */
            x->c = t->size;
        return x;
    }
    if (!strcmp(member, "type") || !strcmp(member, "typename")) {
        /* v.type is a type (#34), which an expression cannot hold: there
           .type is a field, if any; v.typename is the type's Kelvin text */
        Decl *record;
        char c = expr_class(e, &record);
        if (c == 's' && record_has_field(record, member))
            return NULL;
        if (!member[4]) {
            if (c == 'c' || c == 'u')
                return NULL;
            error_at(name->pos, "'.type' is a type, not a value: use it where a type goes, as in 'var w:v.type' or "
                                "'x as v.type'");
        }
        /* .typename is a property also of a C struct, or of what kelvinc
           cannot see: C++ reserves the word, so C headers rarely name a
           field so. A literal is C's: 42 is an int, as 42.size says. */
        Type *t = value_type(e);
        if (!t && seen_bool(e))
            t = base_type("bool", e->pos);
        if (!t && e->kind == E_IDENT) { /* an enum's word is of its enum, as a variable of it is (#622) */
            Decl *en = enum_of(e->text);
            if (en && en->name)
                t = base_type(strfmt("enum %s", en->name), e->pos);
        }
        Expr *x;
        if (t && !type_has_typeof(t)) { /* a count C computes is named as written, [i64](n) (#747), where it was C's ? */
            bare_tags = true;
            char *text = xstrdup(kelvin_type(t));
            bare_tags = false;
            for (char *own = text; (own = strstr(own, KV_OWN));) /* the program's own cf64 is cf64 (#600) */
                memmove(own, own + strlen(KV_OWN), strlen(own + strlen(KV_OWN)) + 1);
            Buf lit = {0}; /* a C string literal */
            buf_puts(&lit, "\"");
            for (const char *ch = text; *ch; ch++) {
                if (*ch == '"' || *ch == '\\' || (*ch == '?' && ch > text && ch[-1] == '?')) /* T??: no trigraph (#220) */
                    buf_puts(&lit, "\\");
                buf_putn(&lit, ch, 1);
            }
            buf_puts(&lit, "\"");
            x = new_expr(E_STRING, name->pos);
            list_push(&x->items, lit.buf);
        } else { /* C's _Generic names a built-in type */
            x = new_expr(E_PROPERTY, name->pos);
            x->a = e;
            x->text = member;
        }
        return x;
    }
    if (!strcmp(member, "isNull")) {
        /* p.isNull is p == nowhere, a bool, of a pointer or a function
           (#50); a field wins where kelvinc is unsure */
        Decl *record;
        char c = expr_class(e, &record);
        if ((c == 's' && record_has_field(record, member)) || c == 'c' || c == 'u')
            return NULL;
        Type *t = value_type(e);
        if (t && t->kind == T_ARRAY)
            error_at(name->pos, "'.isNull' of an array: an array is never null; '&a[0]' is a pointer");
        if (!pointer_expr(e))
            error_at(name->pos, "'.isNull' is a property of pointers and functions%s%s", t ? ", and this is " : "",
                     t ? kelvin_type(t) : "");
        Expr *x = new_expr(E_PROPERTY, name->pos);
        x->a = e;
        x->text = member;
        x->is_bool = true;
        return x;
    }
    if (!strcmp(member, "addr") || !strcmp(member, "hex")) {
        /* p.addr is a pointer's or a function's address as a uintptr_t,
           and p.hex its text, 0x and all the digits (#37) */
        Decl *record;
        char c = expr_class(e, &record);
        Type *t = value_type(e);
        if (t && t->kind == T_ARRAY)
            error_at(name->pos, "'.%s' of an array: an array is no pointer; write '(&a[0]).%s'", member, member);
        if (pointer_expr(e)) {
            Expr *x = new_expr(E_PROPERTY, name->pos);
            x->a = e;
            x->text = member;
            x->op = "pointer";
            return x;
        }
        if (!strcmp(member, "addr")) {
            /* as for .size, a field wins where kelvinc is unsure */
            if ((c == 's' && record_has_field(record, member)) || c == 'c' || c == 'u')
                return NULL;
            error_at(name->pos, "'.addr' is a property of pointers and functions");
        }
    }
    bool is_size = !strcmp(member, "size") || !strcmp(member, "align"); /* x.align, as x.size (#395) */
    bool is_cstr = !strcmp(member, "cstr");
    bool is_text = !strcmp(member, "dec") || !strcmp(member, "hex") || !strcmp(member, "oct") || !strcmp(member, "bin");
    if (!is_size && !is_text && !is_cstr)
        return NULL;
    Decl *record;
    char c = expr_class(e, &record);
    if (c == 's' && record_has_field(record, member))
        return NULL;
    if (c == 'c')
        return NULL;
    if (is_size && c == 'u' && !number_expr(e)) /* (n + 1).size is a number's, no field (#297) */
        return NULL;
    if (is_cstr) {
        /* the receiver's type, when kelvinc can see it, sizes the buffer */
        Type *t = value_type(e);
        if (t && t->kind == T_ARRAY)
            error_at(name->pos, "'.cstr' of an array: C arrays are not values; index it, or put it in a struct");
        if (t && t->kind == T_FUNC)
            error_at(name->pos, "'.cstr' of a function: a function has no text");
        Expr *x = new_expr(E_PROPERTY, name->pos);
        x->a = e;
        x->text = member;
        x->type = c == 's' ? t : NULL;
        x->op = c == 'u' ? "unknown" : NULL;
        return x;
    }
    if (is_text && (c == 'n' || c == 's'))
        error_at(name->pos, "'.%s' is a property of integers%s", member,
                 !strcmp(member, "hex") ? ", of f32/f64, and of pointers and functions"
                 : !strcmp(member, "dec") ? " and of f32/f64"
                                          : "");
    if (is_text && c == 'f' && (!strcmp(member, "oct") || !strcmp(member, "bin")))
        error_at(name->pos, "'.%s' is a property of integers; f32 and f64 have .dec and .hex", member);
    if (is_text && c != 's' && c != 'c') { /* C's long double has neither (#810) */
        Type *ld = seen_number_type(e);
        if (ld && ld->kind == T_BASE && !strcmp(ld->name, "clongdouble"))
            error_at(name->pos, "'.%s' is a property of integers and of f32/f64, and this is clongdouble, C's long double: "
                                "convert it, as in 'f64(x).%s'", member, member);
    }
    Expr *x = new_expr(E_PROPERTY, name->pos);
    x->a = e;
    x->text = member;
    if (is_size && is_function_designator(e)) {
        /* a function's name is a function value (#31): its size is a
           pointer's, sizeof(&f), not C's sizeof of a function */
        Expr *a = new_expr(E_PREFIX, e->pos);
        a->op = "&";
        a->a = e;
        x->a = a;
    }
    return x;
}

/* `=` assigns values and `:=` references (best effort: only where the
   target's type is known) */
static void check_assign_op(const char *op, Type *t, const char *what, Pos pos, Expr *init) {
    int k = ref_kind(t);
    if (!strcmp(op, "=") && k == 1)
        error_at(pos, "%s is a reference (%s): assign it with ':=', not '='", what, kelvin_type(t));
    if (!strcmp(op, ":=") && k == 0) {
        /* `buffer := malloc(n):i64` most likely meant :i64^ */
        if (init && init->kind == E_CAST && !init->op)
            error_at(pos, "%s would be a value (%s): use '=' for a value, or annotate a reference such as '%s^'",
                     what, kelvin_type(t), kelvin_type(t));
        error_at(pos, "%s is a value (%s): assign it with '=', not ':='", what, kelvin_type(t));
    }
}

static Expr *text_in_buffer(Expr *e);

/* A template's text is stored in its block (#39), so a variable of an
   outer block, or a global, would keep it after it is gone; the
   function's own parameters end with its body, so take it in its top
   block, not in a block inside it */
static void reject_template_escape(Expr *target, Expr *value, Pos pos) {
    /* a borrow of a local owner too (#54) */
    if (target->kind == E_IDENT && value->kind == E_PREFIX && !strcmp(value->op, "&") && value->a->kind == E_IDENT &&
        is_owner(value_type(value->a))) {
        int b = binding_index(value->a->text), i = binding_index(target->text);
        int here = scope_marks.len ? (int)(intptr_t)scope_marks.data[scope_marks.len - 1] : 0;
        int globals = scope_marks.len ? (int)(intptr_t)scope_marks.data[0] : scope_names.len;
        if (b >= globals && b >= here && i >= 0 && i < here)
            error_at(pos, "a borrow of '%s' outlives it: '%s' is freed when this block ends, and '%s' is of an "
                          "outer one",
                     value->a->text, value->a->text, target->text);
        return;
    }
    Expr *text = target->kind == E_IDENT ? text_in_buffer(value) : NULL;
    if (!text || text->kind != E_TEMPLATE)
        return;
    int i = binding_index(target->text);
    int here = scope_marks.len ? (int)(intptr_t)scope_marks.data[scope_marks.len - 1] : 0;
    if (i >= here || (i >= params_start && i < params_end && scope_marks.len == body_scopes))
        return;
    error_at(pos, "a template's text lives until this block ends, and '%s' outlives it: make the text in the "
                  "block of '%s', or copy it, as in '%s := strdup(...)'",
             target->text, target->text, target->text);
}

static const char *assign_ops[] = {"=", ":=", "+=", "-=", "*=", "/=", "%=", "<<=", ">>=", "&=", "~=", "|=", "**=", NULL};

/* Is e the same value, or the same place, when evaluated twice: no
   call or assignment in it? */
static bool repeatable(Expr *e) {
    if (!e)
        return true;
    switch (e->kind) {
    case E_LITERAL:
    case E_STRING:
    case E_IDENT:
    case E_SIZEOF_TYPE:
    case E_SIZEOF_EXPR:
        return true;
    case E_FIELD:
    case E_DEREF:
    case E_CAST:
    case E_PROPERTY:
        return repeatable(e->a);
    case E_PREFIX:
        return strcmp(e->op, "++") && strcmp(e->op, "--") && repeatable(e->a);
    case E_INDEX:
        return repeatable(e->a) && repeatable(e->b);
    case E_TERNARY:
        return repeatable(e->a) && repeatable(e->b) && repeatable(e->c);
    case E_BINARY:
        for (int i = 0; assign_ops[i]; i++)
            if (!strcmp(e->op, assign_ops[i]))
                return false;
        return repeatable(e->a) && repeatable(e->b);
    default:
        return false;
    }
}

/* Is the operand at token j, with its postfixes, assigned to, as in
   `*p = 1`, `*p.x += 2` or `*(p + 1) = 3`? */
static bool assigned_after(int j) {
    j = is_p(&toks[j], "(") ? skip_group(j) : j + 1;
    for (;;) {
        if (is_p(&toks[j], ".") && toks[j + 1].kind == TK_IDENT)
            j += 2;
        else if (is_p(&toks[j], "[") || is_p(&toks[j], "("))
            j = skip_group(j);
        else if (is_p(&toks[j], "^"))
            j++;
        else
            break;
    }
    for (int k = 0; assign_ops[k]; k++)
        if (is_p(&toks[j], assign_ops[k]))
            return true;
    return is_p(&toks[j], "++") || is_p(&toks[j], "--");
}

/* The let that assigning to e would change (#27): a let name, its fields,
   and the elements of a let array. Assigning through a pointer, p^ or
   p[i], changes what p points to, which a let pointer does not fix. */
static const char *let_target(Expr *e) {
    switch (e->kind) {
    case E_IDENT:
        return let_kind(e->text) ? e->text : NULL;
    case E_FIELD:
        return e->a ? let_target(e->a) : NULL;
    case E_INDEX: {
        Type *t = value_type(e->a);
        return t && (t->kind == T_ARRAY || is_bytes(t) || is_array_owner(t) || is_dict_owner(t))
                   ? let_target(e->a)
                   : NULL; /* a Bytes's byte too (#54), a Dictionary's value (#65) */
    }
    default:
        return NULL;
    }
}

/* what e is, where kelvinc sees that it is a value and no place an
   assignment sets (#534): a conversion, what a function, a method or an
   operator gives, a literal, a property worked out of its value. NULL of
   a place, and of what only C sees, a macro's call, which C decides */
static const char *no_place(Expr *e) {
    switch (e->kind) {
    case E_LITERAL:
        return "a literal";
    case E_STRING:
    case E_TEMPLATE:
        return "text";
    case E_CAST:
        return e->type ? strfmt("a conversion to %s", kelvin_type(e->type)) : "a conversion";
    case E_BINARY:
    case E_PREFIX:
    case E_POSTFIX:
        return e->op ? strfmt("what '%s' gives", e->op) : "what an operator gives";
    case E_TERNARY:
        return "what '?:' gives";
    case E_CALL:
        if (e->op && !strcmp(e->op, "subscript_get"))
            return NULL;
        if (e->op && !strcmp(e->op, "element_copy") && e->text && !strcmp(e->text, "+"))
            return "what '+' gives"; /* +z (#563) */
        return e->a && e->a->kind == E_IDENT && !e->a->target && !function_named(e->a->text) && !value_type(e->a)
                   ? NULL /* a call kelvinc has no function of: a C macro may be a place */
                   : "what a function gives";
    case E_METHOD:
    case E_PROPERTY:
        if (e->text && !isalpha((unsigned char)e->text[0]) && e->text[0] != '_') /* !!n, a built-in's operator */
            return strfmt("what '%s' gives", e->text);
        return e->text ? strfmt("'.%s'", e->text) : "what a method gives";
    case E_SIZEOF_TYPE:
    case E_SIZEOF_EXPR:
        return "a size";
    case E_FUNC:
        return "a function";
    case E_IDENT: /* f = 1 of a function's name; a variable that holds a function is a place */
        return function_named(e->text) ? strfmt("the function '%s'", e->text) : NULL;
    case E_FIELD: { /* mk().x: a member of a value is a value, of a struct kelvinc sees */
        Type *bt = e->a ? value_type(e->a) : NULL;
        return bt && bt->kind != T_PTR ? no_place(e->a) : NULL;
    }
    default:
        return NULL;
    }
}

/* Assignment is a statement (#26): `=`, `:=` and `+=` and friends appear
   only at the top of an expression statement or of a for clause, where a
   comma list such as `i += 1, j -= 1` runs left to right. Anywhere else,
   as in `a = b = c` or `if (x = f()) != nowhere`, it is an error. */
static bool assign_ok;

/* a change of e, p^ of a read-only borrow, a const T^, or a member or an
   element of it, is an error (#273): &x of a let is one, as is a
   parameter of a const T^; what it borrows does not change */
static void reject_const_change(Expr *e, Pos pos) {
    if (e && e->kind == E_IDENT && !value_type(e) && enum_of(e->text)) /* LIMIT.flip(0) (#469) */
        error_at(pos, "'%s' is an enum's constant and cannot change; copy it into a var, as in 'var k:i32 = %s'",
                 e->text, e->text);
    /* an element through a const T^, p[i], is what it points to, and an
       element of a [const T](N), where it stands or behind a pointer, is
       const (#733): each was C's error */
    for (Expr *x = e; x && (x->kind == E_FIELD || x->kind == E_INDEX); x = x->a) {
        Type *bt = x->kind == E_INDEX && x->a ? value_type(x->a) : NULL;
        if (!bt || !bt->elem || !bt->elem->is_const || is_cstr(bt))
            continue;
        if (bt->kind == T_PTR) {
            bare_tags = true;
            char *pt = kelvin_type(bt);
            bare_tags = false;
            error_at(pos, "this changes what a %s points to, a read-only borrow, as a let's is: borrow a var, or take "
                          "it without const",
                     pt);
        }
        if (bt->kind == T_ARRAY)
            error_at(pos, "this changes an element of a %s, whose elements are const: declare it without const to "
                          "change them",
                     kelvin_type(bt));
    }
    while (e && (e->kind == E_FIELD || e->kind == E_INDEX))
        e = e->a;
    if (!e || e->kind != E_DEREF)
        return;
    Type *p = value_type(e->a);
    if (!p || p->kind != T_PTR || !p->elem || !p->elem->is_const)
        return;
    bare_tags = true;
    char *pt = kelvin_type(p);
    bare_tags = false;
    error_at(pos, "this changes what a %s points to, a read-only borrow, as a let's is: borrow a var, or take it "
                  "without const",
             pt);
}

/* a let, a range's counter, each element of a sequence or a parameter
   cannot change: the target of an assignment or of p++ (#27, #51) */
static void reject_let_change(Expr *lhs, Token *t) {
    const char *let = let_target(lhs);
    if (let && let_kind(let) == LET_RANGE)
        error_at(t->pos, "'%s' counts the range and cannot change; copy it under another name, as in "
                         "'var k:%s = %s'", let, kelvin_type(lookup_type(let)), let);
    if (let && let_kind(let) == LET_EACH)
        error_at(t->pos, "'%s' is each element in turn and cannot change; copy it into a var under "
                         "another name",
                 let);
    if (let && let[0] == '$')
        error_at(t->pos, "'%s' is a parameter and cannot change; copy it into a var", let);
    if (let && !strcmp(let, "self") && parsing_fn && parsing_fn->subscript)
        error_at(t->pos, "a let subscript and a var subscript's getter read self and never change it: a var "
                         "subscript's setter, 'set(v) { ... }', does");
    if (let && !strcmp(let, "self") && parsing_fn && parsing_fn->attribute && !parsing_fn->setter)
        error_at(t->pos, "a let attribute and a var attribute's getter read self and never change it: a var "
                         "attribute's setter, 'set(v) { ... }', does");
    if (let && !strcmp(let, "self") && parsing_fn && parsing_fn->recv && !parsing_fn->setter)
        error_at(t->pos, "a method reads self and never changes it, as a let method: a var method, 'var %s.%s(...)', "
                         "changes the caller's var (#318)",
                 parsing_fn->recv_name, parsing_fn->name);
    if (let && (let_kind(let) == LET_PARAM || let_kind(let) == LET_LENT))
        error_at(t->pos, "'%s' is a let parameter and cannot change; write 'var %s' in the parameter list",
                 let, let);
    if (let)
        error_at(t->pos, "'%s' is a let and cannot change; declare it with var", let);
    /* a pointer that is itself const, p:i64^ const or q:cstr const, a variable's or a member's, does not change
       (#742): C said it of its T *const */
    Type *own = lhs->kind == E_IDENT || lhs->kind == E_FIELD ? target_type(lhs) : NULL;
    if (own && own->is_const && (own->kind == T_PTR || is_cstr(own))) {
        bare_tags = true;
        char *shown = kelvin_type(own);
        bare_tags = false;
        error_at(t->pos, "'%s%s' is %s %s, a pointer that does not change: declare it without const to point it elsewhere",
                 lhs->kind == E_FIELD ? "." : "", lhs->text, article(shown), shown);
    }
    reject_const_change(lhs, t->pos); /* p^ = v through a read-only borrow (#273) */
}

static Expr *assign_to(Expr *lhs, bool ok);

static Expr *parse_assigning(void);

static Expr *parse_assign(void) {
    int mark = expr_begin();
    return expr_end(parse_assigning(), mark);
}

static Expr *parse_assigning(void) {
    bool ok = assign_ok;
    assign_ok = false; /* nothing inside may assign */
    Expr *lhs = parse_conditional();
    bool assigning = false;
    for (int i = 0; assign_ops[i]; i++)
        assigning = assigning || is_p(peek(), assign_ops[i]);
    if (lhs->kind == E_TEMP && assigning) {
        /* d[$"a"] = v (#209): the place is held in the temporaries its key
           needed (#187), so the assignment goes inside them, to the place
           itself: d[k] = v sets the entry, as anywhere; and the innermost,
           which would copy the place out, no longer does */
        Expr *last = lhs;
        while (last->b->kind == E_TEMP)
            last = last->b;
        for (Expr *x = lhs; x->kind == E_TEMP; x = x->b)
            if (x->op && !strcmp(x->op, "copy"))
                x->op = NULL;
        last->b = assign_to(last->b, ok);
        return lhs;
    }
    return assign_to(lhs, ok);
}

/* an assignment, or the expression lhs alone, lhs read */
static Expr *assign_to(Expr *lhs, bool ok) {
    Token *t = peek();
    if ((is_p(t, "++") || is_p(t, "--")) && !newline_before()) {
        /* p++ and p-- step a var pointer kelvinc sees, as statements
           (#51); C decides for a type it cannot see. On the next line,
           ++p starts a statement (#35), an error */
        if (!ok)
            error_at(t->pos, "'%s' is a statement in Kelvin, not a value: step the pointer on a line of its own",
                     t->text);
        advance();
        reject_let_change(lhs, t);
        Type *tt = value_type(lhs);
        if (is_cstr(tt))
            error_at(t->pos, "a cstr is text, not a cursor (#52): walk it with 'for c in s', index it, or step a "
                             "'var p:u8^ := s'");
        if (tt && tt->kind == T_FUNC)
            error_at(t->pos, "'%s' is for pointers, and this is a function", t->text);
        if (tt && tt->kind == T_ARRAY)
            error_at(t->pos, "'%s' is for pointers, and an array does not move: index it, or take a pointer, "
                             "'var p := a'",
                     t->text);
        if (tt && tt->kind == T_PTR && tt->elem->kind == T_BASE && !strcmp(tt->elem->name, "any"))
            error_at(t->pos, "an any^ cannot step: its element has no size");
        Decl *r;
        if (tt && tt->kind != T_PTR && !(tt->kind == T_BASE && type_class(tt, &r) == 'u'))
            error_at(t->pos, "'%s' is for pointers, and this is %s: write 'x %s= 1'", t->text, kelvin_type(tt),
                     t->text[0] == '+' ? "+" : "-");
        Expr *e = new_expr(E_POSTFIX, t->pos);
        e->op = t->text;
        e->a = lhs;
        assign_ok = ok;
        return e;
    }
    if ((is_p(t, "?\?=") || is_p(t, "!!=")) && lhs->kind == E_INDEX && lhs->op && !strcmp(lhs->op, "dict")) {
        /* d[k] ?\?= v sets the entry only where k is absent, d[k] !!= v only
           where it is present (#243); v is made only where it is set, by
           the rules of d[k] = v */
        if (!ok)
            error_at(t->pos, "assignment is a statement in Kelvin, not a value: assign on a line of its own");
        if (let_target(lhs->a))
            error_at(t->pos, "'%s' is a let and cannot change; declare it with var", let_target(lhs->a));
        reject_const_change(lhs->a, t->pos); /* through a read-only borrow (#273) */
        advance();
        Expr *x = new_expr(E_METHOD, t->pos);
        x->a = lhs->a;
        x->text = is_p(t, "?\?=") ? "set_absent" : "set_present";
        x->op = "dict";
        x->type = lhs->type;
        list_push(&x->items, lhs->b);
        Expr *v = case_value(lhs->type->elem);
        assign_ok = ok;
        reject_owner_copy(v, lhs->type->elem, t->pos);
        reject_record_mismatch(v, lhs->type->elem, t->pos);
        check_entry_value(v, lhs->type, t->pos); /* (#246) */
        list_push(&x->items, v);
        return x;
    }
    if (is_p(t, "?\?=") || is_p(t, "!!=")) { /* d0 ?\?= d1, d0 !!= d1 (#237): in place */
        if (!ok)
            error_at(t->pos, "assignment is a statement in Kelvin, not a value: assign on a line of its own");
        advance();
        Expr *y = parse_assign();
        assign_ok = ok;
        return dict_fill(t, lhs, y, true, is_p(t, "?\?="));
    }
    for (int i = 0; assign_ops[i]; i++)
        if (is_p(t, assign_ops[i])) {
            if (!ok)
                error_at(t->pos, "assignment is a statement in Kelvin, not a value: assign on a line of its own");
            advance();
            if (lhs->kind == E_CALL && lhs->op && !strcmp(lhs->op, "subscript_get")) {
                /* v[i] = y and v[i] += y (#136): the setter of the subscript
                   the read chose, on the var that holds v */
                Decl *g = lhs->target;
                char *sname = strfmt("%s=", g->name);
                Decl *setter = NULL;
                List cands = function_named(sname) ? overloads_of(sname, NULL) : (List){0};
                for (int k = 0; k < cands.len && !setter; k++) {
                    Decl *d = cands.data[k];
                    bool same = d->params.len == g->params.len + 1;
                    for (int q = 1; same && q < g->params.len; q++)
                        same = !strcmp(kelvin_type(unqualified(((Var *)d->params.data[q])->type)),
                                       kelvin_type(unqualified(((Var *)g->params.data[q])->type)));
                    if (same)
                        setter = d;
                }
                if (!setter)
                    error_at(t->pos, "this subscript of %s is a let, read and never set: a var subscript has a setter, "
                                     "'var [](i:I):R { get { ... } set(v) { ... } }'",
                             g->recv_name);
                if (!strcmp(t->text, ":="))
                    error_at(t->pos, "':=' sets a reference: a subscript is set with '='");
                if (let_target(lhs->a))
                    error_at(t->pos, "'%s' is a let and cannot change; declare it with var", let_target(lhs->a));
                reject_const_change(lhs->a, t->pos); /* through a read-only borrow (#273) */
                if (lhs->a->kind != E_IDENT && lhs->a->kind != E_FIELD && lhs->a->kind != E_INDEX &&
                    lhs->a->kind != E_DEREF)
                    error_at(t->pos, "a subscript's setter changes the value it is called on, so that value is a variable");
                Expr *v = parse_assign();
                assign_ok = ok;
                if (strcmp(t->text, "=")) {
                    bool twice = repeatable(lhs->a);
                    for (int k = 0; twice && k < lhs->items.len; k++)
                        twice = repeatable(lhs->items.data[k]);
                    if (!twice)
                        error_at(t->pos, "'v[i] %s y' is 'v[i] = v[i] %.*s y', which reads v and i twice, so neither may "
                                         "hold a call",
                                 t->text, (int)strlen(t->text) - 1, t->text);
                    Expr *bin = new_expr(E_BINARY, t->pos);
                    bin->op = strfmt("%.*s", (int)strlen(t->text) - 1, t->text);
                    bin->a = lhs;
                    bin->b = v;
                    v = !strcmp(bin->op, "**") ? power_of(lhs, v, t->pos) /* v[i] **= y (#380) */
                        : overloadable_op(&(Token){.kind = TK_PUNCT, .text = (char *)bin->op})
                            ? resolve_operator(bin, bin->op, lhs, v)
                            : bin;
                }
                Type *pt = ((Var *)setter->params.data[setter->params.len - 1])->type;
                pick_overload(v, pt);
                v = optional_of(string_of_literal(v, pt), pt, v->pos);
                move_argument(v, pt, strfmt("the subscript of %s", g->recv_name));
                Expr *c = new_expr(E_CALL, t->pos);
                c->a = lhs->a;
                c->op = "subscript_set";
                c->target = setter;
                for (int k = 0; k < lhs->items.len; k++)
                    list_push(&c->items, lhs->items.data[k]);
                list_push(&c->items, v);
                return c;
            }
            if (bigint_bits_attr(lhs))
                error_at(t->pos, "a BigInt's '.bits' is a copy of its bits, an Array<bool>: a bit is set with "
                                 "'b.bits[n] = v', and all of them with 'b = BigInt(bools)'");
            if (bigint_bit_read(lhs)) {
                /* b.bits[n] = v, |=, &= and ~= of a bool (#531), as an
                   integer's: in the var that holds b, which grows where
                   n is past its top */
                bigbit_t *r = bigint_bit_read(lhs);
                if (!strcmp(t->text, ":="))
                    error_at(t->pos, "':=' sets a reference: a bit of a BigInt is set with '='");
                int op = !strcmp(t->text, "=") ? 0 : !strcmp(t->text, "|=") ? 1 : !strcmp(t->text, "&=") ? 2
                         : !strcmp(t->text, "~=") ? 3 : -1;
                if (op < 0)
                    error_at(t->pos, "a bit of a BigInt is set with '=', '|=', '&=' or '~=', and a bool, and has no "
                                     "'%s'",
                             t->text);
                if ((r->recv->kind != E_IDENT && r->recv->kind != E_FIELD && r->recv->kind != E_INDEX &&
                     r->recv->kind != E_DEREF) ||
                    (r->recv->kind == E_IDENT && !strncmp(r->recv->text, "_kv_tmp", 7)))
                    error_at(t->pos, "setting a bit of a BigInt changes it, so that BigInt is a variable");
                if (let_target(r->recv))
                    error_at(t->pos, "'%s' is a let and cannot change; declare it with var", let_target(r->recv));
                reject_const_change(r->recv, t->pos);
                Expr *v = parse_assign();
                assign_ok = ok;
                if (!(v->is_bool || seen_bool(v) || bool_shape(v)))
                    error_at(v->pos, "a bit of a BigInt is set with a bool, and this is %s: '!!n' makes one of an "
                                     "integer 0 or 1",
                             value_type(v) ? kelvin_type(value_type(v)) : literal_type(v) ? literal_type(v) : "none");
                Expr *c = bigint_bit_call("kv_bi_bit_put", r->recv, r->n, t->pos);
                Expr *how = new_expr(E_LITERAL, t->pos);
                how->text = strfmt("%d", op);
                list_push(&c->items, v);
                list_push(&c->items, how);
                resolve_call(c);
                return c;
            }
            if (lhs->kind == E_METHOD && lhs->op && !strcmp(lhs->op, "bit_int_bits"))
                error_at(t->pos, "an integer's '.bits' is a copy of its bits, an Array<bool>: a bit is set with "
                                 "'x.bits[n] = b', and all of them with 'x = %s(bools)'",
                         lhs->from->name);
            if (lhs->kind == E_METHOD && lhs->op && !strcmp(lhs->op, "bit_int_at")) {
                /* x.bits[n] = b, |=, &= and ~= of a bool (#530, #454's
                   x.bit(n)): in the var that holds x */
                if (!strcmp(t->text, ":="))
                    error_at(t->pos, "':=' sets a reference: a bit of an integer is set with '='");
                if (strcmp(t->text, "=") && strcmp(t->text, "|=") && strcmp(t->text, "&=") && strcmp(t->text, "~="))
                    error_at(t->pos, "a bit of an integer is set with '=', '|=', '&=' or '~=', and a bool, and has no "
                                     "'%s'",
                             t->text);
                if (let_target(lhs->a))
                    error_at(t->pos, "'%s' is a let and cannot change; declare it with var", let_target(lhs->a));
                reject_const_change(lhs->a, t->pos);
                if (lhs->a->kind != E_IDENT && lhs->a->kind != E_FIELD && lhs->a->kind != E_INDEX &&
                    lhs->a->kind != E_DEREF)
                    error_at(t->pos, "setting a bit of an integer changes it, so that integer is a variable");
                Expr *v = parse_assign();
                assign_ok = ok;
                if (!(v->is_bool || seen_bool(v) || bool_shape(v)))
                    error_at(v->pos, "a bit of an integer is set with a bool, and this is %s: '!!n' makes one of an "
                                     "integer 0 or 1",
                             value_type(v) ? kelvin_type(value_type(v)) : literal_type(v) ? literal_type(v) : "none");
                Expr *c = new_expr(E_METHOD, t->pos);
                c->a = lhs->a;
                c->text = t->text;
                c->op = "bit_int_set";
                c->from = lhs->from;
                list_push(&c->items, lhs->items.data[0]);
                list_push(&c->items, v);
                return c;
            }
            if (lhs->kind == E_METHOD && lhs->op && !strncmp(lhs->op, "num_", 4)) {
                /* x.sign = s, x.exponent = e, x.significand = s of a
                   floating-point number (#383): set in the var that holds
                   it, the sign its bit, -1 or 1 or the program ends (#597),
                   and the other two x anew, of its sign and the other
                   (#598); the others are read, never set */
                bool fl = lhs->from && lhs->from->name[0] == 'f';
                bool sign = !strcmp(lhs->op, "num_sign");
                if (!fl || !(sign || !strcmp(lhs->op, "num_exponent") || !strcmp(lhs->op, "num_significand")))
                    error_at(t->pos, "'.%s' of %s is read, never set: it is worked out of the value", lhs->text,
                             fl ? "a floating-point number" : "an integer");
                if (!strcmp(t->text, ":="))
                    error_at(t->pos, "':=' sets a reference: '.%s' is set with '='", lhs->text);
                if (let_target(lhs->a))
                    error_at(t->pos, "'%s' is a let and cannot change; declare it with var", let_target(lhs->a));
                reject_const_change(lhs->a, t->pos); /* through a read-only borrow (#273) */
                if (lhs->a->kind != E_IDENT && lhs->a->kind != E_FIELD && lhs->a->kind != E_INDEX &&
                    lhs->a->kind != E_DEREF)
                    error_at(t->pos, "'.%s' changes the number it is of, so that number is a variable", lhs->text);
                Expr *v = parse_assign();
                assign_ok = ok;
                if (strcmp(t->text, "=")) {
                    if (!repeatable(lhs->a))
                        error_at(t->pos, "'x.%s %s y' is 'x.%s = x.%s %.*s y', which reads x twice, so x may not hold "
                                         "a call",
                                 lhs->text, t->text, lhs->text, lhs->text, (int)strlen(t->text) - 1, t->text);
                    Expr *bin = new_expr(E_BINARY, t->pos);
                    bin->op = strfmt("%.*s", (int)strlen(t->text) - 1, t->text);
                    bin->a = lhs;
                    bin->b = v;
                    v = !strcmp(bin->op, "**") ? power_of(lhs, v, t->pos) : bin;
                }
                if (sign && (v->is_bool || seen_bool(v) || bool_shape(v) || power_class(v) != 'i'))
                    error_at(v->pos, "'.sign' of a floating-point number is set with -1 or 1, an integer: -1 for "
                                     "negative, 1 for positive (#597)");
                if (!sign && power_class(v) != 'i')
                    error_at(v->pos, "'.%s' is set with an integer, and this is %s", lhs->text,
                             power_class(v) == 'f' ? "a floating-point number" : power_operand_text(v));
                unsigned long long mag;
                bool neg;
                if (sign && int_literal_value(v, &mag, &neg) && mag != 1)
                    error_at(v->pos, "'.sign' of an %s is -1 or 1, and this is %s%s", lhs->from->name, neg ? "-" : "",
                             v->kind == E_PREFIX ? v->a->text : v->text);
                Expr *c = new_expr(E_METHOD, t->pos);
                c->a = lhs->a;
                c->text = lhs->text;
                c->op = "num_set";
                c->from = lhs->from;
                list_push(&c->items, v);
                return c;
            }
            if (lhs->kind == E_METHOD && lhs->attr) {
                /* v.x = y and v.x += y of a computed attribute (#132): its
                   setter, on the var that holds v */
                Type *vt = value_type(lhs->a);
                Decl *setter = NULL;
                for (int k = 0; k < functions.len && !setter; k++) {
                    Decl *d = functions.data[k];
                    if (d->setter && !strcmp(d->name, lhs->text) && vt && !strcmp(d->recv->name, unqualified(vt)->name))
                        setter = d;
                }
                if (!setter)
                    error_at(t->pos, "'%s' is a let attribute, computed and never set: a var attribute has a setter, "
                                     "'var T.%s:R { get { ... } set(v) { ... } }'",
                             lhs->text, lhs->text);
                if (!strcmp(t->text, ":="))
                    error_at(t->pos, "':=' sets a reference: an attribute is set with '='");
                if (let_target(lhs->a))
                    error_at(t->pos, "'%s' is a let and cannot change; declare it with var", let_target(lhs->a));
                reject_const_change(lhs->a, t->pos); /* through a read-only borrow (#273) */
                if (lhs->a->kind != E_IDENT && lhs->a->kind != E_FIELD && lhs->a->kind != E_INDEX &&
                    lhs->a->kind != E_DEREF)
                    error_at(t->pos, "the setter of '%s' changes the value it is called on, so that value is a variable",
                             lhs->text);
                Expr *v = parse_assign();
                assign_ok = ok;
                if (strcmp(t->text, "=")) {
                    if (!repeatable(lhs->a))
                        error_at(t->pos, "'x.%s %s y' is 'x.%s = x.%s %.*s y', which reads x twice, so x may not hold "
                                         "a call",
                                 lhs->text, t->text, lhs->text, lhs->text, (int)strlen(t->text) - 1, t->text);
                    Expr *bin = new_expr(E_BINARY, t->pos);
                    bin->op = strfmt("%.*s", (int)strlen(t->text) - 1, t->text);
                    bin->a = lhs;
                    bin->b = v;
                    v = !strcmp(bin->op, "**") ? power_of(lhs, v, t->pos) /* v[i] **= y (#380) */
                        : overloadable_op(&(Token){.kind = TK_PUNCT, .text = (char *)bin->op})
                            ? resolve_operator(bin, bin->op, lhs, v)
                            : bin;
                }
                Type *pt = ((Var *)setter->params.data[0])->type;
                pick_overload(v, pt);
                v = optional_of(string_of_literal(v, pt), pt, v->pos);
                move_argument(v, pt, strfmt("the setter of '%s'", lhs->text));
                Expr *c = new_expr(E_CALL, t->pos);
                c->a = lhs->a;
                c->op = "attr_set";
                c->text = lhs->text;
                c->target = setter;
                list_push(&c->items, v);
                return c;
            }
            const char *value = no_place(lhs);
            if (value) /* b.i64 = 1, f() = 2, 5 = 2 (#534): Kelvin's error, where it was C's */
                error_at(lhs->pos, "%s is a value, and no place to set: '%s' sets a variable, a member, an element "
                                   "or 'p^'",
                         value, t->text);
            reject_let_change(lhs, t);
            Type *whole = value_type(lhs);
            if (whole && whole->kind == T_ARRAY &&
                !(lhs->kind == E_FIELD && lhs->a && tagged_record(value_type(lhs->a)))) /* v.c = [a, b], a case's (#360) */
                error_at(t->pos, "an array is not assigned: assign its elements, a[i]"); /* (#648), C's error before */
            /* a cstr's bytes never change, and it does not step (#52) */
            if ((lhs->kind == E_INDEX || lhs->kind == E_DEREF) && is_cstr(value_type(lhs->a)))
                error_at(t->pos, "a cstr is immutable (#52): to change text, copy it into a byte array, "
                                 "'var t:[u8](n)' and strcpy, or write through a 'var p:u8^ := s'");
            if ((!strcmp(t->text, "+=") || !strcmp(t->text, "-=")) && is_cstr(value_type(lhs)))
                error_at(t->pos, "a cstr is text, not a cursor (#52): walk it with 'for c in s', index it, or step "
                                 "a 'var p:u8^ := s'");
            if ((!strcmp(t->text, "|=") || !strcmp(t->text, "&=") || !strcmp(t->text, "~=")) &&
                is_set_owner(value_type(lhs))) {
                /* s |= t, s &= t, s ~= t (#73): in place, of another Set in a variable */
                if (!owner_place(lhs))
                    error_at(t->pos, "'%s' on a Set that an expression gives: bind it to a variable first", t->text);
                if (let_target(lhs))
                    error_at(t->pos, "'%s' is a let and cannot change; declare it with var", let_target(lhs));
                reject_const_change(lhs, t->pos); /* through a read-only borrow (#273) */
                Expr *x = new_expr(E_METHOD, t->pos);
                x->a = lhs;
                x->op = "set";
                x->type = value_type(lhs);
                x->text = t->text[0] == '|' ? "insert_all" : t->text[0] == '&' ? "intersect_with" : "symdiff_with";
                Expr *given = parse_assign();
                assign_ok = ok;
                Type *gt = value_type(given);
                /* a borrow, &t, is no Set: a pointer type has no name to compare (#277) */
                if (!gt || gt->kind != T_BASE || strcmp(gt->name, x->type->name) || !owner_place(given))
                    error_at(t->pos, "'%s' takes another %s, in a variable", t->text, kelvin_type(x->type));
                Expr *pb = new_expr(E_PREFIX, t->pos);
                pb->op = "&";
                pb->a = given;
                list_push(&x->items, pb);
                return x;
            }
            if (strcmp(t->text, "=") && strcmp(t->text, ":=") && strcmp(t->text, "+=") && value_type(lhs)) {
                /* xs -= v, s *= 2: an Array, a Dictionary and a Set have += alone (#763), where it was C's error,
                   invalid operands to binary expression; a String and a Bytes too, t -= "a" (#766) */
                Type *lt = unqualified(value_type(lhs));
                bool arr = is_array_owner(lt), dict = is_dict_owner(lt), set = is_set_owner(lt);
                if (is_string(lt) || is_bytes(lt))
                    error_at(t->pos, "%s has no '%s'", is_string(lt) ? "a String" : "a Bytes", t->text);
                if (arr || dict || set)
                    error_at(t->pos, "%s has no '%s'%s", arr ? "an Array" : dict ? "a Dictionary" : "a Set", t->text,
                             strcmp(t->text, "-=") ? ""
                             : arr                 ? ": remove elements with xs.remove(i, n)"
                             : dict                ? ": remove an entry with d.remove(k)"
                                                   : ": remove an element with s.remove(x)");
            }
            if (!strcmp(t->text, "+=") && builtin_owner(value_type(lhs))) {
                /* b += x is b.append(x) (#54, #55) */
                if (is_dict_owner(value_type(lhs)))
                    error_at(t->pos, "a Dictionary has no '+=': add an entry with d[k] = v");
                if (is_set_owner(value_type(lhs))) { /* s += x inserts, s += &other its elements (#71) */
                    if (!owner_place(lhs))
                        error_at(t->pos, "'+=' on a Set that an expression gives: bind it to a variable first");
                    if (let_target(lhs))
                        error_at(t->pos, "'%s' is a let and cannot change; declare it with var", let_target(lhs));
                    reject_const_change(lhs, t->pos); /* through a read-only borrow (#273) */
                    Expr *x = new_expr(E_METHOD, t->pos);
                    x->a = lhs;
                    x->op = "set";
                    x->type = value_type(lhs);
                    Expr *given = parse_assign();
                    assign_ok = ok;
                    Type *gt = value_type(given);
                    if (gt && gt->kind == T_PTR && is_set_owner(gt->elem) && !strcmp(gt->elem->name, x->type->name)) {
                        x->text = "insert_all";
                        list_push(&x->items, given);
                        return x;
                    }
                    /* s += f() of a String: its text held while it is inserted, as s.insert(f()) holds it (#315) */
                    x->text = "insert";
                    List temps = {0}, *saved_temps = chain_temps;
                    chain_temps = &temps;
                    list_push(&x->items, dict_key(given, x->type));
                    chain_temps = saved_temps;
                    return wrap_temps(x, &temps);
                }
                if (!owner_place(lhs))
                    error_at(t->pos, "'+=' on an owner that an expression gives: bind it to a variable first");
                if (let_target(lhs))
                    error_at(t->pos, "'%s' is a let and cannot change; declare it with var", let_target(lhs));
                reject_const_change(lhs, t->pos); /* through a read-only borrow (#273) */
                Expr *x = new_expr(E_METHOD, t->pos);
                x->a = lhs;
                x->text = "append";
                x->op = (char *)builtin_owner(value_type(lhs));
                x->type = value_type(lhs);
                if (x->op[0] == 'a' && is_p(peek(), "{") && x->type && unqualified(x->type)->elem &&
                    unqualified(unqualified(x->type)->elem)->kind == T_FUNC) { /* xs += { $0 + 1 } (#764) */
                    fn_at = cur;
                    fn_type = unqualified(unqualified(x->type)->elem);
                }
                Expr *given = parse_assign();
                check_appended(given, x->op, "+=");
                if (x->op[0] == 'a') {
                    given = element_copy(given, x->type);
                    x->text = (char *)array_append_kind(given, x->type);
                    if (!strcmp(x->text, "append")) { /* one element (#256) */
                        /* text into a String, a T into a T? element (#70, #72) */
                        given = optional_of(string_of_literal(given, x->type->elem), x->type->elem, given->pos);
                        check_element_value(given, x->type, given->pos);
                    }
                }
                list_push(&x->items, given);
                assign_ok = ok;
                return x;
            }
            if (!strcmp(t->text, "=") && lhs->kind == E_INDEX && lhs->op && !strcmp(lhs->op, "dict")) {
                /* d[k] = v adds the entry, or replaces its value, freeing what it held (#65) */
                Expr *x = new_expr(E_METHOD, t->pos);
                x->a = lhs->a;
                x->text = "set";
                x->op = "dict";
                x->type = lhs->type;
                list_push(&x->items, lhs->b);
                if (is_p(peek(), "{") && lhs->type->elem && unqualified(lhs->type->elem)->kind == T_FUNC) {
                    fn_at = cur; /* d[k] = { $0 + 1 } of a Dictionary of functions (#764): of the entry's type */
                    fn_type = unqualified(lhs->type->elem);
                }
                Expr *v = case_value(lhs->type->elem);
                assign_ok = ok;
                reject_owner_copy(v, lhs->type->elem, t->pos);
                reject_record_mismatch(v, lhs->type->elem, t->pos);
                check_entry_value(v, lhs->type, t->pos); /* (#246) */
                list_push(&x->items, v);
                return x;
            }
            if (!strcmp(t->text, "=") && lhs->kind == E_FIELD && lhs->op && !strcmp(lhs->op, "case")) {
                /* v.n = x sets the case and its value (#61): an owner moves in */
                Expr *x = new_expr(E_METHOD, t->pos);
                x->a = lhs->a;
                x->text = lhs->text;
                x->op = "case_set";
                x->target = lhs->target;
                Expr *v = case_value(lhs->type);
                assign_ok = ok;
                reject_owner_copy(v, lhs->type, t->pos);
                reject_record_mismatch(v, lhs->type, t->pos);
                move_argument(v, lhs->type, strfmt("case '%s'", lhs->text));
                list_push(&x->items, v);
                return x;
            }
            if (!strcmp(t->text, "=") || !strcmp(t->text, ":="))
                check_assign_op(t->text, target_type(lhs),
                                lhs->kind == E_IDENT ? strfmt("'%s'", lhs->text) : "this target", t->pos, NULL);
            Expr *e = new_expr(E_BINARY, t->pos);
            e->op = t->text;
            e->a = lhs;
            /* a target of a function type, or one kelvinc cannot see,
               may take an anonymous function (#32) */
            Type *target = value_type(lhs); /* also through a cast or a call */
            Decl *r;
            if (is_p(peek(), "{") &&
                (!target || target->kind == T_FUNC || (target->kind == T_BASE && type_class(target, &r) == 'u'))) {
                fn_at = cur;
                fn_type = target && target->kind == T_FUNC ? target : NULL;
            }
            if (is_kw(peek(), "async") && is_task(target)) { /* t = async f(x) (#312) */
                task_at = cur;
                task_ctx = target;
            }
            e->b = parse_assign();
            assign_ok = ok;
            if (!strcmp(t->text, "<<=") || !strcmp(t->text, ">>=")) /* (#665) */
                reject_wide_shift(lhs, e->b, t->text, e->b->pos);
            if ((!strcmp(t->text, "/=") || !strcmp(t->text, "%=")) && divides_by_zero(lhs, e->b)) /* (#662) */
                error_at(e->b->pos, "'%s 0' divides an integer by zero, which has no value: C leaves it undefined",
                         t->text);
            pick_overload(e->b, target_type(lhs));
            if (!strcmp(t->text, ":="))
                e->b = drop_cstr(e->b, target_type(lhs));
            if (!strcmp(t->text, "="))
                e->b = optional_of(string_of_literal(e->b, target_type(lhs)), target_type(lhs), t->pos); /* (#70, #72) */
            if (!strcmp(t->text, "=")) { /* an owner takes a value and frees what it held (#54) */
                reject_owner_copy(e->b, target_type(lhs), t->pos);
                reject_record_mismatch(e->b, target_type(lhs), t->pos);
                if (target_type(lhs)) { /* in Kelvin's words, not C's (#255) */
                    Type *xt = lhs->kind == E_INDEX && lhs->a ? target_type(lhs->a) : NULL;
                    while (xt && xt->kind == T_TYPEOF)
                        xt = xt->elem;
                    xt = xt ? unqualified(xt) : NULL;
                    bare_tags = true;
                    char *lead = lhs->kind == E_IDENT   ? strfmt("'%s' is", lhs->text)
                                 : lhs->kind == E_FIELD ? strfmt("'.%s' is", lhs->text)
                                 : xt && is_array_owner(xt) ? strfmt("an element of %s is", kelvin_type(xt)) /* (#256) */
                                 : xt && (xt->kind == T_ARRAY || xt->kind == T_PTR) ? "an element is"
                                                                                    : "what is assigned to is";
                    bare_tags = false;
                    check_typed_value(e->b, target_type(lhs), lead, e->b->pos);
                }
                if (lhs->kind == E_IDENT && is_owner(value_type(lhs)))
                    set_moved(lhs->text, false);
                if (lhs->kind != E_IDENT && is_owner(value_type(lhs)) && !is_io(value_type(lhs)))
                    e->recv_type = unqualified(value_type(lhs)); /* p.name = v frees the old one (#134) */
            }
            if (!strcmp(t->text, ":=") && lhs->kind == E_IDENT && target_type(lhs) && target_type(lhs)->kind == T_PTR)
                check_typed_value(e->b, target_type(lhs), strfmt("'%s' is", lhs->text), e->b->pos); /* q := &x of a let (#273) */
            if (!strcmp(t->text, ":=") && target_type(lhs) && unqualified(target_type(lhs))->kind == T_FUNC)
                check_fn_value(e->b, unqualified(target_type(lhs)), NULL, e->b->pos); /* g := { (x:f64):i64 in 2 } of a g:(i64):i64 (#748) */
            reject_template_escape(lhs, e->b, t->pos);
            if (compound_text(e->op)) { /* x op= y that x's type defines, in place (#518) */
                Expr *c = resolve_compound(e, lhs);
                if (c)
                    return c;
            }
            if (!strcmp(e->op, "**=")) { /* x **= y is x = x ** y (#380) */
                if (!repeatable(lhs))
                    error_at(lhs->pos, "'x **= y' is 'x = x ** y', which evaluates x twice, so x may not hold a call");
                e->op = "=";
                e->b = power_of(lhs, e->b, t->pos);
            }
            /* z += w with an operator a struct defines is z = z + w (#42); z <<= n too (#502) */
            if ((strlen(e->op) == 2 && e->op[1] == '=' && strchr("+-*/%&|~", e->op[0])) || !strcmp(e->op, "<<=") ||
                !strcmp(e->op, ">>=")) {
                Expr *bin = new_expr(E_BINARY, t->pos);
                bin->op = strfmt("%.*s", (int)strlen(e->op) - 1, e->op);
                bin->a = lhs;
                bin->b = e->b;
                Expr *call = resolve_operator(bin, bin->op, lhs, e->b);
                if (call != bin) {
                    if (!repeatable(lhs))
                        error_at(lhs->pos, "with an operator a struct defines, 'x %s y' is 'x = x %s y', which evaluates "
                                           "x twice, so x may not hold a call",
                                 e->op, bin->op);
                    e->op = "=";
                    e->b = call;
                    if (lhs->kind == E_IDENT && is_owner(value_type(lhs)))
                        set_moved(lhs->text, false); /* z is given anew (#471) */
                }
            }
            return e;
        }
    assign_ok = ok;
    return lhs;
}

/* an expression statement or a for clause, which may assign */
static Expr *parse_assignments(void) {
    assign_ok = true;
    Expr *e = parse_expr();
    assign_ok = false;
    return e;
}

static Expr *parse_expr(void) {
    Expr *e = parse_assign();
    while (is_p(peek(), ",")) {
        Token *t = advance();
        Expr *c = new_expr(E_BINARY, t->pos);
        c->op = ",";
        c->a = e;
        c->b = parse_assign();
        e = c;
    }
    return e;
}

/* initializer := assign | '{' [designator '='] initializer, ... '}'
   A designator is stored as a member/index chain with a NULL root. */
/* An initializer, for a value of type t when kelvinc sees it (NULL
   otherwise). A list's items take the types of an array's elements or of
   a Kelvin struct's members, so that `{ $0 < $1 }` for a member of a
   function type is an anonymous function of that type (#32). */
static Expr *parse_initializer_for(Type *t) {
    Token *open = peek();
    if (is_kw(open, "async") && is_task(t)) { /* let t:Task<T> = async f(x) (#312) */
        task_at = cur;
        task_ctx = t;
    }
    if (is_p(open, "{") && t && t->kind == T_FUNC) {
        fn_at = cur; /* a member or variable of a function type (#32) */
        fn_type = t;
        return parse_assign();
    }
    if (signature_ahead(cur) || names_ahead(cur))
        return parse_assign(); /* { (a:i32):i32 in ... } (#32); { a in ... }, which takes t's types (#236) */
    bool bracket = is_p(open, "[") && !zero_array_ahead(cur);
    if (is_p(open, "$") && is_p(peek2(), "[") && t && is_array_owner(t)) {
        /* $[...] of the declared Array type (#62) */
        Token *d = advance();
        return array_of_list(d, t, true);
    }
    if (t && (is_dict_owner(t) || is_set_owner(t)) && (is_p(open, "{") || (is_p(open, "$") && is_p(peek2(), "{")))) {
        /* {k: v, ...} or ${k: v, ...} of the declared Dictionary type (#65, #69); {a, b} of a Set (#71) */
        Token *d = is_p(open, "$") ? advance() : open;
        return is_set_owner(t) ? set_of_list(d, t, NULL, NULL) : dict_of_list(d, t, NULL, NULL, is_p(open, "$"));
    }
    if (!bracket && !is_p(open, "{"))
        return parse_assign();
    if (!bracket && optional_record(t) && is_p(peek2(), "}")) {
        /* {} of a T? is none, as a T? declared with no value is (#725):
           it was some of the T's zero */
        Decl *r = optional_record(t);
        advance();
        advance();
        Expr *e = new_expr(E_CALL, open->pos);
        e->a = new_expr(E_IDENT, open->pos);
        e->a->text = r->spelling;
        e->op = "case_make";
        e->target = r;
        e->type = base_type(tag_type_name(r), open->pos);
        e->text = "none";
        return e;
    }
    if (!bracket && variant_record(t) && !is_p(peek2(), ".")) {
        /* {...} of a T? or a Result is the value's initializer, wrapped (#72, #75) */
        Type *inner = ((Var *)variant_record(t)->members.data[value_case(variant_record(t))])->type;
        Expr *c = new_expr(E_COMPOUND, open->pos);
        c->type = inner;
        c->a = parse_initializer_for(inner);
        count_items(inner, c->a);
        return optional_of(c, t, open->pos);
    }
    if (!bracket && tagged_record(t)) /* {.n = 1.5} of an enum with values (#61) */
        return parse_case_initializer(t, tagged_record(t));
    /* an array is initialized with [...], a struct or union with {...}
       (#48); where only C sees the type, either is C's { } */
    Decl *record = NULL;
    char c = t && t->kind == T_BASE ? type_class(t, &record) : 0;
    if (bracket && t && t->kind == T_TYPEOF && computed_decl) {
        /* a list where a v.type of an array of a count C computes is declared, alone or as a row (#779): kc's
           sentence at the declaration's value, where this said the type is v.type: write a value */
        Type *ot = t->elem ? t->elem : value_type(t->of);
        if (ot && ot->kind == T_ARRAY)
            error_at(computed_decl_pos, "an array of a count computed at run time takes no elements in C: give them "
                                        "one by one, a[i] = ...");
    }
    if (bracket && t && t->kind != T_ARRAY && (t->kind != T_BASE || c != 'u'))
        error_at(open->pos, "'[...]' initializes an array, and this is %s: %s", kelvin_type(t),
                 c == 's' || c == 'c' ? "a struct or union is initialized with '{...}'" : "write a value");
    if (!bracket && t && t->kind == T_ARRAY)
        error_at(open->pos, "an array is initialized with '[...]', not '{...}' (#48)");
    if (c != 's')
        record = NULL;
    advance();
    bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
    brace_ends_condition = brace_in_for = false; /* a `{` inside is never a body */
    init_depth++;
    Expr *e = new_expr(E_INIT, open->pos);
    int next = 0;      /* the member of the next item without a designator */
    bool lost = false; /* C's current object is inside a member, which kelvinc does not follow */
    Token *past = NULL; /* the first value past the last member or element (#647) */
    int past_limit = 0;
    bool designated = false;
    List moving_in = {0}; /* the local owners its members take, and their types (#503) */
    while (!is_p(peek(), bracket ? "]" : "}")) {
        Expr *d = NULL;
        Type *dt = t; /* the type that the designators reach */
        int links = 0;
        /* an item that starts with `[` is a nested array unless `=`
           follows the group: a designator, [2] = 5 (#48) */
        while ((is_p(peek(), ".") && (!parsing_fn || designator_ahead(cur))) ||
               (is_p(peek(), "[") && is_p(&toks[skip_group(cur)], "="))) {
            links++;
            Token *tok = advance();
            Expr *x = new_expr(is_p(tok, ".") ? E_FIELD : E_INDEX, tok->pos);
            x->a = d;
            if (x->kind == E_FIELD) {
                /* cstr and the converters' names are keywords, but may be a
                   C struct's fields (#36) */
                x->text = is_kw(peek(), "cstr") || is_converter(peek()) ? advance()->text : expect_ident("a member name");
                Decl *r = NULL;
                Type *member = NULL;
                if (dt && dt->kind == T_BASE && type_class(dt, &r) == 's') {
                    for (int i = 0; i < r->members.len; i++) {
                        Var *m = r->members.data[i];
                        if (!strcmp(m->name, x->text)) {
                            member = m->type;
                            if (!d && r == record)
                                next = i;
                        }
                    }
                }
                dt = member;
            } else {
                x->b = parse_conditional();
                expect_p("]");
                dt = dt && dt->kind == T_ARRAY ? dt->elem : NULL;
            }
            d = x;
        }
        if (links == 1)
            lost = false; /* a designator of a member of t starts over */
        Type *item = d                                ? dt
                     : lost                           ? NULL
                     : t && t->kind == T_ARRAY        ? t->elem
                     : record && next < record->members.len ? ((Var *)record->members.data[next])->type
                                                      : NULL;
        if (d)
            expect_p("=");
        if (!d && !lost && !past) { /* a value past the last member or element, which C only warns of (#647) */
            int limit = record ? (record->kind == D_UNION ? 1 : record->members.len) : -1;
            unsigned long long n;
            bool neg;
            if (bracket && t && t->kind == T_ARRAY && t->size && int_literal_value(t->size, &n, &neg) && !neg)
                limit = (int)n;
            if (limit >= 0 && (record ? next : e->items.len) >= limit) {
                past = peek();
                past_limit = limit;
            }
        }
        bool braced = is_p(peek(), "{") || is_p(peek(), "[");
        Expr *value = string_of_literal(drop_cstr(parse_initializer_for(item), item), item); /* a cstr into a u8^ member (#52) */
        if (item) /* {0.1, 2} of a struct whose member is an f128, [0.1] of an array of them (#813) */
            literal_to_f128(value, item);
        if (item && item->kind == T_ARRAY && value->kind == E_COMPOUND && value->type && value->type->kind == T_ARRAY) {
            if (record) {
                const char *mn = d ? d->text : ((Var *)record->members.data[next])->name;
                array_shape(value, item, strfmt("'%s' of %s is", mn, record_spelling(record)), value->pos);
            } else if (t && t->kind == T_ARRAY) {
                bare_tags = true;
                char *el = strfmt("an element of %s is", kelvin_type(own_unqualified(t)));
                bare_tags = false;
                array_shape(value, item, el, value->pos);
            }
            /* a member or a row that is an array given [T](n), zeros, or ([T])[a, b], a compound literal (#773): its
               list, as a declaration takes it, where C refused the array for a value */
            if (value->a) {
                value = value->a;
            } else {
                Expr *zl = new_expr(E_INIT, value->pos);
                Expr *z = new_expr(E_LITERAL, value->pos);
                z->text = "0";
                list_push(&zl->designators, NULL);
                list_push(&zl->items, z);
                value = zl;
            }
        }
        if (record && item && (!braced || unqualified(item)->kind == T_FUNC) && !lost &&
            links <= 1) { /* a member's value of its kind, as a parameter's (#741); a function's begins with a brace (#748) */
            const char *mname = d ? d->text : ((Var *)record->members.data[next])->name;
            member_value(value, item, strfmt("'%s' of %s is", mname, record_spelling(record)), value->pos);
            pick_overload(value, unqualified(item)); /* a function's name where a member of a function type goes (#748) */
        }
        if (!record && bracket && t && t->kind == T_ARRAY && item && !lost && links <= 1 && !is_optional_type(item) &&
            !variant_record(item) && (!braced || unqualified(item)->kind == T_FUNC)) {
            /* an element of its kind (#752), as a member's (#741): C converted text and a pointer with a warning,
               and went on inside a struct with a number */
            bare_tags = true;
            char *lead = strfmt("an element of %s is", kelvin_type(own_unqualified(t)));
            bare_tags = false;
            if (item->kind == T_ARRAY)
                member_value(value, item, lead, value->pos);
            else
                check_typed_value(value, item, lead, value->pos);
            pick_overload(value, unqualified(item));
        }
        value = optional_of(value, item, value->pos); /* a T into a T? member (#72) */
        if (value->kind == E_IDENT && record && is_owner(item) && is_owner(value_type(value))) {
            list_push(&moving_in, value); /* moves in when the literal ends, as a call's arguments do (#503) */
            list_push(&moving_in, item);
        } else {
            reject_owner_copy(value, item, value->pos);
        }
        /* After `.a.f = ...`, or a struct or array member given a value
           that does not fill it, C goes on inside that member (brace
           elision), which kelvinc does not follow. A string fills an
           array of u8 or i8, and a value of the struct's own type fills
           a struct; a C typedef member is taken as a scalar. */
        Decl *r;
        char c = item && item->kind == T_BASE ? type_class(item, &r) : 0;
        Type *vt = braced ? NULL : value_type(value);
        bool fills = braced || (item && item->kind == T_ARRAY && value->kind == E_STRING) ||
                     (vt && vt->kind == T_BASE && item && item->kind == T_BASE && !strcmp(vt->name, item->name));
        if (links > 1 || (!fills && item && (item->kind == T_ARRAY || c == 's' || c == 'c')))
            lost = true;
        list_push(&e->designators, d);
        list_push(&e->items, value);
        designated = designated || d;
        next++;
        if (!accept_p(","))
            break;
    }
    init_depth--;
    brace_ends_condition = saved_brace;
    brace_in_for = saved_for;
    expect_p(bracket ? "]" : "}");
    e->bracket = bracket;
    if (past) { /* (#647) */
        bare_tags = true;
        const char *what = kelvin_type(bracket ? t : unqualified(t)); /* an array as written, [i64](3) */
        bare_tags = false;
        if (bracket)
            error_at(past->pos, designated ? "%s holds %d elements, and this value is past its last"
                                           : "%s holds %d elements, and this gives %d",
                     what, past_limit, e->items.len);
        else if (record->kind == D_UNION)
            error_at(past->pos, "%s holds one of its members at a time, and this gives a second value: write one, "
                                "as in '{.%s = v}'",
                     what, ((Var *)record->members.data[record->members.len - 1])->name);
        else
            error_at(past->pos, designated ? "%s has %d member%s, and this value is past its last"
                                           : "%s has %d member%s, and this gives %d",
                     what, past_limit, past_limit == 1 ? "" : "s", e->items.len);
    }
    if (moving_in.len) { /* a local owner moves into a struct's literal, as into a call (#503) */
        bare_tags = true;
        char *lit = strfmt("a literal of %s", kelvin_type(unqualified(t)));
        bare_tags = false;
        for (int i = 0; i + 1 < moving_in.len; i += 2)
            move_argument(moving_in.data[i], moving_in.data[i + 1], lit);
    }
    return e;
}

static Expr *parse_initializer(void) { return parse_initializer_for(NULL); }

/* ---------- declarations shared by statements and top level ---------- */

/* The Kelvin type of a number literal: an integer literal is i64 and a
   floating literal is f64 (optionally negated). NULL otherwise. */
static const char *literal_type(Expr *e) {
    if (e->kind == E_PREFIX && (!strcmp(e->op, "-") || !strcmp(e->op, "+")))
        return literal_type(e->a);
    if (e->kind != E_LITERAL || e->text[0] == '\'' || !strcmp(e->text, "true") || !strcmp(e->text, "false") ||
        !strcmp(e->text, "nowhere"))
        return NULL;
    const char *t = e->text;
    if (!strcmp(t, "nan") || !strcmp(t, "inf")) /* (#261) */
        return "f64";
    bool hex = t[0] == '0' && (t[1] == 'x' || t[1] == 'X');
    bool floating = hex ? strpbrk(t, "pP") != NULL : strpbrk(t, ".eE") != NULL;
    return floating ? "f64" : "i64";
}

static Type *base_type(const char *name, Pos pos) {
    Type *t = xcalloc(1, sizeof *t);
    t->kind = T_BASE;
    t->pos = pos;
    t->name = (char *)name;
    return t;
}

/* ---------- Array<T> (#57): a growable array of T, an owner ---------- */

/* the <T> of Array<T>: a value type that owns nothing, for now */
static Type *parse_array_elem(void) {
    if (!accept_p("<"))
        error_at(peek()->pos, "an Array names its element type: Array<T>");
    Type *elem = parse_type_in(TYPE_DECL);
    if (is_p(peek(), ">>")) /* Array<Array<T>>: >> closes two */
        toks[cur].text = ">";
    else if (!accept_p(">"))
        error_at(peek()->pos, "expected '>' after the element type of Array<T>");
    check_array_elem(elem);
    return elem;
}

/* Array([a, b, c]) (#58): the elements written, each as a fixed array's
   initializer item; a [...] among them is an Array in turn, so that
   Array([[0], [1, 2]]) is an Array<Array<i64>>. at is the Array's type
   when written, else it is inferred from the elements as a variable's
   type is (#47, #48). The C is a compound literal of the elements and
   their count, through A_from, which takes their bytes: an owner
   written there is moved in. */
/* Does the [...] at i hold a `:` at its top level that is no ?:'s, so that
   it is a Dictionary's entries (#65)? */
static bool list_is_dict(int i) {
    int end = skip_group(i), depth = 0, q = 0;
    for (int k = i + 1; k < end - 1; k++) {
        if (is_p(&toks[k], "(") || is_p(&toks[k], "[") || is_p(&toks[k], "{"))
            depth++;
        else if (is_p(&toks[k], ")") || is_p(&toks[k], "]") || is_p(&toks[k], "}"))
            depth--;
        else if (depth == 0 && is_p(&toks[k], "?"))
            q++;
        else if (depth == 0 && is_p(&toks[k], ":") && q > 0)
            q--;
        else if (depth == 0 && is_p(&toks[k], ":"))
            return true;
    }
    return false;
}

/* a text literal among the elements of a $[...] or a ${...} whose type
   kelvinc infers (#616): a String of it, as $"..." and $`...` are; the
   outer $ reaches every literal inside, at any depth */
static Expr *dollar_text(Expr *x) {
    if (x->kind == E_STRING) {
        Expr *e = new_expr(E_CALL, x->pos);
        e->a = new_expr(E_IDENT, x->pos);
        e->a->text = "String";
        e->op = "string";
        e->dollar = true;
        list_push(&e->items, x);
        return e;
    }
    if (x->kind == E_TEMPLATE && !(x->op && !strcmp(x->op, "string"))) {
        x->op = "string";
        for (int i = 1; i < x->items.len; i += 2)
            x->items.data[i] = string_piece(x->items.data[i]);
    }
    return x;
}

static Expr *array_of_list(Token *t, Type *at, bool dollar) {
    bool inferred = false;
    if ((at && is_dict_owner(at)) || list_is_dict(cur)) /* [k: v] was a Dictionary's until #69 */
        error_at(peek()->pos, "a Dictionary's entries are written in braces: ${k: v, ...}, and ${:} for none");
    Token *open = expect_p("[");
    Type *elem = at ? at->elem : NULL;
    Expr *list = new_expr(E_INIT, open->pos);
    list->bracket = true;
    init_depth++;
    while (!is_p(peek(), "]")) {
        if ((is_p(peek(), ".") && (!parsing_fn || designator_ahead(cur))) ||
            (is_p(peek(), "[") && is_p(&toks[skip_group(cur)], "=")))
            error_at(peek()->pos, "the elements of an Array are written in order, without designators");
        Expr *x;
        if (is_p(peek(), "[")) {
            if (at && !is_array_owner(elem))
                error_at(peek()->pos, "'[...]' here makes an Array, and an element of %s is %s", kelvin_type(at),
                         kelvin_type(elem));
            x = array_of_list(t, at ? elem : NULL, dollar);
        } else if (dollar && !at && is_p(peek(), "{") && brace_has_colon(cur)) {
            x = dict_of_list(t, NULL, NULL, NULL, true); /* {k: v} within $[...] is a Dictionary (#616) */
        } else {
            x = string_of_literal(drop_cstr(parse_initializer_for(elem), elem), elem); /* a cstr into a u8^ element (#52) */
            if (dollar && !at)
                x = dollar_text(x); /* $["a"] is of Strings, where no type is written (#616) */
            x = optional_of(x, elem, x->pos); /* a T into a T? element (#72) */
            reject_owner_copy(x, elem, x->pos);
            if (at)
                check_element_value(x, at, x->pos); /* (#256) */
        }
        list_push(&list->designators, NULL);
        list_push(&list->items, x);
        if (!accept_p(","))
            break;
    }
    init_depth--;
    expect_p("]");
    if (!at) {
        if (!list->items.len)
            error_at(open->pos, "Array([]) has no element type: write Array<T>()");
        Type *lt = list_type(list, open->pos);
        if (!lt)
            error_at(open->pos, "the elements have no one type kelvinc sees here: write Array<T>([...])");
        check_array_elem(lt->elem);
        at = array_type(t, lt->elem);
        elem = lt->elem;
        for (int i = 0; i < list->items.len; i++)
            reject_owner_copy(list->items.data[i], elem, ((Expr *)list->items.data[i])->pos);
        inferred = dollar;
    }
    Expr *e = new_expr(E_CALL, t->pos);
    e->a = new_expr(E_IDENT, t->pos);
    e->a->text = "Array";
    e->op = "array";
    e->type = at;
    e->dollar = inferred; /* its type the elements', which a written one may yet take (#616) */
    if (!list->items.len)
        return e; /* Array<T>([]) is empty */
    Type *fixed = xcalloc(1, sizeof *fixed);
    fixed->kind = T_ARRAY;
    fixed->pos = open->pos;
    fixed->elem = elem;
    fixed->size = new_expr(E_LITERAL, open->pos);
    fixed->size->text = strfmt("%d", list->items.len);
    Expr *c = new_expr(E_COMPOUND, open->pos);
    c->type = fixed;
    c->a = list;
    list_push(&e->items, c);
    e->text = "list";
    return e;
}

/* where a type that a value gave is checked, the value's place: an error of it is said there, not where the
   value's variable was declared, which the type remembers (#780) */
static const Pos *value_type_at;

/* what may be an element of an Array (#57) */
static void check_array_elem(Type *elem) {
    if (elem->kind == T_ARRAY || (elem->kind == T_BASE && !strcmp(elem->name, "any")))
        error_at(value_type_at ? *value_type_at : elem->pos, "an Array of %s is not here yet: an element is a value C returns",
                 kelvin_type(elem));
}

/* the inside of $[...] that spells t: [T] for an Array<T>, else T */
static char *dollar_spelling(Type *t) {
    if (is_set_owner(t))
        return strfmt("{%s}", kelvin_type(t->elem));
    if (is_dict_owner(t))
        return strfmt("{%s: %s}", kelvin_type(t->key), dollar_spelling(t->elem));
    return is_array_owner(t) ? strfmt("[%s]", dollar_spelling(t->elem)) : kelvin_type(t);
}

/* ${K: V} (#70): Dictionary<K, V>; a [...] value is an Array, a ${...} a
   Dictionary, a {...} a struct with no tag, as everywhere a type goes */
static Type *parse_dollar_dict(Token *at) {
    expect_p("{");
    Type *key = parse_type_in(TYPE_DECL);
    if (accept_p("}")) /* ${T} is Set<T> (#71) */
        return set_type(at, key);
    if (!accept_p(":"))
        error_at(peek()->pos, "expected ':' between the key and value types of ${K: V}, or '}' after the element "
                              "type of a Set, ${T}");
    Type *val = parse_type_in(TYPE_DECL);
    if (is_p(peek(), "("))
        error_at(peek()->pos, "an Array grows, and has no count in its type: write ${%s: %s}, and give the elements "
                              "or a count where it is made",
                 kelvin_type(key), dollar_spelling(val));
    expect_p("}");
    return dict_type(at, key, val);
}

/* $[T] (#64): Array<T>; a [...] inside is an Array in turn, as it is in
   $[[1, 0], [0, 1]], so $[[i64]] is Array<Array<i64>> */
static Type *parse_dollar_array(Token *at) {
    expect_p("[");
    Type *elem = is_p(peek(), "[") ? parse_dollar_array(peek()) : parse_type_in(TYPE_DECL);
    if (is_p(peek(), ":")) /* $[K: V] was a Dictionary's type until #70 */
        error_at(peek()->pos, "a Dictionary's type is written in braces: ${%s: V}, as its entries are", kelvin_type(elem));
    if (is_p(peek(), "("))
        error_at(peek()->pos, "an Array grows, and has no count in its type: write $[%s], and give the elements "
                              "or a count where it is made",
                 dollar_spelling(elem));
    expect_p("]");
    check_array_elem(elem);
    return array_type(at, elem);
}

/* Array<T> as a type: a T_BASE named by its element, with its C name,
   recorded once per program in the order of first use, with the
   top-level declaration that first uses it, where its C is emitted */
static Type *array_type(Token *at, Type *elem) {
    Type *t = xcalloc(1, sizeof *t);
    t->kind = T_BASE;
    t->pos = at->pos;
    t->elem = elem;
    t->name = strfmt("Array<%s>", kelvin_type(elem));
    t->cname = strfmt("_kv_array_%s", mangled_type(elem));
    for (int i = 0; i < program->arrays.len; i++)
        if (!strcmp(((Type *)program->arrays.data[i])->name, t->name))
            return t;
    list_push(&program->arrays, t);
    list_push(&program->array_decls, (void *)(intptr_t)program->decls.len);
    return t;
}

static bool is_array_owner(Type *t) {
    if (t && t->kind == T_TYPEOF)
        t = t->elem;
    return t && t->kind == T_BASE && t->cname && !strncmp(t->name, "Array<", 6);
}

/* ---------- Dictionary<K, V> (#65) ---------- */

static bool is_dict_owner(Type *t) {
    if (t && t->kind == T_TYPEOF)
        t = t->elem;
    return t && t->kind == T_BASE && t->cname && !strncmp(t->name, "Dictionary<", 11);
}

/* a key is an integer (hashed as a number) or a String (the text, kept
   as a copy, read with a cstr or a String) */
static void check_dict_key(Type *key) {
    static const char *ints[] = {"i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", NULL};
    if (is_cstr(key))
        error_at(value_type_at ? *value_type_at : key->pos, "a key of a Dictionary is a String, not a cstr: the Dictionary keeps a copy of the text, "
                           "and is read with a cstr or a String");
    if (is_string(key))
        return;
    for (int i = 0; key->kind == T_BASE && ints[i]; i++)
        if (!strcmp(key->name, ints[i]))
            return;
    error_at(value_type_at ? *value_type_at : key->pos, "a key of a Dictionary is an integer or a String, not %s",
             kelvin_type(key));
}

/* Dictionary<K, V> as a type: a T_BASE named by both, with its C name,
   recorded with the Arrays, in order of first use, for its C (#57) */
static Type *dict_type(Token *at, Type *key, Type *val) {
    check_dict_key(key);
    check_array_elem(val);
    Type *t = xcalloc(1, sizeof *t);
    t->kind = T_BASE;
    t->pos = at->pos;
    t->key = key;
    t->elem = val;
    t->name = strfmt("Dictionary<%s, %s>", kelvin_type(key), kelvin_type(val));
    t->cname = strfmt("_kv_dict_%s_%s", mangled_type(key), mangled_type(val));
    for (int i = 0; i < program->arrays.len; i++)
        if (!strcmp(((Type *)program->arrays.data[i])->name, t->name))
            return t;
    list_push(&program->arrays, t);
    list_push(&program->array_decls, (void *)(intptr_t)program->decls.len);
    return t;
}

/* Set<T> (#71): as a Dictionary with no values; T as a key */
static bool is_set_owner(Type *t) {
    if (t && t->kind == T_TYPEOF)
        t = t->elem;
    return t && t->kind == T_BASE && t->cname && !strncmp(t->name, "Set<", 4);
}

static Type *set_type(Token *at, Type *elem) {
    check_dict_key(elem);
    Type *t = xcalloc(1, sizeof *t);
    t->kind = T_BASE;
    t->pos = at->pos;
    t->key = elem;
    t->elem = elem;
    t->name = strfmt("Set<%s>", kelvin_type(elem));
    t->cname = strfmt("_kv_set_%s", mangled_type(elem));
    for (int i = 0; i < program->arrays.len; i++)
        if (!strcmp(((Type *)program->arrays.data[i])->name, t->name))
            return t;
    list_push(&program->arrays, t);
    list_push(&program->array_decls, (void *)(intptr_t)program->decls.len);
    return t;
}

static Type *parse_set_type(Token *kw) {
    if (!accept_p("<"))
        error_at(peek()->pos, "a Set names its element type: Set<T>");
    Type *elem = parse_type_in(TYPE_DECL);
    if (is_p(peek(), ">>"))
        toks[cur].text = ">";
    else if (!accept_p(">"))
        error_at(peek()->pos, "expected '>' after the element type of Set<T>");
    return set_type(kw, elem);
}

/* ---------- Task<T> (#312): async f(x), a call on a thread of its own ---------- */

/* Task<T>, or Task, of a block without a value: an owner, kv_task in C,
   whose end waits for the thread, as await does */
static Type *task_type(Pos pos, Type *value) {
    if (value && value->kind == T_ARRAY)
        error_at(pos, "a Task gives a value, and an array is none: give an Array, $[%s]", kelvin_type(value->elem));
    Type *t = xcalloc(1, sizeof *t);
    t->kind = T_BASE;
    t->pos = pos;
    t->elem = value ? unqualified(value) : NULL;
    t->name = value ? strfmt("Task<%s>", kelvin_type(t->elem)) : "Task";
    t->cname = "kv_task";
    return t;
}

static bool is_task(Type *t) {
    if (t && t->kind == T_TYPEOF)
        t = t->elem;
    return t && t->kind == T_BASE && t->cname && !strcmp(t->cname, "kv_task");
}

/* ---------- Iterator<T> (#325): a state and a function ---------- */

/* Iterator<T>: an owner, kv_iter in C, whose state is on the heap */
static Type *iter_type(Pos pos, Type *value) {
    if (!value || value->kind == T_ARRAY)
        error_at(pos, "an Iterator gives values, and an array is none: give an Array, $[...]");
    Type *t = xcalloc(1, sizeof *t);
    t->kind = T_BASE;
    t->pos = pos;
    t->elem = unqualified(value);
    t->name = strfmt("Iterator<%s>", kelvin_type(t->elem));
    t->cname = "kv_iter";
    return t;
}

static bool is_iter(Type *t) {
    if (t && t->kind == T_TYPEOF)
        t = t->elem;
    return t && t->kind == T_BASE && t->cname && !strcmp(t->cname, "kv_iter");
}

static int iter_serial;

/* ---------- Range<T> (#373): the integers from one bound to another ---------- */

/* Range<T>, Range<i64> where T is not written: a value, _kv_range_T in C,
   of T's lo and hi and a kind, 0 for lo..<hi, 1 for lo...hi, 2 for lo...,
   whose hi is T's largest; the struct is written once, before the
   declarations */
static bool range_int(Type *u) {
    static const char *ints[] = {"i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", NULL};
    for (int i = 0; u && u->kind == T_BASE && ints[i]; i++)
        if (!strcmp(u->name, ints[i]))
            return true;
    return false;
}

static Type *range_type(Pos pos, Type *elem) {
    Type *u = elem ? unqualified(elem) : NULL;
    if (!range_int(u))
        error_at(pos, "a Range is of integers, i8 to i64 or u8 to u64, and this is %s; convert its bounds, "
                      "as in 'i64(n)'",
                 u ? kelvin_type(u) : "a type kelvinc does not see");
    Type *t = xcalloc(1, sizeof *t);
    t->kind = T_BASE;
    t->pos = pos;
    t->elem = u;
    t->name = strfmt("Range<%s>", kelvin_type(u));
    t->cname = strfmt("_kv_range_%s", u->name);
    for (int i = 0; i < program->ranges.len; i++)
        if (!strcmp(((Type *)program->ranges.data[i])->cname, t->cname))
            return t;
    list_push(&program->ranges, t);
    return t;
}

static bool is_range(Type *t) {
    if (t && t->kind == T_TYPEOF)
        t = t->elem;
    return t && t->kind == T_BASE && t->cname && !strncmp(t->cname, "_kv_range_", 10);
}

/* a range written out, lo..<hi, lo...hi, lo..., ..<hi or ...hi (#373) */
static bool is_range_literal(Expr *e) { return e && e->kind == E_METHOD && e->op && !strcmp(e->op, "range"); }

/* the Range of lo and hi, kind 0 for ..<, 1 for ..., 2 for lo... (#373): no
   lo is 0, and no hi T's largest; T is the upper bound's type where
   kelvinc sees it, else the lower one's, else i64, as a for's (#28), or
   the Range<T> it is given to (string_of_literal) */
static Expr *make_range(Expr *lo, Expr *hi, int kind, Pos pos) {
    Type *t = NULL;
    for (int i = 0; i < 2 && !in_slice; i++) {
        Expr *bound = i == 0 ? hi : lo;
        if (!bound)
            continue;
        Type *seen = value_type(bound);
        const char *lit = literal_type(bound);
        bool flag = bound->is_bool || seen_bool(bound) || bool_shape(bound);
        if (flag || (seen && !is_integer_type(seen)))
            error_at(bound->pos, "a range is of integers, not %s", flag ? "bool" : kelvin_type(seen));
        if (lit && strcmp(lit, "i64"))
            error_at(bound->pos, "a range is of integers, not %s", lit);
        if (!t && seen)
            t = seen;
    }
    if (!lo) {
        lo = new_expr(E_LITERAL, pos);
        lo->text = "0";
    }
    Expr *x = new_expr(E_METHOD, pos);
    x->op = "range";
    x->text = kind == 0 ? "..<" : "...";
    x->a = lo;
    x->b = hi;
    x->type = range_type(pos, t ? t : base_type("i64", pos));
    return x;
}

/* the Iterator<T> of a Range's values (#373), kelvinc's adapter _kv_iterN,
   whose state is where it is, where it ends, and whether it goes on; eager,
   the method that walks it to its end, '.map' and its kin, which a Range
   without one would never finish: written so, lo..., an error, and at run
   time the program ends */
static Expr *range_iter(Expr *r, const char *eager, Pos pos) {
    Type *rt = unqualified(value_type(r));
    if (eager) {
        Expr *w = r;
        if (is_range_literal(w) && !w->b)
            error_at(pos, "'.%s' walks a Range to its end, and %s has none: take the first few, as in "
                          "'.prefix(10).%s', or walk it lazily, '.lazy.map'",
                     eager, w->a->kind == E_LITERAL ? strfmt("%s...", w->a->text) : "lo...", eager);
    }
    Decl *ad = new_decl(D_FN, pos, "static");
    ad->name = strfmt("_kv_iter%d", ++iter_serial);
    ad->ret = optional_type(&(Token){.kind = TK_IDENT, .pos = pos, .text = "Range"}, rt->elem);
    ad->iter_state = rt;
    ad->lazy_op = "range";
    ad->body = new_stmt(S_BLOCK, pos);
    list_push(&anon_fns, ad);
    Expr *x = new_expr(E_METHOD, pos);
    x->a = r;
    x->text = (char *)(eager ? eager : "lazy");
    x->op = eager ? "range_iter_all" : "range_iter";
    x->target = ad;
    x->from = rt;
    x->type = iter_type(pos, rt->elem);
    return x;
}

/* Iterator(state) { ... }, Iterator(state, f), Iterator<T>(...) (#325),
   Swift's sequence(state:next:): an Iterator<T> of the state, moved to the
   heap, and the function that gives each value of it, a T?, then none; its
   $0 is the state itself, which it changes; f, named, takes a borrow of
   the state that may change it, S^. kelvinc writes, as it hoists an
   anonymous function, the adapter that calls it, _kv_iterN */
static Expr *parse_iterator(Token *t) {
    advance();
    Type *value = NULL;
    if (accept_p("<")) {
        value = parse_type_in(TYPE_DECL);
        if (is_p(peek(), ">>"))
            toks[cur].text = ">";
        else if (!accept_p(">"))
            error_at(peek()->pos, "expected '>' after the value type of Iterator<T>");
    }
    expect_p("(");
    bool saved_brace = brace_ends_condition, saved_for = brace_in_for, saved_annotation = ident_annotation_ok;
    brace_ends_condition = brace_in_for = false;
    ident_annotation_ok = true;
    if (is_p(peek(), ")"))
        error_at(peek()->pos, "an Iterator starts from a state, then a function of it: 'Iterator(0) { ... }'");
    Expr *state = parse_assign();
    Type *st = value_type(state) ? unqualified(value_type(state)) : arg_type(state);
    if (!st)
        error_at(state->pos, "an Iterator's state is of a type kelvinc sees: write it, as in '0 as int64', '$[0, 1]' or "
                             "'(point){0, 1}'");
    if (st->kind == T_ARRAY)
        error_at(state->pos, "an Iterator's state is a value, and an array is none: give an Array, $[...], or a struct");
    Type *ctx = xcalloc(1, sizeof *ctx);
    ctx->kind = T_FUNC;
    ctx->pos = t->pos;
    list_push(&ctx->params, st);
    ctx->elem = value ? optional_type(t, unqualified(value)) : NULL;
    Expr *x = new_expr(E_METHOD, t->pos);
    x->text = "Iterator";
    Expr *f;
    if (accept_p(",")) {
        if (is_p(peek(), "{")) {
            anon_ref_first = true;
            anon_iter_infer = !value;
            f = anon_arg(ctx, 1, 0, x, false);
        } else {
            f = parse_assign();
        }
        brace_ends_condition = saved_brace;
        brace_in_for = saved_for;
        ident_annotation_ok = saved_annotation;
        expect_p(")");
    } else {
        brace_ends_condition = saved_brace;
        brace_in_for = saved_for;
        ident_annotation_ok = saved_annotation;
        expect_p(")");
        if (!is_p(peek(), "{") || brace_ends_condition || line_starts_statement())
            error_at(peek()->pos, "an Iterator takes a function of its state after it, 'Iterator(0) { ... }', or after a "
                                  "comma, 'Iterator(0, f)'; in a for, write it in the parentheses");
        anon_ref_first = true;
        anon_iter_infer = !value;
        f = anon_arg(ctx, 1, 0, x, true);
        if (at_statement_level())
            trailing_end = cur;
    }
    anon_ref_first = anon_iter_infer = false;
    Type *ft = value_type(f);
    Type *sp = xcalloc(1, sizeof *sp); /* S^, a named function's parameter */
    sp->kind = T_PTR;
    sp->pos = t->pos;
    sp->elem = st;
    bool anon = f->kind == E_FUNC;
    if (!ft || ft->kind != T_FUNC || ft->params.len != 1 || !ft->elem || !is_optional_type(ft->elem))
        error_at(f->pos, "an Iterator takes a function of its state that gives each value, a T?, then none, and this is %s",
                 ft ? kelvin_type(ft) : "not one");
    Type *fp = unqualified(ft->params.data[0]);
    if (strcmp(kelvin_type(fp), kelvin_type(anon ? st : sp)))
        error_at(f->pos, "an Iterator's function takes its state, %s, %s, and this takes %s", kelvin_type(st),
                 anon ? "which it changes" : strfmt("by a borrow that may change it, %s", kelvin_type(sp)),
                 kelvin_type(fp));
    Type *elem = NULL;
    Decl *r = variant_record(ft->elem);
    for (int i = 0; r && i < r->members.len; i++)
        if (!strcmp(((Var *)r->members.data[i])->name, "some"))
            elem = ((Var *)r->members.data[i])->type;
    if (value && strcmp(kelvin_type(unqualified(value)), kelvin_type(elem)))
        error_at(f->pos, "this Iterator gives %s, and its function gives %s", kelvin_type(value), kelvin_type(elem));
    move_argument(state, st, "'Iterator'"); /* an owner moves in (O5) */
    Decl *ad = new_decl(D_FN, t->pos, "static");
    ad->name = strfmt("_kv_iter%d", ++iter_serial);
    ad->ret = ft->elem;
    ad->iter_fn = f;
    ad->iter_state = st;
    ad->body = new_stmt(S_BLOCK, t->pos);
    list_push(&anon_fns, ad);
    x->a = state;
    x->op = "iter_make";
    x->target = ad;
    x->from = st;
    x->type = iter_type(t->pos, elem);
    return x;
}

static Type *parse_task_type(Token *kw) {
    if (!accept_p("<"))
        return task_type(kw->pos, NULL);
    Type *value = parse_type_in(TYPE_DECL);
    if (is_p(peek(), ">>"))
        toks[cur].text = ">";
    else if (!accept_p(">"))
        error_at(peek()->pos, "expected '>' after the value type of Task<T>");
    return task_type(kw->pos, value);
}

/* ${a, b, c} and Set<T>({a, b, c}) (#71): the elements written, T inferred
   from the first as a key's is, or given; ${} is the empty Set where the
   type is known */
static Expr *set_of_list(Token *t, Type *st, Token *open, Expr *first) {
    bool saved_brace = brace_ends_condition, saved_for = brace_in_for, saved_annotation = ident_annotation_ok;
    brace_ends_condition = brace_in_for = false;
    init_depth++;
    if (!open)
        open = expect_p("{");
    Expr *e = new_expr(E_CALL, t->pos);
    e->a = new_expr(E_IDENT, t->pos);
    e->a->text = "Set";
    e->op = "set";
    e->text = "list";
    e->type = st;
    Type *kt = st ? st->key : NULL;
    if (!first && is_p(peek(), ":"))
        error_at(peek()->pos, "an empty Set is written ${}; ${:} is an empty Dictionary");
    for (Expr *k = first;; k = NULL) {
        if (!k) {
            if (is_p(peek(), "}"))
                break;
            ident_annotation_ok = false;
            k = parse_assign();
            ident_annotation_ok = saved_annotation;
        }
        if (is_p(peek(), ":"))
            error_at(peek()->pos, "a Set holds elements, not entries: ${a, b, c}; a Dictionary's are ${k: v}");
        if (!st) {
            Type *k0 = element_type(k, k->pos);
            if (k0 && is_cstr(k0))
                k0 = base_type("String", k->pos);
            if (!kt) {
                if (!k0)
                    error_at(k->pos, "this element has no type kelvinc sees: write Set<T>({...})");
                kt = k0;
            } else if (!k0 || strcmp(kelvin_type(k0), kelvin_type(kt))) {
                error_at(k->pos, "every element of a Set has one type: this one is %s, the first %s",
                         k0 ? kelvin_type(k0) : "unseen", kelvin_type(kt));
            }
        }
        list_push(&e->items, k);
        if (!accept_p(","))
            break;
    }
    expect_p("}");
    if (!st) {
        if (!kt)
            error_at(open->pos, "${} has no element type here: write Set<T>(), or give the variable a type, as in "
                                "'var s:${String} = ${}'");
        value_type_at = e->items.len ? &((Expr *)e->items.data[0])->pos : NULL; /* ${o}: at the element (#780) */
        st = e->type = set_type(t, kt);
        value_type_at = NULL;
    }
    if (!e->items.len)
        e->text = "";
    /* the text of a String an expression gives, held while the Set is made, where the
       Set's type is written, as in a declaration, as well as in a chain (#315) */
    List temps = {0}, *saved_temps = chain_temps;
    chain_temps = &temps;
    for (int i = 0; i < e->items.len; i++)
        e->items.data[i] = dict_key(e->items.data[i], st);
    chain_temps = saved_temps;
    init_depth--;
    brace_ends_condition = saved_brace;
    brace_in_for = saved_for;
    return wrap_temps(e, &temps);
}

static Type *parse_dict_types(Token *kw) {
    if (!accept_p("<"))
        error_at(peek()->pos, "a Dictionary names its key and value types: Dictionary<K, V>");
    Type *key = parse_type_in(TYPE_DECL);
    if (!accept_p(","))
        error_at(peek()->pos, "expected ',' between the key and value types of Dictionary<K, V>");
    Type *val = parse_type_in(TYPE_DECL);
    if (is_p(peek(), ">>")) /* Dictionary<K, Array<T>>: >> closes two */
        toks[cur].text = ">";
    else if (!accept_p(">"))
        error_at(peek()->pos, "expected '>' after the value type of Dictionary<K, V>");
    return dict_type(kw, key, val);
}

/* a range returned where a Range<T> or a Range<T>? is the result is of T (#373) */
static Expr *string_of_ranged(Expr *x, Type *target) { return is_range_literal(x) ? string_of_literal(x, target) : x; }

/* a string literal where a String is expected (#70): String("...") of it,
   as an Array's, a Dictionary's or a struct's String takes it */
/* a $[...] or ${...} of no written type, given where a type is written
   (#616): of that type, where its text, which the $ made Strings, is
   the written type's text, a cstr; NULL where it is not of it */
static Expr *dollar_retarget(Expr *x, Type *target) {
    if (!x || !x->dollar || !target)
        return x;
    Type *t = unqualified(target);
    if (x->kind == E_CALL && x->op && !strcmp(x->op, "string")) /* a text literal */
        return t->kind == T_PTR && t->cstr && x->items.len == 1 && ((Expr *)x->items.data[0])->kind == E_STRING
                   ? x->items.data[0]
                   : x;
    bool array = x->kind == E_CALL && x->op && !strcmp(x->op, "array") && is_array_owner(t);
    bool dict = x->kind == E_CALL && x->op && !strcmp(x->op, "dict") && is_dict_owner(t);
    if ((!array && !dict) || !strcmp(kelvin_type(unqualified(x->type)), kelvin_type(t)))
        return x;
    if (dict && strcmp(kelvin_type(unqualified(x->type)->key), kelvin_type(t->key)))
        return x;
    List *items = array ? (x->items.len ? &((Expr *)((Expr *)x->items.data[0])->a)->items : NULL) : &x->items;
    for (int i = 0; items && i < items->len; i++) {
        Expr *y = dollar_retarget(items->data[i], t->elem);
        Type *yt = y->kind == E_STRING ? NULL : value_type(y);
        bool text = y->kind == E_STRING && is_cstr(unqualified(t->elem));
        if (!text && (!yt || strcmp(kelvin_type(unqualified(yt)), kelvin_type(unqualified(t->elem)))))
            return x; /* not of it: the mismatch is said where it is checked */
        items->data[i] = y;
    }
    if (array && x->items.len)
        ((Expr *)x->items.data[0])->type->elem = t->elem;
    x->type = target;
    x->dollar = false;
    return x;
}

/* a literal that does not fit the integer type it goes into, which C only
   warns of, its value changed (#663): an integer out of the type's range,
   and a float with a fraction, or out of the range, written where an
   integer goes */
static void reject_unfit_literal(Expr *x, Type *target) {
    if (!x || !target || x->paren)
        return;
    Type *t = target;
    while (t->kind == T_TYPEOF && t->elem)
        t = t->elem;
    if (t->kind != T_BASE || t->cname)
        return;
    /* each type's least, as a magnitude, and greatest, exactly: a long
       double is a double on some machines, which rounds 2^63 - 1 */
    static const struct { const char *name; unsigned long long lo, hi; } ints[] = {
        {"i8", 128ULL, 127ULL},        {"i16", 32768ULL, 32767ULL},
        {"i32", 2147483648ULL, 2147483647ULL},
        {"i64", 9223372036854775808ULL, 9223372036854775807ULL},
        {"u8", 0, 255ULL},             {"u16", 0, 65535ULL},
        {"u32", 0, 4294967295ULL},     {"u64", 0, 18446744073709551615ULL}};
    int k = -1;
    for (int i = 0; i < (int)(sizeof ints / sizeof ints[0]); i++)
        if (!strcmp(t->name, ints[i].name))
            k = i;
    if (k < 0)
        return;
    Expr *lit = x;
    bool neg = false;
    if (lit->kind == E_PREFIX && lit->op && (!strcmp(lit->op, "-") || !strcmp(lit->op, "+"))) {
        neg = lit->op[0] == '-';
        lit = lit->a;
    }
    if (lit->kind != E_LITERAL || !lit->text || !isdigit((unsigned char)lit->text[0]))
        return;
    const char *lt = literal_type(lit);
    char *text = strfmt("%s%s", neg ? "-" : "", lit->text);
    char *range = strfmt("%s does not fit %s, whose values are %s%llu to %llu", text, ints[k].name, ints[k].lo ? "-" : "",
                         ints[k].lo, ints[k].hi);
    unsigned long long mag;
    if (lt && !strcmp(lt, "f64")) { /* 1.5 where an integer goes */
        long double v = strtold(lit->text, NULL);
        if (v != floorl(v))
            error_at(x->pos, "%s has a fraction, and %s has none: write an integer", text, ints[k].name);
        if (v >= 18446744073709551616.0L)
            error_at(x->pos, "%s", range);
        mag = (unsigned long long)v;
    } else {
        bool n;
        if (!int_literal_value(x, &mag, &n))
            return;
    }
    if ((neg && mag > ints[k].lo) || (!neg && mag > ints[k].hi))
        error_at(x->pos, "%s", range);
}

static Expr *string_of_literal(Expr *x, Type *target) {
    reject_unfit_literal(x, target); /* (#663) */
    x = dollar_retarget(x, target); /* (#616) */
    Decl *opt = target && is_range_literal(x) && !is_range(target) ? optional_record(target) : NULL;
    for (int i = 0; opt && i < opt->members.len; i++) /* a Range<T>? takes one too */
        if (!strcmp(((Var *)opt->members.data[i])->name, "some"))
            target = ((Var *)opt->members.data[i])->type;
    if (target && is_range(target) && is_range_literal(x)) { /* a range where a Range<T> goes is of T (#373) */
        x->type = range_type(x->pos, unqualified(target)->elem);
        return x;
    }
    if (!target || !is_string(target) || x->kind != E_STRING)
        return x;
    Expr *e = new_expr(E_CALL, x->pos);
    e->a = new_expr(E_IDENT, x->pos);
    e->a->text = "String";
    e->op = "string";
    list_push(&e->items, x);
    return e;
}

/* the key given to a Dictionary: text for String keys (a cstr, a template,
   or a String's text), an integer otherwise */
static Expr *dict_key(Expr *k, Type *dt) {
    Type *kt = value_type(k);
    if (is_string(dt->key)) {
        if (is_string(kt))
            return property(k, &(Token){.kind = TK_IDENT, .pos = k->pos, .text = "cstr"}, "cstr");
        if (k->kind == E_STRING || k->kind == E_TEMPLATE || is_cstr(kt) ||
            (kt && kt->kind == T_PTR && kt->elem->kind == T_BASE &&
             (!strcmp(kt->elem->name, "u8") || !strcmp(kt->elem->name, "i8"))))
            return k;
        error_at(k->pos, "a key of %s is text: a cstr, a template, or a String", kelvin_type(dt));
    }
    Decl *r;
    char c = expr_class(k, &r);
    if (c != 'i' && c != 'u')
        error_at(k->pos, "a key of %s is an integer%s", kelvin_type(dt), kt ? strfmt(", not %s", kelvin_type(kt)) : "");
    return k;
}

/* ${k: v, ...} and Dictionary<K, V>({k: v, ...}) (#65, braces since #69):
   the entries written; K and V inferred from the first entry as a
   variable's type is, every other entry alike, or given. The C sets each entry into an
   empty Dictionary; a value that owns is moved in */
static Expr *dict_of_list(Token *t, Type *dt, Token *open, Expr *first, bool dollar) {
    bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
    brace_ends_condition = brace_in_for = false;
    init_depth++;
    if (!open)
        open = expect_p("{");
    Expr *e = new_expr(E_CALL, t->pos);
    e->a = new_expr(E_IDENT, t->pos);
    e->a->text = "Dictionary";
    e->op = "dict";
    e->text = "list";
    e->type = dt;
    if (!first && is_set_owner(dt)) { /* ${a, b} of a declared Set (#71) */
        init_depth--;
        brace_ends_condition = saved_brace;
        brace_in_for = saved_for;
        return set_of_list(t, dt, open, NULL);
    }
    if (!first && !dt && is_p(peek(), "}")) /* ${}: an empty Set, typed */
        error_at(open->pos, "${} has no element type here: write Set<T>(), or give the variable a type, as in "
                            "'var s:${String} = ${}'");
    if (!first && dt && is_p(peek(), "}")) /* at the value's start, the $ of ${}, as kc says it (#786): it was at the } */
        error_at(t->pos, "an empty Dictionary is written ${:}");
    if (!first && accept_p(":")) { /* ${:}: empty */
        if (!dt)
            error_at(open->pos, "${:} has no key and value types here: write Dictionary<K, V>(), or give the "
                                "variable a type, as in 'var d:${String: i64} = ${:}'");
        expect_p("}");
        e->text = "";
        init_depth--;
        brace_ends_condition = saved_brace;
        brace_in_for = saved_for;
        return e;
    }
    Type *kt = dt ? dt->key : NULL, *vt = dt ? dt->elem : NULL;
    bool saved_annotation = ident_annotation_ok;
    for (Expr *k = first;; k = NULL) {
        if (!k) {
            if (is_p(peek(), "}"))
                break;
            ident_annotation_ok = false; /* the `:` after a key is the entry's */
            k = parse_assign();
            ident_annotation_ok = saved_annotation;
        }
        if (!dt && !e->items.len && !is_p(peek(), ":")) { /* ${a, b, c}: a Set (#71) */
            init_depth--;
            brace_ends_condition = saved_brace;
            brace_in_for = saved_for;
            return set_of_list(t, NULL, open, k);
        }
        if (!accept_p(":"))
            error_at(peek()->pos, "an entry of a Dictionary is written key: value");
        bool braced = is_p(peek(), "{") || is_p(peek(), "[");
        Expr *v = is_p(peek(), "[") ? array_of_list(t, vt, dollar)
                  : dollar && !dt && is_p(peek(), "{") && brace_has_colon(cur)
                      ? dict_of_list(t, NULL, NULL, NULL, true) /* {k: v} within ${...} is a Dictionary (#616) */
                      : string_of_literal(drop_cstr(parse_initializer_for(vt), vt), vt);
        if (dollar && !dt)
            v = dollar_text(v); /* ${"k": "v"} is of Strings, where no type is written (#616) */
        if (dt && vt && !is_optional_type(vt) && !variant_record(vt) && (!braced || unqualified(vt)->kind == T_FUNC)) {
            /* a value of the Dictionary's kind where its type is written (#752), as an entry's (#246): C's error */
            bare_tags = true;
            char *lead = strfmt("a value of %s is", kelvin_type(unqualified(dt)));
            bare_tags = false;
            check_typed_value(v, vt, lead, v->pos);
            pick_overload(v, unqualified(vt));
        }
        v = optional_of(v, vt, v->pos); /* a T into a T? value (#72) */
        if (v->kind == E_INIT && vt) { /* {...} of a struct or array value, as its compound literal */
            Expr *c = new_expr(E_COMPOUND, v->pos);
            c->type = vt;
            c->a = v;
            count_items(vt, v);
            v = c;
        }
        if (!dt) {
            Type *k0 = element_type(k, k->pos), *v0 = element_type(v, v->pos);
            if (k0 && is_cstr(k0))
                k0 = base_type("String", k->pos);
            if (!kt) {
                if (!k0 || !v0)
                    error_at(k->pos, "the %s of this entry has no type kelvinc sees: write Dictionary<K, V>({...})",
                             k0 ? "value" : "key");
                kt = k0;
                vt = v0;
            } else if (!k0 || strcmp(kelvin_type(k0), kelvin_type(kt))) {
                error_at(k->pos, "every key of a Dictionary has one type: this one is %s, the first %s",
                         k0 ? kelvin_type(k0) : "unseen", kelvin_type(kt));
            } else if (!v0 || strcmp(kelvin_type(v0), kelvin_type(vt))) {
                error_at(v->pos, "every value of a Dictionary has one type: this one is %s, the first %s",
                         v0 ? kelvin_type(v0) : "unseen", kelvin_type(vt));
            }
        }
        reject_owner_copy(v, vt, v->pos);
        reject_record_mismatch(v, vt, v->pos);
        list_push(&e->designators, k);
        list_push(&e->items, v);
        if (!accept_p(","))
            break;
    }
    expect_p("}");
    if (!dt) {
        if (e->items.len) { /* ${o: 1}: a key's and a value's at their places (#780) */
            value_type_at = &((Expr *)e->designators.data[0])->pos;
            check_dict_key(kt);
            value_type_at = &((Expr *)e->items.data[0])->pos;
            check_array_elem(vt);
            value_type_at = NULL;
        }
        dt = e->type = dict_type(t, kt, vt);
        e->dollar = dollar; /* (#616) */
    }
    List temps = {0}, *saved_temps = chain_temps; /* a key's text held, as a Set's element's (#315) */
    chain_temps = &temps;
    for (int i = 0; i < e->designators.len; i++)
        e->designators.data[i] = dict_key(e->designators.data[i], dt);
    chain_temps = saved_temps;
    init_depth--;
    brace_ends_condition = saved_brace;
    brace_in_for = saved_for;
    return wrap_temps(e, &temps);
}

/* cstr (#52): a pointer to const u8 that kelvinc knows as text */
static Type *cstr_type(Pos pos) {
    Type *p = xcalloc(1, sizeof *p);
    p->kind = T_PTR;
    p->pos = pos;
    p->cstr = true;
    p->elem = base_type("u8", pos);
    p->elem->is_const = true;
    return p;
}

static bool is_cstr(Type *t) { return t && t->kind == T_PTR && t->cstr; }

/* ---------- owners (#54): Bytes, and what holds one ---------- */

static bool is_bytes(Type *t) {
    if (t && t->kind == T_TYPEOF)
        t = t->elem;
    return t && t->kind == T_BASE && !strcmp(t->name, "Bytes");
}

/* a bit's place (#387, #530, #531): an integer of 64 bits or fewer, or an
   enum's value, by which flags are named */
static void check_bit_number(Expr *n, const char *what) {
    Decl *r;
    char c = expr_class(n, &r);
    Type *t = value_type(n) ? unqualified(value_type(n)) : NULL;
    bool wide = t && t->kind == T_BASE && (!strcmp(t->name, "i128") || !strcmp(t->name, "u128"));
    if (n->is_bool || seen_bool(n) || bool_shape(n) || (c != 'i' && c != 'u') || wide)
        error_at(n->pos, "%s is an integer of 64 bits or fewer, or an enum's value, and this is %s", what,
                 n->is_bool || seen_bool(n) || bool_shape(n) ? "a bool"
                 : t                                          ? kelvin_type(t)
                 : literal_type(n)                            ? literal_type(n)
                                                              : "not one");
}

static bool is_string(Type *t) {
    if (t && t->kind == T_TYPEOF)
        t = t->elem;
    return t && t->kind == T_BASE && !strcmp(t->name, "String");
}

/* IO (#82): stdio as an owner, a FILE closed when its block ends */
static bool is_io(Type *t) {
    if (t && t->kind == T_TYPEOF)
        t = t->elem;
    return t && t->kind == T_BASE && !strcmp(t->name, "IO");
}

/* IO.stdin, IO.stdout or IO.stderr (#82): a place in C, never closed */
static bool is_io_std(Expr *e) { return e->kind == E_CALL && e->op && !strcmp(e->op, "io_std"); }

/* "bytes" or "string" for the built-in owners, NULL otherwise */
/* the one letter of a built-in owner's kind: b, s, a, d, or t for a Set,
   whose name starts as a String's does (#71) */
static char owner_letter(const char *kind) {
    return kind && kind[0] == 's' && kind[1] == 'e' ? 't' : kind ? kind[0] : 0;
}

/* Is kind one that builtin_owner gives, a built-in method's (#316)? */
static bool builtin_owner_kind(const char *kind) {
    static const char *kinds[] = {"bytes", "string", "array", "dict", "set", "io", NULL};
    for (int i = 0; kinds[i]; i++)
        if (!strcmp(kind, kinds[i]))
            return true;
    return false;
}

static const char *builtin_owner(Type *t) {
    return is_bytes(t)         ? "bytes"
           : is_string(t)      ? "string"
           : is_array_owner(t) ? "array"
           : is_dict_owner(t)  ? "dict"
           : is_set_owner(t)   ? "set"
           : is_io(t)          ? "io"
                               : NULL;
}

/* An owner: a Bytes, a String, a Kelvin struct with an owner member, or an
   array of owners. A variable owns one, and its block frees it. */
static bool is_owner(Type *t) {
    if (!t)
        return false;
    if (t->kind == T_TYPEOF)
        return is_owner(t->elem);
    if (t->kind == T_ARRAY)
        return is_owner(t->elem);
    if (t->kind != T_BASE)
        return false;
    if (is_bytes(t) || is_string(t) || is_array_owner(t) || is_dict_owner(t) || is_set_owner(t) || is_io(t) || is_task(t) || is_iter(t))
        return true;
    Decl *r;
    if (type_class(t, &r) != 's' || !r)
        return false;
    for (int i = 0; i < r->members.len; i++)
        if (((Var *)r->members.data[i])->type && is_owner(((Var *)r->members.data[i])->type))
            return true;
    return false;
}

/* What append and insert take (#54, #55): a byte or a codepoint, text, a
   borrow of the same kind, or a value of it that an expression gives; an
   owner's place would be a copy, and a borrow of the other kind is read
   through its text or its bytes */
static void check_appended(Expr *given, const char *kind, const char *what) {
    const char *name = given->kind == E_IDENT ? given->text : "...";
    if (owner_place(given))
        error_at(given->pos, "'%s' of an owner would copy it: give a borrow, '&%s', or a copy, '%s.copy()'", what,
                 name, name);
    Type *t = value_type(given);
    Type *to = t && t->kind == T_PTR ? t->elem : NULL;
    const char *b = given->kind == E_PREFIX && given->a->kind == E_IDENT ? given->a->text : "b";
    if (to && is_bytes(to) && kind[0] == 's')
        error_at(given->pos, "a String takes text, not a borrow of a Bytes, which may not be UTF-8: give "
                             "'String(&%s)', checked, or '%s.cstr' up to a NUL",
                 b, b);
    if (to && is_string(to) && kind[0] == 'b')
        error_at(given->pos, "a Bytes takes bytes: give the String's bytes, 's.bytes'");
}

/* xs.append(x) (#57): an element, a borrow of an Array of the same
   elements (its elements are appended), or an Array an expression gives
   (appended and freed) */
/* xs += &x, xs.append(&x), xs.insert(i, &x) of one element (#206): the
   Array owns what it holds, so it takes a copy of x; &ys of an Array of
   the same type is its elements, append_ref */
static Expr *element_copy(Expr *given, Type *array) {
    Type *t = value_type(given);
    if (!array || !array->elem || !t || t->kind != T_PTR || !t->elem)
        return given;
    Type *to = unqualified(t->elem);
    if (is_array_owner(to) && !strcmp(to->name, array->name))
        return given;
    if (strcmp(kelvin_type(to), kelvin_type(array->elem)))
        return given;
    Expr *c = new_expr(E_CALL, given->pos);
    c->op = "element_copy";
    list_push(&c->items, given);
    c->type = array->elem;
    return c;
}

static const char *array_append_kind(Expr *given, Type *array) {
    Type *t = value_type(given);
    if (t && t->kind == T_PTR && is_array_owner(t->elem) && !strcmp(t->elem->name, array->name))
        return "append_ref";
    if (is_array_owner(t) && !owner_place(given) && !strcmp(t->name, array->name))
        return "append_owned";
    return "append";
}

/* v given as an element of array, an Array<T> or a [T](n) (#256): of its
   element type, in Kelvin's words, as d[k] = v's (#246) */
static void check_element_value(Expr *v, Type *array, Pos pos) {
    bare_tags = true;
    char *lead = strfmt("an element of %s is", kelvin_type(unqualified(array)));
    bare_tags = false;
    check_typed_value(v, array->elem, lead, pos);
    if (array->elem) /* a function's name where an element of a function type goes (#764): C's error */
        pick_overload(v, unqualified(array->elem));
}

/* a place that owns: a variable, a field, an element, p^ */
static bool owner_place(Expr *e) {
    if (e->kind == E_INDEX && e->op && !strcmp(e->op, "slice"))
        return false; /* a slice is a copy an expression gives (#68) */
    if (e->kind == E_TERNARY && !(e->op && !strcmp(e->op, "coalesce")))
        return owner_place(e->b) && owner_place(e->c); /* c ? s : t gives a place, as s and t are (#203) */
    return is_owner(value_type(e)) &&
           (e->kind == E_IDENT || e->kind == E_FIELD || e->kind == E_INDEX || e->kind == E_DEREF);
}

/* May x, of an owner variant type, be passed by value to its _eq (#79)?
   A place, which keeps it; or a case made on the spot whose value does
   not own (none, ok(5)), so that nothing is lost unfreed */
static bool eq_operand_ok(Expr *x) {
    if (owner_place(x))
        return true;
    if (x->kind == E_CALL && x->op && !strcmp(x->op, "case_make") && x->target) {
        if (!x->items.len)
            return true;
        Var *c = case_named(x->target, x->text, NULL);
        return c && !is_owner(c->type);
    }
    return false;
}

/* an owner is never copied by = (O3): a place of an owner type may not
   initialize or be assigned to another; a value an expression gives moves */
static void reject_owner_copy(Expr *value, Type *target, Pos pos) {
    if (!is_owner(target) || !owner_place(value))
        return;
    if (is_task(target)) /* (#312) */
        error_at(pos, "a Task is not copied: pass it on, or await it");
    if (is_iter(target)) /* (#325) */
        error_at(pos, "an Iterator is not copied: pass it on, or walk it");
    char *what = value->kind == E_IDENT ? strfmt("'%s'", value->text) : "it";
    error_at(pos, "an owner is not copied by '=' (#54): copy its bytes with %s.copy(), or borrow it with ':= &%s'",
             what, value->kind == E_IDENT ? value->text : "...");
}

/* a struct or union takes a value of its own type: where kelvinc sees
   both as Kelvin records and they differ, it says so, as C's message
   would name the C struct, _kv_anonN for one with no tag (#59) */
static void reject_record_mismatch(Expr *value, Type *target, Pos pos) {
    Decl *rt, *rv;
    Type *vt = value_type(value);
    if (target && vt && is_optional_type(vt) && !is_optional_type(target)) /* d[k] is one since #218 */
        error_at(pos, "this is %s, an Optional, where %s goes: unwrap it with '!', or give a default with '?\?'",
                 kelvin_type(unqualified(vt)),
                 kelvin_type(target->kind == T_ARRAY ? target : unqualified(target))); /* an array as written (#772) */
    if (!target || target->kind != T_BASE || !vt || vt->kind != T_BASE)
        return;
    char ct = type_class(target, &rt), cv = type_class(vt, &rv);
    if ((ct != 's' && ct != 'c') || (cv != 's' && cv != 'c') || !rt || !rv || rt == rv)
        return;
    bare_tags = true;
    char *want = kelvin_type(unqualified(target)), *got = kelvin_type(unqualified(vt));
    bare_tags = false;
    error_at(pos, "%s is not %s: a %s takes a value of its own type%s", got, want, ct == 's' ? "struct" : "union",
             rt->spelling || rv->spelling ? ", and two structs with no tag are one type only when their members are "
                                            "written alike"
                                          : "");
}

/* the value of case c of the enum with values whole, as its case holds
   it, in Kelvin's words, not C's (#411): ok($"s") of a Result<i64, E>,
   err(3) of a Result<T, String>, $"s" where an i64? goes */
static void check_case_value(Expr *v, Var *c, Type *whole, Pos pos) {
    if (!v || !c || !c->type || !whole)
        return;
    bare_tags = true;
    char *lead = strfmt("case '%s' of %s holds", c->name, kelvin_type(unqualified(whole)));
    bare_tags = false;
    check_typed_value(v, c->type, lead, pos);
}

static bool is_moved(const char *name) {
    int i = binding_index(name);
    return i >= 0 && scope_moved.data[i];
}

static void set_moved(const char *name, bool moved) {
    int i = binding_index(name);
    if (i >= 0)
        scope_moved.data[i] = (void *)(intptr_t)moved;
}

/* passing an owner by value moves it (O5): a local variable's name may
   be given, and is dead afterwards; a field or an element cannot be */
static void move_argument(Expr *arg, Type *param, const char *what) {
    if (!is_owner(param) || !is_owner(value_type(arg)))
        return;
    if (arg->kind == E_IDENT) {
        int i = binding_index(arg->text);
        int globals = scope_marks.len ? (int)(intptr_t)scope_marks.data[0] : scope_names.len;
        /* a literal's member holds an owner, never a borrow (#503) */
        char *fix = !strncmp(what, "a literal", 9) ? strfmt("copy it, '%s.copy()'", arg->text)
                                                   : strfmt("pass a borrow, '&%s', or a copy", arg->text);
        if (let_kind(arg->text) == LET_EACH)
            error_at(arg->pos, "'%s' is a value its Array, Dictionary, Optional or Result still owns: %s", arg->text, fix);
        if (let_kind(arg->text) == LET_LENT) /* (#501, #510) */
            error_at(arg->pos, "'%s' is %s its caller keeps, lent to %s: %s", arg->text, lent_words(true), lent_words(false),
                     fix);
        if (i >= globals) {
            set_moved(arg->text, true);
            list_push(&moves_pending, arg);
            return;
        }
        error_at(arg->pos, "'%s' is a global owner, which cannot move into %s: %s", arg->text, what, fix);
    }
    if (owner_place(arg))
        error_at(arg->pos, "an owner moves into %s only as a whole variable: pass a borrow, '&...', or a copy", what);
}

/* the start and the end of an expression (#500): at the end of the
   outermost, an owner an argument moved out of is named nowhere else in
   it, as C may evaluate the other after the move, which empties it */
static int expr_begin(void) {
    expr_depth++;
    return moves_pending.len;
}

static Expr *other_naming(Expr *e, Expr *moved) {
    if (!e)
        return NULL;
    if (e->kind == E_IDENT)
        return e != moved && !strcmp(e->text, moved->text) ? e : NULL;
    Expr *o;
    for (int i = 0; i < e->items.len; i++)
        if (e->kind != E_STRING && (o = other_naming(e->items.data[i], moved)))
            return o;
    /* the target of =, s = f(s), is given anew after the move */
    bool target = e->kind == E_BINARY && e->op && !strcmp(e->op, "=") && e->a && e->a->kind == E_IDENT;
    if (!target && (o = other_naming(e->a, moved)))
        return o;
    if ((o = other_naming(e->b, moved)) || (o = other_naming(e->c, moved)) || (o = other_naming(e->d, moved)))
        return o;
    return NULL;
}

static bool moved_by_argument(Expr *x, int mark) {
    for (int i = mark; i < moves_pending.len; i++)
        if (moves_pending.data[i] == x)
            return true;
    return false;
}

static Expr *expr_end(Expr *e, int mark) {
    if (--expr_depth > 0)
        return e;
    for (int i = mark; i < moves_pending.len; i++) {
        Expr *m = moves_pending.data[i], *o = other_naming(e, m);
        if (!o)
            continue;
        if (moved_by_argument(o, mark)) {
            Expr *later = o->pos.line > m->pos.line || (o->pos.line == m->pos.line && o->pos.col > m->pos.col) ? o : m;
            error_at(later->pos, "'%s' moves out twice in this expression, and the second takes what the first left, "
                                 "nothing: give one a copy made in a statement before, as 'let %s2 = %s.copy()'",
                     m->text, m->text, m->text);
        }
        error_at(o->pos, "'%s' moves out in this expression, which names it again, and C may read it after the move, "
                         "when it holds nothing: read it, or copy it, in a statement before",
                 m->text);
    }
    moves_pending.len = mark;
    return e;
}

/* An implicit drop of a cstr's immutability (#52): where a u8^ (to u8
   that is not const) is declared, assigned or passed from a cstr value,
   kelvinc writes the cast, as `v as u8^` would */
static Expr *drop_cstr(Expr *v, Type *target) {
    if (!v || !target || target->kind != T_PTR || target->cstr || target->elem->kind != T_BASE ||
        strcmp(target->elem->name, "u8") || target->elem->is_const || !is_cstr(value_type(v)))
        return v;
    Expr *c = new_expr(E_CAST, v->pos);
    c->op = "as";
    c->a = v;
    c->type = target;
    return c;
}

/* The type of an initializer when none is written: an integer literal is
   an i64, a floating literal an f64, nowhere is an any^, and `v:T`,
   `v as T` or `T(v)` is a T. A bool is a bool (#24, #25): `true`, a
   comparison, &&, || and !, and any value kelvinc sees is a bool, such as
   a bool variable or a Kelvin function's bool result. Any other value
   whose type kelvinc sees has that type (#47). NULL otherwise. */
static Type *arg_type(Expr *e);
static Type *inferred_type(Expr *e, Pos pos);

/* T[] with [a, b, ...] is T[N] (#48): the length is the items' count,
   where none is designated, so that kelvinc knows it, as for T[N] */
static void count_items(Type *t, Expr *init) {
    if (!t || t->kind != T_ARRAY || !init || init->kind != E_INIT || !init->bracket)
        return;
    for (int i = 0; i < init->designators.len; i++)
        if (init->designators.data[i])
            return;
    if (!t->size) {
        t->size = new_expr(E_LITERAL, init->pos);
        t->size->text = strfmt("%d", init->items.len);
    }
    /* the rows of [[T]] count alike, as C needs every inner count: the
       first row's, which every row must match */
    if (t->elem->kind == T_ARRAY && !t->elem->size && init->items.len) {
        Expr *first = init->items.data[0];
        if (first->kind != E_INIT || !first->bracket)
            error_at(first->pos, "the rows of an array of arrays are written [...], or their count is written in "
                                 "the type, as in '[[T](n)]'");
        count_items(t->elem, first);
        for (int i = 1; i < init->items.len; i++) {
            Expr *row = init->items.data[i];
            if (row->kind != E_INIT || !row->bracket || row->items.len != first->items.len)
                error_at(row->pos, "every row of an array of arrays has the count of the first, %d, which C needs "
                                   "in the type",
                         first->items.len);
        }
    }
}

/* The type of [a, b, ...] (#48): T[N] where every item is a T kelvinc
   sees (a literal, a bool, a seen value, or a nested list of one type),
   none designated; NULL otherwise */
/* the type of e as an element of a literal whose type is inferred (#746):
   a value of it, of the plain type where e is read through const, q[0] of
   a const i64^ or a p:i64^ const, or is a volatile's, as a variable
   inferred of it is (#738) */
static Type *element_type(Expr *e, Pos pos) {
    Type *t = inferred_type(e, pos);
    return t ? own_unqualified(t) : NULL;
}

static Type *list_type(Expr *e, Pos pos) {
    if (!e->bracket || !e->items.len)
        return NULL;
    Type *elem = NULL;
    for (int i = 0; i < e->items.len; i++) {
        if (e->designators.data[i])
            return NULL;
        Expr *x = e->items.data[i];
        Type *t = x->kind == E_INIT ? list_type(x, pos) : element_type(x, pos);
        if (!t || (elem && strcmp(kelvin_type(elem), kelvin_type(t))))
            return NULL;
        elem = elem ? elem : t;
    }
    Type *a = xcalloc(1, sizeof *a);
    a->kind = T_ARRAY;
    a->pos = pos;
    a->elem = elem;
    a->size = new_expr(E_LITERAL, pos);
    a->size->text = strfmt("%d", e->items.len);
    return a;
}

/* Is a name all ASCII (#385)? */
static bool ascii_name(const char *s) {
    for (; *s; s++)
        if ((unsigned char)*s >= 0x80)
            return false;
    return true;
}

/* Does the program declare the name, as a variable, a function or a type? */
static bool name_known(const char *s) {
    return binding_index(s) >= 0 || function_named(s) || lookup_type(s);
}

/* a name past ASCII that the program has not declared where it is used
   (#385), which C could not have: Kelvin's error, as C's would be of one
   of ASCII, with the one that differs from it by a variation selector,
   U+FE0F, where the program declares that */
static void reject_unknown_name(Token *t) {
    if (name_known(t->text))
        return;
    const char *near = NULL;
    size_t n = strlen(t->text);
    char *with = strfmt("%s\xef\xb8\x8f", t->text);
    char *without = xstrdup(t->text);
    for (char *q; (q = strstr(without, "\xef\xb8\x8f")) || (q = strstr(without, "\xef\xb8\x8e"));)
        memmove(q, q + 3, strlen(q + 3) + 1);
    if (name_known(with))
        near = with;
    else if (strlen(without) != n && name_known(without))
        near = without;
    if (near)
        error_at(t->pos, "'%s' is not known, but '%s', which differs from it by a variation selector, U+FE0F, is",
                 t->text, near);
    error_at(t->pos, "'%s' is not known: declare it before it is used", t->text);
}

/* the type of arithmetic of literals alone (#385), "i64" or "f64", as a
   literal's, "f64" where any is one; NULL of anything else: digits, -,
   +, ~, the binary arithmetic and bitwise operators, parentheses */
static const char *literal_arithmetic(Expr *e) {
    if (e->kind == E_LITERAL)
        return isdigit((unsigned char)e->text[0]) || e->text[0] == '.' ? literal_type(e) : NULL;
    if (e->kind == E_PREFIX && (!strcmp(e->op, "-") || !strcmp(e->op, "+") || !strcmp(e->op, "~")))
        return literal_arithmetic(e->a);
    if (e->kind != E_BINARY)
        return NULL;
    static const char *ops[] = {"+", "-", "*", "/", "%", "<<", ">>", "&", "|", "~", NULL};
    bool op = false;
    for (int i = 0; ops[i]; i++)
        op = op || !strcmp(e->op, ops[i]);
    const char *a = op ? literal_arithmetic(e->a) : NULL, *b = a ? literal_arithmetic(e->b) : NULL;
    if (!b)
        return NULL;
    return !strcmp(a, "f64") || !strcmp(b, "f64") ? "f64" : "i64";
}

/* the integer literals of arithmetic of literals, each made an i64, so
   that C reckons 65536 * 65536 in 64 bits, as the i64 it infers (#385) */
static void widen_literals(Expr *e) {
    if (e->kind == E_LITERAL && literal_type(e) && !strcmp(literal_type(e), "i64")) {
        Expr *lit = xcalloc(1, sizeof *lit);
        *lit = *e;
        lit->paren = false;
        e->kind = E_CAST;
        e->a = lit;
        e->type = base_type("i64", e->pos);
        e->text = NULL;
        e->paren = true;
        return;
    }
    if (e->kind == E_PREFIX || e->kind == E_BINARY) {
        widen_literals(e->a);
        if (e->kind == E_BINARY)
            widen_literals(e->b);
    }
}

static Type *inferred_type(Expr *e, Pos pos) {
    if (e->kind == E_INIT)
        return list_type(e, pos);
    if (e->kind == E_STRING) /* a string literal is a cstr (#52) */
        return cstr_type(pos);
    if (e->kind == E_FUNC && has_local_size(e->type))
        return NULL; /* a length that names a parameter needs a written type */
    if (e->kind == E_CAST || e->kind == E_FUNC || is_range_literal(e)) /* a range is a Range<T> (#373) */
        return e->type;
    if (seen_bool(e))
        return base_type("bool", pos);
    if (e->kind == E_LITERAL && !strcmp(e->text, "nowhere")) {
        Type *t = xcalloc(1, sizeof *t);
        t->kind = T_PTR;
        t->pos = pos;
        t->elem = base_type("any", pos);
        return t;
    }
    const char *lit = literal_type(e);
    if (lit)
        return base_type(lit, pos);
    if (e->kind == E_BINARY && (lit = literal_arithmetic(e))) { /* 1.0 / 0.0, 60 * 60 (#385) */
        if (!strcmp(lit, "i64"))
            widen_literals(e);
        return base_type(lit, pos);
    }
    /* any other value whose type kelvinc sees (#47): a Kelvin function's
       or method's result, a variable, a field, p^, a[i], &x, a compound
       literal, a template's text; but not arithmetic, whose type is C's
       promotion of its operands, and not what only C sees */
    if (e->kind == E_BINARY || e->kind == E_POSTFIX || (e->kind == E_PREFIX && strcmp(e->op, "&")))
        return NULL;
    /* as overloading sees it (#41): &x of a let points to const, a character
       is a u8, an enumerator its enum, sizeof a size_t; a ?: only between
       two values of one type */
    Type *t = e->kind == E_TERNARY ? value_type(e) : arg_type(e);
    if (t && t->kind == T_ARRAY && e->kind == E_COMPOUND)
        return t; /* ([i32])[1, 2, 3] and [T](n) declare the array itself (#49) */
    if (t && t->kind == T_ARRAY) { /* an array is not copied: the pointer C makes of it */
        Type *p = xcalloc(1, sizeof *p);
        p->kind = T_PTR;
        p->pos = pos;
        p->elem = t->elem;
        return p;
    }
    return t;
}

/* name: type [= init], or (for variables) name = init with the type
   inferred from init */
/* names starting with _kv_ are kelvinc's, in the C it writes (#32, #38),
   and kv_ ones its runtime's */
/* a token of a module of the prelude (#504), built by --prelude, or of its
   header, M.kh: their helpers are the runtime's, kv_rx_compile */
static bool prelude_token(Token *t) {
    static const char *files[] = {"RegExp.k", "RegExp.kh", "UnicodeData.k", "UnicodeData.kh", "BigInt.k", "BigInt.kh", NULL};
    if (prelude_mode)
        return true;
    const char *slash = t->pos.file ? strrchr(t->pos.file, '/') : NULL;
    const char *base = slash ? slash + 1 : t->pos.file;
    for (int i = 0; base && files[i]; i++)
        if (!strcmp(base, files[i]))
            return true;
    return false;
}

static void reject_kv_name(Token *t) {
    if (t->kind == TK_IDENT && !strncmp(t->text, KV_OWN, strlen(KV_OWN)))
        return; /* the program's own type of a prelude's name (#600), so named by main.c, which lets no program write one */
    if (t->kind == TK_IDENT && !strncmp(t->text, "_kv_", 4))
        error_at(t->pos, "names starting with _kv_ are kelvinc's own, in the C it writes: rename '%s'", t->text);
    if (t->kind == TK_IDENT && !runtime_mode && !prelude_token(t) && /* the runtime's own file names them (#289, #504) */
        (!strncmp(t->text, "kv_", 3) || !strncmp(t->text, "KV_", 3) || !strcmp(t->text, "KELVIN_PRELUDE_H")))
        error_at(t->pos, "names starting with kv_ or KV_ are kelvinc's runtime's: rename '%s'", t->text);
}

/* [T](n) of a count C computes at run time is a VLA that is zero-filled
   after its declaration, which a let, const in C, cannot be (#49) */
/* an array of owners, as a variable, waits for its own change (#54) */
static void reject_owner_array(Var *v) {
    if (v->type && v->type->kind == T_ARRAY && is_owner(v->type->elem))
        error_at(v->pos, "an array of owners is not here yet: a struct may hold them");
}

static void reject_owner_array(Var *v);
static void reject_let_vla(Var *v, int let) {
    Expr *z = v->init;
    if (let && z && z->kind == E_COMPOUND && !z->a && v->type && v->type->kind == T_ARRAY && v->type->size &&
        v->type->size->kind != E_LITERAL)
        error_at(v->pos, "'%s' is a let of a count computed at run time, which C cannot fill: write 'var %s'", v->name,
                 v->name);
}

static Var *parse_var(bool with_init, int let) {
    Var *v = xcalloc(1, sizeof *v);
    v->pos = peek()->pos;
    reject_kv_name(peek());
    v->name = expect_ident("a name");
    char *what = strfmt("'%s'", v->name);
    if (with_init && (is_p(peek(), "=") || is_p(peek(), ":="))) {
        Token *op = advance();
        /* in scope from here, as in C, so the initializer sees it, as in
           `let point: i16 = sizeof(point)`; its type is filled in below */
        declare_binding(v->name, NULL, let);
        int bound_at = scope_types.len - 1; /* the initializer may bind temporaries after it (#187) */
        v->init = parse_initializer();
        v->type = inferred_type(v->init, v->pos);
        if (v->type) /* a value read through const, s[0] of a cstr or p^ of a let's address, is a value: the variable
                        inferred of it is of the plain type, which a var changes (#738); what a pointer points to keeps
                        its const */
            v->type = own_unqualified(v->type);
        reject_unfit_literal(v->init, v->type); /* let x = 18446744073709551615, an i64 (#678) */
        reject_let_vla(v, let);
        reject_owner_copy(v->init, v->type, v->init->pos);
        reject_owner_array(v);
        scope_types.data[bound_at] = v->type;
        if (!v->type && v->init->kind == E_FUNC)
            error_at(v->pos, "'%s' needs a type: in %s, an array length names a parameter, which a function type "
                             "cannot carry; write a type without it, as in a pointer",
                     v->name, kelvin_type(v->init->type));
        if (!v->type && v->init->kind == E_CALL && v->init->op && !strcmp(v->init->op, "await")) /* (#312) */
            error_at(v->init->pos, "this Task has no value, as its function has no result: await it alone, as a line "
                                   "of its own");
        if (!v->type)
            error_at(v->pos,
                     "'%s' needs a type: write '%s:T = ...' (or '%s:T := ...' for a reference); Kelvin infers a type "
                     "from literals, bools, values written 'v:T', 'v as T' or 'T(v)', anonymous functions that write "
                     "their parameters, and values whose type it sees, not from arithmetic or what only C sees",
                     v->name, v->name, v->name);
        check_assign_op(op->text, v->type, what, op->pos, v->init);
        return v;
    }
    expect_p(":");
    if (!with_init && peek()->kind == TK_IDENT && !strcmp(peek()->text, "lent") &&
        (peek2()->kind == TK_IDENT || peek2()->kind == TK_KEYWORD || is_p(peek2(), "{") || is_p(peek2(), "$"))) {
        advance(); /* b:lent T (#510): an owner its caller keeps, as an operator's (#501) */
        v->lent_written = true;
    }
    v->type = parse_type();
    if (with_init) /* a declaration: in scope before its initializer */
        declare_binding(v->name, v->type, let);
    if (with_init)
        reject_owner_array(v);
    if (with_init && (is_p(peek(), "=") || is_p(peek(), ":="))) {
        Token *op = advance();
        check_assign_op(op->text, v->type, what, op->pos, NULL);
        /* a function type types an anonymous function (#32) */
        computed_decl = true;
        computed_decl_pos = peek()->pos;
        v->init = parse_initializer_for(v->type);
        computed_decl = false;
        if (v->type && v->type->kind == T_ARRAY && counts_var(v->type) &&
            (v->init->kind == E_INIT || v->init->kind == E_STRING || (v->init->kind == E_COMPOUND && v->init->a)))
            /* var v:[i64](n) = [1, 2, 3] of a var's n (#779): kc's sentence, where it was C's error, variable-sized
               object may not be initialized; zeros, [i64](n), are taken */
            error_at(v->init->pos, "an array of a count computed at run time takes no elements in C: give them one "
                                   "by one, a[i] = ...");
        count_items(v->type, v->init);
        reject_let_vla(v, let);
        v->init = string_of_literal(drop_cstr(v->init, v->type), v->type); /* a literal into a String (#70) */
        v->init = optional_of(v->init, v->type, v->init->pos); /* a T into a T? (#72) */
        reject_owner_copy(v->init, v->type, v->init->pos);
        reject_record_mismatch(v->init, v->type, v->init->pos);
        Type *at = v->type && v->type->kind == T_TYPEOF && v->type->elem ? v->type->elem : v->type; /* a b.type's too (#767) */
        array_shape(v->init, at, strfmt("'%s' is", v->name), v->init->pos); /* zeros and a compound literal of its shape (#773) */
        if (at && at->kind == T_ARRAY && v->init->kind != E_INIT) /* var a:[i64](3) = 5, where C said an array takes a list (#741) */
            member_value(v->init, at, strfmt("'%s' is", v->name), v->init->pos);
        check_typed_value(v->init, v->type, strfmt("'%s' is", v->name), v->init->pos); /* (#255) */
        reject_owner_array(v);
        pick_overload(v->init, v->type);
    } else if (with_init && parsing_fn && v->type && v->type->kind == T_ARRAY && !v->type->size) {
        /* var v:[i64], no count and no value (#762): C's error, definition of variable with array type needs an
           explicit size or an initializer; kc's sentence */
        bare_tags = true;
        char *w = kelvin_type(v->type), *e = kelvin_type(v->type->elem);
        bare_tags = false;
        error_at(v->pos, "%s takes its count from its elements: write [%s](N), or the elements", w, e);
    }
    return v;
}

/* parameter k of a function: `_:T` is unnamed (#388), as C's `f(int)`,
   a name of kelvinc's own that the body cannot spell, so that `_` may
   stand for several parameters and none is read */
/* the words of a lent parameter's errors: an operator's operand (#501), or
   a function's or a method's parameter written b:lent T (#510) */
static const char *lent_words(bool what) {
    bool op = parsing_fn && parsing_fn->op;
    return what ? (op ? "an operand" : "a value") : (op ? "the operator" : "this function");
}

/* b:lent T (#510): lent its caller's owner, as an operator's are (#501);
   for an owner alone, and a let */
static bool lent_param(Var *p, bool mutable) {
    if (!p->lent_written)
        return false;
    if (mutable)
        error_at(p->pos, "'%s' is lent, its caller's, and cannot change: 'var' asks for one of its own, a copy, "
                         "which 'lent' is not",
                 p->name);
    if (!is_owner(param_type(p->type)))
        error_at(p->pos, "'lent' is for an owner, a String, a Bytes, an Array, a Dictionary, a Set or a struct that "
                         "owns: %s is given as it is",
                 kelvin_type(param_type(p->type)));
    return true;
}

static Var *parse_param(int k) {
    Var *p = parse_var(false, LET_NONE);
    if (!strcmp(p->name, "_"))
        p->name = strfmt("_kv_arg%d", k);
    return p;
}

/* let|var name[: type] [= or := init] {, ...} (#27): each name is in
   scope after its declarator. A let is C's const, so it needs a value,
   except in an extern declaration. */
static void parse_var_one(List *out, bool is_let, const char *storage) {
    Var *v = parse_var(true, is_let ? LET_VALUE : LET_NONE); /* declares it */
    v->is_let = is_let;
    if (is_let && !v->init && !(storage && !strcmp(storage, "extern")))
        error_at(v->pos, "a let needs a value: write 'let %s = ...', or 'var %s' if it changes later", v->name,
                 v->name);
    list_push(out, v);
}

/* alignas(N) or alignas(T) (#396), C23's name, before a declaration of a
   variable or a member, which each of its names takes; spent where a
   declaration takes it, else an error at the next */
static Expr *align_next;
static Type *align_type_next;
static Token *align_tok;
static bool align_used;

static void parse_alignas(void) {
    if (is_kw(peek(), "_Alignas"))
        error_at(peek()->pos, "'_Alignas' is C11's spelling: Kelvin writes alignas(N) or alignas(T) before the "
                              "declaration");
    if (!is_kw(peek(), "alignas"))
        return;
    if (align_next || align_type_next)
        error_at(peek()->pos, "'alignas' is written once");
    align_tok = advance();
    if (paren_type_ahead(true)) {
        advance();
        align_type_next = parse_type();
    } else {
        expect_p("(");
        align_next = parse_conditional();
        unsigned long long n;
        bool neg;
        if (int_literal_value(align_next, &n, &neg) && (neg || !n || (n & (n - 1))))
            error_at(align_next->pos, "an alignment is a power of two, as C's: 1, 2, 4, 8, 16, ...");
    }
    expect_p(")");
    align_used = false;
}

static void end_alignas(void) {
    if ((align_next || align_type_next) && !align_used)
        error_at(align_tok->pos, "'alignas' is for a variable or a member: 'alignas(16) var buf:[u8](64)'");
    align_next = NULL;
    align_type_next = NULL;
    align_used = false;
}

static void parse_var_list(List *out, bool is_let, const char *storage) {
    Expr *ae = align_next; /* (#396): each name takes it */
    Type *at = align_type_next;
    align_used = true;
    int from = out->len;
    do
        parse_var_one(out, is_let, storage);
    while (accept_p(","));
    for (int i = from; i < out->len; i++) {
        ((Var *)out->data[i])->align = ae;
        ((Var *)out->data[i])->align_type = at;
    }
}

/* thread_local before or after static or extern (#641): each thread its
   own of the variable, C's _Thread_local, which the declaration takes */
static bool thread_next;
static Token *thread_tok;

static void parse_thread_local(void) {
    if (peek()->kind == TK_IDENT && !strcmp(peek()->text, "thread_local") &&
        (is_kw(peek2(), "var") || is_kw(peek2(), "let") || is_kw(peek2(), "static") || is_kw(peek2(), "extern"))) {
        if (thread_next)
            error_at(peek()->pos, "'thread_local' is written once");
        thread_tok = advance();
        thread_next = true;
    }
}

/* a variable thread_local makes its thread's own (#641): of no owner,
   which a thread's end would not free, and of a value C initializes */
static void take_thread_local(Var *v) {
    if (!thread_next)
        return;
    if (v->type && is_owner(v->type))
        error_at(v->pos, "a thread_local holds no owner (#641): '%s' is %s, which no thread's end frees; keep a "
                         "pointer to one, or give each Task its own",
                 v->name, kelvin_type(v->type));
    if (v->first_use)
        error_at(v->pos, "a thread_local's value is one C initializes, a constant (#641): '%s' is given its value "
                         "at its first use otherwise; give it one, or set it in each thread",
                 v->name);
    v->thread_local = true;
}

static const char *parse_storage(void) {
    parse_thread_local();
    const char *storage = NULL;
    if (accept_kw("static"))
        storage = "static";
    else if (accept_kw("extern"))
        storage = "extern";
    parse_thread_local();
    return storage;
}

/* inline let f(...) (#392): C's static inline, the function parse_fn_tail
   reads next, `inline` written before or after static */
static bool inline_next;
static Token *inline_tok;

static void parse_inline(void) {
    if (!is_kw(peek(), "inline"))
        return;
    if (inline_next)
        error_at(peek()->pos, "'inline' is written once");
    inline_tok = advance();
    inline_next = true;
}

/* the storage of a declaration with its inline (#392), which only a function
   defined here takes */
static const char *parse_storage_inline(void) {
    if (inline_next)
        error_at(inline_tok->pos, "'inline' is for a function, a method or an operator");
    end_alignas();
    parse_alignas(); /* alignas(16) var buf:[u8](64) (#396), before or after static */
    parse_inline();
    const char *storage = parse_storage();
    parse_inline();
    parse_alignas();
    if (inline_next && storage && !strcmp(storage, "extern"))
        error_at(inline_tok->pos, "an extern function is defined elsewhere: 'inline' is for one defined here");
    if (inline_next && !is_kw(peek(), "let") && !is_kw(peek(), "var"))
        error_at(inline_tok->pos, "'inline' is for a function, a method or an operator: 'inline let f(...) { ... }'");
    return storage;
}

/* ---------- statements ---------- */

static Stmt *parse_stmt(void);

/* typedef is C's, which Kelvin has not: its typealias names a type anew
   (#149), so a typedef says so (#294) */
static void reject_typedef(Token *t) {
    if ((t->kind == TK_KEYWORD || t->kind == TK_IDENT) && !strcmp(t->text, "typedef"))
        error_at(t->pos, "'typedef' is C's: Kelvin names a type anew with typealias, 'typealias A = T', at the top "
                         "level (#294)");
}

/* Report C-style declarations at the start of a statement or a `for`
   initializer, with their Kelvin spelling:

     i32 * r = &x;    struct pt *p;    size_t n = 0;    const u8 *s;
     size_t a[3];     static size_t m;  size_t f(void);  FILE **pp;

   As Kelvin these would be discarded multiplications or juxtaposed names,
   but C reads the ones that start with a typedef name as declarations.
   `T ~ b = 0` is caught too: Kelvin's `~` prints as `^`, which Apple's
   clang reads as a block-pointer declarator. Only shapes that end the
   statement (`;`, `,` or `=` after the declarator) are reported, so
   `n * f(x) == 4 || g();` is still an expression. */
/* C's `T (*name)(...)` or `T *(*name)(...)` at token i: a pointer to a
   function, which Kelvin writes `name:(...):T` (#31); `how` is "var "
   where a declaration starts with var */
static void reject_c_fn_pointer(int i, const char *how) {
    int k = i;
    while (is_qualifier(&toks[k]))
        k++;
    if (is_kw(&toks[k], "struct") || is_kw(&toks[k], "union") || is_kw(&toks[k], "enum"))
        k++;
    if ((toks[k].kind != TK_IDENT && !is_base_word(&toks[k])) || kelvin_for_c_word(&toks[k]))
        return;
    const char *type = toks[k++].text;
    Buf stars = {0};
    buf_puts(&stars, "");
    for (; is_p(&toks[k], "*"); k++)
        buf_puts(&stars, "^");
    if (is_p(&toks[k], "(") && is_p(&toks[k + 1], "*") && toks[k + 2].kind == TK_IDENT && is_p(&toks[k + 3], ")") &&
        is_p(&toks[k + 4], "("))
        error_at(toks[i].pos, "'%s' looks like a C function-pointer declaration: write '%s%s:(...):%s%s' (#31)",
                 toks[k + 2].text, how, toks[k + 2].text, type, stars.buf);
}

/* Does a statement end before token i, which is on a new line and cannot
   go on with it, or is a `}` or the end of the file (#35)? */
static bool statement_ends_at(int i) {
    Token *t = &toks[i];
    if (is_p(t, "}") || t->kind == TK_EOF || t->kind == TK_FILE_END)
        return true;
    return line_break(t - 1, t) &&
           (!continues_expression(t) || (is_p(t, "(") && at_statement_level()) || self_statement_at(i));
}

static void reject_c_declaration(void) {
    reject_c_fn_pointer(cur, "var ");
    int i = cur;
    Pos pos = toks[i].pos;
    const char *storage = NULL;
    if (is_kw(&toks[i], "static") || is_kw(&toks[i], "extern") || is_kw(&toks[i], "register") ||
        is_kw(&toks[i], "auto"))
        storage = toks[i++].text;
    bool base_const = false, base_volatile = false;
    for (; is_qualifier(&toks[i]); i++)
        *(is_kw(&toks[i], "const") ? &base_const : &base_volatile) = true;
    char *type;
    if (is_kw(&toks[i], "struct") || is_kw(&toks[i], "union") || is_kw(&toks[i], "enum")) {
        if (toks[i + 1].kind != TK_IDENT)
            return;
        type = strfmt("%s %s", toks[i].text, toks[i + 1].text);
        i += 2;
    } else if (toks[i].kind == TK_IDENT || is_base_word(&toks[i])) {
        static const char *statement_words[] = {"__attribute__", "_Pragma", NULL};
        for (int k = 0; statement_words[k]; k++)
            if (!strcmp(toks[i].text, statement_words[k]))
                return;
        if (is_maker(&toks[i]) && is_p(&toks[i + 1], "("))
            return;
        type = toks[i].text;
        i++;
    } else {
        return;
    }
    for (; is_qualifier(&toks[i]); i++)
        *(is_kw(&toks[i], "const") ? &base_const : &base_volatile) = true;
    Buf suffix = {0};
    buf_puts(&suffix, "");
    bool block = false;
    while (is_p(&toks[i], "*") || is_p(&toks[i], "**")) { /* `**`, a power's token since #380, is two here */
        buf_puts(&suffix, is_p(&toks[i], "**") ? "^^" : "^");
        for (i++; is_qualifier(&toks[i]); i++)
            buf_printf(&suffix, " %s", toks[i].text);
    }
    if (!suffix.len && is_p(&toks[i], "~")) {
        block = true;
        i++;
    }
    /* the declarator: a name, possibly parenthesized, then (...), [...]
       or ^ suffixes */
    int name_at = i;
    /* T (*f)(...) and T *(*f)(...): a pointer to a function (#31) */
    if (is_p(&toks[i], "(") && is_p(&toks[i + 1], "*") && toks[i + 2].kind == TK_IDENT && is_p(&toks[i + 3], ")") &&
        is_p(&toks[i + 4], "(")) {
        int end = skip_group(i + 4);
        if (is_p(&toks[end], ";") || is_p(&toks[end], ",") || is_p(&toks[end], "="))
            error_at(pos, "'%s' looks like a C function-pointer declaration: write 'var %s:(...):%s%s%s%s' (#31)",
                     toks[i + 2].text, toks[i + 2].text, base_const ? "const " : "", base_volatile ? "volatile " : "",
                     type, suffix.buf);
    }
    if (is_p(&toks[i], "(") && (suffix.len || block)) {
        /* `T * (p) = ...`; without a `*`, `name(x)` is a call (or the
           documented typedef ambiguity) and is left alone */
        int end = skip_group(i);
        for (name_at = i; name_at < end && toks[name_at].kind != TK_IDENT; name_at++)
            ;
        if (name_at == end)
            return;
        i = end;
    } else if (toks[i].kind == TK_IDENT) {
        i++;
    } else {
        return;
    }
    bool function = false, function_pointer = false;
    List dims = {0}; /* each [N] of a C array, as written, for the hint (#49) */
    /* a `(` on the next line starts the next statement (#35) */
    while ((is_p(&toks[i], "(") && !line_break(&toks[i - 1], &toks[i])) || is_p(&toks[i], "[") ||
           is_p(&toks[i], "^")) {
        if (is_p(&toks[i], "^"))
            buf_puts(&suffix, "^");
        if (is_p(&toks[i], "(")) {
            function_pointer = function_pointer || is_p(&toks[i - 1], "^");
            function = true;
        }
        int end = is_p(&toks[i], "^") ? i + 1 : skip_group(i);
        if (is_p(&toks[i], "["))
            list_push(&dims, source_text(i + 1, end - 1));
        i = end;
    }
    /* also `size_t n` at the end of a line or before a `}` (#35) */
    if (!is_p(&toks[i], ";") && !is_p(&toks[i], ",") && !is_p(&toks[i], "=") && !statement_ends_at(i))
        return;
    /* `a * b` and `a ~ b` are expressions where C sees a is no type: a
       Kelvin variable or function (but `a * b = c` is no expression), or
       the one expression a body returns; and where b is declared in this
       block already, C could not declare it again */
    if ((suffix.len || block) && !storage && !base_const && !base_volatile && !strchr(type, ' ') &&
        ((binding_index(type) >= 0 && !is_p(&toks[i], "=")) || returned_statement(cur, i) ||
         (toks[name_at].kind == TK_IDENT && bound_here(toks[name_at].text))))
        return;
    const char *name = toks[name_at].text;
    if (block)
        error_at(pos, "'%s ~ %s' as a statement would be read by C as a block-pointer declaration; "
                      "declarations are written 'var name:type'", type, name);
    char *quals = strfmt("%s%s", base_const ? "const " : "", base_volatile ? "volatile " : "");
    if (function_pointer)
        error_at(pos, "'%s' looks like a C function-pointer declaration: write 'var %s:(...):%s%s' (#31)", name,
                 name, quals, type);
    if (function)
        error_at(pos, "functions are declared at the top level as 'let %s(...):%s%s%s'", name, quals, type, suffix.buf);
    char *spelled = strfmt("%s%s%s", quals, type, suffix.buf);
    for (int k = dims.len - 1; k >= 0; k--) /* int a[2][3] is [[i32](3)](2) (#49) */
        spelled = strfmt("[%s]%s%s%s", spelled, *(char *)dims.data[k] ? "(" : "", (char *)dims.data[k],
                         *(char *)dims.data[k] ? ")" : "");
    error_at(pos, "declarations are written 'var name:type', as in '%s%svar %s:%s'", storage ? storage : "",
             storage ? " " : "", name, spelled);
}

static Stmt *new_stmt(StmtKind kind, Pos pos) {
    Stmt *s = xcalloc(1, sizeof *s);
    s->kind = kind;
    s->pos = pos;
    return s;
}

/* #import, of a C header or a Kelvin file (#40), is for the top level;
   #inline C (#197) for the top level and a function's blocks (#198) */
static void reject_inner_import(void) {
    if (peek()->kind == TK_IMPORT || peek()->kind == TK_IMPORT_K)
        error_at(peek()->pos, "#import is for the top level of a file, outside functions, structs and blocks");
    if (peek()->kind == TK_INLINE_C)
        error_at(peek()->pos, "#inline C is for the top level of a file and a function's blocks, outside structs, "
                              "unions and enums");
}

/* the statements of a block whose `{` (t) has been read, and its `}` */
/* What is moved out is kept by the path that moved it (#605), where one
   list of the names served every path: the branches of an if and the
   cases of a switch are not both run, so what one moved is not moved in
   the other, and after them a name is moved where any path that goes on
   moved it; a block that ends in a return goes on nowhere. Its copies,
   put back and added: */
typedef struct {
    void **flags;
    int len;
} Moved;

static Moved moved_now(void) {
    Moved m = {xmalloc(sizeof(void *) * (size_t)(scope_moved.len + 1)), scope_moved.len};
    memcpy(m.flags, scope_moved.data, sizeof(void *) * (size_t)m.len);
    return m;
}

static void moved_back(Moved m) {
    for (int i = 0; i < m.len && i < scope_moved.len; i++)
        scope_moved.data[i] = m.flags[i];
}

static void moved_add(Moved m) {
    for (int i = 0; i < m.len && i < scope_moved.len; i++)
        if (m.flags[i])
            scope_moved.data[i] = m.flags[i];
}

static void moved_into(Moved *all) { /* what is moved now, added to all */
    for (int i = 0; i < all->len && i < scope_moved.len; i++)
        if (scope_moved.data[i])
            all->flags[i] = scope_moved.data[i];
}

/* the switch being read: what was moved when it began, and in a case of
   it that goes on to what follows the switch; the kind of the statement
   read last in a block, a return before a case's label ending that case */
static Moved switch_began, switch_after;
static bool in_switch_moves;
static int last_stmt_kind = -1;

/* a case's or the default's label: the case before it is over. What it
   moved goes on after the switch unless it ended in a return, and this
   case begins as the switch did, or as the one before left it where that
   ended in fallthrough */
static void case_begins(bool fell) {
    if (!in_switch_moves)
        return;
    if (last_stmt_kind != S_RETURN)
        moved_into(&switch_after);
    if (!fell)
        moved_back(switch_began);
}

static Stmt *parse_block_rest(Token *t) {
    Stmt *s = new_stmt(S_BLOCK, t->pos);
    /* a block that ends in a return is left by it, so what it moved is
       not moved for what follows the block, which is reached only where
       the block was not entered (#605): if c { return s } and then s */
    Moved began = moved_now();
    int outer = began.len;
    void **before = began.flags;
    open_scope();
    block_depth++;
    int depth = expr_depth, pending = moves_pending.len;
    expr_depth = 0; /* its statements are expressions of their own (#500) */
    while (!is_p(peek(), "}")) {
        if (peek()->kind == TK_EOF || peek()->kind == TK_FILE_END)
            error_at(t->pos, "unterminated block");
        if (peek()->kind != TK_INLINE_C) /* a statement of a function's (#198) */
            reject_inner_import();
        list_push(&s->stmts, parse_stmt());
        last_stmt_kind = ((Stmt *)s->stmts.data[s->stmts.len - 1])->kind;
    }
    expr_depth = depth;
    moves_pending.len = pending;
    block_depth--;
    close_scope();
    if (s->stmts.len && ((Stmt *)s->stmts.data[s->stmts.len - 1])->kind == S_RETURN && scope_moved.len >= outer)
        memcpy(scope_moved.data, before, sizeof(void *) * (size_t)outer);
    free(before);
    advance();
    return s;
}

static Stmt *parse_block(void) { return parse_block_rest(expect_p("{")); }

/* The end of a statement or a declaration: a `;`, or a new line, a `}`
   or the end of the file after it, as in Swift (#35) */
static void end_statement(void) {
    if (accept_p(";") || is_p(peek(), "}") || peek()->kind == TK_EOF || peek()->kind == TK_FILE_END || newline_before())
        return;
    if (cur == trailing_end)
        error_at(peek()->pos, "expected ';' or a new line after the trailing function, before what follows");
    if (is_p(peek(), ")") || is_p(peek(), "]")) { /* one too many: (a + 1)) * 2 (#555) */
        const char *opener = is_p(peek(), ")") ? "(" : "[";
        char *open = xmalloc((size_t)cur + 1);
        int depth = 0;
        for (int i = 0; i < cur; i++) {
            if (is_p(&toks[i], "{") || is_p(&toks[i], "(") || is_p(&toks[i], "["))
                open[depth++] = toks[i].text[0];
            else if ((is_p(&toks[i], "}") || is_p(&toks[i], ")") || is_p(&toks[i], "]")) && depth > 0)
                depth--;
        }
        bool alone = depth == 0 || open[depth - 1] != opener[0];
        free(open);
        if (alone)
            error_at(peek()->pos, "%s closes nothing: no '%s' is open here", desc(peek()), opener);
    }
    error_at(peek()->pos, "expected ';' or a new line before %s", desc(peek()));
}

/* ---------- anonymous functions (#32) ---------- */

static Decl *new_decl(DeclKind kind, Pos pos, const char *storage);

static bool is_in(Token *t) { return t->kind == TK_IDENT && !strcmp(t->text, "in"); }

/* the index just past the type that starts at token i, a function type
   included, or -1 */
static int any_type_end(int i) {
    int dot = typeof_at(i);
    if (dot >= 0)
        return type_suffix_end(dot + 2); /* after ':', v.type is the type (#34) */
    if (!is_p(&toks[i], "("))
        return type_shape_end(i);
    int j = skip_group(i);
    return is_p(&toks[j], ":") ? any_type_end(j + 1) : j;
}

/* Does the `{` at token i open an anonymous function that writes its
   parameters, as in `{ (a:i32, b:i32):bool in ... }`? It does when `in`
   follows the parameters and the result type. Without the `in`, the
   shapes (a:T), (var a:T) and () still say so, unless an expression can
   go on there, as in the initializer items `(n:u8):i64,` (n annotated
   twice) and `(n:i64) * 2`. */
static bool signature_ahead(int i) {
    if (!is_p(&toks[i], "{") || !is_p(&toks[i + 1], "("))
        return false;
    int j = skip_group(i + 1);
    if (is_p(&toks[j], ":"))
        j = any_type_end(j + 1);
    if (j < 0)
        return false;
    if (is_in(&toks[j]))
        return true;
    Token *f = &toks[i + 2];
    bool shape = is_p(f, ")") || is_kw(f, "var") || (f->kind == TK_IDENT && is_p(&toks[i + 3], ":"));
    return shape && !continues_expression(&toks[j]) && !is_p(&toks[j], "}") && !is_p(&toks[j], ";");
}

/* the type that argument k of a call to `callee` takes, where kelvinc
   can see it: a Kelvin function's parameter, or a function value's */
static Type *call_param_type(Expr *callee, int k) {
    if (callee->kind == E_IDENT && !lookup_type(callee->text) && function_named(callee->text)) {
        /* the type all the overloads that have parameter k agree on (#41) */
        List all = overloads_of(callee->text, NULL);
        Type *t = NULL;
        for (int i = 0; i < all.len; i++) {
            Decl *f = all.data[i];
            if (k >= f->params.len)
                continue;
            Type *u = ((Var *)f->params.data[k])->type;
            if (t && strcmp(kelvin_type(unqualified(t)), kelvin_type(unqualified(u))))
                return NULL;
            t = u;
        }
        return t;
    }
    Type *t = value_type(callee);
    return t && t->kind == T_FUNC && k < t->params.len ? t->params.data[k] : NULL;
}

/* how many arguments a call to callee takes, where kelvinc sees a
   function that is not variadic; -1 otherwise */
static int call_arity(Expr *callee) {
    if (callee->kind == E_IDENT && !lookup_type(callee->text) && function_named(callee->text)) {
        /* the most any overload takes (#41) */
        List all = overloads_of(callee->text, NULL);
        int n = 0;
        for (int i = 0; i < all.len; i++) {
            Decl *f = all.data[i];
            if (f->variadic)
                return -1;
            n = f->params.len > n ? f->params.len : n;
        }
        return n;
    }
    Type *t = value_type(callee);
    return t && t->kind == T_FUNC && !t->variadic ? t->params.len : -1;
}

/* the method that recv.name(...) calls: the one of recv's type, or when
   kelvinc cannot see that type, the only method so named */
static Decl *method_named(Expr *recv, const char *name) {
    Type *rt = value_type(recv);
    if (!rt)
        rt = arg_type(recv); /* 1.0.i, (-1.0).i (#148): a literal's own type, f64 */
    if (rt && rt->kind != T_BASE) /* a pointer, an array, a function: no method of the program is on it (#179) */
        return NULL;
    bool seen = rt && rt->kind == T_BASE;
    Decl *found = NULL;
    int n = 0;
    for (int i = 0; i < functions.len; i++) {
        Decl *d = functions.data[i];
        if (!d->recv || d->setter || strcmp(d->name, name) || (seen && strcmp(d->recv->name, rt->name)))
            continue;
        if (!found || strcmp(found->recv->name, d->recv->name))
            n++; /* a prototype and its definition are one method */
        found = d;
    }
    return n == 1 ? found : NULL;
}

/* The methods of the name on the receiver's type kelvinc sees, one per
   signature, a definition before its prototype (#158); none where the
   receiver's type is unseen */
static List method_candidates(Expr *recv, const char *name) {
    List out = {0};
    Type *rt = value_type(recv);
    if (!rt)
        rt = arg_type(recv);
    if (!rt || rt->kind != T_BASE)
        return out;
    for (int i = 0; i < functions.len; i++) {
        Decl *d = functions.data[i];
        if (!d->recv || d->setter || d->attribute || d->type_fn || strcmp(d->name, name) || strcmp(d->recv->name, rt->name))
            continue;
        bool seen = false;
        for (int j = 0; j < out.len && !seen; j++) {
            Decl *o = out.data[j];
            if (!strcmp(signature(o), signature(d))) {
                if (d->body)
                    out.data[j] = d;
                seen = true;
            }
        }
        if (!seen)
            list_push(&out, d);
    }
    return out;
}

/* the arguments between the '(' at token i and its ')', counted by the
   commas at their depth: 0 for '()', -1 where no ')' closes it (#168) */
static int call_args_ahead(int i) {
    int depth = 0, args = 0;
    bool any = false;
    for (int k = i + 1; toks[k].kind != TK_EOF && toks[k].kind != TK_FILE_END; k++) {
        Token *t = &toks[k];
        if (is_p(t, "(") || is_p(t, "[") || is_p(t, "{")) {
            depth++;
        } else if (is_p(t, ")") || is_p(t, "]") || is_p(t, "}")) {
            if (depth == 0)
                return any ? args + 1 : 0;
            depth--;
        } else if (depth == 0 && is_p(t, ",")) {
            args++;
        }
        any = true;
    }
    return -1;
}

/* Does a method of the name on the receiver take no argument? (#164) */
static bool method_takes_none(Expr *recv, const char *name) {
    List cands = method_candidates(recv, name);
    for (int i = 0; i < cands.len; i++)
        if (!((Decl *)cands.data[i])->params.len)
            return true;
    return false;
}

/* the type of parameter k for an anonymous argument of a method call
   (#158): among overloads, the one that has a function there, if one does */
static Type *method_param_type(List *cands, Decl *m, int k) {
    if (cands->len > 1) {
        Type *only = NULL;
        int n = 0;
        for (int i = 0; i < cands->len; i++) {
            Decl *d = cands->data[i];
            Type *t = k < d->params.len ? ((Var *)d->params.data[k])->type : NULL;
            if (t && unqualified(t)->kind == T_FUNC) {
                only = t;
                n++;
            }
        }
        if (n == 1)
            return only;
    }
    return m && k < m->params.len ? ((Var *)m->params.data[k])->type : NULL;
}

/* Is t a value kelvinc writes a printer for (#123): a struct, a union or
   an enum with values it sees, an Optional, a Result, an Array, a
   Dictionary or a Set? */
static bool showable(Type *t) {
    Decl *record;
    return t && (is_array_owner(t) || is_dict_owner(t) || is_set_owner(t) || is_range(t) || shown_array(t) ||
                 (type_class(t, &record) == 's' && record));
}

/* Has a value of t no size (#499)? A struct or union of no fields, or of
   fields of no size only, and an array of such; C's sizeof of an array of
   them is 0, so its count is its declared length, not sizeof(a) / sizeof
   a[0], which is 0 / 0 */
static bool zero_size(Type *t) {
    if (t && t->kind == T_TYPEOF)
        t = t->elem;
    if (t && t->kind == T_ARRAY)
        return zero_size(t->elem);
    Decl *r;
    if (type_class(t, &r) != 's' || r->tagged)
        return false;
    for (int i = 0; i < r->members.len; i++) {
        Var *m = r->members.data[i];
        if (!m->type || !zero_size(m->type))
            return false;
    }
    return true;
}

/* a fixed array that print shows as [a, b] (#481): of a known count, and
   not of bytes, whose text is a string's */
static bool shown_array(Type *t) {
    if (!t || t->kind != T_ARRAY || !t->size)
        return false;
    Type *e = t->elem;
    return !(e->kind == T_BASE && !e->is_volatile && (!strcmp(e->name, "u8") || !strcmp(e->name, "i8")));
}

/* x's type as print sees it: an array parameter's declared array, which
   C makes a pointer, else value_type's (#481) */
static Type *shown_value_type(Expr *x) {
    Var *param = x->kind == E_IDENT ? param_named(x->text) : NULL;
    if (param && param->type && param->type->kind == T_ARRAY && param->type->size)
        return param->type;
    return value_type(x);
}

/* the count of x, a shown array, where C's sizeof is not it: a let array
   parameter's declared length, as for x in it walks (#30, #481); NULL
   for sizeof's */
/* whether e, a count, is none C's constant (#779), as kc's constant_count has it: a constant is an integer
   written, sizeof, an enumerator or a name only C sees, and these by a minus and + - * / %. A let's name is none,
   though C may fold a const of a constant: an extension, which kelvinc left to C, the user's answer */
static bool count_var(Expr *e) {
    if (!e)
        return false;
    if (e->kind == E_LITERAL || e->kind == E_SIZEOF_TYPE || e->kind == E_SIZEOF_EXPR)
        return false;
    if (e->kind == E_IDENT) /* an enumerator, or C's own, a macro or a header's constant */
        return !(enumerator_named(e->text) || binding_index(e->text) < 0);
    if (e->kind == E_PREFIX && e->op && (!strcmp(e->op, "-") || !strcmp(e->op, "+")))
        return count_var(e->a);
    if (e->kind == E_BINARY && e->op &&
        (!strcmp(e->op, "+") || !strcmp(e->op, "-") || !strcmp(e->op, "*") || !strcmp(e->op, "/") || !strcmp(e->op, "%")))
        return count_var(e->a) || count_var(e->b);
    return true; /* a call, a member, a conversion: computed */
}

/* whether an array's type t has, at any depth, a count count_var tells */
static bool counts_var(Type *t) {
    for (; t && t->kind == T_ARRAY; t = t->elem)
        if (count_var(t->size))
            return true;
    return false;
}

/* whether a row of an array of arrays, t, has a count that names a local or a parameter, or is a v.type kelvinc
   does not see through (#776): its printer, a C function, could not name the count */
static bool rows_computed(Type *t) {
    for (Type *r = t; r;) {
        if (r->kind == T_TYPEOF) {
            if (!r->elem)
                return true;
            r = r->elem;
        } else if (r->kind == T_ARRAY) {
            if (r->size_local || names_local(r->size))
                return true;
            r = r->elem;
        } else {
            return false;
        }
    }
    return false;
}

static Expr *shown_count(Expr *x) {
    Type *st = shown_value_type(x);
    if (st && st->kind == T_TYPEOF && st->elem)
        st = st->elem;
    if (st && st->kind == T_ARRAY && rows_computed(st->elem)) /* println(g) of a [[i64](n)](2) (#776): C's error before */
        error_at(x->pos, "an array of arrays of a count C computes is not printed whole: print its rows, println(g[i])");
    Var *param = x->kind == E_IDENT ? param_named(x->text) : NULL;
    if (!param || !param->type || param->type->kind != T_ARRAY || !param->type->size)
        return NULL;
    if (!param->is_let)
        error_at(x->pos, "'%s' is a var array parameter, a pointer in C that may have moved: show its elements, as in "
                         "'for i in 0..<n'",
                 param->name);
    if (!length_holds(param->type->size))
        error_at(x->pos, "'%s' is an array parameter whose declared length uses a call, a var or a name that a local "
                         "hides, so it may not be what it was at the call: show its elements, as in 'for i in 0..<n'",
                 param->name);
    return param->type->size;
}

/* print and println show a struct, an enum with values, an Optional, a
   Result, an Array, a Dictionary and a Set by kelvinc's printer of it,
   on one line (#122, #123), and v.pretty indented (#124): each such
   argument becomes a "show" property the codegen writes */
static void print_records_as_text(Expr *call) {
    for (int i = 0; i < call->items.len; i++) {
        Expr *x = call->items.data[i];
        if (x->kind == E_PROPERTY && x->op && !strcmp(x->op, "pretty")) {
            x->op = "show"; /* printed where it stands, indented, not made a String */
            x->type = cstr_type(x->pos);
            continue;
        }
        Type *t = shown_value_type(x);
        if (!showable(t))
            continue;
        if (is_owner(t) && !owner_place(x)) /* held while it prints (#187) */
            x = make_temp(x, "a value that an expression gives is printed once bound: bind it to a variable first");
        Expr *s = new_expr(E_PROPERTY, x->pos);
        s->a = x;
        s->text = "show";
        s->op = "show";
        s->recv_type = shown_array(t) ? own_unqualified(t) : unqualified(t); /* an array stays one (#481) */
        s->type = cstr_type(x->pos);
        s->c = shown_count(x); /* a fixed array's count (#481) */
        call->items.data[i] = s;
    }
}

/* print and println cannot show a function (#31) */
/* print and println of a lazy Sequence (#323), whose values are made as
   they are asked for: its own text would not paste back, and its values'
   would call its function */
static void reject_lazy_text(Expr *x, const char *who) {
    Decl *r = NULL;
    Type *t = value_type(x);
    if (t && type_class(t, &r) == 's' && r && r->lazy)
        error_at(x->pos, "%s cannot show a lazy Sequence, whose values are made only as they are asked for: walk it "
                         "with for, or fold it, as in '.reduce'",
                 who);
}

/* grapheme(c0, c1, ...) and String.fromCodepoints(c0, c1, ...) (#526):
   the prelude's, which take an Array<u32>, of any number of integers are
   its kv_codepoints_string of an array of them as i64, their count and
   whether the first grapheme alone, which checks them all; none is an
   err(empty) */
static bool unicodedata_decl(Decl *d) {
    const char *slash = d->pos.file ? strrchr(d->pos.file, '/') : NULL;
    const char *base = slash ? slash + 1 : d->pos.file;
    return base && (!strcmp(base, "UnicodeData.k") || !strcmp(base, "UnicodeData.kh"));
}

static void codepoints_call(Expr *x) {
    Expr *f = x->a;
    if (f->kind != E_IDENT || !f->text)
        return;
    bool one = !strcmp(f->text, "grapheme");
    if (!one && strcmp(f->text, "String.fromCodepoints"))
        return;
    List cands = overloads_of(f->text, NULL);
    if (!cands.len)
        return;
    for (int i = 0; i < cands.len; i++)
        if (!unicodedata_decl(cands.data[i])) /* a program's own grapheme */
            return;
    if (x->items.len == 1 && is_array_owner(value_type(x->items.data[0])))
        return; /* the Array<u32> */
    Expr *list = new_expr(E_INIT, x->pos);
    list->bracket = true;
    for (int i = 0; i < x->items.len; i++) {
        Expr *v = x->items.data[i];
        Decl *record;
        char c = expr_class(v, &record);
        if (c == 'u' && (int_expr(v) || v->kind == E_SIZEOF_TYPE || v->kind == E_SIZEOF_EXPR))
            c = 'i';
        else if (c == 'u' && float_operand(v))
            c = 'f';
        bool text = is_text_expr(v) || is_string(value_type(v));
        bool known = c != 'u' || seen_bool(v) || bool_shape(v) || v->is_bool || text;
        if (known && c != 'i') {
            Type *at = arg_type(v);
            error_at(v->pos, "%s(...) takes codepoints, integers, or one Array<u32>, and this is %s", f->text,
                     v->is_bool || seen_bool(v) || bool_shape(v) ? "a bool"
                     : text && one ? "text: $\"...\"[0] is its first grapheme, a String"
                     : text        ? "text: $\"...\" is a String of it"
                     : at   ? kelvin_type(at)
                     : c == 'f' ? "a float"
                                : "neither");
        }
        Expr *e = new_expr(E_CAST, v->pos);
        e->type = base_type("i64", v->pos);
        e->paren = true;
        e->a = v;
        list_push(&list->items, e);
        list_push(&list->designators, NULL);
    }
    if (!x->items.len) { /* C has no empty array: one 0, of a count of none */
        Expr *z = new_expr(E_LITERAL, x->pos);
        z->text = "0";
        list_push(&list->items, z);
        list_push(&list->designators, NULL);
    }
    Type *fixed = xcalloc(1, sizeof *fixed);
    fixed->kind = T_ARRAY;
    fixed->pos = x->pos;
    fixed->elem = base_type("i64", x->pos);
    fixed->size = new_expr(E_LITERAL, x->pos);
    fixed->size->text = strfmt("%d", list->items.len);
    Expr *arr = new_expr(E_COMPOUND, x->pos);
    arr->type = fixed;
    arr->a = list;
    Expr *n = new_expr(E_LITERAL, x->pos);
    n->text = strfmt("%d", x->items.len);
    Expr *b = new_expr(E_LITERAL, x->pos);
    b->text = one ? "true" : "false";
    Expr *g = new_expr(E_IDENT, f->pos);
    g->text = "kv_codepoints_string";
    List helper = overloads_of(g->text, NULL);
    if (helper.len != 1)
        error_at(f->pos, "%s(...) of integers is the prelude's UnicodeData's, which has no kv_codepoints_string", f->text);
    g->target = helper.data[0];
    x->a = g;
    x->items = (List){0};
    list_push(&x->items, arr);
    list_push(&x->items, n);
    list_push(&x->items, b);
}

static void check_print_args(Expr *call) {
    if (call->a->kind != E_IDENT || (strcmp(call->a->text, "print") && strcmp(call->a->text, "println")))
        return;
    for (int i = 0; i < call->items.len; i++) {
        Expr *x = call->items.data[i];
        Type *t = value_type(x);
        if (t && t->kind == T_FUNC)
            error_at(x->pos, "%s cannot show a function: a function has no text", call->a->text);
        reject_lazy_text(x, call->a->text);
    }
    print_records_as_text(call);
    /* the prelude's macro counts up to 16 values (P22); beyond, C's error
       would name a pasted token */
    if (call->items.len > 16)
        error_at(((Expr *)call->items.data[16])->pos, "%s takes up to 16 values, and this has %d: write two calls",
                 call->a->text, call->items.len);
}

/* An anonymous function as argument k of call, taking its types from
   the parameter it is passed to when kelvinc can see it; arity is how
   many arguments the call takes, or -1. One inside the parentheses is
   an expression, which may go on, as in `f({ (a:i64):i64 in a }(3))`;
   a trailing one is the argument itself. */
static Expr *anon_arg(Type *param, int arity, int k, Expr *call, bool trailing) {
    if (arity >= 0 && k >= arity) {
        const char *who = call->kind == E_METHOD ? strfmt("'.%s()'", call->text)
                          : call->kind == E_IDENT ? strfmt("'%s'", call->text)
                          : call->kind == E_FIELD && call->a && call->a->kind == E_IDENT
                              ? strfmt("'%s.%s'", call->a->text, call->text)
                              : "this function";
        error_at(peek()->pos, "%s takes %d argument%s, and this anonymous function would be argument %d", who, arity,
                 arity == 1 ? "" : "s", k + 1);
    }
    if (param && param->kind != T_FUNC) {
        Decl *r;
        char c = type_class(param, &r);
        bool aggregate = param->kind == T_ARRAY || (param->kind == T_BASE && (c == 's' || c == 'c'));
        if (!trailing && aggregate && !signature_ahead(cur))
            error_at(peek()->pos, "a list is not a value here: the parameter is %s, so write a compound literal, as "
                                  "in '(%s){...}'",
                     kelvin_type(param), kelvin_type(param));
        if (param->kind != T_TYPEOF && (param->kind != T_BASE || type_class(param, &r) != 'u'))
            error_at(peek()->pos, "an anonymous function cannot be passed here: the parameter is %s, not a function",
                     kelvin_type(param));
        /* a C typedef, which may name a function type */
        pending_note = strfmt("; it is argument %d, whose parameter is %s: is an argument missing?", k + 1,
                              kelvin_type(param));
        param = NULL;
    }
    if (trailing)
        return parse_anon_fn(param);
    fn_at = cur;
    fn_type = param;
    return parse_assign();
}

static Expr *text_in_buffer(Expr *e);
static bool has_effect(Expr *e);

/* Is e an assignment, or a comma list with one? */
static bool is_assignment(Expr *e) {
    if (e->kind != E_BINARY)
        return false;
    if (!strcmp(e->op, ","))
        return is_assignment(e->a) || is_assignment(e->b);
    for (int i = 0; assign_ops[i]; i++)
        if (!strcmp(e->op, assign_ops[i]))
            return true;
    return false;
}

/* Returning text in the function's own buffer (#21) is an error */
/* c ? s : make() of an owner, where one arm is a place and the other a
   value an expression gives (#203): returned, each arm moves out; anywhere
   else one would be freed and the other not, an error once the function
   is read, when what is returned is known */
static void forget_choice(Expr *e) {
    for (int i = 0; i < mixed_choices.len; i += 2)
        if (mixed_choices.data[i] == e) {
            mixed_choices.data[i + 1] = mixed_choices.data[--mixed_choices.len];
            mixed_choices.data[i] = mixed_choices.data[--mixed_choices.len];
            i -= 2;
        }
}

static void reject_mixed_choices(void) {
    if (!mixed_choices.len)
        return;
    Expr *e = mixed_choices.data[0];
    error_at(e->pos, "this ?: chooses between %s, an owner's place, and a value an expression gives, so one would be "
                     "freed and the other not: return it, copy the place with .copy(), or choose with if",
             (char *)mixed_choices.data[1]);
}

/* return b moves a local owner out (O4); a field or an element of one
   cannot go alone, and a borrow of a local owner dies with it (O6);
   return c ? a : b moves whichever arm it gives (#203) */
static void return_owner(Expr *e) {
    if (e->kind == E_TERNARY && !(e->op && !strcmp(e->op, "coalesce")) && is_owner(value_type(e))) {
        forget_choice(e);
        return_owner(e->b);
        return_owner(e->c);
        return;
    }
    if (e->kind == E_IDENT && is_owner(value_type(e))) {
        if (let_kind(e->text) == LET_EACH)
            error_at(e->pos, "'%s' is a value its Array, Dictionary, Optional or Result still owns: return a copy, '%s.copy()'", e->text,
                     e->text);
        if (let_kind(e->text) == LET_LENT) /* (#501, #510) */
            error_at(e->pos, "'%s' is %s its caller keeps, lent to %s: return a copy, '%s.copy()'", e->text,
                     lent_words(true), lent_words(false), e->text);
        int i = binding_index(e->text);
        int globals = scope_marks.len ? (int)(intptr_t)scope_marks.data[0] : scope_names.len;
        if (i >= globals)
            set_moved(e->text, true);
        return;
    }
    if (owner_place(e))
        error_at(e->pos, "an owner is returned as a whole variable, which moves out: a part of one is copied with "
                         ".copy()");
    if (e->kind == E_PREFIX && !strcmp(e->op, "&") && e->a->kind == E_IDENT && is_owner(value_type(e->a))) {
        int i = binding_index(e->a->text);
        int globals = scope_marks.len ? (int)(intptr_t)scope_marks.data[0] : scope_names.len;
        if (i >= globals)
            error_at(e->pos, "a borrow of '%s' is returned, and '%s' is freed when this function returns: return "
                             "'%s' itself, which moves it out",
                     e->a->text, e->a->text, e->a->text);
    }
}

static void reject_returned_text(Expr *e, bool anon) {
    Expr *text = text_in_buffer(e);
    if (text && text->kind == E_TEMPLATE)
        error_at(text->pos, "a template's text lives in this function's block, which is gone once it returns: "
                            "the caller makes the text itself, as in 'println(`...`)'");
    if (text && anon)
        error_at(text->pos, "'.%s' text lives in a buffer of this function, which is gone once it returns: "
                            "the caller takes the text itself, as in '{ println($0.%s) }'",
                 text->text, text->text);
    if (text)
        error_at(text->pos, "'.%s' text lives in a buffer of this function, which is gone once it returns: "
                            "the caller takes the text itself, as in 'println(x.%s)'",
                 text->text, text->text);
}

/* Is a built-in method of an owner, of kind's letter, one with no value:
   an Array's or a Bytes's append, insert and remove(i, n), any one's
   clear, reserve and compact, an IO's write, flush, close, print, println
   and rewind (#316)? */
static bool builtin_no_value(char ok, const char *m) {
    if (!strncmp(m, "append", 6) || !strcmp(m, "clear") || !strcmp(m, "reserve") || !strcmp(m, "compact"))
        return true;
    if (!strcmp(m, "insert") || !strcmp(m, "remove"))
        return ok == 'a' || ok == 'b';
    static const char *io[] = {"write", "flush", "close", "print", "println", "rewind", NULL};
    for (int i = 0; ok == 'i' && io[i]; i++)
        if (!strcmp(m, io[i]))
            return true;
    return false;
}

/* Whether a call of a function whose name overloads share (#41) has a
   result, as far as kelvinc sees: 1 where the overload chosen has one, or
   each of those C chooses among, 0 where it has none, or none of them
   has, and -1 where some have and some have not, or the call is of no
   such name. The callee's own type is not asked: of a name with several
   functions it is none kelvinc sees (#593). */
static int overloaded_result(Expr *e) {
    if (e->kind != E_CALL || e->op || !e->a || e->a->kind != E_IDENT)
        return -1;
    if (e->target)
        return e->target->kind == D_FN ? e->target->ret != NULL : -1;
    int with = 0;
    for (int i = 0; i < e->cands.len; i++)
        with += ((Decl *)e->cands.data[i])->ret != NULL;
    return !e->cands.len ? -1 : with == e->cands.len ? 1 : with ? -1 : 0;
}

/* Does kelvinc see that e has no value: a call of print or println, of a
   Kelvin function, method or function value with no result, of a
   built-in method with none, or of _Pragma or asm, or a comma or ?: with
   one? */
static bool no_value(Expr *e) {
    switch (e->kind) {
    case E_CALL: {
        if (e->op && !strcmp(e->op, "await")) /* of a Task without a value (#312) */
            return !e->type;
        if (!e->a)
            return false;
        static const char *words[] = {"print", "println", "_Pragma", NULL};
        if (e->a->kind == E_IDENT && binding_index(e->a->text) < 0)
            for (int i = 0; words[i]; i++)
                if (!strcmp(e->a->text, words[i]))
                    return true;
        int r = overloaded_result(e); /* of an overloaded function (#593) */
        if (r >= 0)
            return !r;
        Type *t = value_type(e->a);
        return t && t->kind == T_FUNC && !t->elem;
    }
    case E_METHOD: {
        if (e->op && builtin_owner_kind(e->op))
            return builtin_no_value(owner_letter(e->op), e->text);
        if (e->op && !strncmp(e->op, "bit_", 4)) /* (#387, #454) */
            return !e->type;
        Decl *m = e->method ? e->method : method_named(e->a, e->text);
        return m && !m->ret;
    }
    case E_BINARY:
        return !strcmp(e->op, ",") && no_value(e->b);
    case E_TERNARY:
        return no_value(e->b) || no_value(e->c);
    default:
        return false;
    }
}

/* An argument kelvinc sees has no value, a call of a function with no
   result among them, is an error here rather than C's (#316) */
static void reject_valueless_args(Expr *call) {
    if (call->kind != E_CALL && call->kind != E_METHOD)
        return;
    for (int k = 0; k < call->items.len; k++) {
        Expr *x = call->items.data[k], *at = x;
        if (!x || !no_value(x))
            continue;
        while ((at->kind == E_CALL || at->kind == E_METHOD) && at->a) /* where the call starts */
            at = at->a;
        const char *who = call->kind == E_METHOD                                ? strfmt("'.%s'", call->text)
                          : call->a && call->a->kind == E_IDENT && call->a->text ? strfmt("'%s'", call->a->text)
                                                                                : "this function";
        if (x->kind == E_CALL && x->op && !strcmp(x->op, "await"))
            error_at(at->pos, "this Task has no value, as its function has no result, so it cannot be argument %d of "
                              "%s: await it alone, as a line of its own",
                     k + 1, who);
        error_at(at->pos, "this has no value, so it cannot be argument %d of %s: make the call alone, as a line of its "
                          "own",
                 k + 1, who);
    }
}

/* the receiver of a var method (#318), which changes it: a variable, a
   member, an element or what a pointer points to, not a let, nor
   through a read-only borrow */
static void reject_var_method_receiver(Expr *recv, const char *member, Pos pos) {
    if (let_target(recv))
        error_at(pos, "'.%s' is a var method, which changes '%s', a let: declare it with var", member, let_target(recv));
    reject_const_change(recv, pos);
    if (recv->kind != E_IDENT && recv->kind != E_FIELD && recv->kind != E_INDEX && recv->kind != E_DEREF)
        error_at(pos, "'.%s' is a var method, which changes the value it is called on, so that value is a variable",
                 member);
}

/* Does the statement expression e leave a value behind: one with no
   effect, or (with calls) a call of a Kelvin function, method or function
   value kelvinc sees has a result? */
static bool drops_value(Expr *e, bool calls) {
    if (!has_effect(e))
        return true;
    if (!calls)
        return false;
    switch (e->kind) {
    case E_CALL: {
        int r = overloaded_result(e); /* of an overloaded function (#593) */
        if (r >= 0)
            return r;
        Type *t = value_type(e->a);
        return t && t->kind == T_FUNC && t->elem;
    }
    case E_METHOD: {
        Decl *m = e->method ? e->method : method_named(e->a, e->text);
        return m && m->ret;
    }
    case E_BINARY:
        return !strcmp(e->op, ",") && drops_value(e->b, calls);
    case E_TERNARY:
        return drops_value(e->b, calls) || drops_value(e->c, calls);
    default:
        return false;
    }
}

/* The statement at the end of a path through s that drops a value, as
   in `if c { 1 } else { 2 }`, a case's last statement (one with no
   effect, before another case) or a block's; NULL if none */
static Stmt *dropped_at_end(Stmt *s, bool calls) {
    if (!s)
        return NULL;
    switch (s->kind) {
    case S_EXPR:
        return drops_value(s->expr, calls) ? s : NULL;
    case S_BLOCK:
        return s->stmts.len ? dropped_at_end(s->stmts.data[s->stmts.len - 1], calls) : NULL;
    case S_IF: {
        Stmt *b = dropped_at_end(s->body, calls);
        return b ? b : dropped_at_end(s->els, calls);
    }
    case S_LABEL:
        return dropped_at_end(s->body, calls);
    case S_SWITCH: {
        if (!s->body || s->body->kind != S_BLOCK)
            return dropped_at_end(s->body, calls);
        /* a case ends at the next (#63), so each case's last statement is
           at the end */
        List *l = &s->body->stmts;
        for (int k = 0; k < l->len; k++) {
            Stmt *next = k + 1 < l->len ? l->data[k + 1] : NULL;
            if (next && next->kind != S_CASE && next->kind != S_DEFAULT)
                continue;
            Stmt *d = dropped_at_end(l->data[k], calls);
            if (d)
                return d;
        }
        return NULL;
    }
    default:
        return NULL;
    }
}

/* A function with a result whose body is one expression returns it, as
   in `square(x:i64):i64 { x * x }` (#35), anonymous ones too (#32). main
   keeps C's rule that its end returns 0. One assignment or one call
   kelvinc sees has no value is an error there, as is a body that ends,
   on any path, in a value it drops; in main, one with no effect. */
static void finish_drops(int from) {
    for (int i = from; i < pending_drops.len; i++) {
        Stmt *s = pending_drops.data[i];
        if (!s->closed)
            continue; /* returned by implicit_return */
        if (!s->name && is_task(value_type(s->expr))) /* (#312) */
            error_at(s->expr->pos, "a Task dropped here would be awaited at once: bind it, 'let t = async f(x)', and "
                                   "await it when its value is wanted");
        if (!s->name)
            error_at(s->pos, "a struct that owns is given and dropped here: bind it to a variable, which frees it");
        Expr *drop = new_expr(E_CALL, s->pos);
        drop->a = new_expr(E_IDENT, s->pos);
        drop->a->text = s->name;
        drop->op = "c";
        list_push(&drop->items, s->expr);
        s->expr = drop;
        s->closed = false;
    }
    pending_drops.len = from;
}

static void implicit_return_of(Decl *d) {
    if (!d->ret || !d->body || !d->body->stmts.len)
        return;
    List *stmts = &d->body->stmts;
    Stmt *last = stmts->data[stmts->len - 1];
    if (stmts->len == 1 && last->kind == S_EXPR && !is_main(d)) {
        if (is_assignment(last->expr))
            error_at(last->pos, "an assignment has no value (#26), but this function has a result, of type %s: "
                                "assign, then 'return' a value",
                     kelvin_type(d->ret));
        if (no_value(last->expr))
            error_at(last->pos, "this has no value, but this function has a result, of type %s: write 'return' "
                                "with a value after it",
                     kelvin_type(d->ret));
        last->kind = S_RETURN;
        last->closed = false; /* its owner is returned, not dropped (#81) */
        literal_to_f128(last->expr, d->ret); /* { 0.1 } of an f128's function (#813) */
        reject_unfit_literal(last->expr, d->ret); /* (#663) */
        pick_overload(last->expr, d->ret);
        last->expr = optional_of(string_of_ranged(last->expr, d->ret), d->ret, last->expr->pos); /* a T, or none, of a T? result, as return wraps it (#114) */
        reject_record_mismatch(last->expr, d->ret, last->expr->pos); /* a T? where a T goes (#218) */
        require_bool_return(last->expr, d);                            /* a bool of a bool function (#240) */
        if (!d->text_method) /* T.cstr() returns its template to the caller's buffer (#53) */
            reject_returned_text(last->expr, d->anon);
        return_owner(last->expr);
        return;
    }
    Stmt *dropped = dropped_at_end(last, !is_main(d));
    if (dropped && is_main(d))
        error_at(dropped->pos, "main's end returns 0, as in C, so it does not return this value: write 'return' "
                               "before it");
    if (dropped)
        error_at(dropped->pos, "this value would be dropped: a body returns its value without 'return' only when "
                               "it is one expression, so write 'return' before it");
}

/* ... and once a body is read, what is returned is known (#203) */
static void implicit_return(Decl *d) {
    implicit_return_of(d);
    reject_mixed_choices();
}

/* Does e do something as a statement: an assignment, a call, or a
   comma or ?: of those? */
static bool has_effect(Expr *e) {
    switch (e->kind) {
    case E_TEMP: /* (#187) */
        return e->b && has_effect(e->b);
    case E_CALL:
    case E_METHOD:
        return true;
    case E_TERNARY:
        return has_effect(e->b) && has_effect(e->c);
    case E_BINARY:
        if (!strcmp(e->op, ","))
            return has_effect(e->a) && has_effect(e->b);
        for (int i = 0; assign_ops[i]; i++)
            if (!strcmp(e->op, assign_ops[i]))
                return true;
        return false;
    default:
        return false;
    }
}

/* The property in e whose text is in a buffer of the block that makes
   it, as .hex's is (#21), looking through `as`, ?: and the comma; NULL if
   none. .cstr of a string kelvinc sees is the string itself (P34). */
static Expr *text_in_buffer(Expr *e) {
    switch (e->kind) {
    case E_TEMPLATE: /* (#39); $`...` is a String on the heap (#67) */
        return e->op && !strcmp(e->op, "string") ? NULL : e;
    case E_CAST: /* i64(x.hex) is a number (#36) */
        return e->op && !strncmp(e->op, "text", 4) ? NULL : text_in_buffer(e->a);
    case E_TERNARY: {
        Expr *b = text_in_buffer(e->b);
        return b ? b : text_in_buffer(e->c);
    }
    case E_BINARY: {
        /* the comma's value, and pointer steps: text + 2, text - 1 */
        if (!strcmp(e->op, ","))
            return text_in_buffer(e->b);
        if (strcmp(e->op, "+") && strcmp(e->op, "-"))
            return NULL;
        Expr *a = text_in_buffer(e->a);
        return a ? a : !strcmp(e->op, "+") ? text_in_buffer(e->b) : NULL;
    }
    case E_PREFIX: /* &text[i] */
        return !strcmp(e->op, "&") && e->a->kind == E_INDEX ? text_in_buffer(e->a->a) : NULL;
    case E_PROPERTY: {
        /* .typename is a string literal C chooses (#34), .addr a number (#37) */
        if (!strcmp(e->text, "size") || !strcmp(e->text, "align") || !strcmp(e->text, "typename") ||
            !strcmp(e->text, "type") || !strcmp(e->text, "addr") || !strcmp(e->text, "count") ||
            !strcmp(e->text, "isNull") ||
            !strcmp(e->text, "capacity") ||
            (e->op && !strcmp(e->op, "tagged")))
            return NULL; /* .count and .isNull are numbers too (#49, #50) */
        if (is_owner(value_type(e))) /* a new owner, as d.keys, s.elements, f.abspath and a.pretty are (#280) */
            return NULL;
        if (!strcmp(e->text, "next") || !strcmp(e->text, "prev"))
            return text_in_buffer(e->a);
        if (strcmp(e->text, "cstr") || e->a->kind == E_STRING)
            return strcmp(e->text, "cstr") ? e : NULL;
        Expr *inner = text_in_buffer(e->a); /* `...`.cstr is the template's text (#39) */
        if (inner)
            return inner;
        Type *t = value_type(e->a);
        bool string = t && t->kind == T_PTR && t->elem->kind == T_BASE &&
                      (!strcmp(t->elem->name, "u8") || !strcmp(t->elem->name, "i8"));
        return string ? NULL : e;
    }
    default:
        return NULL;
    }
}

/* a function's body, whose `{` (open) has been read */
static Stmt *parse_fn_body(Token *open) {
    int saved_first = body_first, saved_end = body_end, saved_scopes = body_scopes;
    body_first = cur;
    body_end = skip_nested((int)(open - toks)) - 1;
    body_scopes = scope_marks.len + 1; /* the block parse_block_rest opens */
    Stmt *s = parse_block_rest(open);
    body_first = saved_first;
    body_end = saved_end;
    body_scopes = saved_scopes;
    return s;
}

/* The type of arithmetic for the result of a .map function (#182), where
   kelvinc sees it without C's promotions: the one number type of both
   operands, or of one where the other is a literal it fits (an integer
   literal with any number type, a floating one with f32 or f64); a
   unary - or ~ keeps its operand's; NULL otherwise, which asks for the
   result to be written. Elsewhere arithmetic infers nothing (#47). */
static Type *arithmetic_type(Expr *e) {
    if (!e)
        return NULL;
    if (e->kind == E_PREFIX && (!strcmp(e->op, "-") || !strcmp(e->op, "~")))
        return arithmetic_type(e->a);
    Type *t = value_type(e);
    if (t && t->kind == T_BASE && number_kind(t))
        return t;
    if (e->kind != E_BINARY)
        return NULL;
    static const char *ops[] = {"+", "-", "*", "/", "%", "&", "|", "^", "<<", ">>", NULL};
    bool arith = false;
    for (int i = 0; ops[i]; i++)
        arith = arith || !strcmp(e->op, ops[i]);
    if (!arith)
        return NULL;
    bool la = e->a->kind == E_LITERAL, lb = e->b->kind == E_LITERAL;
    Type *ta = la ? NULL : arithmetic_type(e->a), *tb = lb ? NULL : arithmetic_type(e->b);
    if (!strcmp(e->op, "<<") || !strcmp(e->op, ">>"))
        return ta; /* the left operand's type */
    if (ta && tb)
        return !strcmp(kelvin_type(ta), kelvin_type(tb)) ? ta : NULL;
    Type *seen = ta ? ta : tb;
    Expr *lit = ta ? e->b : e->a;
    if (!seen || lit->kind != E_LITERAL)
        return NULL;
    bool floating = strchr(lit->text, '.') || ((strchr(lit->text, 'e') || strchr(lit->text, 'E')) && strncmp(lit->text, "0x", 2));
    bool seen_float = !strcmp(number_kind(seen), "f64");
    if (lit->text[0] == '\'' || !strcmp(lit->text, "true") || !strcmp(lit->text, "false") || !isdigit((unsigned char)lit->text[0]))
        return NULL;
    return floating && !seen_float ? NULL : seen;
}

/* An anonymous function's C name (#38): _kv_, the top-level declaration
   it is written in, and fn, numbered 1, 2, ... when it repeats, as in
   _kv_main_fn and _kv_main_fn1 */
static char *anon_name(void) {
    for (int n = top_name ? -1 : 0;; n++) {
        char *name = !top_name ? strfmt("_kv_fn%d", n)
                     : n < 0   ? strfmt("_kv_%s_fn", top_name)
                               : strfmt("_kv_%s_fn%d", top_name, n + 1);
        bool used = false;
        for (int i = 0; i < anon_names.len && !used; i++)
            used = !strcmp(anon_names.data[i], name);
        if (!used) {
            list_push(&anon_names, name);
            return name;
        }
    }
}

/* An anonymous function, from its `{` to its `}`: a static inline
   function of its own in C (#33), declared before the top-level
   declaration around it and defined after it. It encloses nothing, as C has no closures: it may
   use globals and functions, not the locals of the function around it.
   Its parameters are written, as in `{ (a:i32, b:i32):bool in ... }`,
   or come from ctx, the function type it is passed or assigned as, and
   are then $0, $1, ...; with neither, it has none. A body that is one
   expression is the result, as in `{ $0 < $1 }`, or without a result,
   may be one assignment, as in `{ total += $0 }`. */
/* Is `{ a, b in` at i: the parameters of an anonymous function by name
   alone, whose types its context gives (#236)? */
static bool names_ahead(int i) {
    if (!is_p(&toks[i], "{"))
        return false;
    for (int k = i + 1;; k += 2) {
        if (toks[k].kind != TK_IDENT || is_in(&toks[k]))
            return false;
        if (is_in(&toks[k + 1]))
            return true;
        if (!is_p(&toks[k + 1], ","))
            return false;
    }
}

/* whether anonymous function f is lent its parameter k (#242, #244): one
   it writes var gets a copy */
static bool lends_param(Expr *f, int k) {
    if (!f || f->kind != E_FUNC)
        return false;
    for (int i = 0; i < anon_fns.len; i++) {
        Decl *d = anon_fns.data[i];
        if (!strcmp(d->name, f->text))
            return k < d->params.len && ((Var *)d->params.data[k])->lent;
    }
    return false;
}

static Expr *parse_anon_fn(Type *ctx) {
    Token *open = peek();
    bool written = signature_ahead(cur);
    bool named = !written && names_ahead(cur); /* { v0, v1 in ... } (#236) */
    if (named && !ctx)
        error_at(open->pos, "the parameters of this function are named without their types, which nothing here gives: "
                            "write them, as in '{ (a:i64, b:i64):i64 in ... }'");
    bool infer = infer_anon_result;
    infer_anon_result = false;
    const char *bool_result = bool_anon_result;
    bool_anon_result = NULL;
    int lend_from = lend_anon_from; /* (#242, #244) */
    lend_anon_from = -1;
    bool ref_first = anon_ref_first, iter_infer = anon_iter_infer; /* (#325) */
    anon_ref_first = anon_iter_infer = false;
    List saved_nones = iter_nones;
    iter_nones = (List){0};
    Decl *saved_filter = filter_fn;
    Decl *d = new_decl(D_FN, open->pos, "static inline"); /* inline by default (#33) */
    d->name = anon_name();
    d->iter_infer = iter_infer;
    Decl *saved_fn = parsing_fn;
    int saved_start = params_start, saved_end = params_end, saved_anon = anon_start, saved_kind = anon_kind,
        saved_init = init_depth;
    const char *saved_note = anon_note;
    bool saved_signature = in_signature;
    in_signature = false;
    anon_note = pending_note;
    pending_note = NULL;
    d->anon = true;
    list_push(&anon_written, d); /* checked once every body is read (#625) */
    filter_fn = bool_result ? d : NULL; /* a filter's, named so in its messages (#239) */
    if (bool_result)
        filter_name = bool_result;
    bool saved_assign = assign_ok, saved_brace = brace_ends_condition, saved_for = brace_in_for,
         saved_annotation = ident_annotation_ok, saved_body = stmt_is_body;
    assign_ok = brace_ends_condition = brace_in_for = stmt_is_body = false;
    ident_annotation_ok = true;
    init_depth = 0;
    open_scope();
    params_start = params_end = anon_start = scope_names.len;
    parsing_fn = d; /* from here, the names in its types are checked as in its body */
    List *saved_chain = chain_temps; /* its body's temporaries are its own, not the call's around it (#437) */
    chain_temps = NULL;
    if (written) {
        anon_kind = ANON_WRITTEN;
        in_signature = true;
        advance();
        expect_p("(");
        while (!is_p(peek(), ")")) {
            if (accept_p("...")) {
                if (d->params.len == 0)
                    error_at(open->pos, "a variadic function needs at least one named parameter");
                d->variadic = true;
                break;
            }
            bool mutable = accept_kw("var");
            reject_c_fn_pointer(cur, "");
            Var *p = parse_param(d->params.len);
            if (p->lent_written) /* (#510) */
                error_at(p->pos, "'lent' is for a function's or a method's parameter: an anonymous function is lent "
                                 "the elements .map and .sort give it (#244), and owns what else it takes");
            p->is_let = !mutable;
            /* lent (#242, #244): an element its caller keeps, read, never moved;
               a var asks for one of its own, a copy */
            p->lent = lend_from >= 0 && d->params.len >= lend_from && is_owner(p->type) && !mutable;
            if (ref_first && !d->params.len) { /* an Iterator's state itself (#325) */
                p->ref = true;
                p->is_let = p->lent = false;
            }
            declare_binding(p->name, param_type(p->type), p->lent ? LET_EACH : p->is_let ? LET_PARAM : LET_NONE);
            list_push(&d->params, p);
            if (!accept_p(","))
                break;
        }
        expect_p(")");
        bool result = accept_p(":");
        if (result && void_result_ahead()) { /* :() (#141) */
            advance();
            advance();
            d->ret = NULL;
        } else
            d->ret = result ? parse_type() : ctx ? ctx->elem : NULL;
        if (!result && has_local_size(d->ret))
            error_at(open->pos, "the result type, %s, has an array length or a .type written in another scope, which kelvinc "
                                "cannot carry into this function: write the result",
                     kelvin_type(d->ret));
        if (!is_in(peek()))
            error_at(peek()->pos, "expected 'in' after the parameters, as in '{ (a:i32):i32 in a * 2 }'");
        advance();
        in_signature = false;
    } else if (ctx) {
        if (named) { /* { a, b in ... }: the names, of the context's types (#236) */
            advance();
            int n = 0;
            for (int k = cur; !is_in(&toks[k]); k++)
                n += toks[k].kind == TK_IDENT;
            if (n != ctx->params.len)
                error_at(open->pos, "this function names %d parameter%s, and it is called with %d", n, n == 1 ? "" : "s",
                         ctx->params.len);
        }
        for (int k = 0; k < ctx->params.len; k++) {
            Var *p = xcalloc(1, sizeof *p);
            p->name = strfmt("$%d", k);
            if (named) {
                Token *nt = advance();
                if (strcmp(nt->text, "_")) /* { _, b in ... } leaves $0 unnamed (#388) */
                    p->name = nt->text;
                reject_kv_name(nt);
                if (k + 1 < ctx->params.len)
                    expect_p(",");
            }
            p->pos = open->pos;
            /* an array length that names a local or a parameter was written
               in another scope, where it means something else: the outer
               array becomes the pointer C makes of it, and a length
               anywhere else cannot be carried over */
            Type *pt = ctx->params.data[k];
            if (pt->kind == T_ARRAY && (!pt->size || pt->size_local))
                pt = param_type(pt);
            if (has_local_size(pt))
                error_at(open->pos, "the type of $%d, %s, has an array length or a .type written in another scope, which "
                                    "kelvinc cannot carry into this function: write its parameters, as in "
                                    "'{ (a:T):R in ... }'",
                         k, kelvin_type(pt));
            p->type = pt;
            p->is_let = true;
            p->lent = lend_from >= 0 && k >= lend_from && is_owner(pt); /* lent (#242, #244) */
            if (ref_first && k == 0) { /* $0 of an Iterator's function: its state itself (#325) */
                p->ref = true;
                p->is_let = p->lent = false;
            }
            declare_binding(p->name, param_type(p->type), p->lent ? LET_EACH : p->is_let ? LET_PARAM : LET_NONE);
            list_push(&d->params, p);
        }
        d->ret = ctx->elem;
        if (has_local_size(d->ret))
            error_at(open->pos, "the result type, %s, has an array length or a .type written in another scope, which kelvinc "
                                "cannot carry into this function: write its parameters and result",
                     kelvin_type(d->ret));
        d->variadic = ctx->variadic;
        anon_kind = ANON_CONTEXT;
        if (named)
            advance(); /* in */
    } else {
        anon_kind = ANON_BARE;
    }
    params_end = scope_names.len;
    int drops_from = pending_drops.len;
    d->body = parse_fn_body(written || named ? open : expect_p("{"));
    /* one expression is the result, as in { $0 < $1 } (#32, #35); without
       a result, it must do something, as { total += $0 } does: `{x: 1}`
       is a label in a body, and a list where C's argument is meant */
    Stmt *only = d->body->stmts.len == 1 ? d->body->stmts.data[0] : NULL;
    while (only && only->kind == S_LABEL)
        only = only->body;
    if (infer && !written && !d->ret && anon_kind == ANON_CONTEXT) {
        /* .map { ... } (#80): the result is the one expression's type */
        if (!only || only->kind != S_EXPR)
            error_at(open->pos, "the function of '.map' gives a value: one expression, as in '{ $0 + 1 }', or written "
                                "parameters and a result, as in '{ (v:i64):i64 in ... }'");
        d->ret = inferred_type(only->expr, only->expr->pos);
        if (!d->ret)
            d->ret = arithmetic_type(only->expr); /* $0 * 2 of an i64 (#182): the operands' one number type */
        if (!d->ret)
            error_at(only->expr->pos, "the result of this function is not a type kelvinc sees: write its parameters "
                                      "and result, as in '{ (v:i64):i64 in v * 2 }', or convert the value, as in "
                                      "'i64(...)'");
    }
    if (d->iter_infer && !d->ret) /* (#325) */
        error_at(open->pos, "an Iterator's function gives each value, 'return v', then none, 'return none', and this "
                            "returns no value: return one, or write the type, as in 'Iterator<int64>(...)'");
    iter_nones = saved_nones;
    if (only && only->kind == S_EXPR && !d->ret && !has_effect(only->expr)) {
        if (anon_kind == ANON_BARE)
            error_at(only->expr->pos, "a list is not a value here: write a compound literal, as in "
                                      "'(i32[3]){1, 2, 3}'; as a function with no parameters and no result, this "
                                      "would do nothing");
        error_at(only->expr->pos, "this function, of type %s, has no result, so its body would discard this "
                                  "value: write a call or an assignment, or give the type a result",
                 kelvin_type(fn_type_of(d)));
    }
    implicit_return(d);
    filter_fn = saved_filter;
    finish_drops(drops_from);
    close_scope();
    parsing_fn = saved_fn;
    chain_temps = saved_chain;
    params_start = saved_start;
    params_end = saved_end;
    anon_start = saved_anon;
    bool bare = anon_kind == ANON_BARE;
    anon_kind = saved_kind;
    init_depth = saved_init;
    anon_note = saved_note;
    in_signature = saved_signature;
    assign_ok = saved_assign;
    brace_ends_condition = saved_brace;
    brace_in_for = saved_for;
    ident_annotation_ok = saved_annotation;
    stmt_is_body = saved_body;
    list_push(&anon_fns, d);
    Expr *e = new_expr(E_FUNC, open->pos);
    e->text = d->name;
    e->type = fn_type_of(d);
    if (bare && !d->body->stmts.len)
        list_push(&empty_braces, e); /* {} (#743) */
    return e;
}

/* ---------- async f(x) and await (#312) ---------- */

/* async f(x): the call made on a thread of its own, at once, which gives
   a Task<R> of f's result, or a Task where f has none. The arguments are
   worked out here and passed as any call passes them, a value copied
   and an owner moved in (O5), so that the two threads share nothing: a
   parameter that is a pointer, a cstr or an array would share what it
   points to, and is an error. f is a Kelvin function kelvinc sees, or a
   function value. In C the call is made by a function of its own, the
   thread's, from an environment that holds the arguments and the result */
static Expr *parse_async(Token *kw) {
    Type *ctx = task_at == (int)(kw - toks) ? task_ctx : NULL;
    task_at = -1;
    if (is_p(peek(), "{"))
        error_at(peek()->pos, "'async' takes a call, as in 'async f(x)', which passes the function what it needs: a "
                              "block would take the names around it, which Kelvin does not enclose");
    if (!parsing_fn)
        error_at(kw->pos, "'async' starts a call on a thread of its own, in a function: write it in one");
    Expr *x = parse_postfix_chain();
    Expr *held = NULL, *call = x; /* the call, inside what its operands hold (#187) */
    while (call->kind == E_TEMP && call->b) {
        held = call;
        call = call->b;
    }
    if (call->kind == E_METHOD)
        error_at(call->pos, "'async' runs a function, and this is a method, whose self the two threads would share: "
                            "call a function, passing it what it needs");
    bool plain = call->kind == E_CALL && !call->op;
    Decl *f = plain ? call->target : NULL;
    Type *ft = plain && !f ? call->fn_type : NULL;
    if (plain && !f && !ft && call->cands.len)
        error_at(call->pos, "'%s' is overloaded, and here C would choose which: 'async' takes one kelvinc sees, so "
                            "convert the arguments to the types of one",
                 call->a->kind == E_IDENT ? call->a->text : "this function");
    if (!f && !ft)
        error_at(call->pos, "'async' takes a call of a Kelvin function or a function value, whose types kelvinc sees, "
                            "as in 'async f(x)'");
    if (f ? f->variadic : ft->variadic)
        error_at(call->pos, "'async' takes a function of so many parameters, and this one is variadic");
    Decl *d = new_decl(D_FN, kw->pos, "static");
    d->name = anon_name();
    d->anon = d->task = true;
    d->task_call = call;
    d->ret = f ? f->ret : ft->elem;
    if (d->ret)
        d->ret = unqualified(d->ret);
    int n = f ? f->params.len : ft->params.len;
    for (int k = 0; k < n; k++) {
        Type *written = f ? ((Var *)f->params.data[k])->type : ft->params.data[k];
        Type *pt = param_type(written);
        Expr *arg = k < call->items.len ? call->items.data[k] : call;
        if (pt->kind == T_PTR && pt->cstr)
            error_at(arg->pos, "'async' would share this text with the call's thread: the parameter is a cstr, where a "
                               "String would move in");
        if (pt->kind == T_PTR || pt->kind == T_ARRAY)
            error_at(arg->pos, "'async' would share what this points to with the call's thread: the parameter is %s, "
                               "and the function takes values, copied, and owners, moved",
                     kelvin_type(written));
        Var *p = xcalloc(1, sizeof *p);
        p->name = strfmt("_kv_a%d", k);
        p->pos = arg->pos;
        p->type = unqualified(pt);
        list_push(&d->params, p);
    }
    d->body = new_stmt(S_BLOCK, kw->pos); /* the thread's function, where the prototype has none */
    list_push(&anon_fns, d);
    Expr *e = new_expr(E_CALL, kw->pos);
    e->a = new_expr(E_IDENT, kw->pos);
    e->a->text = "async";
    e->op = "async";
    e->method = d;
    e->type = task_type(kw->pos, d->ret);
    if (ctx && strcmp(kelvin_type(unqualified(ctx)), kelvin_type(e->type)))
        error_at(kw->pos, "this call gives %s, and %s is wanted here", kelvin_type(e->type), kelvin_type(ctx));
    if (!held)
        return e;
    held->b = e;
    return x;
}

/* await t: waits for the Task's thread, and gives its value, once: t
   holds nothing afterwards, as a move leaves it */
static Expr *parse_await(Token *kw) {
    Expr *x = parse_unary();
    Type *xt = value_type(x);
    if (xt && xt->kind == T_TYPEOF)
        xt = xt->elem;
    if (!is_task(xt))
        error_at(x->pos, "'await' waits for a Task, which 'async f(x)' gives, and this is %s",
                 xt ? kelvin_type(xt) : "not one kelvinc sees");
    if (x->kind == E_IDENT) {
        if (let_kind(x->text) == LET_EACH)
            error_at(x->pos, "'%s' is a Task its Array or Dictionary still owns: await it there, as 'await xs[i]'",
                     x->text);
        int globals = scope_marks.len ? (int)(intptr_t)scope_marks.data[0] : scope_names.len;
        if (binding_index(x->text) >= globals)
            set_moved(x->text, true);
    }
    Expr *e = new_expr(E_CALL, kw->pos);
    e->a = new_expr(E_IDENT, kw->pos);
    e->a->text = "await";
    e->op = "await";
    e->text = owner_place(x) ? "place" : "value";
    e->type = xt->elem;
    list_push(&e->items, x);
    return e;
}

/* $k, or $[k] with a number k: parameter k of the innermost anonymous
   function (#32) */
static Expr *parse_dollar(void) {
    Token *t = advance();
    const char *digits = t->text + 1;
    bool bracket = !*digits;
    if (bracket) {
        if (!accept_p("["))
            error_at(t->pos, "'$' alone is not a value: $\"text\" is a String, $[a, b] an Array, ${k: v} a "
                             "Dictionary, and an anonymous function's parameters are $[0], $[1], ..., or $0, $1, ...");
        Token *n = peek();
        if (n->kind != TK_NUMBER || strspn(n->text, "0123456789") != strlen(n->text))
            error_at(n->pos, "$[...] takes a number, as in $[0]: each parameter may have a type of its own");
        advance();
        expect_p("]");
        digits = n->text;
    }
    /* the spelling as written, for messages */
    char *name = bracket ? strfmt("$[%s]", digits) : t->text;
    if (digits[0] == '0' && digits[1]) {
        const char *rest = digits + strspn(digits, "0");
        error_at(t->pos, "'%s' has a leading zero: write %s", name,
                 strfmt(bracket ? "$[%s]" : "$%s", *rest ? rest : "0"));
    }
    /* more digits than a parameter count has is out of range, without
       converting them */
    int k = strlen(digits) > 6 ? 1000000 : atoi(digits);
    if (anon_start < 0) {
        int at = (int)(t - toks);
        const char *hint =
            init_depth ? "; there, '{' starts an initializer list, so an anonymous function writes its parameters, "
                         "as in '{ (a:i64):i64 in a + 1 }'"
            : body_after_call >= 0 && at > body_after_call && at < skip_nested(body_after_call)
                ? "; in the head of if, while or for, a '{' after a call starts the body, so pass the function "
                  "inside the parentheses"
            : block_after_call >= 0 && at > block_after_call && at < skip_nested(block_after_call)
                ? "; a trailing function starts on the line of the call's ')': on the next line, '{' starts a "
                  "block"
                : "";
        error_at(t->pos, "'%s' is a parameter of an anonymous function, and this is not in one%s", name, hint);
    }
    if (in_signature)
        error_at(t->pos, "'%s' cannot be used in the parameters or result of the function it names", name);
    if (anon_kind == ANON_BARE)
        error_at(t->pos, "kelvinc cannot see this anonymous function's parameters, so '%s' has no type: write "
                         "them, as in '{ (a:i32, b:i32):bool in ... }'%s",
                 name, anon_note ? anon_note : "");
    if (k < 0 || k >= parsing_fn->params.len)
        error_at(t->pos, "'%s': this anonymous function has %d parameter%s", name, parsing_fn->params.len,
                 parsing_fn->params.len == 1 ? "" : "s");
    Var *p = parsing_fn->params.data[k];
    int i = binding_index(p->name);
    if (i < params_start || i >= params_end)
        error_at(t->pos, "'%s' is '%s', which a local name hides here", name, p->name);
    Expr *e = new_expr(E_IDENT, t->pos);
    e->text = p->name;
    return e;
}

/* the body of if/else/while/do/for or a label: a declaration is not
   allowed there, as in C */
static Stmt *parse_body(void) {
    stmt_is_body = true;
    return parse_stmt();
}

/* Does a declaration start at token i: `[static|extern] let` or `var`
   (#27)? */
static bool binding_ahead(int i) {
    if (is_kw(&toks[i], "static") || is_kw(&toks[i], "extern"))
        i++;
    return is_kw(&toks[i], "let") || is_kw(&toks[i], "var");
}

/* C-era Kelvin's `name: i32 = 0;` without let or var (#27): a name, `:`,
   and a type that starts with a type word, such as `i32`, `u8 const^`
   or `struct p`. `again: n = 0;` stays a label before a statement.
   Returns whether it is instead an annotation that is the statement's
   expression (#35): one an operator follows, as in `n:i64 * 2`, or the
   one a body returns, as in `{ n:i64 }`. */
static bool reject_bare_declaration(int i) {
    int first = i;
    if (is_kw(&toks[i], "static") || is_kw(&toks[i], "extern"))
        i++;
    if (toks[i].kind != TK_IDENT || !is_p(&toks[i + 1], ":"))
        return false;
    Token *t = &toks[i + 2];
    if (first == i && t->kind == TK_IDENT && !is_base_word(t) && !tag_name_ahead(t, false)) {
        /* a C typedef kelvinc cannot see, as in `{ n:size_t }`, annotates
           a name it sees as the expression a body returns; anywhere else
           `name:` is a label, as in `again: n = 0` */
        int end = type_shape_end(i + 2);
        if (end < 0 || binding_index(toks[i].text) < 0 || i != body_first || !parsing_fn || !parsing_fn->ret ||
            is_main(parsing_fn))
            return false;
        Token *e = &toks[end];
        return binary_prec(e) > 0 || is_kw(e, "as") || is_p(e, "?") || returned_statement(i, end);
    }
    if (!is_base_word(t) && !is_qualifier(t) && !is_kw(t, "struct") && !is_kw(t, "union") && !is_kw(t, "enum") &&
        !tag_name_ahead(t, false) && !is_p(t, "("))
        return false;
    if (is_p(t, "(")) {
        /* `again: (x) = 1;` and `out: (i64(n));` are labels */
        Token *in = &toks[i + 3];
        bool typed = is_p(in, ")") || (is_base_word(in) && !is_p(in + 1, "(")) || is_qualifier(in) ||
                     is_kw(in, "struct") || is_kw(in, "union") || is_kw(in, "enum") ||
                     is_p(&toks[skip_group(i + 2)], ":");
        if (!typed)
            return false;
    }
    int end = is_p(t, "(") ? any_type_end(i + 2) : type_shape_end(i + 2);
    if (end < 0)
        return false;
    Token *e = &toks[end];
    if (first == i && !is_p(t, "(") && (binary_prec(e) > 0 || is_kw(e, "as") || is_p(e, "?")))
        return true;
    /* `n:i32` at the end of a line or before a `}` too (#35) */
    bool ends = is_p(e, ";") || statement_ends_at(end);
    if (first == i && !is_p(t, "(") && ends && returned_statement(i, end))
        return true;
    if (is_p(e, "=") || is_p(e, ":=") || is_p(e, ",") || ends)
        error_at(toks[i].pos, "declarations start with let or var: write 'var %s:...', or 'let %s:...' if it "
                              "never changes",
                 toks[i].text, toks[i].text);
    return false;
}

static Stmt *parse_declaration(void) {
    Stmt *s = new_stmt(S_VAR, peek()->pos);
    s->storage = parse_storage();
    parse_alignas(); /* static alignas(16) var (#396) */
    bool is_let = accept_kw("let");
    if (!is_let && !accept_kw("var"))
        error_at(peek()->pos, "expected 'let' or 'var'");
    bool thread = thread_next;
    if (thread && !s->storage)
        s->storage = "static"; /* a thread_local in a block is static, each thread's own (#641) */
    bool saved = static_init;
    static_init = s->storage && !strcmp(s->storage, "static");
    parse_var_list(&s->vars, is_let, s->storage);
    static_init = saved;
    for (int i = 0; thread && i < s->vars.len; i++)
        take_thread_local(s->vars.data[i]);
    thread_next = false;
    return s;
}

/* one label of a case: of an enum with values, a case's bare name (#61);
   otherwise C's constant expression */
static void parse_case_label(Stmt *s) {
    if (switch_record && peek()->kind == TK_IDENT &&
        (is_p(peek2(), ":") || is_p(peek2(), ",") || is_p(peek2(), "("))) { /* case n:, case a, b:, case n(x): (#119) */
        int k;
        Var *c = case_named(switch_record, peek()->text, &k);
        if (!c)
            error_at(peek()->pos, "%s has no case '%s': the cases are %s", record_spelling(switch_record),
                     peek()->text, case_list(switch_record));
        Token *cn = advance();
        s->expr = new_expr(E_LITERAL, cn->pos);
        s->expr->text = strfmt("%d", k);
        s->name = c->name;
        if (accept_p("(")) {
            /* case n(x): (#119) binds x, a let, to the case's value for the
               case's body, as if let n(x) = e does; a let the enum still owns */
            if (!c->type)
                error_at(cn->pos, "case '%s' of %s carries no value: nothing to bind, write 'case %s:'", c->name,
                         record_spelling(switch_record), c->name);
            Token *b = peek();
            reject_kv_name(b);
            s->name2 = expect_ident(strfmt("a name, as in 'case %s(x):'", c->name));
            expect_p(")");
            s->type = c->type;
            declare_binding(s->name2, c->type, LET_EACH);
        }
        return;
    }
    bool saved = ident_annotation_ok;
    ident_annotation_ok = false;
    s->expr = parse_conditional();
    ident_annotation_ok = saved;
}

/* the Kelvin enum (C's kind) that t names, with its enumerators */
static Decl *plain_enum_of(Type *t) {
    if (t && t->kind == T_TYPEOF)
        t = t->elem;
    if (!t || t->kind != T_BASE || strncmp(t->name, "enum ", 5))
        return NULL;
    Decl *r = record_named(t->name + 5);
    return r && r->kind == D_ENUM && r->has_body ? r : NULL;
}

/* A switch's block (#63): it starts with a case, no case is empty before
   another (a case ends at the next: write `case a, b:` for one body), and
   every value is handled: every case of an enum with values, every
   enumerator of a Kelvin enum, or `default:`. One exhaustive by its cases
   is marked closed, for C. */
static void check_switch(Stmt *s) {
    List *l = &s->body->stmts;
    if (!l->len || (((Stmt *)l->data[0])->kind != S_CASE && ((Stmt *)l->data[0])->kind != S_DEFAULT))
        error_at(l->len ? ((Stmt *)l->data[0])->pos : s->body->pos, "a switch's block starts with 'case' or 'default:'");
    bool has_default = false;
    List labels = {0}; /* Stmt *: every case label, chains included */
    for (int k = 0; k < l->len; k++) {
        Stmt *x = l->data[k];
        if (x->kind == S_DEFAULT)
            has_default = true;
        if (x->kind != S_CASE && x->kind != S_DEFAULT)
            continue;
        for (Stmt *c = x; c && c->kind == S_CASE; c = c->els)
            list_push(&labels, c);
        Stmt *next = k + 1 < l->len ? l->data[k + 1] : NULL;
        if (next && (next->kind == S_CASE || next->kind == S_DEFAULT))
            error_at(next->pos, "a case ends at the next case, and the one before this has no body: write 'case a, "
                                "b:' to share a body, or 'break' to do nothing");
    }
    if (has_default)
        return;
    Decl *tr = tagged_record(s->type), *pe = tr ? NULL : plain_enum_of(s->type);
    Decl *r = tr ? tr : pe;
    if (!r)
        error_at(s->pos, "a switch handles every value: add 'default:'");
    Buf missing = {0};
    buf_puts(&missing, "");
    int n = 0;
    for (int i = 0; i < r->members.len; i++) {
        Var *m = r->members.data[i];
        bool found = false;
        for (int k = 0; !found && k < labels.len; k++) {
            Stmt *c = labels.data[k];
            found = tr ? c->name && !strcmp(c->name, m->name)
                       : c->expr->kind == E_IDENT && !strcmp(c->expr->text, m->cname ? m->cname : m->name);
        }
        if (!found)
            buf_printf(&missing, "%s%s", n++ ? ", " : "", m->name);
    }
    if (n)
        error_at(s->pos, "switch on %s is not exhaustive: %s %s missing; write every %s, or add 'default:'",
                 record_spelling(tr ? tr : pe), missing.buf, n == 1 ? "is" : "are", tr ? "case" : "enumerator");
    s->closed = true;
}

/* The condition of if, while or do (#23): a bool, with no parentheses
   needed, as in `if n > 0 { ... }` */
static Expr *parse_condition(const char *what) {
    if (is_p(peek(), "(")) {
        /* C's `if (x) y = 1;`: the body must be a block */
        Token *after = after_matching_paren(cur);
        /* after `do { } while (n > 0)`, the next line is the next statement (#35) */
        if (!strcmp(what, "do") && after && line_break(after - 1, after))
            after = NULL;
        if (after && (after->kind == TK_IDENT || after->kind == TK_NUMBER || after->kind == TK_STRING ||
                      after->kind == TK_TPL_HEAD ||
                      is_kw(after, "return") || is_kw(after, "break") || is_kw(after, "continue") ||
                      is_kw(after, "goto") || is_kw(after, "if") || is_kw(after, "while") || is_kw(after, "for") ||
                      is_kw(after, "do") || is_kw(after, "switch") || (is_p(after, ";") && strcmp(what, "do"))))
            error_at(after->pos, "the body of '%s' is a block: write '%s cond { ... }'", what, what);
    }
    bool saved = brace_ends_condition;
    brace_ends_condition = strcmp(what, "do") != 0;
    Expr *e = parse_expr();
    brace_ends_condition = saved;
    require_bool(e);
    return e;
}

/* the body of if, else, while or do: a block (#23) */
static Stmt *parse_block_body(const char *what) {
    if (!is_p(peek(), "{"))
        error_at(peek()->pos, "expected '{': the body of '%s' is a block, as in '%s cond { ... }'", what,
                 strcmp(what, "do") ? what : "while");
    return parse_block();
}

/* an integer, an enum, or a C typedef name kelvinc cannot see */
static bool is_integer_type(Type *t) {
    Decl *record;
    char c = type_class(t, &record);
    return c == 'i' || c == 'u';
}

/* for i in a..<b { } and for i in a...b { } (#28): i runs from a up to
   b, without b or with it, and is a let in the body. Both bounds are
   evaluated once. A bound is an expression down to the shifts, so
   `0..<n - 1` ends before n - 1. i's type is written (`for i: u8 in`) or
   comes from the bounds: the upper one's type if kelvinc sees it, else the
   lower one's, else i64 for literals. `for _ in 0..<n` names no variable. */
/* Where the binding of name that C will see sits, or -1: inside an
   anonymous function, the function around it is out of sight (#32) */
static int visible_binding(const char *name) {
    int locals = scope_marks.len ? (int)(intptr_t)scope_marks.data[0] : scope_names.len;
    for (int i = scope_names.len - 1; i >= 0; i--) {
        if (anon_start >= 0 && i >= locals && i < anon_start)
            continue;
        if (!strcmp(scope_names.data[i], name))
            return i;
    }
    return -1;
}

/* Does the declared length of an array parameter, evaluated again in the
   body, still give what it gave at the call? It does when it is made of
   numbers, lets and C's constants (BUFSIZ), with no call, no var and no
   name that a local hides (#30). */
static bool length_holds(Expr *e) {
    switch (e->kind) {
    case E_LITERAL:
    case E_SIZEOF_TYPE:
        return true;
    case E_IDENT: {
        int i = visible_binding(e->text);
        if (i < 0)
            return true; /* a C constant */
        if (i >= params_end)
            return false; /* a local hides it */
        /* a let, or a function or enumerator (no type); not a var */
        return (int)(intptr_t)scope_lets.data[i] != LET_NONE || !scope_types.data[i];
    }
    case E_BINARY:
        return length_holds(e->a) && length_holds(e->b);
    case E_PREFIX:
        return strcmp(e->op, "&") && length_holds(e->a);
    case E_TERNARY:
        return length_holds(e->a) && length_holds(e->b) && length_holds(e->c);
    case E_CAST:
    case E_SIZEOF_EXPR:
        return length_holds(e->a);
    case E_PROPERTY:
        return !strcmp(e->text, "size") && length_holds(e->a);
    default:
        return false;
    }
}

/* Is e part of a value that C discards at the end of the statement that
   makes it, a field of what a call or ?: returns? An array there is gone
   before the loop runs. A row of an array that kelvinc cannot see is
   taken to be one too. */
static bool in_temporary(Expr *e) {
    if (e->kind == E_INDEX) {
        Type *t = value_type(e->a);
        return (!t || t->kind == T_ARRAY) && in_temporary(e->a);
    }
    if (e->kind != E_FIELD || !e->a)
        return false;
    Expr *b = e->a;
    return b->kind == E_CALL || b->kind == E_METHOD || b->kind == E_TERNARY || in_temporary(b);
}

/* Is e main's argv, or a step from it along .next or .prev? Kelvin writes
   it u8^^, and C insists on char ** (P13). */
static bool from_main_argv(Expr *e) {
    if (e->kind == E_PROPERTY && (!strcmp(e->text, "next") || !strcmp(e->text, "prev")))
        return from_main_argv(e->a);
    if (e->kind != E_IDENT || !parsing_fn || parsing_fn->recv || strcmp(parsing_fn->name, "main") ||
        parsing_fn->params.len < 2)
        return false;
    return param_named(e->text) == parsing_fn->params.data[1];
}

/* for x in s { } (#30): each element of a sequence that ends at a
   terminator, chosen by s's type. A pointer to numbers or pointers gives
   s^, s.next^, ... up to the first 0 or nowhere, and a nowhere s is
   empty; a pointer to a struct with a `next` field gives each node's
   pointer along next, up to nowhere; an array of known length gives its
   elements, stopping early at a 0 or nowhere (an array of structs gives
   all of them). A let array parameter has the length it was declared
   with; a var one may have moved, so it is a pointer. A pointer kelvinc
   cannot see, such as getenv()'s, is walked like a pointer. x is a let,
   of the element's type unless written `for x:T in s`, and s is
   evaluated once. */
/* the method next of t, a struct or union of the program, which makes a
   value of t an iterator (#318), the one with no parameters where there
   are more; NULL where t has none */
static Decl *iterator_next(Type *t) {
    t = t ? unqualified(t) : NULL;
    if (is_iter(t)) /* Iterator<T> (#325) */
        return iter_builtin_next(t);
    if (!t || t->kind != T_BASE || !t->name)
        return NULL;
    Decl *found = NULL;
    for (int i = 0; i < functions.len; i++) {
        Decl *d = functions.data[i];
        if (!d->recv || d->setter || d->attribute || d->type_fn || strcmp(d->name, "next") || !d->recv->name ||
            strcmp(d->recv->name, t->name))
            continue;
        if (!found || (found->params.len && !d->params.len) || (!d->params.len && d->body))
            found = d;
    }
    return found;
}

/* Is e a place a var method may change: a variable, a member, an
   element, or what a pointer points to (#318)? */
static bool changeable_place(Expr *e) {
    return e->kind == E_IDENT || e->kind == E_FIELD || e->kind == E_INDEX || e->kind == E_DEREF;
}

/* the stand-in next of an Iterator<T> (#325), kv_iter_next, which
   gives a T?, as a var method that takes nothing would */
static Decl *iter_builtin_next(Type *it) {
    Decl *d = new_decl(D_FN, it->pos, NULL);
    d->name = "next";
    d->recv_name = "Iterator";
    d->var_method = true;
    d->iter_builtin = true;
    d->ret = optional_type(&(Token){.kind = TK_IDENT, .pos = it->pos, .text = "Iterator"}, unqualified(it)->elem);
    return d;
}

/* what an iterator's next gives, its Optional's some (#318) */
static Type *iterator_elem(Decl *next) {
    Decl *r = variant_record(next->ret);
    for (int i = 0; r && i < r->members.len; i++) {
        Var *m = r->members.data[i];
        if (!strcmp(m->name, "some"))
            return m->type;
    }
    return NULL;
}

/* it.map, .filter, .reduce, .flatMap (#319): the iterator walked to its
   end, its values gathered into an Array that the expression gives, which
   the Array's own method then walks and frees (#183); a var walked so
   stays at its end, as a for leaves it; at, the method's name */
static Expr *iterator_array(Expr *it, Decl *next, Token *at) {
    const char *tn = next->recv_name;
    if (!next->var_method || next->params.len || !next->ret || !is_optional_type(next->ret))
        error_at(at->pos, "'.%s' walks an iterator by its next(), a var method that takes nothing and gives each "
                          "value, then none: write 'var %s.next():T?'",
                 at->text, tn);
    if (let_target(it))
        error_at(at->pos, "'.%s' walks an iterator by its var next(), which changes '%s', a let: declare it with var",
                 at->text, let_target(it));
    reject_const_change(it, at->pos);
    Expr *x = new_expr(E_METHOD, at->pos);
    x->a = it;
    x->text = "next";
    x->op = changeable_place(it) ? "iter_array" : "iter_array_tmp";
    x->method = next;
    x->from = unqualified(value_type(it));
    x->type = array_type(at, iterator_elem(next));
    return x;
}

/* the method makeIterator of t, a struct or union of the program, which
   makes a value of t a Sequence (#321), the one with no parameters where
   there are more; NULL where t has none */
static Decl *sequence_maker(Type *t) {
    t = t ? unqualified(t) : NULL;
    if (!t || t->kind != T_BASE || !t->name)
        return NULL;
    Decl *found = NULL;
    for (int i = 0; i < functions.len; i++) {
        Decl *d = functions.data[i];
        if (!d->recv || d->setter || d->attribute || d->type_fn || strcmp(d->name, "makeIterator") ||
            !d->recv->name || strcmp(d->recv->name, t->name))
            continue;
        if (!found || (found->params.len && !d->params.len) || (!d->params.len && d->body))
            found = d;
    }
    return found;
}

/* s.makeIterator() (#321), the fresh iterator a Sequence gives, which the
   loop or the method walks; s reads and never changes, so it may be a
   let; at, where the error points */
static Expr *sequence_iterator(Expr *seq, Decl *mk, Pos at) {
    const char *tn = mk->recv_name;
    if (mk->var_method || mk->params.len || !mk->ret || !iterator_next(mk->ret))
        error_at(at, "a Sequence gives a fresh iterator by its makeIterator(), a let method that takes nothing and "
                     "gives a value whose 'var next():T?' gives each value: write 'let %s.makeIterator():I'",
                 tn);
    Expr *call = new_expr(E_METHOD, seq->pos);
    call->a = seq;
    call->text = "makeIterator";
    call->method = mk;
    return call;
}

/* a struct kelvinc makes for a lazy Sequence (#323), named, of one member */
static Decl *lazy_record(const char *name, const char *member, Type *t, Pos pos) {
    Decl *r = new_decl(D_STRUCT, pos, NULL);
    r->name = (char *)name;
    r->has_body = true;
    r->lazy = true;
    Var *m = xcalloc(1, sizeof *m);
    m->pos = pos;
    m->name = (char *)member;
    m->type = t;
    list_push(&r->members, m);
    list_push(&records, r);
    list_push(&lazy_records, r);
    return r;
}

/* a function of a lazy Sequence (#323), its body kelvinc's: hoisted as an
   anonymous function is, its prototype before the function that makes it */
static Decl *lazy_function(Decl *r, const char *name, Type *ret, Pos pos) {
    Decl *d = new_decl(D_FN, pos, "static");
    d->recv = base_type(strfmt("struct %s", r->name), pos);
    d->recv_name = r->name;
    d->name = (char *)name;
    d->ret = ret;
    d->cname = strfmt("%s__%s", r->name, name);
    d->body = new_stmt(S_BLOCK, pos);
    list_push(&functions, d);
    list_push(&anon_fns, d);
    return d;
}

/* the function of .lazy.map or .lazy.filter (#323, #327), of each value
   of type elem, as an Array's map or filter parses one; x the call, for
   its messages */
static Expr *parse_lazy_fn(Expr *x, Token *name, const char *member, Type *elem, const char *me) {
    bool is_map = !strcmp(member, "map");
    bool call = is_p(peek(), "(") && !line_ends_expression();
    if (!call && !(is_p(peek(), "{") && !brace_ends_condition && !line_starts_statement()))
        error_at(peek()->pos, "%s takes a function of a value: write '.lazy.%s(f)' or '.lazy.%s { ... }'", me, member,
                 member);
    Type *ctx = xcalloc(1, sizeof *ctx);
    ctx->kind = T_FUNC;
    ctx->pos = name->pos;
    list_push(&ctx->params, elem);
    ctx->elem = is_map ? NULL : base_type("bool", name->pos);
    bool saved = ident_annotation_ok, saved_brace = brace_ends_condition;
    Expr *f;
    infer_anon_result = is_map;
    bool_anon_result = is_map ? NULL : me;
    lend_anon_from = 0; /* each value lent (#244) */
    if (call) {
        advance();
        ident_annotation_ok = true;
        brace_ends_condition = false;
        if (is_p(peek(), ")"))
            error_at(peek()->pos, "%s takes a function of a value: write '.lazy.%s(f)' or '.lazy.%s { ... }'", me, member,
                     member);
        f = is_p(peek(), "{") ? anon_arg(ctx, 1, 0, x, false) : parse_assign();
        if (is_p(peek(), ","))
            error_at(peek()->pos, "%s takes one function", me);
        ident_annotation_ok = saved;
        brace_ends_condition = saved_brace;
        expect_p(")");
    } else {
        f = anon_arg(ctx, 1, 0, x, true);
        if (at_statement_level())
            trailing_end = cur;
    }
    infer_anon_result = false;
    bool_anon_result = NULL;
    lend_anon_from = -1;
    Type *ft = value_type(f);
    if (!ft || ft->kind != T_FUNC || ft->params.len != 1 || !ft->elem)
        error_at(f->pos, "%s takes a function of one parameter, a value, with a result, and this is %s", me,
                 ft ? kelvin_type(ft) : "not one");
    if (strcmp(kelvin_type(unqualified(ft->params.data[0])), kelvin_type(elem)))
        error_at(f->pos, "%s calls its function with each value, %s, and this takes %s", me, kelvin_type(elem),
                 kelvin_type(ft->params.data[0]));
    if (!is_map && strcmp(kelvin_type(unqualified(ft->elem)), "bool"))
        error_at(f->pos, "%s takes a function that says whether to keep a value, a bool, and this gives %s", me,
                 kelvin_type(ft->elem));
    return f;
}

/* s.lazy.map(f), s.lazy.filter(f) (#323), Swift's: a lazy Sequence, a
   struct kelvinc makes that holds base, the Sequence, a copy of it where
   it is a place that owns; its makeIterator gives an iterator whose next
   calls the base's next, and f, only when it is asked, so nothing is
   gathered, and an endless Sequence may be walked in part. A lazy
   Sequence's own map and filter are lazy too; the name read is member */
static Expr *parse_lazy_op(Expr *base, Token *name, const char *member) {
    bool is_map = !strcmp(member, "map");
    const char *me = strfmt("'.lazy.%s'", member);
    Type *bt = unqualified(value_type(base));
    Decl *mk = sequence_maker(bt);
    sequence_iterator(base, mk, name->pos); /* its makeIterator, checked */
    Type *itt = unqualified(mk->ret);
    Decl *nx = iterator_next(itt);
    if (!nx->var_method || nx->params.len || !nx->ret || !is_optional_type(nx->ret))
        error_at(name->pos, "%s walks an iterator by its next(), a var method that takes nothing and gives each value, "
                            "then none: write 'var %s.next():T?'",
                 me, nx->recv_name);
    Type *elem = iterator_elem(nx);
    Expr *x = new_expr(E_METHOD, name->pos);
    x->a = base;
    x->text = (char *)member;
    Expr *f = parse_lazy_fn(x, name, member, elem, me);
    Type *ft = value_type(f);
    int n = ++lazy_serial;
    Decl *seq = lazy_record(strfmt("_kv_lazy%d", n), "base", bt, name->pos);
    Decl *walk = lazy_record(strfmt("_kv_lazy%d_it", n), "it", itt, name->pos);
    Type *walk_t = base_type(strfmt("struct %s", walk->name), name->pos);
    Decl *maker = lazy_function(seq, "makeIterator", walk_t, name->pos);
    maker->lazy_maker = mk;
    Decl *next = lazy_function(walk, "next", is_map ? optional_type(name, unqualified(ft->elem)) : nx->ret, name->pos);
    next->var_method = true;
    next->lazy_op = member;
    next->lazy_fn = f;
    next->lazy_next = nx;
    next->lazy_lent = lends_param(f, 0);
    x->op = is_owner(bt) && owner_place(base) ? "lazy_make_copy" : "lazy_make";
    x->type = base_type(strfmt("struct %s", seq->name), name->pos);
    x->from = bt;
    return x;
}

/* it.lazy.map(f), it.lazy.filter(f) of an Iterator<T> (#327): an
   Iterator<U> whose state is it, moved in, and whose next asks it for each
   value and calls f only as it is asked, kelvinc's adapter _kv_iterN;
   one-shot, a plain Iterator, whose own map and filter are eager, so a
   chain writes .lazy again */
static Expr *parse_iter_lazy(Expr *base, Token *name, const char *member) {
    bool is_map = !strcmp(member, "map");
    const char *me = strfmt("'.lazy.%s'", member);
    Type *bt = unqualified(value_type(base));
    Type *elem = bt->elem;
    Expr *x = new_expr(E_METHOD, name->pos);
    x->a = base;
    x->text = (char *)member;
    Expr *f = parse_lazy_fn(x, name, member, elem, me);
    Type *ft = value_type(f);
    Type *u = is_map ? unqualified(ft->elem) : elem;
    move_argument(base, bt, "'.lazy'"); /* the Iterator moves in (O5) */
    Decl *ad = new_decl(D_FN, name->pos, "static");
    ad->name = strfmt("_kv_iter%d", ++iter_serial);
    ad->ret = optional_type(name, u);
    ad->iter_fn = f;
    ad->iter_state = bt;
    ad->lazy_op = member;
    ad->lazy_next = iter_builtin_next(bt);
    ad->lazy_lent = lends_param(f, 0);
    ad->body = new_stmt(S_BLOCK, name->pos);
    list_push(&anon_fns, ad);
    x->op = "iter_make";
    x->target = ad;
    x->from = bt;
    x->type = iter_type(name->pos, u);
    return x;
}

/* what .prefix takes (#372): all that iterates, a Sequence, an iterator,
   an Iterator<T>, an Array, a Dictionary, a Set, a String */
static bool prefix_receiver(Type *t) {
    t = unqualified(t);
    return t && (sequence_maker(t) || iterator_next(t) || is_iter(t) || is_array_owner(t) || is_dict_owner(t) ||
                 is_set_owner(t) || is_string(t) || is_range(t));
}

/* x.prefix(n) and x.prefix { ... } (#372), Haskell's take and takeWhile,
   Swift's prefix(_:) and prefix(while:): the first n values, or those up
   to the first that f says false for. Of an Array, a Dictionary, a Set or
   a String, a new one of the kind, eager; of what may be endless, a
   Sequence, an iterator or an Iterator<T>, a lazy Iterator<T> whose next
   asks the base only for the values it gives, so that
   Iterator(-1) { $0 += 1; $0 }.prefix(10) ends: kelvinc's adapter
   _kv_iterN, its state the base, moved in, a count left and a flag */
static Expr *parse_prefix(Expr *e, Token *name, bool call) {
    const char *me = "'.prefix'";
    Type *vt = unqualified(value_type(e));
    Decl *mk = sequence_maker(vt), *nx = mk ? NULL : iterator_next(vt);
    bool iter = !mk && !nx && is_iter(vt);
    Expr *base = e;
    Type *bt = vt, *elem = NULL;
    Decl *next = NULL;
    if (mk) { /* a Sequence: a fresh iterator of it */
        if (is_owner(vt) && !owner_place(e))
            e = make_temp(e, "a Sequence that an expression gives: bind it to a variable first");
        base = sequence_iterator(e, mk, name->pos);
        bt = unqualified(value_type(base));
        next = iterator_next(bt);
        elem = iterator_elem(next);
    } else if (nx) {
        next = nx;
        elem = iterator_elem(nx);
    } else if (iter) {
        next = iter_builtin_next(vt);
        elem = vt->elem;
    } else if (is_string(vt)) {
        elem = base_type("String", name->pos); /* each grapheme (#522) */
    } else if (is_range(vt)) {
        elem = vt->elem; /* a Range's (#373): of n a Range, of f an Iterator of it, below */
    } else {
        elem = vt->elem; /* an Array's element, a Set's, a Dictionary's value */
    }
    Expr *x = new_expr(E_METHOD, name->pos);
    x->a = base;
    x->text = "prefix";
    Type *ctx = xcalloc(1, sizeof *ctx);
    ctx->kind = T_FUNC;
    ctx->pos = name->pos;
    list_push(&ctx->params, elem);
    ctx->elem = base_type("bool", name->pos);
    bool saved = ident_annotation_ok, saved_brace = brace_ends_condition;
    Expr *n = NULL, *f = NULL;
    bool_anon_result = me;
    lend_anon_from = 0; /* each value lent (#244) */
    if (call) {
        advance();
        ident_annotation_ok = true;
        brace_ends_condition = false;
        if (is_p(peek(), ")"))
            error_at(peek()->pos, "%s takes a count, '.prefix(n)', or a function of a value, '.prefix { ... }'", me);
        if (is_p(peek(), "{")) {
            f = anon_arg(ctx, 1, 0, x, false);
        } else {
            Expr *a = parse_assign();
            Type *at = value_type(a);
            if (at && at->kind == T_FUNC)
                f = a;
            else
                n = a;
        }
        if (is_p(peek(), ","))
            error_at(peek()->pos, "%s takes one count, or one function", me);
        ident_annotation_ok = saved;
        brace_ends_condition = saved_brace;
        expect_p(")");
    } else {
        f = anon_arg(ctx, 1, 0, x, true);
        if (at_statement_level())
            trailing_end = cur;
    }
    bool_anon_result = NULL;
    lend_anon_from = -1;
    if (n) {
        Decl *r;
        char c = expr_class(n, &r);
        bool flag = n->is_bool || bool_shape(n);
        if (flag || (c != 'i' && c != 'u'))
            error_at(n->pos, "%s takes a count, an integer, or a function that says whether to keep each value, and this is %s",
                     me, flag ? "a bool" : c == 'f' ? "a floating-point number" : value_type(n) ? kelvin_type(value_type(n)) : "not one");
    } else {
        Type *ft = value_type(f);
        if (!ft || ft->kind != T_FUNC || ft->params.len != 1 || !ft->elem)
            error_at(f->pos, "%s takes a function of one parameter, a value, with a result, and this is %s", me,
                     ft ? kelvin_type(ft) : "not one");
        if (strcmp(kelvin_type(unqualified(ft->params.data[0])), kelvin_type(elem)))
            error_at(f->pos, "%s calls its function with each value, %s, and this takes %s", me, kelvin_type(elem),
                     kelvin_type(ft->params.data[0]));
        if (strcmp(kelvin_type(unqualified(ft->elem)), "bool"))
            error_at(f->pos, "%s takes a function that says whether to keep a value, a bool, and this gives %s", me,
                     kelvin_type(ft->elem));
    }
    list_push(&x->items, n ? n : f);
    if (is_range(vt) && n) { /* r.prefix(n) (#373): the Range of its first n values */
        x->op = "range_prefix";
        x->from = vt;
        x->type = vt;
        return x;
    }
    if (is_range(vt)) { /* r.prefix { ... } (#373): lazy, of the Range's Iterator */
        base = range_iter(e, NULL, name->pos);
        x->a = base;
        bt = unqualified(value_type(base));
        next = iter_builtin_next(bt);
    }
    if (next) { /* lazy: an Iterator<T> of the base, moved in */
        if (!mk && is_owner(bt))
            move_argument(base, bt, "'.prefix'");
        Decl *ad = new_decl(D_FN, name->pos, "static");
        ad->name = strfmt("_kv_iter%d", ++iter_serial);
        ad->ret = next->ret;
        ad->iter_fn = f;
        ad->iter_state = bt;
        ad->lazy_op = f ? "prefix_while" : "prefix";
        ad->lazy_next = next;
        ad->lazy_lent = f ? lends_param(f, 0) : false;
        ad->body = new_stmt(S_BLOCK, name->pos);
        list_push(&anon_fns, ad);
        x->op = "iter_prefix";
        x->target = ad;
        x->from = bt;
        x->type = iter_type(name->pos, elem);
        return x;
    }
    const char *kind = is_string(vt) ? "string" : is_dict_owner(vt) ? "dict" : is_set_owner(vt) ? "set" : "array";
    x->op = strfmt("%s_prefix%s%s%s", kind, f ? "While" : "", owner_place(e) ? "" : "_tmp",
                   f && lends_param(f, 0) ? "_lent" : "");
    x->from = vt;
    x->type = vt;
    return x;
}

static Stmt *parse_for_each(Stmt *s, Type *written) {
    s->kind = S_FOR_EACH;
    Expr *seq = s->expr;
    Type *t = value_type(seq);
    Var *param = seq->kind == E_IDENT ? param_named(seq->text) : NULL;
    if (param && param->is_let && param->type->kind == T_ARRAY && param->type->size) {
        if (!length_holds(param->type->size))
            error_at(seq->pos,
                     "for over %s: its declared length uses a call, a var or a name that a local hides, so it "
                     "may not be what it was at the call; index it, as in 'for i in 0..<n'",
                     param->name);
        t = param->type;
        s->step = t->size;
    } else if (t && t->kind == T_ARRAY && t->size && zero_size(t->elem)) {
        s->step = t->size; /* elements of no size: their declared count (#499) */
    }
    if ((!t || t->kind == T_ARRAY) && in_temporary(seq))
        error_at(seq->pos, "for over an array in a value that a call or '?:' returns: C discards the value before "
                           "the loop runs, so copy it into a let first, as in 'let v = make(); for x in v.xs'");
    Type *elem = NULL;
    Decl *record = NULL;
    bool io_read = seq->kind == E_METHOD && seq->op && !strcmp(seq->op, "io") && !strcmp(seq->text, "read");
    bool io_lines = seq->kind == E_PROPERTY && seq->op && !strcmp(seq->op, "io") && !strcmp(seq->text, "lines");
    Decl *next = io_read || io_lines ? NULL : iterator_next(t);
    if (next) {
        /* an iterator (#318): each value its var next():T? gives, up to
           none; the loop changes it, as next does */
        const char *tn = next->recv_name;
        if (!next->var_method)
            error_at(seq->pos, "for walks an iterator by its next(), which changes it, and '%s.next' is a let method, "
                               "which reads it: write 'var %s.next():T?'",
                     tn, tn);
        if (next->params.len || !next->ret || !is_optional_type(next->ret))
            error_at(seq->pos, "for walks an iterator by its next(), which takes nothing and gives each value, then "
                               "none: write 'var %s.next():T?'",
                     tn);
        if (s->name2)
            error_at(s->pos, "two loop variables walk a Dictionary's entries; an iterator's values take one");
        if (let_target(seq))
            error_at(seq->pos, "for walks an iterator by its var next(), which changes '%s', a let: declare it with var",
                     let_target(seq));
        reject_const_change(seq, seq->pos);
        if (!changeable_place(seq))
            error_at(seq->pos, "for walks an iterator by its var next(), which changes it, so it is a variable");
        s->each = EACH_ITER;
        s->next = next;
        elem = iterator_elem(next);
        if (written && strcmp(kelvin_type(written), kelvin_type(elem)))
            error_at(written->pos, "the loop variable of %s is %s, what its next() gives, not %s", tn,
                     kelvin_type(elem), kelvin_type(written));
        s->elem = next->ret;
        Type *x = xcalloc(1, sizeof *x);
        *x = *elem;
        x->is_const = x->is_volatile = x->is_restrict = false;
        s->type = x;
        open_scope();
        if (strcmp(s->name, "_"))
            declare_binding(s->name, x, LET_EACH);
        if (!is_p(peek(), "{"))
            error_at(peek()->pos, "expected '{': the body of 'for' is a block, as in 'for %s in s { ... }'", s->name);
        s->body = parse_block();
        close_scope();
        return s;
    }
    if (io_read || io_lines) {
        /* f.read(n): the next n bytes at most, a Bytes; f.lines: each line,
           a Result<String, i64> (#82, #406), err the offset in the line
           where its UTF-8 breaks; the loop owns the one it holds, x
           borrows it */
        if (s->name2)
            error_at(s->pos, "two loop variables walk a Dictionary's entries; an IO's chunks or lines take one");
        s->each = io_read ? EACH_IO_READ : EACH_IO_LINES;
        if (io_read)
            s->step = seq->items.data[0];
        elem = io_read ? base_type("Bytes", seq->pos)
                       : variant_type(&(Token){.kind = TK_IDENT, .pos = seq->pos, .text = "lines"}, "res",
                                      base_type("String", seq->pos), base_type("i64", seq->pos));
        if (written && strcmp(kelvin_type(written), kelvin_type(elem)))
            error_at(written->pos, "the loop variable of %s is a %s, not %s", io_read ? ".read(n)" : ".lines",
                     kelvin_type(elem), kelvin_type(written));
    } else if (is_set_owner(t)) { /* its elements, in order (#71) */
        if (!owner_place(seq))
            error_at(seq->pos, "for over a Set that an expression gives: bind it to a variable first");
        if (s->name2)
            error_at(s->pos, "two loop variables walk a Dictionary's entries; a Set's elements take one");
        s->each = EACH_DICT;
        elem = t->elem;
    } else if (is_dict_owner(t)) { /* its entries, in order (#65): the key, or key and value */
        if (!owner_place(seq))
            error_at(seq->pos, "for over a Dictionary that an expression gives: bind it to a variable first");
        s->each = EACH_DICT;
        elem = t->key;
    } else if (is_bytes(t) || is_string(t) || is_array_owner(t)) {
        /* its count bytes, NULs included (#54); a String's codepoints
           (#55); an Array's elements (#57) */
        if (!owner_place(seq))
            error_at(seq->pos, "for over a %s that an expression gives: bind it to a variable first",
                     is_bytes(t) ? "Bytes" : is_string(t) ? "String" : "Array");
        s->each = is_string(t) ? EACH_STRING : EACH_BYTES;
        elem = is_array_owner(t) ? t->elem : base_type(is_bytes(t) ? "u8" : "u32", seq->pos);
        /* a String's graphemes (#522), each a String the loop holds; by
           codepoint of s.codepoints (#521, #527) and of a type written,
           for n:u32 in s (#480) */
        if (is_string(t) && !s->codepoints && (!written || is_string(written)))
            elem = base_type("String", seq->pos);
    } else if (!t) {
        s->each = EACH_UNSEEN;
    } else if (t->kind == T_ARRAY) {
        if (!t->size)
            error_at(seq->pos, "a flexible array member has no length to walk: index it");
        elem = t->elem;
        if (elem->kind == T_ARRAY)
            error_at(seq->pos, "for over an array of arrays: index it, as in 'for x in a[0]'");
        char c = elem->kind == T_BASE ? type_class(elem, &record) : 'n';
        s->each = c == 's' || c == 'c' ? EACH_RECORDS : EACH_ARRAY;
    } else if (t->kind == T_PTR) {
        elem = t->elem;
        char c = elem->kind == T_BASE ? type_class(elem, &record) : 'n';
        if (elem->kind == T_BASE && !strcmp(elem->name, "any"))
            error_at(seq->pos, "an any^ has no elements to walk: convert it first, as in 'p as u8^'");
        if (c == 'c')
            error_at(seq->pos, "for over %s: kelvinc cannot see its fields, so it cannot follow a next field",
                     kelvin_type(t));
        if (c == 's') {
            Var *next = NULL;
            for (int i = 0; i < record->members.len; i++) {
                Var *m = record->members.data[i];
                if (!strcmp(m->name, "next"))
                    next = m;
            }
            if (!next || next->type->kind != T_PTR)
                error_at(seq->pos, "for over %s: a list is followed through a pointer field named next, and %s "
                                   "has none",
                         kelvin_type(t), kelvin_type(elem));
            s->each = EACH_LIST;
            elem = t; /* the loop variable is the node's pointer */
            if (written && written->kind != T_PTR)
                error_at(written->pos, "the loop variable of a list is each node's pointer, %s, not %s",
                         kelvin_type(t), kelvin_type(written));
        } else {
            s->each = EACH_POINTER;
            s->from_argv = elem->kind == T_PTR && from_main_argv(seq);
        }
    } else {
        Decl *r;
        if (type_class(t, &r) != 'u')
            error_at(seq->pos, "for x in s walks a pointer, a list or an array, and this is %s; for a count, "
                               "write 'for i in 0..<n'",
                     kelvin_type(t));
        s->each = EACH_UNSEEN; /* a C typedef, such as a char pointer */
    }
    if (s->name2 && s->each != EACH_DICT)
        error_at(s->pos, "two loop variables walk a Dictionary's entries, 'for k, v in d', and this is %s",
                 t ? kelvin_type(t) : "not one");
    /* the hidden pointer reads s's elements; only x takes a written type */
    s->elem = s->each == EACH_DICT ? t->elem : elem;
    Type *x = written ? written : elem;
    /* x is a copy, so it drops the element's qualifiers */
    if (x) {
        Type *plain = xcalloc(1, sizeof *plain);
        *plain = *x;
        plain->is_const = plain->is_volatile = plain->is_restrict = false;
        x = plain;
    }
    s->type = x;
    open_scope();
    if (strcmp(s->name, "_"))
        declare_binding(s->name, x, LET_EACH);
    if (s->name2 && strcmp(s->name2, "_")) {
        Type *vt = xcalloc(1, sizeof *vt);
        *vt = *s->elem;
        vt->is_const = vt->is_volatile = vt->is_restrict = false;
        declare_binding(s->name2, vt, LET_EACH);
    }
    if (!is_p(peek(), "{"))
        error_at(peek()->pos, "expected '{': the body of 'for' is a block, as in 'for %s in s { ... }'", s->name);
    s->body = parse_block();
    close_scope();
    return s;
}

static Stmt *parse_for_each_hold(Stmt *s, Type *written);

/* for x in s of a Sequence (#321): x walks s.makeIterator(), a fresh
   iterator held for the loop, and s stays as it was; a Sequence an
   expression gives that owns is held first, around it, and freed after */
static Stmt *parse_for_each_held(Stmt *s, Type *written) {
    Expr *seq = s->expr;
    if (seq->kind == E_METHOD && seq->attr && !strcmp(seq->text, "codepoints") && is_string(value_type(seq->a))) {
        /* for c in s.codepoints (#521): s walked by codepoint, in place,
           with no Array made of them */
        s->expr = seq = seq->a;
        s->codepoints = true;
        if (!written) /* each a u32, as the Array's elements are (#527) */
            written = base_type("u32", seq->pos);
    }
    Type *t = value_type(seq);
    Decl *mk = sequence_maker(t);
    if (!mk)
        return parse_for_each_hold(s, written);
    if (s->name2)
        error_at(s->pos, "two loop variables walk a Dictionary's entries; a Sequence's values take one");
    Stmt *decl = NULL;
    if (is_owner(t) && !owner_place(seq)) {
        Var *v = xcalloc(1, sizeof *v);
        v->name = strfmt("_kv_tmp%d", ++temp_serial);
        v->pos = seq->pos;
        v->type = unqualified(t);
        v->init = seq;
        v->is_let = true;
        declare_binding(v->name, v->type, LET_VALUE);
        Expr *id = new_expr(E_IDENT, seq->pos);
        id->text = v->name;
        seq = id;
        decl = new_stmt(S_VAR, s->pos);
        list_push(&decl->vars, v);
    }
    s->expr = sequence_iterator(seq, mk, seq->pos);
    Stmt *loop = parse_for_each_hold(s, written);
    if (!decl)
        return loop;
    Stmt *block = new_stmt(S_BLOCK, s->pos);
    list_push(&block->stmts, decl);
    list_push(&block->stmts, loop);
    return block;
}

/* for x in make() (#187): what the loop walks, held in a hidden let of a
   block around the loop, which frees it when the loop is done; an IO's
   .read(n) and .lines walk as they read, and are left as they are */
static Stmt *parse_for_each_hold(Stmt *s, Type *written) {
    Expr *seq = s->expr;
    Type *t = value_type(seq);
    bool io_walk = (seq->kind == E_METHOD && seq->op && !strcmp(seq->op, "io") && !strcmp(seq->text, "read")) ||
                   (seq->kind == E_PROPERTY && seq->op && !strcmp(seq->op, "io") && !strcmp(seq->text, "lines"));
    /* an iterator an expression gives, as for x in countdown(3), is held
       in a hidden var, which its next() changes (#318) */
    bool iter = !io_walk && iterator_next(t) && !changeable_place(seq);
    if (!iter && (io_walk || !is_owner(t) || owner_place(seq)))
        return parse_for_each(s, written);
    Var *v = xcalloc(1, sizeof *v);
    v->name = strfmt("_kv_tmp%d", ++temp_serial);
    v->pos = seq->pos;
    v->type = unqualified(t);
    v->init = seq;
    v->is_let = !iter;
    declare_binding(v->name, v->type, iter ? LET_NONE : LET_VALUE);
    Expr *id = new_expr(E_IDENT, seq->pos);
    id->text = v->name;
    s->expr = id;
    Stmt *decl = new_stmt(S_VAR, s->pos);
    list_push(&decl->vars, v);
    Stmt *loop = parse_for_each(s, written);
    Stmt *block = new_stmt(S_BLOCK, s->pos);
    list_push(&block->stmts, decl);
    list_push(&block->stmts, loop);
    return block;
}

/* for x in r of a Range (#373): x walks its values, the kind read at run
   time, a let of T, or written 'for x:U in r', each converted */
static Stmt *parse_for_range(Stmt *s, Type *written) {
    if (s->name2)
        error_at(s->pos, "two loop variables walk a Dictionary's entries, 'for k, v in d': a Range counts with one");
    if (written && !is_integer_type(written))
        error_at(written->pos, "a range is of integers, not %s", kelvin_type(written));
    s->each = 1;
    s->elem = unqualified(value_type(s->expr))->elem;
    Type *plain = xcalloc(1, sizeof *plain);
    *plain = *(written ? written : s->elem);
    plain->is_const = plain->is_volatile = plain->is_restrict = false;
    s->type = plain;
    open_scope();
    if (strcmp(s->name, "_"))
        declare_binding(s->name, plain, LET_RANGE);
    if (!is_p(peek(), "{"))
        error_at(peek()->pos, "expected '{': the body of 'for' is a block, as in 'for %s in r { ... }'", s->name);
    s->body = parse_block();
    close_scope();
    return s;
}

/* for line in IO(path).lines, for b in IO(path).read(n) (#466): the IO
   the expression gives is held as a temporary around the property, which
   the loop would not see as an IO's walk; each temporary becomes a hidden
   let of a block around the loop, which closes it when the loop is done,
   and the loop walks the IO as it would a variable's. NULL where the
   sequence is no IO's walk held so */
static Stmt *parse_for_io_held(Stmt *s, Type *written) {
    List vars = {0};
    Expr *e = s->expr;
    while (e->kind == E_TEMP && !e->op && e->b) {
        Var *v = xcalloc(1, sizeof *v);
        v->name = e->text;
        v->pos = e->pos;
        v->type = e->type;
        v->init = e->a;
        v->is_let = true;
        list_push(&vars, v);
        e = e->b;
    }
    bool io_walk = (e->kind == E_METHOD && e->op && !strcmp(e->op, "io") && !strcmp(e->text, "read")) ||
                   (e->kind == E_PROPERTY && e->op && !strcmp(e->op, "io") && !strcmp(e->text, "lines"));
    if (!vars.len || !io_walk)
        return NULL;
    s->expr = e;
    Stmt *block = new_stmt(S_BLOCK, s->pos);
    for (int i = 0; i < vars.len; i++) {
        Stmt *d = new_stmt(S_VAR, s->pos);
        list_push(&d->vars, vars.data[i]);
        list_push(&block->stmts, d);
    }
    list_push(&block->stmts, parse_for_each(s, written));
    return block;
}

static Stmt *parse_for_in(Pos pos) {
    Stmt *s = new_stmt(S_FOR_IN, pos);
    Token *name = peek();
    reject_kv_name(name);
    s->name = advance()->text;
    if (accept_p(",")) { /* for k, v in d: a Dictionary's entries (#65) */
        reject_kv_name(peek());
        s->name2 = expect_ident("the value's name, as in 'for k, v in d'");
    }
    Type *written = accept_p(":") ? parse_type() : NULL;
    if (peek()->kind != TK_IDENT || strcmp(peek()->text, "in"))
        error_at(peek()->pos, "expected 'in', as in 'for %s in 0..<n { ... }', or 'for (...)'", s->name);
    advance();
    int prec = binary_prec(&(Token){.kind = TK_PUNCT, .text = "<<"});
    bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
    brace_ends_condition = brace_in_for = true; /* `for c in s {` */
    if (is_p(peek(), "..<") || is_p(peek(), "...")) { /* for i in ..<n, ...n: from 0 (#373) */
        s->expr = new_expr(E_LITERAL, peek()->pos);
        s->expr->text = "0";
    } else {
        s->expr = parse_binary(prec);
    }
    brace_ends_condition = saved_brace;
    brace_in_for = saved_for;
    if (is_p(peek(), ".."))
        error_at(peek()->pos, "expected '..<' or '...' in a range, as in '0..<n' or '1...n'");
    if (!is_p(peek(), "...") && !is_p(peek(), "..<")) {
        if (is_range(value_type(s->expr)))
            return parse_for_range(s, written);
        Stmt *io = parse_for_io_held(s, written);
        if (io)
            return io;
        return parse_for_each_held(s, written);
    }
    if (s->name2)
        error_at(pos, "two loop variables walk a Dictionary's entries, 'for k, v in d': a range counts with one");
    if (accept_p("..."))
        s->closed = true;
    else if (!accept_p("..<"))
        error_at(peek()->pos, "expected '..<' or '...' in a range, as in '0..<n' or '1...n'");
    if (s->closed && is_p(peek(), "{")) { /* for i in 0... { }: up to the type's largest (#373) */
        s->step = NULL;
    } else {
        bool saved = brace_ends_condition;
        saved_for = brace_in_for;
        brace_ends_condition = brace_in_for = true;
        s->step = parse_binary(prec);
        brace_ends_condition = saved;
        brace_in_for = saved_for;
    }
    /* both bounds, and a written type, must be integers */
    if (written && !is_integer_type(written))
        error_at(written->pos, "a range is of integers, not %s", kelvin_type(written));
    Type *t = written;
    for (int i = 0; i < 2; i++) {
        Expr *bound = i == 0 ? s->step : s->expr;
        if (!bound)
            continue;
        Type *seen = value_type(bound);
        const char *lit = literal_type(bound);
        if (seen && !is_integer_type(seen))
            error_at(bound->pos, "a range is of integers, not %s", kelvin_type(seen));
        if (lit && strcmp(lit, "i64"))
            error_at(bound->pos, "a range is of integers, not %s", lit);
        if (!t && seen)
            t = seen;
    }
    if (!t)
        t = base_type("i64", name->pos);
    if (!s->step && !range_int(unqualified(t)))
        error_at(t->pos, "a range without an end walks up to its type's largest, and this is %s: write the type, as in "
                         "'for %s:int64 in 0... { }'",
                 kelvin_type(t), s->name);
    /* the counter must change: drop const and volatile from the bound's type */
    Type *plain = xcalloc(1, sizeof *plain);
    *plain = *t;
    plain->is_const = plain->is_volatile = plain->is_restrict = false;
    plain->unqual = plain->kind == T_TYPEOF; /* also those __typeof__ keeps (#34) */
    t = plain;
    s->type = t;
    open_scope();
    if (strcmp(s->name, "_"))
        declare_binding(s->name, t, LET_RANGE);
    if (!is_p(peek(), "{"))
        error_at(peek()->pos, "expected '{': the body of 'for' is a block, as in 'for %s in a..<b { ... }'", s->name);
    s->body = parse_block();
    close_scope();
    return s;
}

static Stmt *parse_stmt_here(void);

/* Does the block at token i hold a label, which goto may reach? */
static bool holds_label(int i) {
    if (!is_p(&toks[i], "{"))
        return false;
    int end = skip_nested(i);
    for (int k = i + 1; k < end; k++)
        if (toks[k].kind == TK_IDENT && is_p(&toks[k + 1], ":") &&
            (is_p(&toks[k - 1], "{") || is_p(&toks[k - 1], "}") || is_p(&toks[k - 1], ";") ||
             line_break(&toks[k - 1], &toks[k])))
            return true;
    return false;
}

static char *raw_text(int i, int end);

/* a variable that a static_assert's condition reads (#394), which C does
   not count as a constant, or NULL; sizeof and .size read none */
static const char *unconstant(Expr *e) {
    if (!e || e->kind == E_SIZEOF_TYPE || e->kind == E_SIZEOF_EXPR ||
        (e->kind == E_PROPERTY && e->text && (!strcmp(e->text, "size") || !strcmp(e->text, "align"))))
        return NULL;
    if (e->kind == E_IDENT)
        return lookup_type(e->text) && !enum_of(e->text) && !function_named(e->text) ? e->text : NULL;
    const char *v = unconstant(e->a);
    v = v ? v : unconstant(e->b);
    v = v ? v : unconstant(e->c);
    for (int i = 0; !v && i < e->items.len; i++)
        v = unconstant(e->items.data[i]);
    return v;
}

/* static_assert(cond) or static_assert(cond, "message") (#394), C23's
   name: C's _Static_assert, which the C compiler judges as it compiles,
   its message the condition as written where none is */
static void parse_static_assert(Expr **cond, char **message) {
    Token *kw = advance();
    if (is_kw(kw, "_Static_assert"))
        error_at(kw->pos, "'_Static_assert' is C11's spelling: Kelvin writes static_assert(cond, \"message\"), its "
                          "message optional");
    expect_p("(");
    int start = cur;
    *cond = parse_assign();
    int end = cur;
    const char *v = unconstant(*cond);
    if (v)
        error_at((*cond)->pos, "a static_assert is judged as C compiles, before the program runs, and '%s' is a "
                               "variable, which C does not count as a constant",
                 v);
    if (accept_p(",")) {
        if (peek()->kind != TK_STRING || peek()->tpl)
            error_at(peek()->pos, "a static_assert's message is a string literal: static_assert(cond, \"message\")");
        Buf b = {0};
        while (peek()->kind == TK_STRING && !peek()->tpl)
            buf_printf(&b, "%s%s", b.len ? " " : "", advance()->text);
        *message = b.buf;
    } else {
        const char *t = raw_text(start, end);
        Buf b = {0};
        buf_puts(&b, "\"");
        for (; *t; t++) {
            if (*t == '\\' || *t == '"')
                buf_printf(&b, "\\%c", *t);
            else if (*t == '\n')
                buf_puts(&b, " ");
            else if (*t == '?')
                buf_puts(&b, "\\?");
            else
                buf_putn(&b, t, 1);
        }
        buf_puts(&b, "\"");
        *message = b.buf;
    }
    expect_p(")");
    end_statement();
}

/* x, x^, x[i]: what C could read as a declarator (#402) */
static bool declarator_like(Expr *e) {
    if (e->kind == E_IDENT)
        return true;
    return (e->kind == E_DEREF || e->kind == E_INDEX) && e->a && declarator_like(e->a);
}

/* a statement name(x), or name(x) = v, of a name kelvinc does not see
   (#402): were name a C typedef, C would read it as a declaration of x,
   shadowing an x around it, so the C is if (1) name(x), where a
   declaration is no statement and a typedef there C's error, and a call
   or a macro is as before */
static bool declaration_shaped(Expr *e) {
    Expr *c = e->kind == E_BINARY && !strcmp(e->op, "=") ? e->a : e;
    return c->kind == E_CALL && c->a && c->a->kind == E_IDENT && c->items.len == 1 &&
           declarator_like(c->items.data[0]) && binding_index(c->a->text) < 0 && !function_named(c->a->text) &&
           strcmp(c->a->text, "print") && strcmp(c->a->text, "println"); /* the prelude's */
}

static Stmt *parse_stmt(void) {
    int saved = stmt_start;
    end_alignas(); /* the declaration before took it, or nothing did (#396) */
    if (is_kw(peek(), "alignas") || is_kw(peek(), "_Alignas")) {
        parse_alignas();
        if (!binding_ahead(cur))
            error_at(align_tok->pos, "'alignas' is for a variable or a member: 'alignas(16) var buf:[u8](64)'");
    }
    stmt_start = cur;
    Stmt *s = parse_stmt_here();
    stmt_start = saved;
    return s;
}

static Stmt *parse_stmt_here(void) {
    Token *t = peek();
    Pos pos = t->pos;
    bool as_body = stmt_is_body;
    stmt_is_body = false;
    reject_typedef(t);

    if (t->kind == TK_IDENT && !strcmp(t->text, "thread_local") &&
        (is_kw(peek2(), "var") || is_kw(peek2(), "let") || is_kw(peek2(), "static"))) { /* (#641) */
        if (as_body)
            error_at(pos, "a declaration cannot be the body of a statement or follow a label; put it in a block, "
                          "or write 'label: ;' before it");
        Stmt *s = parse_declaration();
        end_statement();
        return s;
    }
    if (is_kw(t, "_Thread_local"))
        error_at(pos, "'_Thread_local' is C's spelling: Kelvin writes 'thread_local var x' (#641)");
    if (t->kind == TK_INLINE_C) { /* C statements where they stand (#198) */
        if (as_body)
            error_at(pos, "#inline C cannot be the body of a statement or follow a label; put it in a block");
        Stmt *s = new_stmt(S_INLINE_C, pos);
        s->name = advance()->text;
        return s;
    }
    if (is_p(t, "{"))
        return parse_block();
    if (accept_p(";"))
        return new_stmt(S_EMPTY, pos);
    if (binding_ahead(cur)) {
        int at = cur + 1 + (is_kw(t, "static") || is_kw(t, "extern"));
        Decl *lr = toks[at].kind == TK_IDENT && is_p(&toks[at + 1], ".") ? record_path(at, NULL) : NULL;
        if (lr && lr->kelvin_name && !strncmp(lr->name, "_kv_", 4)) /* (#391) */
            error_at(toks[at].pos, "a method of a type defined inside a function is not available yet: define %s at "
                                   "the top level, or write a function that takes it",
                     lr->kelvin_name);
        reject_c_fn_pointer(at, "var ");
        if (function_shape(at) == 2 && params_ahead(at + 1)) {
            /* let f(...):R { ... } inside a function (#180): a function of the
               program as one at the top level is, written where it is used,
               named in this block alone, and seeing globals and its own
               parameters, not the locals around it, as C has no closures */
            if (!is_kw(t, "let") || !parsing_fn)
                error_at(toks[at].pos, "a function defined inside a function is written 'let %s(...)', in a function's body",
                         toks[at].text);
            advance();
            parse_nested_fn(pos);
            return new_stmt(S_EMPTY, pos);
        }
        if (as_body)
            error_at(pos, "a declaration cannot be the body of a statement or follow a label; put it in a block, "
                          "or write 'label: ;' before it");
        Stmt *s = parse_declaration();
        end_statement();
        return s;
    }
    bool annotation = reject_bare_declaration(cur);
    if (is_kw(t, "register") && (is_kw(peek2(), "var") || is_kw(peek2(), "let"))) /* left out on purpose (#640) */
        error_at(t->pos, "'register' is C's hint to keep a variable in a register, which compilers decide for "
                         "themselves: Kelvin leaves it out on purpose (#640); write 'var' alone");
    if (is_kw(t, "static") || is_kw(t, "extern") || is_kw(t, "register") || is_kw(t, "auto"))
        reject_c_declaration();
    if (accept_kw("if")) {
        Stmt *s = new_stmt(S_IF, pos);
        if (is_kw(peek(), "let")) {
            /* if let x = e { ... } (#74): e an Optional or a Result; its value
               binds x, a let it still owns, when present */
            advance();
            Token *name = peek();
            reject_kv_name(name);
            char *first = expect_ident("a name, as in 'if let x = e'");
            char *casename = NULL;
            if (accept_p("(")) {
                /* if let err(e) = r (#78): the case by its name, and the
                   name its value binds; of any enum with values */
                casename = first;
                reject_kv_name(peek());
                s->name = expect_ident(strfmt("a name, as in 'if let %s(x) = e'", casename));
                expect_p(")");
            } else {
                s->name = first;
            }
            if (!accept_p("="))
                error_at(peek()->pos, "expected '=' after the name of 'if let %s'", s->name);
            bool saved_brace = brace_ends_condition;
            brace_ends_condition = true;
            s->expr = parse_expr();
            brace_ends_condition = saved_brace;
            Type *et = value_type(s->expr);
            Decl *r = et ? (casename ? tagged_record(et) : variant_record(et)) : NULL;
            if (!r)
                error_at(s->expr->pos, casename ? "'if let %s(%s)' takes an enum with values, a Result or an Optional, and this is %s"
                                                : "'if let' takes an Optional or a Result, and this is %s",
                         casename ? casename : et ? kelvin_type(et) : "not one", casename ? s->name : "",
                         et ? kelvin_type(et) : "not one");
            if (casename) {
                int k;
                Var *c = case_named(r, casename, &k);
                if (!c)
                    error_at(name->pos, "%s has no case '%s': its cases are %s", kelvin_type(et), casename, case_list(r));
                if (!c->type)
                    error_at(name->pos, "case '%s' of %s carries no value to bind: test it with '.is(%s)'", casename,
                             kelvin_type(et), casename);
                s->each = k;
            } else {
                s->each = value_case(r);
            }
            s->elem = unqualified(et);
            Type *vt = xcalloc(1, sizeof *vt);
            *vt = *((Var *)r->members.data[s->each])->type;
            vt->is_const = vt->is_volatile = vt->is_restrict = false;
            s->type = vt;
            s->closed = s->expr->kind == E_IDENT || s->expr->kind == E_FIELD || s->expr->kind == E_INDEX ||
                        s->expr->kind == E_DEREF; /* a place: read where it is */
            Moved began = moved_now(); /* (#605) */
            open_scope();
            declare_binding(s->name, vt, LET_EACH);
            s->body = parse_block_body("if let");
            close_scope();
            if (accept_kw("else")) {
                if (!is_kw(peek(), "if") && !is_p(peek(), "{"))
                    error_at(peek()->pos, "expected '{' or 'if' after 'else': the body of 'else' is a block");
                Moved then = moved_now(); /* the else begins as the if did, and after both what either moved is moved */
                moved_back(began);
                s->els = is_p(peek(), "{") ? parse_block() : parse_stmt();
                moved_add(then);
            }
            return s;
        }
        s->expr = parse_condition("if");
        Moved began = moved_now(); /* (#605) */
        s->body = parse_block_body("if");
        if (accept_kw("else")) {
            if (!is_kw(peek(), "if") && !is_p(peek(), "{"))
                error_at(peek()->pos, "expected '{' or 'if' after 'else': the body of 'else' is a block");
            Moved then = moved_now(); /* the else begins as the if did, and after both what either moved is moved */
            moved_back(began);
            s->els = is_p(peek(), "{") ? parse_block() : parse_stmt();
            moved_add(then);
        }
        return s;
    }
    if (accept_kw("while")) {
        Stmt *s = new_stmt(S_WHILE, pos);
        s->expr = parse_condition("while");
        s->body = parse_block_body("while");
        return s;
    }
    if (accept_kw("do")) {
        Stmt *s = new_stmt(S_DO, pos);
        s->body = parse_block_body("do");
        if (!accept_kw("while"))
            error_at(peek()->pos, "expected 'while' after the body of 'do'");
        s->expr = parse_condition("do");
        end_statement();
        return s;
    }
    if (accept_kw("for")) {
        if (peek()->kind == TK_IDENT)
            return parse_for_in(pos);
        Stmt *s = new_stmt(S_FOR, pos);
        expect_p("(");
        open_scope();
        if (binding_ahead(cur) && !is_kw(peek(), "static") && !is_kw(peek(), "extern")) {
            s->init = parse_declaration();
        } else if (!is_p(peek(), ";")) {
            reject_bare_declaration(cur);
            reject_c_declaration();
            s->init = new_stmt(S_EXPR, peek()->pos);
            s->init->expr = parse_assignments();
        }
        expect_p(";");
        if (!is_p(peek(), ";")) {
            s->expr = parse_expr();
            require_bool(s->expr);
        }
        expect_p(";");
        if (!is_p(peek(), ")"))
            s->step = parse_assignments();
        expect_p(")");
        s->body = parse_body();
        close_scope();
        return s;
    }
    if (accept_kw("switch")) {
        /* switch v { case a: ... case b, c: ... default: ... } (#63): no
           parentheses needed, a case ends at the next, every value is
           handled; of an enum with values, on its case (#61) */
        Stmt *s = new_stmt(S_SWITCH, pos);
        bool saved_brace = brace_ends_condition;
        brace_ends_condition = true;
        s->expr = parse_expr();
        brace_ends_condition = saved_brace;
        if (!is_p(peek(), "{"))
            error_at(peek()->pos, "expected '{': the body of 'switch' is a block of cases, as in 'switch v { case a: ... }'");
        Decl *tr = tagged_record(value_type(s->expr));
        s->type = value_type(s->expr); /* for the check of its cases */
        if (tr) {
            Expr *x = new_expr(E_PROPERTY, s->expr->pos);
            x->a = s->expr;
            x->text = "case";
            x->op = "tagged";
            s->expr = x;
        }
        Decl *saved = switch_record;
        int saved_depth = case_depth, saved_floor = case_floor;
        bool saved_fall = fall_pending;
        Pos saved_fall_pos = fall_pos;
        switch_record = tr;
        case_depth = block_depth + 1;
        fall_pending = false;
        Moved saved_began = switch_began, saved_after = switch_after; /* (#605) */
        bool saved_moves = in_switch_moves;
        switch_began = moved_now();
        switch_after = moved_now();
        in_switch_moves = true;
        s->body = parse_block();
        /* after it, what any case that goes on moved; the last case goes
           on too unless it ended in a return, which the block put back */
        moved_add(switch_after);
        switch_began = saved_began;
        switch_after = saved_after;
        in_switch_moves = saved_moves;
        if (fall_pending)
            error_at(fall_pos, "'fallthrough' in the last case of a switch, which has no next case to go on into");
        fall_pending = saved_fall;
        fall_pos = saved_fall_pos;
        case_depth = saved_depth;
        case_floor = saved_floor;
        switch_record = saved;
        check_switch(s);
        for (int k = 0; k < s->body->stmts.len; k++) /* a case that binds (#119): the subject is read in its body */
            if (((Stmt *)s->body->stmts.data[k])->kind == S_CASE && ((Stmt *)s->body->stmts.data[k])->name2)
                s->name2 = "binds";
        return s;
    }
    if (accept_kw("case")) {
        if (case_depth < 0)
            error_at(pos, "'case' outside a switch");
        if (case_depth != block_depth)
            error_at(pos, "a case is written at the top of the switch's block, not inside a statement of it");
        Stmt *s = new_stmt(S_CASE, pos), *last = s;
        for (;;) {
            parse_case_label(last);
            if (last->name2 && (last != s || is_p(peek(), ",")))
                error_at(last->pos, "a case that binds a value, 'case %s(%s):', stands alone: it cannot share a body "
                                    "with another case",
                         last->name, last->name2);
            if (!accept_p(","))
                break;
            Stmt *more = new_stmt(S_CASE, peek()->pos); /* case a, b: one body for both */
            last->els = more;
            last = more;
        }
        if (fall_pending && s->name2)
            error_at(fall_pos, "'fallthrough' cannot go on into a case that binds a value, 'case %s(%s):'", s->name,
                     s->name2);
        case_begins(fall_pending); /* (#605) */
        case_floor = scope_names.len; /* (#628) */
        fall_pending = false;
        expect_p(":");
        return s;
    }
    if (accept_kw("default")) {
        if (case_depth < 0)
            error_at(pos, "'default' outside a switch");
        if (case_depth != block_depth)
            error_at(pos, "'default' is written at the top of the switch's block, not inside a statement of it");
        case_begins(fall_pending); /* (#605) */
        case_floor = scope_names.len; /* (#628) */
        fall_pending = false;
        expect_p(":");
        return new_stmt(S_DEFAULT, pos);
    }
    if (accept_kw("break")) {
        end_statement();
        return new_stmt(S_BREAK, pos);
    }
    if (accept_kw("continue")) {
        end_statement();
        return new_stmt(S_CONTINUE, pos);
    }
    if (is_kw(peek(), "static_assert") || is_kw(peek(), "_Static_assert")) { /* (#394) */
        Stmt *s = new_stmt(S_ASSERT, pos);
        parse_static_assert(&s->expr, &s->name);
        return s;
    }
    if (accept_kw("fallthrough")) { /* Swift's (#386): on into the next case's body, its label unchecked */
        if (case_depth < 0)
            error_at(pos, "'fallthrough' outside a switch");
        fall_pending = true;
        fall_pos = pos;
        end_statement();
        return new_stmt(S_FALLTHROUGH, pos);
    }
    if (accept_kw("return")) {
        Stmt *s = new_stmt(S_RETURN, pos);
        if (is_kw(peek(), "async") && parsing_fn && is_task(parsing_fn->ret)) { /* return async f(x) (#312) */
            task_at = cur;
            task_ctx = parsing_fn->ret;
        }
        /* a function type types an anonymous function (#32) */
        Type *ret = parsing_fn && parsing_fn->ret && parsing_fn->ret->kind == T_FUNC ? parsing_fn->ret : NULL;
        if (is_p(peek(), "{") && ret) {
            fn_at = cur;
            fn_type = ret;
        }
        /* `return` at the end of a line takes the value on the next line
           in a function with a result, as in Swift, and in one without, has
           nothing to return (#35) */
        bool result = parsing_fn && parsing_fn->ret;
        bool infer_iter = parsing_fn && parsing_fn->iter_infer && !parsing_fn->ret; /* (#325) */
        Decl *rd = NULL;
        char rc = result && parsing_fn->ret->kind == T_BASE && !parsing_fn->ret->cname ? type_class(parsing_fn->ret, &rd) : 0;
        if (is_p(peek(), "{") && result && !ret && !signature_ahead(cur) &&
            (variant_record(parsing_fn->ret) || rc == 's' || rc == 'c')) {
            /* return {...} (#77): the list takes the result type, as a
               declaration's does: a struct's or union's, an enum with
               values' {.n = v}, or the value of a Result or a T?, wrapped */
            Token *open = peek();
            if (variant_record(parsing_fn->ret)) {
                s->expr = parse_initializer_for(parsing_fn->ret);
            } else {
                Expr *c = new_expr(E_COMPOUND, open->pos);
                c->type = parsing_fn->ret;
                c->a = parse_initializer_for(parsing_fn->ret);
                s->expr = c;
            }
        } else if (!is_p(peek(), ";") && !is_p(peek(), "}") && peek()->kind != TK_EOF && peek()->kind != TK_FILE_END &&
                   (result || infer_iter || !newline_before())) {
            s->expr = parse_expr();
            if (infer_iter && s->expr->kind == E_IDENT && !strcmp(s->expr->text, "none") && binding_index("none") < 0) {
                list_push(&iter_nones, s); /* an Iterator's none, before its type is seen (#325) */
                end_statement();
                return s;
            }
            if (infer_iter) { /* the first value an Iterator's function returns types it: T? of its T (#325) */
                Type *vt = inferred_type(s->expr, s->expr->pos);
                if (!vt)
                    vt = arithmetic_type(s->expr);
                if (!vt)
                    error_at(s->expr->pos, "the values of this Iterator are of a type kelvinc does not see here: write it, "
                                           "as in 'Iterator<int64>(...)', or convert the value, as in 'i64(...)'");
                parsing_fn->ret = optional_type(&(Token){.kind = TK_IDENT, .pos = s->expr->pos, .text = "Iterator"},
                                                unqualified(vt));
                result = true;
                for (int i = 0; i < iter_nones.len; i++) {
                    Stmt *n = iter_nones.data[i];
                    n->expr = optional_of(n->expr, parsing_fn->ret, n->expr->pos);
                }
                iter_nones.len = 0;
            }
            pick_overload(s->expr, result ? parsing_fn->ret : NULL);
            if (!result && parsing_fn)
                reject_void_return(s->expr, parsing_fn); /* (#427) */
            if (result)
                s->expr = optional_of(string_of_ranged(dollar_retarget(s->expr, parsing_fn->ret), parsing_fn->ret), parsing_fn->ret, s->expr->pos); /* return v of a T? (#72) */
            reject_record_mismatch(s->expr, parsing_fn->ret, s->expr->pos);  /* a T? where a T goes (#218) */
            if (result)
                require_bool_return(s->expr, parsing_fn); /* a bool of a bool function (#240) */
            if (result)
                reject_unfit_literal(s->expr, parsing_fn->ret); /* (#663) */
            if (result && parsing_fn->ret->kind != T_FUNC && !is_optional_type(parsing_fn->ret) &&
                !variant_record(parsing_fn->ret)) /* in Kelvin's words, where C's were (#627) */
                check_typed_value(s->expr, parsing_fn->ret, strfmt("%s returns", fn_shown(parsing_fn)), s->expr->pos);
            if (result && unqualified(parsing_fn->ret)->kind == T_FUNC) /* a function returned, of the result's type (#748) */
                check_fn_value(s->expr, unqualified(parsing_fn->ret), NULL, s->expr->pos);
        }
        /* the function's own buffers are gone once it returns (#32, #35) */
        if (s->expr && result && !parsing_fn->text_method)
            reject_returned_text(s->expr, parsing_fn->anon);
        if (s->expr && result)
            return_owner(s->expr);
        bool semicolon = is_p(peek(), ";");
        end_statement();
        Token *n = peek();
        if (!s->expr && !semicolon && !as_body && !is_p(n, "}") && n->kind != TK_EOF && n->kind != TK_FILE_END &&
            !is_kw(n, "case") &&
            !is_kw(n, "default") && !(n->kind == TK_IDENT && is_p(n + 1, ":")) && !holds_label((int)(n - toks)))
            error_at(n->pos, "this never runs: in a function with no result, 'return' ends at the end of its line, "
                             "and this follows it in the same block");
        return s;
    }
    if (accept_kw("goto")) {
        Stmt *s = new_stmt(S_GOTO, pos);
        s->name = expect_ident("a label");
        end_statement();
        return s;
    }
    if (t->kind == TK_IDENT && is_p(peek2(), ":") && !annotation) {
        Stmt *s = new_stmt(S_LABEL, pos);
        reject_kv_name(peek());
        s->name = advance()->text;
        advance();
        s->body = parse_body();
        return s;
    }
    if (t->kind == TK_IDENT && !strcmp(t->text, "_Pragma") && is_p(peek2(), "(") &&
        peek_at(2)->kind == TK_STRING && is_p(peek_at(3), ")") &&
        (is_p(peek_at(4), ";") || is_p(peek_at(4), "}") || peek_at(4)->kind == TK_EOF || peek_at(4)->kind == TK_FILE_END ||
         line_break(peek_at(3), peek_at(4)))) {
        pragma_statement = true;
        Stmt *s = new_stmt(S_EXPR, pos);
        s->expr = parse_assignments();
        pragma_statement = false;
        end_statement();
        return s;
    }
    if ((is_kw(t, "struct") || is_kw(t, "union") || is_kw(t, "enum")) && peek2()->kind == TK_IDENT &&
        is_p(peek_at(2), "{")) {
        /* a type defined inside a function (#391): the block's, from here
           on; a type of the top level in C, written before the function */
        advance();
        record_local = true;
        Decl *d = parse_record(pos, is_kw(t, "struct") ? D_STRUCT : is_kw(t, "union") ? D_UNION : D_ENUM);
        record_local = false;
        list_push(&program->decls, d);
        return new_stmt(S_EMPTY, pos);
    }
    reject_c_declaration();
    bool call_like = (is_maker(t) && is_p(peek2(), "(")) ||
                     ((!strcmp(t->text, "String") || !strcmp(t->text, "Bytes")) && is_p(peek2(), "(")) || /* String(x) (#158) */
                     ((!strcmp(t->text, "Array") || !strcmp(t->text, "Dictionary") || !strcmp(t->text, "Set")) &&
                      (is_p(peek2(), "(") || is_p(peek2(), "<"))) || /* Array<T>(n) (#182) */
                     ((is_kw(t, "IO") || is_kw(t, "OS") || is_kw(t, "SYS")) && is_p(peek2(), ".")) || /* IO.stdout... (#82, #94) */
                     ((is_converter(t) || !strcmp(t->text, "String") || !strcmp(t->text, "Bytes")) && is_p(peek2(), ".") &&
                      peek_at(2)->kind == TK_IDENT); /* bool.random(), i64.max, f64.pi * 2.0, String.fromCodepoints(c): a value
                                                        of the type's own, which begins a statement, a body's one too (#549) */
    if (!call_like && (starts_type(t) || (tag_name_ahead(t, false) && !is_p(peek2(), "(") && !is_p(peek2(), ".")))) {
        const char *example = "T";
        if ((is_kw(t, "struct") || is_kw(t, "union") || is_kw(t, "enum")) && peek2()->kind == TK_IDENT)
            example = strfmt("%s %s", t->text, peek2()->text);
        else if ((is_base_word(t) && !is_kw(t, "any")) || t->kind == TK_IDENT)
            example = t->text;
        error_at(pos, "declarations are written 'var name:type', as in 'var x:%s'", example);
    }
    Stmt *s = new_stmt(S_EXPR, pos);
    bool saved = ident_annotation_ok;
    ident_annotation_ok = ident_annotation_ok || annotation; /* n:point */
    s->expr = parse_assignments();
    ident_annotation_ok = saved;
    end_statement();
    s->c_guard = declaration_shaped(s->expr);
    /* an owner an expression gives, unbound (O4): freed at once, or an
       error for a struct, unless it is the function's one expression,
       returned, which finish_drops decides when the body ends (#81) */
    Type *dt = value_type(s->expr);
    if (is_owner(dt) && !owner_place(s->expr)) {
        s->closed = true;
        s->name = !builtin_owner(dt) ? NULL
                  : is_bytes(dt)     ? "kv_bytes_discard"
                  : is_string(dt)    ? "kv_string_discard"
                  : is_io(dt)        ? "kv_io_discard"
                                     : strfmt("%s_discard", dt->cname);
        list_push(&pending_drops, s);
    }
    return s;
}

/* ---------- top level ---------- */

static Decl *new_decl(DeclKind kind, Pos pos, const char *storage) {
    Decl *d = xcalloc(1, sizeof *d);
    d->kind = kind;
    d->pos = pos;
    d->storage = storage;
    d->prelude = prelude_file(pos.file); /* (#600) */
    return d;
}

/* the operators a Kelvin struct may define (#42) */
static bool overloadable_op(Token *t) {
    static const char *ops[] = {"+", "-", "*", "/", "%", "==", "!=", "<", "<=", ">", ">=", "**", /* ** (#380) */
                                "&", "|", "~", "<<", ">>", NULL}; /* bitwise (#502) */
    for (int i = 0; ops[i]; i++)
        if (is_p(t, ops[i]))
            return true;
    return false;
}

/* x op= y that a type defines (#518): static let +=(a:T^, b:U), which
   changes the value at a in place */
static bool compound_text(const char *s) {
    static const char *ops[] = {"+=", "-=", "*=", "/=", "%=", "**=", "&=", "|=", "~=", "<<=", ">>=", NULL};
    for (int i = 0; ops[i]; i++)
        if (!strcmp(s, ops[i]))
            return true;
    return false;
}

static bool compound_op(Token *t) { return t->kind == TK_PUNCT && compound_text(t->text); }

/* the type x op= y's definition changes (#518): what its first parameter
   points to, a Kelvin struct or union, not const; NULL where it is not */
static Type *compound_target(Decl *d) {
    Type *pt = d->params.len ? param_type(((Var *)d->params.data[0])->type) : NULL;
    Type *to = pt && pt->kind == T_PTR ? pt->elem : NULL;
    return to && !to->is_const && kelvin_record(to) ? to : NULL;
}

/* What starts at token i at the top level: 1 a method `type.name(`, 2 a
   function `name(`, 3 an operator `+(` (#42), 4 another `op(`, which no
   struct may define, or 0 none of these */
static int function_shape(int i) {
    Token *t = &toks[i];
    int sr = spelled_receiver(i);
    if (sr >= 0)
        return is_p(&toks[sr + 2], "(") ? 5 : 6; /* enum{...}.name(), a method of a type with no tag (#121); an attribute */
    if ((t->kind == TK_IDENT || is_base_word(t)) && is_p(t + 1, ".") && (t[2].kind == TK_IDENT || is_kw(&t[2], "cstr")) &&
        is_p(t + 3, "("))
        return 1; /* T.cstr() defines a struct's text (#53) */
    if ((t->kind == TK_IDENT || is_base_word(t)) && is_p(t + 1, ".") && t[2].kind == TK_IDENT &&
        (is_p(t + 3, ":") || is_p(t + 3, "=")))
        return 6; /* T.x:R { }, an attribute (#131-#133) */
    if ((t->kind == TK_IDENT || t->kind == TK_KEYWORD) && is_p(t + 1, "[") && is_p(t + 2, "]") && is_p(t + 3, "("))
        return 7; /* T[](i:I):R { }, a subscript (#136) */
    if (t->kind == TK_IDENT && is_p(t + 1, "("))
        return 2;
    if ((overloadable_op(t) || compound_op(t)) && is_p(t + 1, "("))
        return 3; /* x op= y of a type too (#518) */
    if (t->kind == TK_PUNCT && is_p(t + 1, "(") && !is_p(t, "(") && !is_p(t, ";"))
        return 4;
    return 0;
}

/* Do parameters follow the `(` at token i: `)`, `...`, `var` or `name:`?
   Otherwise `name(` is a call or C's statement words, such as _Pragma */
static bool params_ahead(int i) {
    Token *t = &toks[i + 1];
    return is_p(t, ")") || is_p(t, "...") || is_kw(t, "var") || (t->kind == TK_IDENT && is_p(t + 1, ":"));
}

static void check_overload(Decl *d, Token *name);

static Decl *parse_fn_tail(Decl *d, Token *name, Pos pos);
static Decl *parse_fn(Pos pos, const char *storage);

/* let f(...):R { ... } inside a function (#180): parsed as a function of
   the program, fenced from the locals around it as an anonymous function
   is, and emitted before and after the top-level declaration around it
   as one; bound by its name in the block, which function_named finds */
static Decl *parse_nested_fn(Pos pos) {
    Decl *outer = parsing_fn;
    int saved_start = params_start, saved_end = params_end, saved_anon = anon_start, saved_kind = anon_kind,
        saved_init = init_depth;
    bool saved_signature = in_signature, saved_assign = assign_ok, saved_brace = brace_ends_condition,
         saved_for = brace_in_for, saved_annotation = ident_annotation_ok, saved_body = stmt_is_body;
    assign_ok = brace_ends_condition = brace_in_for = stmt_is_body = in_signature = false;
    ident_annotation_ok = true;
    init_depth = 0;
    anon_kind = ANON_WRITTEN;
    anon_start = scope_names.len + 1; /* past its own name, which parse_fn binds here; its parameters follow */
    nested_outer = outer;
    Decl *d = parse_fn(pos, "static");
    nested_outer = NULL;
    if (!d->body)
        error_at(pos, "a function defined inside a function has a body: a prototype is written at the top level");
    params_start = saved_start;
    params_end = saved_end;
    anon_start = saved_anon;
    anon_kind = saved_kind;
    init_depth = saved_init;
    in_signature = saved_signature;
    assign_ok = saved_assign;
    brace_ends_condition = saved_brace;
    brace_in_for = saved_for;
    ident_annotation_ok = saved_annotation;
    stmt_is_body = saved_body;
    list_push(&anon_fns, d); /* declared before, and defined after, the top-level declaration around it */
    return d;
}

static Decl *parse_fn(Pos pos, const char *storage) {
    Decl *d = new_decl(D_FN, pos, storage);
    Token *name = peek();
    d->imported = name->imported;
    d->nested_in = nested_outer; /* (#180) */
    if (name->kind == TK_PUNCT) { /* +(a:T, b:U):R, an operator (#42) */
        d->op = advance()->text;
        d->name = strfmt("operator%s", d->op);
    } else {
        reject_kv_name(name);
        d->name = expect_ident("a function name");
    }
    if (!strcmp(d->name, "print") || !strcmp(d->name, "println"))
        error_at(name->pos, "'%s' is part of the Kelvin prelude and cannot be redefined", d->name);
    if (lib_mode && !strcmp(d->name, "main"))
        error_at(name->pos, "a library has no main: kelvinc --lib builds the file into libkM, for programs to import");
    Decl *wr;
    int wk;
    if (!d->op && anon_word(d->name, &wr, &wk)) /* (#120) */
        error_at(name->pos, "'%s' is a case of %s, a word of the program: name the function otherwise, or give the "
                            "enum a tag",
                 d->name, record_spelling(wr));
    return parse_fn_tail(d, name, pos);
}

/* the parameters, the result and the body of a function, after its name:
   a plain function's, an operator's, or a function of a type's (#111) */
/* the function just begun takes the inline before it (#392): C's static inline */
static void take_inline(Decl *d) {
    if (align_next || align_type_next) /* (#396) */
        error_at(align_tok->pos, "'alignas' is for a variable or a member: a function's alignment is the C compiler's");
    if (!inline_next)
        return;
    inline_next = false;
    if (!d->op && !d->recv && !d->type_fn && d->name && !strcmp(d->name, "main"))
        error_at(inline_tok->pos, "main is C's main, called once: it is not inline");
    d->storage = "static inline";
}

static Decl *parse_fn_tail(Decl *d, Token *name, Pos pos) {
    take_inline(d);
    declaring_fn = true;
    if (!d->op)
        declare_name(d->name);
    declaring_fn = false;
    d->bind_index = scope_names.len - 1; /* a nested function is found by its binding (#180) */
    open_scope();
    params_start = scope_names.len;
    if (!d->static_attr) /* static let T.x:R { } (#595): no parameters, and no parentheses */
        expect_p("(");
    while (!d->static_attr && !is_p(peek(), ")")) {
        if (accept_p("...")) {
            if (d->params.len == 0)
                error_at(pos, "a variadic function needs at least one named parameter");
            d->variadic = true;
            break;
        }
        bool mutable = accept_kw("var"); /* parameters are lets unless var (#27) */
        reject_c_fn_pointer(cur, "");
        Var *p = parse_param(d->params.len);
        p->is_let = !mutable;
        p->number = numeric_type(param_type(p->type));
        /* an operator is lent an owner its caller keeps, read, never moved;
           a var asks for a copy of its own (#501) */
        p->lent = lent_param(p, mutable) || (d->op && !mutable && is_owner(param_type(p->type)));
        declare_binding(p->name, param_type(p->type), p->lent ? LET_LENT : p->is_let ? LET_PARAM : LET_NONE);
        list_push(&d->params, p);
        if (!accept_p(","))
            break;
    }
    if (!d->static_attr)
        expect_p(")");
    params_end = scope_names.len;
    if (accept_p(":")) {
        if (void_result_ahead()) { /* :() is no result, written out (#141) */
            advance();
            advance();
        } else {
            d->ret = parse_type();
            if (typeof_names_local(d->ret))
                error_at(d->ret->pos, "the result type, %s, names a parameter, which C has not seen where it writes "
                                      "the result: write the type itself",
                         kelvin_type(d->ret));
        }
    }
    if (d->static_attr && !d->ret)
        error_at(name->pos, "an attribute has a value: write its type, as in 'static let %s:R { ... }'", d->name);
    check_overload(d, name);
    list_push(&functions, d);
    /* a module's header says a computed attribute of a type so, { get }
       (#595): with nothing after its type it would be a stored one's */
    if (d->static_attr && in_kh(name->pos) && is_p(peek(), "{") && peek2()->kind == TK_IDENT &&
        !strcmp(peek2()->text, "get") && is_p(peek_at(2), "}")) {
        advance();
        advance();
        advance();
        d->kelvin_proto = true;
        close_scope();
        return d;
    }
    if (d->static_attr && !is_p(peek(), "{") && !name->ahead)
        error_at(peek()->pos, "an attribute is computed by its body: write 'static let %s:%s { ... }'", d->name,
                 d->ret ? kelvin_type(d->ret) : "R");
    /* a prototype ends with `;` or a new line (#35); a body is a block */
    if (!accept_p(";") && (is_p(peek(), "{") || !(newline_before() || peek()->kind == TK_EOF))) {
        Decl *outer = parsing_fn; /* NULL at the top level; the function around a nested one (#180) */
        parsing_fn = d;
        int drops_from = pending_drops.len;
        d->body = parse_fn_body(expect_p("{"));
        parsing_fn = outer;
        implicit_return(d);
        finish_drops(drops_from);
    }
    if (!d->body && in_kh(name->pos) && !(d->storage && !strcmp(d->storage, "extern")))
        d->kelvin_proto = true; /* the library's (#146); a C function's is extern let there */
    close_scope();
    return d;
}

/* A function's overloads (#41) differ in their parameter types; one of
   the same types is its prototype or definition, with the same result.
   main has one form. An operator (#42) takes one or two values, at least
   one of a Kelvin struct or union, and has a result. */
static void check_overload(Decl *d, Token *name) {
    if (d->op && compound_text(d->op)) {
        /* x op= y (#518): two parameters, the first a pointer to the value
           it changes, in place, and no result */
        if (d->params.len != 2 || d->variadic || !compound_target(d))
            error_at(name->pos, "'%s' changes the value its first parameter points to: write 'static let %s(a:T^, b:U)', "
                                "T a Kelvin struct or union (#518)",
                     d->op, d->op);
        if (d->ret)
            error_at(name->pos, "'%s' changes the value a points to and gives nothing: drop its result type", d->op);
    } else if (d->op) {
        int n = d->params.len;
        bool unary = !strcmp(d->op, "-") || !strcmp(d->op, "~"); /* -a, ~a (#502) */
        if ((n != 2 && !(n == 1 && unary)) || d->variadic)
            error_at(name->pos, "operator %s takes %s", d->op, unary ? "one or two values" : "two values");
        bool record = false;
        for (int k = 0; k < n; k++)
            record = record || kelvin_record(((Var *)d->params.data[k])->type);
        if (!record)
            error_at(name->pos, "an operator is for a Kelvin struct or union: at least one of its values must be one");
        if (!d->ret)
            error_at(name->pos, "operator %s has no result: write its type, as in 'let %s(...):T'", d->op, d->op);
    }
    for (int i = 0; i < functions.len; i++) {
        Decl *e = functions.data[i];
        if (e->recv || (d->op ? !e->op || strcmp(e->op, d->op) : e->op || strcmp(e->name, d->name)))
            continue;
        if (!strcmp(d->name, "main") && strcmp(signature(e), signature(d)))
            error_at(name->pos, "main cannot be overloaded: it is C's main, with one form");
        if (strcmp(signature(e), signature(d)))
            continue;
        if (!d->op && e->prelude != d->prelude) /* the program's own beside the prelude's (#600): two functions */
            continue;
        if (d->op && e->prelude != d->prelude) { /* an operator has no Kelvin. to say which (#606): the prelude's alone */
            Buf types = {0};
            buf_puts(&types, "");
            bare_tags = true;
            for (int k = 0; k < d->params.len; k++)
                buf_printf(&types, "%s%s", k ? ", " : "", kelvin_type(unqualified(((Var *)d->params.data[k])->type)));
            bare_tags = false;
            error_at(d->prelude ? e->pos : name->pos,
                     "operator %s of (%s) is the prelude's, and a program defines no other of the same types (#606): "
                     "an operator has no Kelvin. to say which is meant, as Kelvin.name says of a function; write a "
                     "function of a name of its own",
                     d->op, types.buf);
        }
        if ((!e->ret) != (!d->ret) || (e->ret && strcmp(kelvin_type(e->ret), kelvin_type(d->ret))))
            error_at(name->pos, "'%s' is declared with these parameter types already, with another result: "
                                "overloads differ in their parameter types",
                     d->op ? d->op : d->name);
    }
}

/* type.name(params): T { ... }, a method with an implicit `self`. The
   receiver is a struct or union declared earlier, or a built-in type. */
static void check_text_method(Decl *d, Token *name);

static Decl *parse_method_of(Pos pos, const char *storage);

/* the method parse_method reads next is a var method, var T.m(...)
   (#318), whose self is the caller's var */
static bool var_method_next;

/* a method, with Self in scope as its receiver's type (#140) */
static Decl *parse_method(Pos pos, const char *storage) {
    bool saved_scope = self_scope;
    Token *saved_self = self_tok;
    Type *saved_self_sp = self_spelled;
    Decl *d = parse_method_of(pos, storage);
    self_scope = saved_scope;
    self_tok = saved_self;
    self_spelled = saved_self_sp;
    return d;
}

static Decl *parse_method_of(Pos pos, const char *storage) {
    Type *spelled = NULL;
    Token *recv = peek();
    if (in_extend) {
        /* extend T { let f() {} } (#130): T is the block's, not written */
        recv = ext_tok;
        spelled = ext_spelled;
        if (spelled && storage && !strcmp(storage, "static"))
            error_at(peek()->pos, "a function of a type is called by the type's name, and a type with no tag has "
                                  "none: write a method, or a function that takes it");
    } else if (spelled_receiver(cur) >= 0) {
        /* a method of a type with no tag, by its spelling (#121):
           let enum{none, some: i64}.orZero():i64 { ... } */
        if (storage && !strcmp(storage, "static"))
            error_at(recv->pos, "a function of a type is called by the type's name, and a type with no tag has none: "
                                "write a method, or a function that takes it");
        spelled = parse_type();
    } else {
        advance();
    }
    if (!in_extend)
        advance(); /* . */
    self_scope = true; /* Self is the receiver's type (#140) */
    self_tok = recv;
    self_spelled = spelled;
    if (!spelled)
        rewrite_self(cur, recv);
    Token *name = peek();
    if (storage && !strcmp(storage, "static")) {
        /* static let T.name(params):R { ... } (#111): a function of the
           type, Swift's static func, with no self, called as T.name(...);
           T a struct, union or enum with values of the program */
        bool builtin_owner_type = is_kw(recv, "Bytes") || is_kw(recv, "String"); /* Bytes.f(...) too (#168) */
        bool computed = is_p(peek2(), ":"); /* static let T.x:R { } (#595) */
        /* an integer type's computed attribute too (#668), i64.primes of
           <Prime>: read as T.x, a call of the function T.x */
        bool int_attr = computed && recv->kind == TK_KEYWORD && int_width(base_type(recv->text, recv->pos));
        if (recv->kind == TK_KEYWORD && !builtin_owner_type && computed && !int_attr)
            error_at(recv->pos, "a computed attribute of a type is declared on a struct, union or enum of the program, "
                                "on Bytes or String, or on an integer type: of '%s', which is built in, write a stored "
                                "one, 'static let %s.%s = ...'",
                     recv->text, recv->text, name->text);
        if (recv->kind == TK_KEYWORD && !builtin_owner_type && !int_attr)
            error_at(recv->pos, "a function of a type is declared on a struct, union or enum of the program, or on "
                                "Bytes or String: '%s' is built in",
                     recv->text);
        if (!builtin_owner_type && !int_attr && !record_named(recv->text))
            error_at(recv->pos, "'%s' is not a struct, union or enum declared before this function", recv->text);
        if (is_kw(name, "cstr"))
            error_at(name->pos, "'.cstr' is a method, the text of a value: write 'let %s.cstr():cstr'", recv->text);
        reject_kv_name(name);
        Decl *d = new_decl(D_FN, pos, NULL);
        d->imported = name->imported;
        d->type_fn = true;
        d->static_attr = computed;
        d->recv_name = recv->text;
        d->name = strfmt("%s.%s", recv->text, expect_ident("a function name"));
        for (int i = 0; i < functions.len; i++) { /* one name, an attribute or a function (#595) */
            Decl *o = functions.data[i];
            if (o->type_fn && !strcmp(o->name, d->name) && o->static_attr != computed)
                error_at(name->pos, "'%s' is %s of %s already: one name is an attribute of a type, read as %s, or a "
                                    "function of it, called",
                         name->text, o->static_attr ? "a computed attribute" : "a function", recv->text, d->name);
        }
        if (computed) /* one name, a stored attribute or a computed one */
            for (int i = 0; i < type_attrs.len; i++)
                if (!strcmp(type_attrs.data[i], strfmt("%s__%s", recv->text, name->text)))
                    error_at(name->pos, "'%s' is a stored attribute of %s already, 'static let %s = ...': an attribute "
                                        "of a type is stored or computed, not both",
                             name->text, recv->text, d->name);
        return parse_fn_tail(d, name, pos);
    }
    Decl *d = new_decl(D_FN, pos, storage);
    take_inline(d); /* (#392) */
    reject_kv_name(name);
    d->var_method = var_method_next;
    var_method_next = false;
    /* T.cstr() defines a struct's or union's text (#53) */
    d->text_method = is_kw(name, "cstr");
    d->name = d->text_method || (is_converter(peek()) && is_p(peek2(), ":")) /* an attribute b.i64 (#507) */
                  ? advance()->text
                  : expect_ident("a method name");
    d->recv_name = recv->text;
    if (spelled) {
        Decl *r = anon_record_of(spelled);
        d->recv_name = r->name; /* _kv_anonN, so the C name is _kv_anonN__name */
        d->recv = spelled;
    }
    if (!strcmp(d->name, "toString") || !strcmp(d->name, "fmt"))
        error_at(name->pos, "%s() " SHELVED_HINT, d->name);
    if (d->text_method && recv->kind == TK_KEYWORD && !spelled)
        error_at(name->pos, "a built-in type's text is fixed: '.cstr' may be defined for a struct or a union (#53)");
    if (spelled) {
        /* the receiver is the type of its spelling */
    } else if (recv->kind == TK_KEYWORD) {
        if (is_kw(recv, "any") || is_kw(recv, "cstr"))
            error_at(recv->pos, "'%s' cannot have methods", recv->text);
        d->recv = base_type(recv->text, recv->pos);
    } else {
        Decl *r = NULL;
        for (int i = records.len - 1; i >= 0 && !r; i--) {
            Decl *c = records.data[i];
            if (c->name && !strcmp(c->name, recv->text))
                r = c;
        }
        if (!r)
            error_at(recv->pos, "'%s' is not a struct or union declared before this method", recv->text);
        if (r->kind == D_ENUM)
            error_at(recv->pos, "enums cannot have methods: C cannot tell an enum from its integer type");
        d->recv = base_type(strfmt("%s %s", r->kind == D_STRUCT ? "struct" : "union", r->name), recv->pos);
    }
    open_scope();
    params_start = scope_names.len;
    /* let T.x:R { ... } (#131): a computed attribute, read as v.x, no
       parentheses; its body has self, as a method's, which both read and
       never change (#137, #138) */
    d->attribute = !d->text_method && is_p(peek(), ":");
    if (d->var_method && d->text_method)
        error_at(name->pos, "'.cstr' reads a value and never changes it: write 'let %s.cstr()'", d->recv_name);
    if (d->var_method && recv->kind == TK_KEYWORD && !spelled)
        error_at(name->pos, "a var method changes the caller's var, which a built-in type's method cannot: declare it "
                            "on a struct or a union of the program");
    declare_binding("self", d->recv, d->var_method ? LET_NONE : LET_PARAM); /* the caller's var (#318) */
    if (d->attribute)
        reject_attribute_member(d->recv, name);
    if (!d->attribute)
        expect_p("(");
    while (!d->attribute && !is_p(peek(), ")")) {
        if (accept_p("...")) {
            d->variadic = true;
            break;
        }
        bool mutable = accept_kw("var"); /* parameters are lets unless var (#27) */
        reject_c_fn_pointer(cur, "");
        Var *p = parse_param(d->params.len);
        p->is_let = !mutable;
        p->number = numeric_type(param_type(p->type));
        p->lent = lent_param(p, mutable); /* b:lent T (#510) */
        declare_binding(p->name, param_type(p->type), p->lent ? LET_LENT : p->is_let ? LET_PARAM : LET_NONE);
        list_push(&d->params, p);
        if (!accept_p(","))
            break;
    }
    if (!d->attribute)
        expect_p(")");
    params_end = scope_names.len;
    if (accept_p(":")) {
        if (void_result_ahead()) { /* :() (#141) */
            advance();
            advance();
            d->ret = NULL;
        } else
            d->ret = parse_type();
        if (typeof_names_local(d->ret))
            error_at(d->ret->pos, "the result type, %s, names a parameter, which C has not seen where it writes the "
                                  "result: write the type itself",
                     kelvin_type(d->ret));
    }
    if (d->attribute && !strcmp(d->name, "string") && d->ret && is_string(d->ret) && !d->type_fn && d->recv &&
        kelvin_record(d->recv)) { /* a type's own text as a String, of any length (#506) */
        d->string_text = true;
        for (int i = 0; i < functions.len; i++) {
            Decl *o = functions.data[i];
            if (o != d && o->recv && o->text_method && !strcmp(kelvin_type(o->recv), kelvin_type(d->recv)))
                error_at(name->pos, "%s has its own text already, '.cstr()': a type gives its text once, by "
                                    "'.string' or by '.cstr()'",
                         kelvin_type(d->recv));
        }
    }
    if (d->text_method && d->recv)
        for (int i = 0; i < functions.len; i++) {
            Decl *o = functions.data[i];
            if (o != d && o->string_text && !strcmp(kelvin_type(o->recv), kelvin_type(d->recv)))
                error_at(name->pos, "%s has its own text already, '.string': a type gives its text once, by "
                                    "'.string' or by '.cstr()'",
                         kelvin_type(d->recv));
        }
    if (d->attribute && !is_p(peek(), "{") && !in_kh(name->pos) && !name->ahead) /* a prototype in M.kh (#146), or kelvinc's own (#544) */
        error_at(peek()->pos, "an attribute is computed by its body: write 'let %s.%s:%s { ... }'", d->recv_name,
                 d->name, kelvin_type(d->ret));
    list_push(&functions, d);
    /* a prototype ends with `;` or a new line (#35); a body is a block */
    if (!accept_p(";") && (is_p(peek(), "{") || !(newline_before() || peek()->kind == TK_EOF))) {
        parsing_fn = d;
        int drops_from = pending_drops.len;
        d->body = parse_fn_body(expect_p("{"));
        parsing_fn = NULL;
        if (d->text_method)
            check_text_method(d, name); /* before the body's last value is its result */
        implicit_return(d);
        finish_drops(drops_from);
    }
    if (d->text_method && !d->body && !in_kh(name->pos))
        error_at(name->pos, "'.cstr' of %s needs its body here: a prototype is not needed", d->recv_name);
    if (!d->body && in_kh(name->pos))
        d->kelvin_proto = true; /* the library's (#146) */
    close_scope();
    return d;
}

/* the receiver of an attribute (#131-#133): a struct, union or enum with
   values of the program, a built-in type, or one with no tag by its
   spelling; its name for the C names */
static Type *attribute_receiver(Token *recv, Type *spelled, char **recv_name) {
    if (spelled) {
        *recv_name = anon_record_of(spelled)->name;
        return spelled;
    }
    *recv_name = recv->text;
    if (recv->kind == TK_KEYWORD) {
        if (is_kw(recv, "any") || is_kw(recv, "cstr"))
            error_at(recv->pos, "'%s' cannot have attributes", recv->text);
        if (is_kw(recv, "IO"))
            require_module("IO", recv->pos);
        return base_type(recv->text, recv->pos);
    }
    Decl *r = NULL;
    for (int i = records.len - 1; i >= 0 && !r; i--) {
        Decl *c = records.data[i];
        if (c->name && !strcmp(c->name, recv->text))
            r = c;
    }
    if (!r)
        error_at(recv->pos, "'%s' is not a struct, union or enum declared before this attribute", recv->text);
    if (r->kind == D_ENUM)
        error_at(recv->pos, "enums cannot have attributes: C cannot tell an enum from its integer type");
    return base_type(strfmt("%s %s", r->kind == D_STRUCT ? "struct" : "union", r->name), recv->pos);
}

/* an attribute named as a member of its struct is an error (#131): the
   member is stored, the attribute computed, and v.x would mean both */
static void reject_attribute_member(Type *recv, Token *name) {
    Decl *r;
    if (recv && type_class(recv, &r) == 's' && record_has_field(r, name->text))
        error_at(name->pos, "'%s' is a member of %s already: an attribute is computed, a member stored, so name the "
                            "attribute otherwise",
                 name->text, record_spelling(r));
}

/* the body of an attribute's getter or setter, self declared as a
   method's, and param, the setter's new value, if any */
static void attribute_body(Decl *d, Var *param) {
    open_scope();
    params_start = scope_names.len;
    declare_binding("self", d->recv, d->setter ? LET_NONE : LET_PARAM); /* a getter never changes self (#137) */
    if (param) {
        param->number = numeric_type(param_type(param->type));
        declare_binding(param->name, param_type(param->type), LET_PARAM);
        list_push(&d->params, param);
    }
    params_end = scope_names.len;
    list_push(&functions, d);
    parsing_fn = d;
    int drops_from = pending_drops.len;
    d->body = parse_fn_body(expect_p("{"));
    parsing_fn = NULL;
    implicit_return(d);
    finish_drops(drops_from);
    close_scope();
}

/* var T.x:R { get { ... } set(v) { ... } } (#132): a computed attribute
   with a setter, read as t.x, written as t.x = v on the var that holds t,
   whose self is that var; at the name, the receiver read */
static void parse_var_attribute(Program *prog, Pos pos, Token *recv, Type *spelled) {
    char *rname;
    Type *rt = attribute_receiver(recv, spelled, &rname);
    bool saved_scope = self_scope;
    Token *saved_self = self_tok;
    Type *saved_self_sp = self_spelled;
    self_scope = true; /* Self (#140) */
    self_tok = recv;
    self_spelled = spelled;
    if (!spelled)
        rewrite_self(cur, recv);
    Token *name = peek();
    reject_kv_name(name);
    reject_attribute_member(rt, name);
    char *nm = expect_ident("an attribute name");
    if (!is_p(peek(), ":"))
        error_at(peek()->pos, "a var attribute has a type, a getter and a setter: 'var %s.%s:R { get { ... } set(v) "
                              "{ ... } }'",
                 recv->text, nm);
    advance();
    Type *vt = parse_type();
    if (!is_p(peek(), "{") && (in_kh(name->pos) || name->ahead)) {
        /* var T.x:R in a module's header (#146): the getter's and the
           setter's prototypes; kelvinc's own too, before a use (#544) */
        Decl *g = new_decl(D_FN, pos, NULL);
        g->imported = name->imported;
        g->recv = rt;
        g->recv_name = rname;
        g->name = nm;
        g->attribute = true;
        g->ret = vt;
        g->kelvin_proto = !name->ahead;
        list_push(&functions, g);
        Decl *s = new_decl(D_FN, pos, NULL);
        s->imported = name->imported;
        s->recv = rt;
        s->recv_name = rname;
        s->name = nm;
        s->setter = true;
        s->kelvin_proto = !name->ahead;
        Var *p = xcalloc(1, sizeof *p);
        p->pos = name->pos;
        p->name = "v";
        p->type = vt;
        p->is_let = true;
        p->number = numeric_type(param_type(p->type));
        list_push(&s->params, p);
        list_push(&functions, s);
        add_top_decl(prog, g);
        add_top_decl(prog, s);
        if (name->ahead)
            accept_p(";"); /* which ends kelvinc's own prototype (#544) */
        self_scope = saved_scope;
        self_tok = saved_self;
        self_spelled = saved_self_sp;
        return;
    }
    expect_p("{");
    if (!(peek()->kind == TK_IDENT && !strcmp(peek()->text, "get")))
        error_at(peek()->pos, "a var attribute starts with its getter, 'get { ... }', then its setter, 'set(v) { ... }'");
    advance();
    Decl *g = new_decl(D_FN, pos, NULL);
    g->imported = name->imported;
    g->recv = rt;
    g->recv_name = rname;
    g->name = nm;
    g->attribute = true;
    g->ret = vt;
    attribute_body(g, NULL);
    if (!(peek()->kind == TK_IDENT && !strcmp(peek()->text, "set")))
        error_at(peek()->pos, "after the getter comes the setter, 'set(v) { ... }', with v the new value; a let "
                              "attribute, 'let %s.%s:R { ... }', has none",
                 recv->text, nm);
    advance();
    expect_p("(");
    Token *vn = peek();
    reject_kv_name(vn);
    Var *p = xcalloc(1, sizeof *p);
    p->pos = vn->pos;
    p->name = expect_ident("the new value's name, as in 'set(v)'");
    p->type = vt;
    p->is_let = true;
    expect_p(")");
    Decl *s = new_decl(D_FN, pos, NULL);
    s->imported = name->imported;
    s->recv = rt;
    s->recv_name = rname;
    s->name = nm;
    s->setter = true;
    attribute_body(s, p);
    expect_p("}");
    add_top_decl(prog, g);
    add_top_decl(prog, s);    self_scope = saved_scope;
    self_tok = saved_self;
    self_spelled = saved_self_sp;

}

/* static let T.x:R = v and static var T.x = v (#133): a type attribute, a
   global read as T.x, named T__x in C; at the name, the receiver read */
static void parse_type_attribute(Program *prog, Pos pos, bool is_let, Token *recv, Type *spelled) {
    if (spelled)
        error_at(peek()->pos, "a type attribute is read by the type's name, as T.x, and a type with no tag has none");
    if (recv->kind == TK_KEYWORD && !is_converter(recv)) /* f64.pi (#148) */
        error_at(recv->pos, "a type attribute is of a struct, union or enum of the program, or of a number type: '%s' "
                            "has none",
                 recv->text);
    if (recv->kind != TK_KEYWORD && !record_named(recv->text))
        error_at(recv->pos, "'%s' is not a struct, union or enum declared before this attribute", recv->text);
    bool saved_scope = self_scope;
    Token *saved_self = self_tok;
    Type *saved_self_sp = self_spelled;
    self_scope = true; /* Self (#140) */
    self_tok = recv;
    self_spelled = NULL;
    rewrite_self(cur, recv);
    int before = scope_names.len;
    Var *v = parse_var(true, is_let ? LET_VALUE : LET_NONE); /* declares it, by its own name */
    v->is_let = is_let;
    bool declared = !v->init && in_kh(recv->pos); /* a library's, in its header (#146): extern in C */
    if (is_let && !v->init && !declared)
        error_at(v->pos, "a static let needs a value: write 'static let %s.%s = ...', or 'static var' if it changes",
                 recv->text, v->name);
    if (function_named(strfmt("%s.%s", recv->text, v->name))) /* (#595) */
        error_at(v->pos, "'%s' is a computed attribute or a function of %s already: an attribute of a type is stored "
                         "or computed, not both",
                 v->name, recv->text);
    char *cn = strfmt("%s__%s", recv->text, v->name);
    for (int i = scope_names.len - 1; i >= before; i--)
        if (!strcmp(scope_names.data[i], v->name)) {
            scope_names.data[i] = cn;
            break;
        }
    v->name = cn;
    list_push(&type_attrs, cn);
    Decl *d = new_decl(D_VAR, pos, declared ? "extern" : NULL);
    list_push(&d->members, v);
    add_top_decl(prog, d);
    end_statement();    self_scope = saved_scope;
    self_tok = saved_self;
    self_spelled = saved_self_sp;

}

/* the items of a comma expression, v[r, c]'s indices (#136) */
static void flatten_commas(Expr *e, List *out) {
    if (e && e->kind == E_BINARY && !strcmp(e->op, ",")) {
        flatten_commas(e->a, out);
        flatten_commas(e->b, out);
        return;
    }
    if (e)
        list_push(out, e);
}

/* the subscript among name's overloads that the indices fit (#136): the
   one of their count, else the one their types match */
static Decl *choose_subscript(const char *name, List *args, Pos pos, const char *type) {
    List all = overloads_of(name, NULL), fit = {0};
    for (int i = 0; i < all.len; i++)
        if (((Decl *)all.data[i])->params.len == args->len + 1)
            list_push(&fit, all.data[i]);
    if (!fit.len)
        error_at(pos, "no subscript of %s takes %d ind%s", type, args->len, args->len == 1 ? "ex" : "ices");
    if (fit.len == 1)
        return fit.data[0];
    /* first a literal as the type it infers to, i64, f64 or cstr; then as
       any type of its kind */
    Decl *exact = NULL;
    int n = 0;
    for (int strict = 1; strict >= 0 && !n; strict--)
        for (int i = 0; i < fit.len; i++) {
            Decl *d = fit.data[i];
            bool same = true;
            for (int k = 0; same && k < args->len; k++) {
                Expr *a = args->data[k];
                Type *pt = unqualified(((Var *)d->params.data[k + 1])->type);
                Type *at = value_type(a);
                Decl *r;
                bool fl = a->text && strpbrk(a->text, ".eEpP") && strncmp(a->text, "0x", 2);
                if (at)
                    same = !strcmp(kelvin_type(unqualified(at)), kelvin_type(pt));
                else if (a->kind == E_STRING)
                    same = strict ? is_cstr(pt) : is_cstr(pt) || is_string(pt);
                else if (a->kind != E_LITERAL || !a->text || a->text[0] == '\'')
                    same = false;
                else if (strict)
                    same = !strcmp(kelvin_type(pt), fl ? "f64" : "i64");
                else
                    same = type_class(pt, &r) == (fl ? 'f' : 'i');
            }
            if (same)
                exact = d, n++;
        }
    if (n != 1)
        error_at(pos, "the indices fit %s subscript of %s: write their types, as in 'v[i as i64]'",
                 n ? "more than one" : "no", type);
    return exact;
}

/* let T[](i:I, ...):R { } and var T[](i:I, ...):R { get { } set(v) { } }
   (#136): a subscript, read as v[i], written as v[i] = y on the var that
   holds v. Each is a function of the type, T.[] and T.[]=, whose first
   parameter is _kv_selfp, a pointer to the receiver that self names, so
   overloads differ by the indices' types and nothing is moved; at the
   [, the receiver read */
static void parse_subscript(Program *prog, Pos pos, bool is_let, Token *recv, Type *spelled) {
    char *rname;
    Type *rt = attribute_receiver(recv, spelled, &rname);
    Decl *rec;
    if (rt->kind != T_BASE || type_class(rt, &rec) != 's')
        error_at(recv->pos, "a subscript is of a struct, a union or an enum with values of the program: '%s' has its "
                            "own indexing",
                 recv->text);
    Token *at = peek();
    expect_p("[");
    expect_p("]");
    bool saved_scope = self_scope;
    Token *saved_self = self_tok;
    Type *saved_self_sp = self_spelled;
    self_scope = true; /* Self (#140) */
    self_tok = recv;
    self_spelled = spelled;
    if (!spelled)
        rewrite_self(cur, recv);
    char *get = strfmt("%s.[]", rname), *set = strfmt("%s.[]=", rname);
    declare_name(get);
    declare_name(set);
    Decl *g = new_decl(D_FN, pos, NULL);
    g->imported = at->imported;
    g->type_fn = true;
    g->subscript = true;
    g->recv_name = rname;
    g->name = get;
    Type *cself = xcalloc(1, sizeof *cself); /* const T^, the getter's view of the receiver */
    cself->kind = T_PTR;
    cself->pos = at->pos;
    cself->elem = xcalloc(1, sizeof *cself->elem);
    *cself->elem = *rt;
    cself->elem->is_const = true;
    Var *sp = xcalloc(1, sizeof *sp);
    sp->pos = at->pos;
    sp->name = "_kv_selfp";
    sp->type = cself;
    sp->is_let = true;
    list_push(&g->params, sp);
    open_scope();
    params_start = scope_names.len;
    declare_binding("self", rt, LET_PARAM); /* a getter reads its receiver: self does not change */
    List indices = {0};
    expect_p("(");
    while (!is_p(peek(), ")")) {
        reject_c_fn_pointer(cur, "");
        Var *p = parse_param(g->params.len);
        p->is_let = true;
        p->number = numeric_type(param_type(p->type));
        p->lent = lent_param(p, false); /* i:lent BigInt, its caller's, as a function's (#510, #614) */
        declare_binding(p->name, param_type(p->type), p->lent ? LET_LENT : LET_PARAM);
        list_push(&g->params, p);
        list_push(&indices, p);
        if (!accept_p(","))
            break;
    }
    expect_p(")");
    if (!indices.len)
        error_at(at->pos, "a subscript takes at least one index, as in 'let [](i:i64):R { ... }'");
    params_end = scope_names.len;
    if (!accept_p(":"))
        error_at(peek()->pos, "a subscript gives a value: write its type, as in 'let [](i:i64):R { ... }'");
    g->ret = parse_type();
    check_overload(g, at);
    list_push(&functions, g);
    if (!is_p(peek(), "{") && in_kh(at->pos)) {
        /* let T[](i:I):R and var T[](i:I):R in a module's header (#146):
           the getter's prototype, and the setter's */
        g->kelvin_proto = true;
        close_scope();
        add_top_decl(prog, g);
        if (!is_let) {
            Decl *s = new_decl(D_FN, pos, NULL);
            s->imported = at->imported;
            s->type_fn = true;
            s->subscript = true;
            s->setter = true;
            s->recv_name = rname;
            s->name = set;
            s->kelvin_proto = true;
            Type *mself = xcalloc(1, sizeof *mself);
            mself->kind = T_PTR;
            mself->pos = at->pos;
            mself->elem = rt;
            Var *msp = xcalloc(1, sizeof *msp);
            *msp = *sp;
            msp->type = mself;
            list_push(&s->params, msp);
            for (int i = 0; i < indices.len; i++) {
                Var *p = xcalloc(1, sizeof *p);
                *p = *(Var *)indices.data[i];
                list_push(&s->params, p);
            }
            Var *v = xcalloc(1, sizeof *v);
            v->pos = at->pos;
            v->name = "v";
            v->type = g->ret;
            v->is_let = true;
            v->number = numeric_type(param_type(v->type));
            list_push(&s->params, v);
            check_overload(s, at);
            list_push(&functions, s);
            add_top_decl(prog, s);
        }
        self_scope = saved_scope;
        self_tok = saved_self;
        self_spelled = saved_self_sp;
        return;
    }
    if (!is_let) {
        expect_p("{");
        if (!(peek()->kind == TK_IDENT && !strcmp(peek()->text, "get")))
            error_at(peek()->pos, "a var subscript starts with its getter, 'get { ... }', then its setter, 'set(v) { ... }'");
        advance();
    }
    parsing_fn = g;
    int drops_from = pending_drops.len;
    g->body = parse_fn_body(expect_p("{"));
    parsing_fn = NULL;
    implicit_return(g);
    finish_drops(drops_from);
    close_scope();
    add_top_decl(prog, g);
    if (is_let)
    {
        self_scope = saved_scope;
        self_tok = saved_self;
        self_spelled = saved_self_sp;
        return;
    }
    if (!(peek()->kind == TK_IDENT && !strcmp(peek()->text, "set")))
        error_at(peek()->pos, "after the getter comes the setter, 'set(v) { ... }', with v the new value");
    advance();
    expect_p("(");
    Token *vn = peek();
    reject_kv_name(vn);
    char *vname = expect_ident("the new value's name, as in 'set(v)'");
    expect_p(")");
    Decl *s = new_decl(D_FN, pos, NULL);
    s->imported = at->imported;
    s->type_fn = true;
    s->subscript = true;
    s->setter = true;
    s->recv_name = rname;
    s->name = set;
    Type *mself = xcalloc(1, sizeof *mself); /* T^, the setter's: the caller's var */
    mself->kind = T_PTR;
    mself->pos = at->pos;
    mself->elem = rt;
    Var *msp = xcalloc(1, sizeof *msp);
    *msp = *sp;
    msp->type = mself;
    list_push(&s->params, msp);
    open_scope();
    params_start = scope_names.len;
    declare_binding("self", rt, LET_NONE); /* a setter changes the caller's var */
    for (int i = 0; i < indices.len; i++) {
        Var *p = xcalloc(1, sizeof *p);
        *p = *(Var *)indices.data[i];
        declare_binding(p->name, param_type(p->type), LET_PARAM);
        list_push(&s->params, p);
    }
    Var *v = xcalloc(1, sizeof *v);
    v->pos = vn->pos;
    v->name = vname;
    v->type = g->ret;
    v->is_let = true;
    v->number = numeric_type(param_type(v->type));
    declare_binding(vname, param_type(v->type), LET_PARAM);
    list_push(&s->params, v);
    params_end = scope_names.len;
    check_overload(s, vn);
    list_push(&functions, s);
    parsing_fn = s;
    drops_from = pending_drops.len;
    s->body = parse_fn_body(expect_p("{"));
    parsing_fn = NULL;
    finish_drops(drops_from);
    close_scope();
    expect_p("}");
    add_top_decl(prog, s);    self_scope = saved_scope;
    self_tok = saved_self;
    self_spelled = saved_self_sp;

}

/* Self is T from token i to the end of the declaration or the block
   there (#140): each token Self becomes T's, so that the lookaheads that
   tell a type from an expression, sizeof(Self), (Self){...}, see T. The
   span ends at the `}` that closes the group opened at or after i, at a
   `;` at the top, or at a new line there that starts a statement */
static void rewrite_self(int i, Token *recv) {
    int depth = 0, start = i;
    for (; toks[i].kind != TK_EOF && toks[i].kind != TK_FILE_END; i++) {
        Token *t = &toks[i];
        if (is_p(t, "(") || is_p(t, "[") || is_p(t, "{")) {
            depth++;
        } else if (is_p(t, ")") || is_p(t, "]") || is_p(t, "}")) {
            if (--depth < 0 || (depth == 0 && is_p(t, "}")))
                return;
        } else if (depth == 0 && is_p(t, ";")) {
            return;
        } else if (depth == 0 && i > start && line_break(t - 1, t) && !continues_expression(t)) {
            return;
        }
        if (t->kind == TK_IDENT && !strcmp(t->text, "Self")) {
            t->text = recv->text;
            t->kind = recv->kind;
        }
    }
}

/* typealias A = T (#149), Swift's: from here on, A is T wherever a name
   is read, as a type, before a dot, as a converter or an extend's: each
   later token A becomes T's, as Self becomes the receiver's (#140). T is
   a struct, a union or an enum with values of the program, or a built-in
   type; A is a new name */
static void parse_typealias(void) {
    Token *kw = advance();
    Token *name = peek();
    if (name->kind == TK_KEYWORD)
        error_at(name->pos, "'%s' is a type already: an alias is a new name, as in 'typealias real = f64'", name->text);
    if (name->kind != TK_IDENT)
        error_at(name->pos, "typealias names the alias, then its type: 'typealias A = T'");
    if (record_named(name->text) || binding_index(name->text) >= 0 || function_named(name->text))
        error_at(name->pos, "'%s' is declared already: an alias is a new name", name->text);
    advance();
    if (!accept_p("="))
        error_at(peek()->pos, "expected '=' after the alias's name: 'typealias %s = T'", name->text);
    Token *target = peek();
    if (is_p(target, "(")) { /* typealias op = (i64):i64 (#403) */
        Type *t = parse_type();
        if (!fn_typed(t))
            error_at(target->pos, "an alias in parentheses is of a function type, as in 'typealias op = (i64):i64'");
        list_push(&fn_aliases, (void *)name->text);
        list_push(&fn_aliases, t);
        end_statement();
        return;
    }
    bool base = is_base_word(target) && !is_kw(target, "any");
    if (!base && !(target->kind == TK_IDENT && record_named(target->text)))
        error_at(target->pos, "'%s' is not a type kelvinc sees: an alias is of a struct, union or enum with values "
                              "declared before it, or of a built-in type",
                 target->text);
    advance();
    end_statement();
    for (int i = cur; toks[i].kind != TK_EOF; i++)
        if (toks[i].kind == TK_IDENT && !strcmp(toks[i].text, name->text)) {
            toks[i].text = target->text;
            toks[i].kind = target->kind;
        }
    (void)kw;
}

static char header_end(int i, int *end);

/* Is the static member named at nm a computed attribute of the type,
   static let x:R { ... } (#595): a type, and then a body, where a stored
   one, static let x:R = v, has a value? It is read, T.x, and each read
   computes it; it is a let, as nothing sets it. */
static bool static_computed(Token *nm, bool is_let) {
    int end;
    if (nm->kind != TK_IDENT || !is_p(nm + 1, ":"))
        return false;
    /* its header alone, where kelvinc wrote it ahead as a prototype (#505):
       a stored one is never written so */
    if (!nm->ahead && header_end((int)(nm - toks), &end) != 'b')
        return false;
    if (!is_let)
        error_at(nm->pos, "a computed attribute of a type is read and never set: write 'static let %s:R { ... }', or "
                          "'static var %s = v' for a stored one",
                 nm->text, nm->text);
    return true;
}

/* extend T { ... } (#130), Swift's extension: the members of T without
   writing T: let f() {} a method, static let f() {} a function of the
   type, let x:R {} a computed attribute, var x:R { get set } one with a
   setter, static let x = v and static var x = v type attributes, and
   static let x:R {} a computed one (#595) */
static void parse_extend(Program *prog) {
    advance(); /* extend */
    Token *recv = peek();
    Type *spelled = NULL;
    if (is_p(recv, "{") || ((is_kw(recv, "enum") || is_kw(recv, "union") || is_kw(recv, "struct")) && is_p(peek2(), "{")))
        spelled = parse_type();
    else if (recv->kind == TK_IDENT || is_base_word(recv))
        advance();
    else
        error_at(recv->pos, "extend names the type it extends, as in 'extend point { ... }'");
    if (!spelled && recv->kind == TK_IDENT && !record_named(recv->text))
        error_at(recv->pos, "'%s' is not a struct, union or enum declared before this extend", recv->text);
    expect_p("{");
    bool saved = in_extend;
    Token *saved_tok = ext_tok;
    Type *saved_spelled = ext_spelled;
    in_extend = true;
    ext_tok = recv;
    ext_spelled = spelled;
    bool saved_scope = self_scope;
    Token *saved_self = self_tok;
    Type *saved_self_sp = self_spelled;
    self_scope = true; /* Self is T in the block (#140) */
    self_tok = recv;
    self_spelled = spelled;
    if (!spelled)
        rewrite_self(cur - 1, recv); /* from the { */
    char *rname = spelled ? anon_record_of(spelled)->name : recv->text;
    while (!is_p(peek(), "}")) {
        Token *m = peek();
        if (m->kind == TK_EOF || m->kind == TK_FILE_END)
            error_at(recv->pos, "extend has no closing '}'");
        stmt_start = cur;
        const char *storage = parse_storage_inline();
        if (storage && !strcmp(storage, "extern"))
            error_at(m->pos, "extern is not for a member of extend: declare it at the top level");
        if (!is_kw(peek(), "let") && !is_kw(peek(), "var"))
            error_at(peek()->pos, "extend holds let f() { }, static let f() { }, let x:R { }, var x:R { get { } set(v) "
                                  "{ } }, static let x = v, static var x = v and static let +(a:T, b:T):T { }; found %s",
                     desc(peek()));
        bool is_let = is_kw(peek(), "let");
        Token *nm = peek_at(1), *after = peek_at(2);
        if (is_p(nm, "[") && is_p(after, "]")) {
            /* let [](i:I):R { } and var [](i:I):R { get set } (#136) */
            if (storage)
                error_at(m->pos, "a subscript has self, so it is not static: write '%s [](i:I):R { ... }'",
                         is_let ? "let" : "var");
            advance(); /* let or var */
            parse_subscript(prog, m->pos, is_let, recv, spelled);
            continue;
        }
        if (nm->kind == TK_PUNCT) {
            /* static let +(a:T, b:T):T { } (#135): an operator, as Swift's
               static func +, which is the top level's let + */
            if ((!overloadable_op(nm) && !compound_op(nm)) || !is_p(after, "("))
                error_at(nm->pos, "'%s' cannot be defined: an operator is one of + - * / %% ** == != < <= > >= & | ~ << >>, "
                                  "unary - and ~, or x op= y of one of them (#518)",
                         nm->text);
            if (!storage || !is_let)
                error_at(m->pos, "an operator in extend is a function of the type, as Swift's static func: write 'static "
                                 "let %s(a:%s, b:%s):%s { ... }'",
                         nm->text, recv->text, recv->text, recv->text);
            advance(); /* let */
            char *tn;
            Type *rt = attribute_receiver(recv, spelled, &tn);
            top_name = strfmt("%s_op", rname);
            Decl *d = parse_fn(m->pos, NULL);
            bool takes = false;
            for (int k = 0; k < d->params.len && !takes; k++) {
                Type *pt = unqualified(((Var *)d->params.data[k])->type);
                takes = pt && pt->kind == T_BASE && rt->kind == T_BASE && !strcmp(pt->name, rt->name);
            }
            if (compound_op(nm)) { /* x op= y changes a Self, through a Self^ (#518) */
                Type *to = compound_target(d);
                takes = to && rt->kind == T_BASE && !strcmp(unqualified(to)->name, rt->name);
            }
            if (!takes && compound_op(nm))
                error_at(nm->pos, "'%s' in extend %s changes a %s: write 'static let %s(a:Self^, b:U)'", nm->text,
                         recv->text, recv->text, nm->text);
            if (!takes)
                error_at(nm->pos, "an operator in extend %s takes a %s, as one of its values", recv->text, recv->text);
            add_top_decl(prog, d);
            continue;
        }
        if (is_p(after, "(")) {
            if (!is_let && storage)
                error_at(m->pos, "a function of the type has no self to change: write 'static let %s(...)'", nm->text);
            advance();
            top_name = strfmt("%s_%s", rname, nm->text);
            var_method_next = !is_let; /* var m(...): self is the caller's var (#318) */
            add_top_decl(prog, parse_method(m->pos, storage));
        } else if (storage && static_computed(nm, is_let)) { /* static let x:R { } (#595) */
            advance();
            top_name = strfmt("%s_%s", rname, nm->text);
            add_top_decl(prog, parse_method(m->pos, storage));
        } else if (storage) {
            advance();
            parse_type_attribute(prog, m->pos, is_let, recv, spelled);
        } else if (is_p(after, ":") && is_let) {
            advance();
            top_name = strfmt("%s_%s", rname, nm->text);
            add_top_decl(prog, parse_method(m->pos, NULL));
        } else if (is_p(after, ":")) {
            advance();
            top_name = strfmt("%s_%s", rname, nm->text);
            parse_var_attribute(prog, m->pos, recv, spelled);
        } else if (is_p(after, "=")) {
            error_at(after->pos, "an instance attribute is computed, 'let %s:R { ... }': a stored one is a member of the "
                                 "struct; a value of the type is 'static let %s = ...'",
                     nm->text, nm->text);
        } else {
            error_at(after->pos, "expected '(' for a method, or ':' for an attribute, after '%s'", nm->text);
        }
    }
    expect_p("}");
    in_extend = saved;
    ext_tok = saved_tok;
    ext_spelled = saved_spelled;
    self_scope = saved_scope;
    self_tok = saved_self;
    self_spelled = saved_self_sp;
}

/* T.cstr() (#53): no parameters, a cstr result, a body that is one
   template literal, whose text kelvinc writes into the caller's buffer
   as the derived text would be; one per type */
static void check_text_method(Decl *d, Token *name) {
    if (d->params.len || d->variadic)
        error_at(name->pos, "'.cstr' takes no parameters: it is a property, read as 'v.cstr'");
    if (!d->ret || !is_cstr(d->ret))
        error_at(name->pos, "'.cstr' gives a cstr: write '%s.cstr():cstr'", d->recv_name);
    Stmt *only = d->body->stmts.len == 1 ? d->body->stmts.data[0] : NULL;
    if (!only || (only->kind != S_RETURN && only->kind != S_EXPR) || !only->expr ||
        (only->expr->kind != E_TEMPLATE && only->expr->kind != E_STRING))
        error_at(name->pos, "the body of '.cstr' is one template literal, as in '{ `(${self.x}, ${self.y})` }': its "
                            "text goes into the caller's buffer, which kelvinc sizes from the template (#53)");
    for (int i = 0; i < functions.len; i++) {
        Decl *e = functions.data[i];
        if (e != d && e->text_method && !strcmp(e->recv_name, d->recv_name))
            error_at(name->pos, "'.cstr' of %s is defined already", d->recv_name);
    }
}

/* T.n(x), T.none (#61), and a word of a top-level anonymous enum with
   values, n(x), none (#120): the value made, the case's value parsed */
static Expr *case_maker(Token *t, Token *cn, Decl *r, Var *c) {
    const char *how = r->spelling ? c->name : strfmt("%s.%s", r->name, c->name);
    Expr *e = new_expr(E_CALL, t->pos);
    e->a = new_expr(E_IDENT, t->pos);
    e->a->text = t->text;
    e->op = "case_make";
    e->text = c->name;
    e->target = r;
    e->type = base_type(tag_type_name(r), t->pos);
    if (c->type) {
        if (!is_p(peek(), "("))
            error_at(cn->pos, "case '%s' of %s carries a value: write %s(value)", c->name, record_spelling(r), how);
        advance();
        bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
        brace_ends_condition = brace_in_for = false;
        Expr *v = case_value(c->type);
        brace_ends_condition = saved_brace;
        brace_in_for = saved_for;
        expect_p(")");
        reject_record_mismatch(v, c->type, v->pos);
        check_case_value(v, c, e->type, v->pos);
        move_argument(v, c->type, strfmt("case '%s'", c->name)); /* given by value, an owner moves (O5) */
        list_push(&e->items, v);
    } else if (is_p(peek(), "(")) {
        error_at(peek()->pos, "case '%s' of %s carries no value: write %s", c->name, record_spelling(r), how);
    }
    return e;
}

static Decl *parse_record(Pos pos, DeclKind kind) {
    /* enum T { none; some: i32 }: a case with a value makes an enum with
       values, a tagged union, a struct in C (#61) */
    if (kind == D_ENUM && is_p(peek(), "{") && brace_has_colon(cur)) {
        /* enum { red; rgb: {r: u8, g: u8, b: u8} } with no tag at the top
           level (#120): the type of its spelling, as where a type goes, and
           its cases words of the program, red and rgb({1, 2, 3}), as C's
           anonymous enum declares its enumerators */
        Token *open = peek();
        Type *ty = parse_anon_record(D_STRUCT, true);
        Decl *r = anon_record_of(ty);
        for (int i = 0; i < r->members.len; i++) {
            Var *c = r->members.data[i];
            if (!strcmp(c->name, "ok") || !strcmp(c->name, "err") || !strcmp(c->name, "none") || !strcmp(c->name, "some"))
                error_at(c->pos, "'%s' is a word of Result and Optional (#72, #75): a case of an enum with no tag is a "
                                 "word of the program, so name it otherwise, or give the enum a tag",
                         c->name);
            if (function_named(c->name))
                error_at(c->pos, "'%s' is a function: a case of an enum with no tag is a word of the program, so name it "
                                 "otherwise, or give the enum a tag",
                         c->name);
            Decl *other;
            int k;
            if (anon_word(c->name, &other, &k) && other != r)
                error_at(c->pos, "'%s' is a case of %s already: a case of an enum with no tag is a word of the program",
                         c->name, record_spelling(other));
        }
        for (int i = 0; i < anon_words.len; i++)
            if (anon_words.data[i] == r)
                return NULL; /* the same spelling declared again: the same words */
        list_push(&anon_words, r);
        (void)open;
        return NULL;
    }
    bool tagged = kind == D_ENUM && peek()->kind == TK_IDENT && is_p(peek2(), "{") && brace_has_colon(cur + 1);
    Decl *d = new_decl(tagged ? D_STRUCT : kind, pos, NULL);
    d->tagged = tagged;
    if (kind == D_ENUM && is_p(peek(), "{"))
        d->name = NULL; /* anonymous enum: a group of int constants */
    else {
        reject_kv_name(peek());
        Token *nt = peek();
        d->name = expect_ident("a tag name");
        if (nest_outer) { /* struct point { enum kind { ... } } (#389): point.kind, point__kind in C */
            if (nested_record(nest_outer, d->name))
                error_at(nt->pos, "'%s' is defined in %s already", d->name, record_spelling(nest_outer));
            d->outer = nest_outer;
            d->kelvin_name = strfmt("%s.%s", nest_outer->kelvin_name ? nest_outer->kelvin_name : nest_outer->name,
                                    d->name);
            d->name = strfmt("%s__%s", nest_outer->name, d->name);
            Decl *same = record_named(d->name);
            if (same && !same->outer)
                error_at(nt->pos, "%s is %s in C, the name of a type declared already: rename one of them",
                         d->kelvin_name, d->name);
        } else if (record_local) { /* struct point { ... } in a block (#391): the block's, _kv_main_point in C */
            for (int i = local_types.len - 1;
                 i >= 0 && (int)(intptr_t)local_type_depths.data[i] == scope_marks.len; i--)
                if (!strcmp(((Decl *)local_types.data[i])->kelvin_name, d->name))
                    error_at(nt->pos, "'%s' is defined in this block already", d->name);
            d->kelvin_name = d->name;
            d->name = hidden_name(d->name);
            list_push(&local_types, d);
            list_push(&local_type_depths, (void *)(intptr_t)scope_marks.len);
            record_local = false;
        }
    }
    if (!d->outer && d->name) {
        Decl *same = record_named(d->name);
        if (same && same->outer)
            error_at(pos, "%s is %s in C, the name of this type: rename one of them", same->kelvin_name, d->name);
    }
    list_push(&records, d);
    Decl *saved_body = record_body, *saved_outer = nest_outer;
    record_body = d; /* its members name its nested types bare (#389) */
    nest_outer = NULL;
    if (accept_p("{")) {
        d->has_body = true;
        if (tagged)
            parse_cases(d);
        while (!tagged && !is_p(peek(), "}")) {
            reject_inner_import();
            if (kind == D_ENUM) {
                Var *v = xcalloc(1, sizeof *v);
                v->pos = peek()->pos;
                reject_kv_name(peek());
                v->name = expect_ident("an enumerator");
                Decl *wr;
                int wk;
                if (anon_word(v->name, &wr, &wk)) /* (#120) */
                    error_at(v->pos, "'%s' is a case of %s, a word of the program: name the enumerator otherwise",
                             v->name, record_spelling(wr));
                declare_name(v->name);
                if (parsing_fn) { /* the block's (#391), _kv_main_red in C */
                    v->cname = hidden_name(v->name);
                    list_push(&local_enums, v);
                    list_push(&local_enum_at, (void *)(intptr_t)(scope_names.len - 1));
                }
                if (accept_p("="))
                    v->init = parse_conditional();
                list_push(&d->members, v);
                if (!accept_p(","))
                    break;
            } else if ((is_kw(peek(), "struct") || is_kw(peek(), "union") || is_kw(peek(), "enum")) &&
                       peek2()->kind == TK_IDENT && is_p(peek_at(2), "{")) {
                /* a type of its own, defined inside (#389): point.kind, as Swift's;
                   written before this one in C */
                Token *kw = advance();
                nest_outer = d;
                Decl *n = parse_record(kw->pos, is_kw(kw, "struct") ? D_STRUCT : is_kw(kw, "union") ? D_UNION : D_ENUM);
                nest_outer = NULL;
                list_push(&program->decls, n); /* before the function it is in too (#391) */
            } else {
                Expr *outer_e = align_next; /* a member's own alignas(16) data: [u8](64) (#396), */
                Type *outer_t = align_type_next; /* not one written before the struct */
                align_next = NULL;
                align_type_next = NULL;
                parse_alignas();
                Expr *ae = align_next;
                Type *at = align_type_next;
                align_next = outer_e;
                align_type_next = outer_t;
                do {
                    reject_c_fn_pointer(cur, "");
                    Var *m = parse_var(false, LET_NONE);
                    m->align = ae;
                    m->align_type = at;
                    if (kind == D_UNION && is_owner(m->type))
                        error_at(m->pos, "a union cannot hold an owner (#54): which member to free is unknown");
                    if (parsing_fn && has_local_size(m->type)) /* (#391) */
                        error_at(m->pos, "a type defined inside a function is written before it in C, where its "
                                         "locals are not known: '%s' of %s counts by one; write the count",
                                 m->name, kelvin_type(m->type));
                    list_push(&d->members, m);
                } while (accept_p(","));
                end_statement();
            }
        }
        expect_p("}");
    }
    record_body = saved_body;
    nest_outer = saved_outer;
    if (!d->outer || !accept_p(",")) /* struct s { struct t { n:i64 }, m:t } (#389) */
        end_statement();
    return d;
}

/* {x:f64, y:f64} (#59): a struct with no tag, by its members alone. One
   spelling is one C struct, _kv_anonN, declared before the top-level
   declaration that first writes it, so that two written alike are one
   type; its derived .cstr, free and take come with it as any struct's */
static Type *parse_anon_record(DeclKind kind, bool tagged) {
    Token *open = expect_p("{");
    Decl *d = new_decl(kind, open->pos, NULL);
    d->has_body = true;
    d->tagged = tagged;
    bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
    brace_ends_condition = brace_in_for = false;
    if (tagged)
        parse_cases(d);
    while (!tagged && !is_p(peek(), "}")) {
        reject_inner_import();
        do {
            reject_c_fn_pointer(cur, "");
            Var *m = parse_var(false, LET_NONE);
            if (kind == D_UNION && is_owner(m->type))
                error_at(m->pos, "a union cannot hold an owner (#54): which member to free is unknown");
            list_push(&d->members, m);
        } while (accept_p(","));
        end_statement();
    }
    brace_ends_condition = saved_brace;
    brace_in_for = saved_for;
    expect_p("}");
    if (!d->members.len)
        error_at(open->pos, "%s with no tag names its %s: %s", tagged ? "an enum" : kind == D_UNION ? "a union" : "a struct",
                 tagged ? "cases" : "members", tagged ? "enum{i:i32, f:f32}" : kind == D_UNION ? "union{i:i32, f:f32}" : "{x:f64, y:f64}");
    Buf b = {0};
    buf_puts(&b, tagged ? "enum{" : kind == D_UNION ? "union{" : "{");
    for (int i = 0; i < d->members.len; i++) {
        Var *m = d->members.data[i];
        if (m->type)
            buf_printf(&b, "%s%s: %s", i ? ", " : "", m->name, kelvin_type(m->type));
        else
            buf_printf(&b, "%s%s", i ? ", " : "", m->name);
    }
    buf_puts(&b, "}");
    Decl *same = NULL;
    for (int i = 0; !same && i < anon_records.len; i++)
        if (!strcmp(((Decl *)anon_records.data[i])->spelling, b.buf))
            same = anon_records.data[i];
    if (!same) {
        d->name = strfmt("_kv_anon%d", untagged_count() + 1);
        d->spelling = b.buf;
        list_push(&anon_records, d);
        list_push(&records, d);
        list_push(&program->decls, d);
        same = d;
    }
    return base_type(tag_type_name(same), open->pos);
}

/* the untagged structs, unions and enums so far, _kv_anon1 on, which
   the Optionals and Results beside them in anon_records do not count:
   the prelude's Result<String, CodepointError> (#526) moved every
   program's own */
static int untagged_count(void) {
    int n = 0;
    for (int i = 0; i < anon_records.len; i++)
        n += !strncmp(((Decl *)anon_records.data[i])->name, "_kv_anon", 8);
    return n;
}

/* {reader: IO, writer: IO}, what IO.pipe() gives (#87): an untagged
   struct, registered as one written in the program is */
/* an untagged struct from its spelling, "reader: IO, writer: IO",
   registered as one written in the program is, so that a Result may
   hold it and its derived functions free what it owns (#87, #95,
   #97, #102) */
static Type *anon_struct(Token *at, const char *spec) {
    char *spelling = strfmt("{%s}", spec);
    Decl *same = NULL;
    for (int i = 0; !same && i < anon_records.len; i++)
        if (!strcmp(((Decl *)anon_records.data[i])->spelling, spelling))
            same = anon_records.data[i];
    if (!same) {
        Decl *d = new_decl(D_STRUCT, at->pos, NULL);
        d->has_body = true;
        char *copy = xstrdup(spec);
        for (char *field = strtok(copy, ","); field; field = strtok(NULL, ",")) {
            while (*field == ' ')
                field++;
            char *colon = strchr(field, ':');
            *colon = '\0';
            char *type = colon + 1;
            while (*type == ' ')
                type++;
            Var *m = xcalloc(1, sizeof *m);
            m->name = xstrdup(field);
            m->pos = at->pos;
            m->type = base_type(type, at->pos);
            list_push(&d->members, m);
        }
        d->name = strfmt("_kv_anon%d", untagged_count() + 1);
        d->spelling = spelling;
        list_push(&anon_records, d);
        list_push(&records, d);
        list_push(&program->decls, d);
        same = d;
    }
    return base_type(tag_type_name(same), at->pos);
}

static Type *pipe_type(Token *at) { return anon_struct(at, "reader: IO, writer: IO"); }
static Type *temp_type(Token *at) { return anon_struct(at, "io: IO, path: String"); }

/* the structs OS's members give (#95, #102), by the member's gives */
static const char *struct_spec(const char *gives) {
    static const struct { const char *gives, *spec; } specs[] = {
        {"stat", "dev: i64, ino: i64, mode: i32, nlink: i64, uid: i32, gid: i32, size: i64, atime: f64, mtime: f64, "
                 "ctime: f64, isdir: bool, isfile: bool, islink: bool"},
        {"uname", "sysname: String, nodename: String, release: String, version: String, machine: String"},
        {"splitext", "root: String, ext: String"},
        {"loadavg", "one: f64, five: f64, fifteen: f64"},
        {"terminalsize", "columns: i64, lines: i64"},
        {"diskusage", "total: i64, used: i64, free: i64"},
    };
    for (size_t i = 0; i < sizeof specs / sizeof specs[0]; i++)
        if (!strcmp(gives, specs[i].gives))
            return specs[i].spec;
    return NULL;
}

static Type *stat_type(Token *at) { return anon_struct(at, struct_spec("stat")); }

static Decl *anon_record_of(Type *t) {
    if (!t || t->kind != T_BASE || !t->name)
        return NULL;
    const char *n = !strncmp(t->name, "struct _kv_anon", 15) || !strncmp(t->name, "struct _kv_opt_", 15) ||
                            !strncmp(t->name, "struct _kv_res_", 15)
                        ? t->name + 7
                    : !strncmp(t->name, "union _kv_anon", 14)                                              ? t->name + 6
                                                                                                                : NULL;
    Decl *r = n ? record_named(n) : NULL;
    return r && r->spelling ? r : NULL;
}

/* ---------- an enum with values (#61): a tagged union ---------- */

/* Is there a `:` at depth 1 inside the {...} group at i? */
static bool brace_has_colon(int i) {
    int end = skip_nested(i);
    for (int k = i + 1, depth = 0; k < end; k++) {
        if (is_p(&toks[k], "(") || is_p(&toks[k], "[") || is_p(&toks[k], "{"))
            depth++;
        else if (is_p(&toks[k], ")") || is_p(&toks[k], "]") || is_p(&toks[k], "}"))
            depth--;
        else if (depth == 0 && is_p(&toks[k], ":"))
            return true;
    }
    return false;
}

/* the cases of enum T { none; some: i32 }: a name, with a value's type
   after `:` or none, separated by `,`, `;` or a line break */
static void parse_cases(Decl *d) {
    while (!is_p(peek(), "}")) {
        reject_inner_import();
        do {
            Var *v = xcalloc(1, sizeof *v);
            v->pos = peek()->pos;
            reject_kv_name(peek());
            v->name = expect_ident("a case name");
            if (case_named(d, v->name, NULL))
                error_at(v->pos, "case '%s' is written twice", v->name);
            if (accept_p(":"))
                v->type = parse_type_in(TYPE_DECL);
            if (v->type && v->type->kind == T_ARRAY && !v->type->size) /* its count written, as kc's (#361) */
                error_at(v->pos, "%s as a case takes its count: write [%s](N)", kelvin_type(v->type),
                         kelvin_type(v->type->elem));
            if (is_p(peek(), "="))
                error_at(peek()->pos, "a case of an enum with values is known by its name, not by a number");
            list_push(&d->members, v);
        } while (accept_p(","));
        end_statement();
    }
    if (d->members.len > 255)
        error_at(d->pos, "an enum with values has up to 255 cases: its tag is one byte");
    set_no_eq(d);
}

/* the value given to a case (#61): an expression, or, for a case of a
   struct or array type, its initializer list, as (T){...} */
static Expr *case_value(Type *t) {
    Decl *r;
    bool list = (is_p(peek(), "{") && t && ((t->kind == T_BASE && type_class(t, &r) == 's') || t->kind == T_ARRAY)) ||
                (is_p(peek(), "[") && t && t->kind == T_ARRAY); /* [a, b] of an array case (#361) */
    Expr *v;
    if (list) {
        v = new_expr(E_COMPOUND, peek()->pos);
        v->type = t;
        v->a = parse_initializer_for(t);
        count_items(t, v->a);
    } else {
        v = parse_assign();
        pick_overload(v, t);
        v = optional_of(string_of_literal(drop_cstr(v, t), t), t, v->pos); /* (#70, #72) */
    }
    return v;
}

/* ---------- Optional<T>, T? (#72): an enum with values, none and some ---------- */

/* A variant (#75): Result<T, U> is an enum with values with the cases
   ok: T and err: U, and Optional<T>, T?, is its special case, with the
   cases none and some: T. One record per spelling, made as a struct
   with no tag is (#59); kind is "res" or "opt". */
static void check_variant_part(Token *at, const char *what, Type *t) {
    if (t->kind == T_ARRAY)
        error_at(at->pos, "%s holds a value, and an array is none: hold an Array, $[%s]", what,
                 kelvin_type(t->elem));
    if (t->kind == T_FUNC)
        error_at(at->pos, "%s of a function type has no spelling yet", what);
}

/* Does a case's value of this type compare with == (#79)? Numbers,
   bools, pointers (a cstr by its address, as Kelvin compares it), a
   String or a Bytes by its bytes, and an enum with values whose
   cases all do; not an array, a struct or union, an Array, a Dictionary
   or a Set. The first case that does not is the record's no_eq. */
static bool eq_type(Type *t) {
    if (!t || t->kind == T_PTR || t->kind == T_FUNC)
        return true;
    if (t->kind == T_ARRAY && t->size && t->elem) { /* an enum case's array, element by element (#361) */
        Decl *r = NULL;
        char c = type_class(t->elem, &r);
        return c == 'i' || c == 'f' || t->elem->kind == T_PTR ||
               (t->elem->kind == T_BASE && !strcmp(t->elem->name, "bool"));
    }
    if (is_dict_owner(t) || is_array_owner(t)) /* a Dictionary (#235), an Array (#247) compares where its values do */
        return eq_type(t->elem);
    if (is_range(t)) /* a Range, by its kind and bounds (#376) */
        return true;
    if (t->kind == T_ARRAY || t->cname || is_io(t))
        return false;
    if (is_string(t) || is_bytes(t))
        return true;
    Decl *r = NULL;
    char c = type_class(t, &r);
    if (c == 's')
        return r && r->tagged && !r->no_eq;
    return c != 'c';
}

static void set_no_eq(Decl *d) {
    d->no_eq = NULL;
    for (int i = 0; i < d->members.len && !d->no_eq; i++)
        if (!eq_type(((Var *)d->members.data[i])->type))
            d->no_eq = ((Var *)d->members.data[i])->name;
}

static Type *variant_type(Token *at, const char *kind, Type *a, Type *b) {
    bool opt = !strcmp(kind, "opt");
    check_variant_part(at, opt ? "an Optional" : "a Result", a);
    if (b)
        check_variant_part(at, "a Result", b);
    bare_tags = true;
    char *spelling = opt ? strfmt("%s?", kelvin_type(unqualified(a)))
                         : strfmt("Result<%s, %s>", kelvin_type(unqualified(a)), kelvin_type(unqualified(b)));
    bare_tags = false;
    Decl *same = NULL;
    for (int i = 0; !same && i < anon_records.len; i++)
        if (!strcmp(((Decl *)anon_records.data[i])->spelling, spelling))
            same = anon_records.data[i];
    if (!same) {
        Decl *d = new_decl(D_STRUCT, at->pos, NULL);
        d->has_body = true;
        d->tagged = true;
        d->name = opt ? strfmt("_kv_opt_%s", mangled_type(a))
                      : strfmt("_kv_res_%s_%s", mangled_type(a), mangled_type(b));
        d->spelling = spelling;
        Var *first = xcalloc(1, sizeof *first), *second = xcalloc(1, sizeof *second);
        first->pos = second->pos = at->pos;
        if (opt) { /* none, some: T */
            first->name = "none";
            second->name = "some";
            second->type = unqualified(a);
        } else { /* ok: T, err: U */
            first->name = "ok";
            first->type = unqualified(a);
            second->name = "err";
            second->type = unqualified(b);
        }
        list_push(&d->members, first);
        list_push(&d->members, second);
        set_no_eq(d);
        list_push(&anon_records, d);
        list_push(&records, d);
        list_push(&program->decls, d);
        same = d;
    }
    return base_type(tag_type_name(same), at->pos);
}

static Type *optional_type(Token *at, Type *inner) { return variant_type(at, "opt", inner, NULL); }

/* the record of t, if t is an Optional or a Result */
static Decl *variant_record(Type *t) {
    Decl *r = tagged_record(t);
    return r && r->name && (!strncmp(r->name, "_kv_opt_", 8) || !strncmp(r->name, "_kv_res_", 8)) ? r : NULL;
}

static Decl *optional_record(Type *t) {
    Decl *r = variant_record(t);
    return r && !strncmp(r->name, "_kv_opt_", 8) ? r : NULL;
}

/* the case that holds the value: some of an Optional, ok of a Result */
static int value_case(Decl *r) { return !strncmp(r->name, "_kv_opt_", 8) ? 1 : 0; }

static Type *parse_result_type(Token *kw) {
    if (!accept_p("<"))
        error_at(peek()->pos, "a Result names its types: Result<T, U>, ok: T or err: U");
    Type *t = parse_type_in(TYPE_DECL);
    if (!accept_p(","))
        error_at(peek()->pos, "expected ',' between the types of Result<T, U>");
    Type *u = parse_type_in(TYPE_DECL);
    if (is_p(peek(), ">>"))
        toks[cur].text = ">";
    else if (!accept_p(">"))
        error_at(peek()->pos, "expected '>' after the types of Result<T, U>");
    return variant_type(kw, "res", t, u);
}

/* Optional<T>.some(v), Optional<T>.none, Result<T, U>.ok(v), Result<T, U>.err(e)
   (#75), and Optional<T>(v), Optional<T>(), Result<T, U>(v) for the value */
static Expr *variant_constructor(Token *t, Type *vt) {
    Decl *r = variant_record(vt);
    Var *c = NULL;
    int k = 0;
    bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
    brace_ends_condition = brace_in_for = false;
    if (accept_p(".")) {
        Token *cn = peek();
        char *name = expect_ident("a case name");
        c = case_named(r, name, &k);
        if (!c)
            error_at(cn->pos, "%s has no case '%s': the cases are %s", r->spelling, name, case_list(r));
    } else {
        if (!is_p(peek(), "("))
            error_at(peek()->pos, "%s is a type: make one with %s(v), %s.%s(v), or write it after ':'", r->spelling,
                     r->spelling, r->spelling, ((Var *)r->members.data[value_case(r)])->name);
        k = value_case(r);
        c = r->members.data[k];
    }
    Expr *e = new_expr(E_CALL, t->pos);
    e->a = new_expr(E_IDENT, t->pos);
    e->a->text = r->spelling;
    e->op = "case_make";
    e->text = c->name;
    e->target = r;
    e->type = vt;
    if (is_p(peek(), "(")) {
        advance();
        Expr *v = NULL;
        if (!is_p(peek(), ")"))
            v = case_value(c->type ? c->type : NULL);
        expect_p(")");
        if (!c->type && v)
            error_at(v->pos, "case '%s' of %s carries no value", c->name, r->spelling);
        if (c->type && !v) { /* Optional<T>() is none */
            if (!optional_record(vt))
                error_at(t->pos, "case '%s' of %s carries a value: write %s.%s(v)", c->name, r->spelling, r->spelling,
                         c->name);
            e->text = "none";
        } else if (v) {
            reject_record_mismatch(v, c->type, v->pos);
            check_case_value(v, c, vt, v->pos);
            move_argument(v, c->type, strfmt("case '%s'", c->name));
            list_push(&e->items, v);
        }
    } else if (c->type) {
        error_at(peek()->pos, "case '%s' of %s carries a value: write %s.%s(v)", c->name, r->spelling, r->spelling,
                 c->name);
    }
    brace_ends_condition = saved_brace;
    brace_in_for = saved_for;
    return e;
}

static Type *parse_optional_type(Token *kw) {
    if (!accept_p("<"))
        error_at(peek()->pos, "an Optional names its type: Optional<T>, or T?");
    Type *inner = parse_type_in(TYPE_DECL);
    if (is_p(peek(), ">>"))
        toks[cur].text = ">";
    else if (!accept_p(">"))
        error_at(peek()->pos, "expected '>' after the type of Optional<T>");
    return optional_type(kw, inner);
}

/* a value where a T? is expected (#72): none, the T? itself, or a T,
   which becomes some(T); an owner moves in, as a case's value does */
static Expr *optional_of(Expr *v, Type *target, Pos pos) {
    Decl *r = target ? variant_record(target) : NULL;
    if (!r)
        return v;
    Type *vt = value_type(v);
    if (vt && vt->kind == T_BASE && !strcmp(vt->name, tag_type_name(r)))
        return v; /* a T? or a Result already */
    if (v->kind == E_TERNARY && !(v->op && !strcmp(v->op, "coalesce"))) {
        /* c ? a : b where a T? or a Result is expected (#116): each arm is
           wrapped on its own, so that c ? v : none and c ? ok(v) : err(e)
           are what return and a declaration take */
        v->b = optional_of(v->b, target, v->b->pos);
        v->c = optional_of(v->c, target, v->c->pos);
        return v;
    }
    Expr *e = new_expr(E_CALL, pos);
    e->a = new_expr(E_IDENT, pos);
    e->a->text = r->spelling;
    e->op = "case_make";
    e->target = r;
    e->type = base_type(tag_type_name(r), pos);
    if (optional_record(target) && v->kind == E_IDENT && !strcmp(v->text, "none") && binding_index("none") < 0) {
        e->text = "none";
        return e;
    }
    if (optional_record(target) && v->kind == E_CALL && v->op && !strcmp(v->op, "word") && !strcmp(v->a->text, "some"))
        error_at(v->a->pos, "some(v) makes no Optional: give v itself where a T? goes, which becomes some(v); some(v) is "
                         "a pattern, as in 'if let some(v) = x' (#224)");
    if (optional_record(target) && v->kind == E_CALL && v->op && !strcmp(v->op, "word"))
        error_at(pos, "an Optional has no case '%s': its cases are none and some; a Result has ok and err",
                 v->a->text);
    if (!optional_record(target) && v->kind == E_CALL && v->op && !strcmp(v->op, "word") && !strcmp(v->a->text, "some"))
        error_at(v->a->pos, "a Result has no case 'some': write ok(v), or err(e) (#224)");
    if (!optional_record(target) && v->kind == E_IDENT && !strcmp(v->text, "none") && binding_index("none") < 0)
        error_at(pos, "a Result has no case 'none': write err(e), or ok(v)");
    if (!optional_record(target) && v->kind == E_CALL && v->op && !strcmp(v->op, "word")) {
        /* ok(v) and err(e) where a Result is expected (#75): words, as none is */
        int k;
        Var *c = case_named(r, v->a->text, &k);
        Expr *x = v->items.data[0];
        if (is_empty_braces(x) && c->type && c->type->kind != T_FUNC) /* ok({}), as ok({1, 2}) (#743) */
            error_at(x->pos, "a list is not a value here: write a compound literal, as in '(i32[3]){1, 2, 3}'; as a "
                             "function with no parameters and no result, this would do nothing");
        pick_overload(x, c->type);
        x = optional_of(string_of_literal(drop_cstr(x, c->type), c->type), c->type, pos);
        reject_record_mismatch(x, c->type, pos);
        check_case_value(x, c, target, x->pos);
        move_argument(x, c->type, strfmt("case '%s'", c->name));
        e->text = c->name;
        list_push(&e->items, x);
        return e;
    }
    Var *some = r->members.data[value_case(r)];
    pick_overload(v, some->type);
    v = string_of_literal(drop_cstr(v, some->type), some->type);
    v = optional_of(v, some->type, pos); /* a T?? takes a T too */
    reject_record_mismatch(v, some->type, pos);
    check_case_value(v, some, target, v->pos);
    move_argument(v, some->type, strfmt("'%s'", some->name));
    e->text = some->name;
    list_push(&e->items, v);
    return e;
}

static Var *case_named(Decl *r, const char *name, int *index) {
    for (int i = 0; i < r->members.len; i++) {
        Var *m = r->members.data[i];
        if (!strcmp(m->name, name)) {
            if (index)
                *index = i;
            return m;
        }
    }
    return NULL;
}

/* the record of t, if it is an enum with values */
static Decl *tagged_record(Type *t) {
    Decl *r = NULL;
    if (t && type_class(t, &r) == 's' && r && r->tagged)
        return r;
    return NULL;
}

static char *case_list(Decl *r) {
    Buf b = {0};
    buf_puts(&b, "");
    for (int i = 0; i < r->members.len; i++)
        buf_printf(&b, "%s%s", i ? ", " : "", ((Var *)r->members.data[i])->name);
    return b.buf;
}

/* the spelling of a record in a message: its name, or its members */
static char *record_spelling(Decl *r) {
    if (r->spelling)
        return r->spelling;
    if (r->kelvin_name) /* point.kind (#389) */
        return r->kelvin_name;
    return r->name;
}

/* {.n = 1.5} or {.none} of an enum with values (#61): one case, by its
   name; in C, {.tag = k, .u.n = 1.5} */
static Expr *parse_case_initializer(Type *t, Decl *r) {
    (void)t;
    Token *open = expect_p("{");
    Expr *e = new_expr(E_INIT, open->pos);
    bool saved_brace = brace_ends_condition, saved_for = brace_in_for;
    brace_ends_condition = brace_in_for = false;
    init_depth++;
    if (is_p(peek(), "}")) { /* {}: the first case, zeroed */
        init_depth--;
        brace_ends_condition = saved_brace;
        brace_in_for = saved_for;
        advance();
        return e;
    }
    Var *first = r->members.data[0];
    if (!accept_p("."))
        error_at(peek()->pos, "a case of %s is written by its name: {.%s%s}", record_spelling(r), first->name,
                 first->type ? " = ..." : "");
    Token *cn = peek();
    char *name = expect_ident("a case name");
    int k;
    Var *c = case_named(r, name, &k);
    if (!c)
        error_at(cn->pos, "%s has no case '%s': the cases are %s", record_spelling(r), name, case_list(r));
    Expr *tag = new_expr(E_FIELD, cn->pos);
    tag->text = "tag";
    Expr *kv = new_expr(E_LITERAL, cn->pos);
    kv->text = strfmt("%d", k);
    list_push(&e->designators, tag);
    list_push(&e->items, kv);
    if (c->type) {
        if (!accept_p("="))
            error_at(peek()->pos, "case '%s' carries a value: write {.%s = ...}", c->name, c->name);
        Expr *v = drop_cstr(parse_initializer_for(c->type), c->type);
        reject_owner_copy(v, c->type, v->pos);
        reject_record_mismatch(v, c->type, v->pos);
        check_case_value(v, c, t, v->pos);
        Expr *u = new_expr(E_FIELD, cn->pos);
        u->text = "u";
        Expr *d = new_expr(E_FIELD, cn->pos);
        d->a = u;
        d->text = c->name;
        list_push(&e->designators, d);
        list_push(&e->items, v);
    } else if (is_p(peek(), "=")) {
        error_at(peek()->pos, "case '%s' carries no value: write {.%s}", c->name, c->name);
    }
    if (accept_p(",") && !is_p(peek(), "}"))
        error_at(peek()->pos, "an enum with values holds one case at a time: write one");
    init_depth--;
    brace_ends_condition = saved_brace;
    brace_in_for = saved_for;
    expect_p("}");
    return e;
}

/* A top-level declaration and the anonymous functions in it (#32):
   declared before it, so that it may use them, and defined after it, so
   that they may use it and everything it declares */
static void add_top_decl(Program *prog, Decl *d) {
    for (int i = 0; i < lazy_records.len; i++) /* a lazy Sequence's structs (#323), before their functions */
        list_push(&prog->decls, lazy_records.data[i]);
    lazy_records.len = 0;
    if (anon_fns.len && (d->kind == D_STRUCT || d->kind == D_UNION) && d->name) {
        Decl *tag = xcalloc(1, sizeof *tag); /* struct s; for the prototypes */
        *tag = *d;
        tag->has_body = false;
        tag->members = (List){0};
        list_push(&prog->decls, tag);
    }
    for (int i = 0; i < anon_fns.len; i++) {
        Decl *proto = xcalloc(1, sizeof *proto);
        *proto = *(Decl *)anon_fns.data[i];
        proto->body = NULL;
        list_push(&prog->decls, proto);
        list_push(&proto_copies, proto); /* named with its original, later (#180) */
        list_push(&proto_copies, anon_fns.data[i]);
    }
    list_push(&prog->decls, d);
    for (int i = 0; i < anon_fns.len; i++)
        list_push(&prog->decls, anon_fns.data[i]);
    anon_fns.len = 0;
}

/* the C names of the types nested in the struct or union whose body opens
   at token i (#389), prefix theirs, into *names */
static void nested_names(int open, const char *prefix, List *names) {
    int end = skip_nested(open);
    for (int k = open + 1, depth = 0; k < end; k++) {
        if (is_p(&toks[k], "{") || is_p(&toks[k], "(") || is_p(&toks[k], "["))
            depth++;
        else if (is_p(&toks[k], "}") || is_p(&toks[k], ")") || is_p(&toks[k], "]"))
            depth--;
        else if (!depth && (is_kw(&toks[k], "struct") || is_kw(&toks[k], "union") || is_kw(&toks[k], "enum")) &&
                 toks[k + 1].kind == TK_IDENT && is_p(&toks[k + 2], "{")) {
            char *name = strfmt("%s__%s", prefix, toks[k + 1].text);
            list_push(names, name);
            if (!is_kw(&toks[k], "enum"))
                nested_names(k + 2, name, names);
        }
    }
}

static bool listed(List *names, const char *name) {
    for (int i = 0; i < names->len; i++)
        if (!strcmp(names->data[i], name))
            return true;
    return false;
}

/* let point.kind.isRound(), static let, var, extend point.kind { } (#389):
   the receiver, a path of nested types at the head of a top-level
   declaration, where no variable's path can stand, folded into one name,
   point__kind, the type's C name, as a type of the top level is named */
/* ---------- the prototypes kelvinc writes (#505) ---------- */

/* A function, a method, an operator or a function of a type may be called
   before it is written, as in Swift and kc (#505): where a declaration
   before its definition names it, kelvinc writes its header as its
   prototype there, after the types and the imports its header needs, as if
   the program had written it; a member of extend T { } goes into an extend
   T { } of prototypes. A prototype and its definition are one overload. */
typedef struct {
    int start, name, body; /* the first token, the name's, where its header ends */
    int item;              /* the top-level declaration it is in */
    const char *recv;      /* extend T's T, or NULL */
    int recv_kind;         /* T's token: a name, or the word of a built-in type, extend i64 (#543) */
    bool attr;             /* an attribute, let T.x:R { }, read as v.x (#544) */
} AheadFn;

/* whether t names the type of a method: a struct's, a union's or an
   enum's name, or a built-in type's word, let i64.m( and extend i64 (#543) */
static bool ahead_recv(Token *t) { return t->kind == TK_IDENT || is_base_word(t); }

static bool storage_kw(Token *t) { return is_kw(t, "static") || is_kw(t, "extern") || is_kw(t, "inline"); }

/* where the header of the function whose name is at name ends: its
   body's {, or, of a prototype or C's declaration, the token after it;
   -1 where it is no function */
static int ahead_body(int name, bool in_extend, bool *attr) {
    int i = name + 1;
    bool dotted = false;
    if (ahead_recv(&toks[name]) && is_p(&toks[i], ".") && toks[i + 1].kind == TK_IDENT) {
        i += 2; /* let T.m(, let i64.m( (#543) */
        dotted = true;
    }
    /* let T.x:R { } and, in extend T { }, let x:R { }: an attribute (#544) */
    *attr = is_p(&toks[i], ":") && (dotted || in_extend) && toks[i - 1].kind == TK_IDENT;
    if (!is_p(&toks[i], "(") && !*attr)
        return -1;
    int j = *attr ? i : skip_nested(i);
    if (is_p(&toks[j], ":")) {
        j++;
        if (is_p(&toks[j], "{"))
            j = skip_nested(j); /* a result written in braces, {x:f64, y:f64} */
        while (toks[j].kind != TK_EOF && !is_p(&toks[j], "{") && !is_p(&toks[j], ";") &&
               !line_break(&toks[j - 1], &toks[j])) {
            if (*attr && (is_p(&toks[j], "=") || is_p(&toks[j], ":=")))
                return -1; /* static let x:T = v, a value of the type, no attribute */
            j = is_p(&toks[j], "(") || is_p(&toks[j], "[") ? skip_nested(j)
                : ((is_kw(&toks[j], "enum") || is_kw(&toks[j], "struct") || is_kw(&toks[j], "union") ||
                    is_p(&toks[j], "$")) && /* ${K: V}, a Dictionary's type (#544) */
                   is_p(&toks[j + 1], "{"))
                    ? skip_nested(j + 1) /* enum{nothing, just: i64} */
                    : j + 1;
        }
    }
    if (*attr && !is_p(&toks[j], "{"))
        return -1; /* an attribute is computed by its body */
    return j;
}

/* whether the token at i reads or sets the attribute name: v.name */
static bool ahead_read(int i, const char *name) {
    return i > 0 && toks[i].kind == TK_IDENT && !strcmp(toks[i].text, name) && is_p(&toks[i - 1], ".");
}

/* whether the token at i names the function name where it is called or
   given as a value: f(, x.f(, g(f), = f; not a case of an enum, { f; } */
static bool ahead_use(int i, const char *name) {
    if (toks[i].kind != TK_IDENT || strcmp(toks[i].text, name) || i == 0)
        return false;
    Token *prev = &toks[i - 1], *next = &toks[i + 1];
    if (is_kw(prev, "let") || is_kw(prev, "var") ||
        (is_p(prev, ".") && i >= 3 && (is_kw(&toks[i - 3], "let") || is_kw(&toks[i - 3], "var"))))
        return false; /* an overload's own name, let f( and let T.f(, defines it */
    if (is_p(next, "("))
        return true;
    return (is_p(prev, "(") || is_p(prev, ",") || is_p(prev, "=") || is_p(prev, ":=") || is_kw(prev, "return")) &&
           !is_p(next, ":") && !is_p(next, "=");
}

static Token *written_toks; /* the tokens as written, before the prototypes, which a module's header copies (#507) */

/* whether each ( [ { of the n tokens is closed by its own ) ] }, and each of
   those closes one (#555) */
static bool brackets_balance(int n) {
    char *open = xmalloc((size_t)n + 1);
    int depth = 0;
    bool ok = true;
    for (int i = 0; i < n && ok; i++) {
        Token *t = &toks[i];
        if (is_p(t, "{") || is_p(t, "(") || is_p(t, "["))
            open[depth++] = t->text[0];
        else if (is_p(t, "}") || is_p(t, ")") || is_p(t, "]")) {
            char want = is_p(t, "}") ? '{' : is_p(t, ")") ? '(' : '[';
            ok = depth > 0 && open[--depth] == want;
        }
    }
    free(open);
    return ok && depth == 0;
}

static void forward_prototypes(void) {
    written_toks = NULL;
    int n = 0;
    while (toks[n].kind != TK_EOF)
        n++;
    /* A ) ] } that closes nothing, or a ( [ { left open, is an error the
       parser says where it meets it. Here it would put the count of what is
       open out by one from there on, a method of extend T { } would pass for
       a function of the top level, and its header, written as a prototype
       before the error, would be the first thing the parser refuses, of
       'Self' with no T: so no prototype is written, and the parser says
       what is wrong, where it is (#555). */
    if (!brackets_balance(n))
        return;
    List starts = {0}, types = {0}, imports = {0}, fns = {0};
    for (int i = 0, depth = 0; i < n; i++) {
        Token *t = &toks[i], *prev = i ? &toks[i - 1] : NULL;
        if (is_p(t, "{") || is_p(t, "(") || is_p(t, "["))
            depth++;
        else if (is_p(t, "}") || is_p(t, ")") || is_p(t, "]"))
            depth--;
        if (depth != 0 || is_p(t, "}"))
            continue;
        if (t->kind == TK_IMPORT || t->kind == TK_FILE_END || t->kind == TK_IMPORT_K)
            list_push(&imports, (void *)(intptr_t)(i + 1));
        bool new_line = !prev || line_break(prev, t) || is_p(prev, ";");
        bool head = is_kw(t, "let") || is_kw(t, "var") || is_kw(t, "struct") || is_kw(t, "union") || is_kw(t, "enum") ||
                    storage_kw(t) || is_kw(t, "static_assert") || is_kw(t, "_Static_assert") || is_kw(t, "alignas") ||
                    (t->kind == TK_IDENT && (!strcmp(t->text, "extend") || !strcmp(t->text, "typealias"))) ||
                    t->kind == TK_IMPORT || t->kind == TK_IMPORT_K || t->kind == TK_FILE_END || t->kind == TK_INLINE_C;
        if (!head || !new_line)
            continue;
        list_push(&starts, (void *)(intptr_t)i);
        if ((is_kw(t, "struct") || is_kw(t, "union") || is_kw(t, "enum")) && t[1].kind == TK_IDENT) {
            int k = i + 2;
            while (toks[k].kind != TK_EOF && !is_p(&toks[k], "{") && !line_break(&toks[k - 1], &toks[k]))
                k++;
            list_push(&types, t[1].text);
            list_push(&types, (void *)(intptr_t)(is_p(&toks[k], "{") ? skip_nested(k) : k));
        }
        if (t->kind == TK_IDENT && !strcmp(t->text, "typealias") && t[1].kind == TK_IDENT) {
            int k = i + 2;
            while (toks[k].kind != TK_EOF && !line_break(&toks[k - 1], &toks[k]))
                k++;
            list_push(&types, t[1].text);
            list_push(&types, (void *)(intptr_t)k);
        }
        int k = i;
        while (storage_kw(&toks[k]))
            k++;
        if ((is_kw(&toks[k], "let") || is_kw(&toks[k], "var")) &&
            (toks[k + 1].kind == TK_IDENT || overloadable_op(&toks[k + 1]) ||
             (is_base_word(&toks[k + 1]) && is_p(&toks[k + 2], ".") && toks[k + 3].kind == TK_IDENT)) &&
            !(toks[k + 1].kind == TK_IDENT && !strcmp(toks[k + 1].text, "main"))) {
            bool attr = false;
            int body = ahead_body(k + 1, false, &attr);
            if (body >= 0 && !(t->imported && !is_p(&toks[body], "{"))) { /* not a module header's prototype */
                AheadFn *f = xcalloc(1, sizeof *f);
                *f = (AheadFn){i, k + 1, body, i, NULL, TK_IDENT, attr};
                list_push(&fns, f);
            }
        }
        if (t->kind == TK_IDENT && !strcmp(t->text, "extend") && ahead_recv(&t[1]) && is_p(&t[2], "{")) {
            int end = skip_nested(i + 2);
            for (int j = i + 3, d = 0; j < end - 1; j++) { /* its members */
                if (d == 0 && (j == i + 3 || line_break(&toks[j - 1], &toks[j]) || is_p(&toks[j - 1], ";"))) {
                    int m = j;
                    while (storage_kw(&toks[m]))
                        m++;
                    bool member_attr = (m == j || (m == j + 1 && is_kw(&toks[j], "static") && is_kw(&toks[m], "let"))) &&
                                       toks[m + 1].kind == TK_IDENT &&
                                       is_p(&toks[m + 2], ":"); /* let x:R { }, var x:R { get set } (#544); static
                                                                   let x:R { }, computed (#595) */
                    if ((is_kw(&toks[m], "let") || is_kw(&toks[m], "var")) &&
                        (toks[m + 1].kind == TK_IDENT || overloadable_op(&toks[m + 1])) &&
                        (is_p(&toks[m + 2], "(") || member_attr)) {
                        bool attr = false;
                        int body = ahead_body(m + 1, true, &attr);
                        if (body >= 0 && !(toks[j].imported && !is_p(&toks[body], "{"))) {
                            AheadFn *f = xcalloc(1, sizeof *f);
                            *f = (AheadFn){j, m + 1, body, i, t[1].text, t[1].kind, attr};
                            list_push(&fns, f);
                        }
                    }
                }
                if (is_p(&toks[j], "{") || is_p(&toks[j], "(") || is_p(&toks[j], "["))
                    d++;
                else if (is_p(&toks[j], "}") || is_p(&toks[j], ")") || is_p(&toks[j], "]"))
                    d--;
            }
        }
    }
    /* where each one's prototype goes, if a declaration before it names it */
    List at = {0}; /* per prototype: its place, then its AheadFn */
    for (int f = 0; f < fns.len; f++) {
        AheadFn *a = fns.data[f];
        int base = 0;
        for (int k = 0; k < imports.len; k++)
            if ((int)(intptr_t)imports.data[k] <= a->item)
                base = base > (int)(intptr_t)imports.data[k] ? base : (int)(intptr_t)imports.data[k];
        bool known = true;
        for (int i = a->start; i < a->body && known; i++) /* the types its header names, and its extend's */
            for (int k = 0; k < types.len; k += 2) {
                bool named = (toks[i].kind == TK_IDENT && !strcmp(toks[i].text, types.data[k])) ||
                             (i == a->start && a->recv && !strcmp(a->recv, types.data[k]));
                if (!named)
                    continue;
                int end = (int)(intptr_t)types.data[k + 1];
                if (end > a->item)
                    known = false; /* written after it: no prototype goes before it */
                else if (end > base)
                    base = end;
            }
        int place = -1;
        for (int k = 0; k < starts.len && place < 0; k++)
            if ((int)(intptr_t)starts.data[k] >= base)
                place = (int)(intptr_t)starts.data[k];
        if (!known || place < 0 || place >= a->start || (!a->recv && place >= a->item))
            continue;
        bool used = overloadable_op(&toks[a->name]);
        const char *name = ahead_recv(&toks[a->name]) && is_p(&toks[a->name + 1], ".") ? toks[a->name + 2].text
                                                                                         : toks[a->name].text;
        for (int i = place; i < a->start && !used; i++)
            used = a->attr ? ahead_read(i, name) : ahead_use(i, name);
        if (!used)
            continue;
        list_push(&at, (void *)(intptr_t)place);
        list_push(&at, a);
    }
    if (!at.len)
        return;
    List out = {0};
    for (int i = 0; i <= n; i++) {
        for (int k = 0; k < at.len; k += 2) { /* each prototype of this place, those of one extend together */
            AheadFn *a = at.data[k + 1];
            if ((int)(intptr_t)at.data[k] != i || !a)
                continue;
            Token *first = &toks[a->start];
            if (a->recv) {
                Token *ext = xmalloc(sizeof *ext * 3);
                ext[0] = (Token){TK_IDENT, first->pos, "extend", first->pos.line, false, first->imported, false, false, false, false};
                ext[1] = (Token){a->recv_kind, first->pos, (char *)a->recv, first->pos.line, false, first->imported, false, false, false, false};
                ext[2] = (Token){TK_PUNCT, first->pos, "{", first->pos.line, false, first->imported, false, false, false, false};
                for (int e = 0; e < 3; e++)
                    list_push(&out, &ext[e]);
            }
            for (int m = k; m < at.len; m += 2) {
                AheadFn *b = at.data[m + 1];
                if (!b || (int)(intptr_t)at.data[m] != i || (b->recv == NULL) != (a->recv == NULL) ||
                    (a->recv && strcmp(a->recv, b->recv)) || (!a->recv && m != k))
                    continue;
                for (int h = b->start; h < b->body; h++) {
                    Token *c = xmalloc(sizeof *c);
                    *c = toks[h]; /* imported where its file is, which names it in C (#146) */
                    c->ahead = true;
                    list_push(&out, c);
                }
                Token *semi = xmalloc(sizeof *semi);
                *semi = (Token){TK_PUNCT, toks[b->body - 1].pos, ";", toks[b->body - 1].pos.line, false,
                                toks[b->body - 1].imported, false, false, false, false};
                list_push(&out, semi);
                at.data[m + 1] = NULL;
            }
            if (a->recv) {
                Token *close = xmalloc(sizeof *close);
                *close = (Token){TK_PUNCT, first->pos, "}", first->pos.line, false, first->imported, false, false, false, false};
                list_push(&out, close);
            }
        }
        list_push(&out, &toks[i]);
    }
    Token *all = xmalloc(sizeof(Token) * (size_t)out.len);
    for (int i = 0; i < out.len; i++)
        all[i] = *(Token *)out.data[i];
    written_toks = toks;
    toks = all;
}

/* ---------- a type or a global used before it is written (#626) ---------- */

/* A struct, a union, an enum, a typealias or a global may be used before
   it is written, as a function may (#505) and as in Swift: before the
   parser reads them, each that a declaration before it names is moved up
   to just before that one, after the ones it names itself, and never past
   an #import or a file before it. Two records that point at each other
   are each declared ahead, `struct b;`. Each moved one ends in `;`, as
   its tokens keep their places in the source, which the parser reads a
   line's end by. Nothing moves where nothing is used before it */
typedef struct {
    int start, end; /* its tokens */
    bool movable;   /* a struct's, a union's, an enum's, a typealias's or a global's */
    const char *kw; /* "struct" or "union" of a record, which may be declared ahead */
    int seg;        /* how many imports and files are before it */
    List names;     /* the names it declares */
    int state;      /* 0 not placed, 1 being placed, 2 placed */
    bool declared;  /* `struct NAME;` of it put ahead */
} HoistItem;

static HoistItem *hoist_items;
static int hoist_count;
static List hoist_out;
static int hoist_depth; /* how many are being placed around the one placed */
/* the names the movable ones declare, hashed: each slot an item's index + 1 */
static const char **hoist_keys;
static int *hoist_vals, hoist_cap;

static unsigned hoist_hash(const char *s) {
    unsigned h = 5381;
    while (*s)
        h = h * 33 + (unsigned char)*s++;
    return h;
}

static void hoist_put(const char *name, int item) {
    unsigned i = hoist_hash(name) & (unsigned)(hoist_cap - 1);
    while (hoist_keys[i] && strcmp(hoist_keys[i], name))
        i = (i + 1) & (unsigned)(hoist_cap - 1);
    if (!hoist_keys[i]) { /* the first one that declares it */
        hoist_keys[i] = name;
        hoist_vals[i] = item + 1;
    }
}

static int hoist_get(const char *name) {
    unsigned i = hoist_hash(name) & (unsigned)(hoist_cap - 1);
    while (hoist_keys[i]) {
        if (!strcmp(hoist_keys[i], name))
            return hoist_vals[i] - 1;
        i = (i + 1) & (unsigned)(hoist_cap - 1);
    }
    return -1;
}

/* the movable one that item k names and that is written after it, in
   its part of the program, for each name it reads: f is called with it */
static void hoist_place(int k);

static bool hoist_body_end; /* the last item placed is no movable one, and ends in } */

static void hoist_token(Token *t) { list_push(&hoist_out, t); }

static void hoist_semi(Token *last) {
    if (is_p(last, ";"))
        return;
    Token *semi = xmalloc(sizeof *semi);
    *semi = (Token){TK_PUNCT, last->pos, ";", last->pos.line, false, last->imported, false, false, false, false};
    semi->end_line = last->end_line;
    hoist_token(semi);
}

/* a `;` before first where the parser would not see a line end before it */
static void hoist_apart(Token *first) {
    Token *last = hoist_out.len ? hoist_out.data[hoist_out.len - 1] : NULL;
    if (last && hoist_body_end)
        return; /* a function moved down ends at its body's }, and takes no ; (#807) */
    if (last && !line_break(last, first))
        hoist_semi(last);
}

/* whether word stands as a word in text, C's */
static bool hoist_word_in(const char *text, const char *word) {
    size_t n = strlen(word);
    for (const char *p = strstr(text, word); p; p = strstr(p + 1, word)) {
        bool before = p == text || !(isalnum((unsigned char)p[-1]) || p[-1] == '_');
        bool after = !(isalnum((unsigned char)p[n]) || p[n] == '_');
        if (before && after)
            return true;
    }
    return false;
}

/* whether item m, or one written after item j that it names, names a
   type that the #inline C of item j writes: a name where a type goes,
   after a `:`, a `[` or a `<`, that no item of the program declares and
   that stands in its C */
static bool hoist_needs_c(int m, int j, int depth) {
    HoistItem *mt = &hoist_items[m];
    const char *c = toks[hoist_items[j].start].text;
    for (int i = mt->start + 1; i < mt->end; i++) {
        if (toks[i].kind != TK_IDENT)
            continue;
        int x = hoist_get(toks[i].text);
        if (x < 0) {
            Token *p = &toks[i - 1];
            if (c && (is_p(p, ":") || is_p(p, "[") || is_p(p, "<")) && hoist_word_in(c, toks[i].text))
                return true;
        } else if (x != m && x > j && depth < 8 && hoist_needs_c(x, j, depth + 1)) {
            return true;
        }
    }
    return false;
}

static void hoist_place(int k) {
    HoistItem *it = &hoist_items[k];
    if (it->state)
        return;
    it->state = 1;
    int after = -1; /* the last item this one is written after, where it is */
    for (int i = it->start; i < it->end; i++) {
        if (toks[i].kind != TK_IDENT)
            continue;
        int m = hoist_get(toks[i].text);
        if (m < 0 || m == k)
            continue;
        HoistItem *mt = &hoist_items[m];
        if (mt->state == 1 && mt->kw && !mt->declared) { /* each points at the other: declare it ahead */
            Token *first = &toks[mt->start];
            Token *ahead = xmalloc(sizeof *ahead * 2);
            ahead[0] = (Token){TK_KEYWORD, first->pos, (char *)mt->kw, first->pos.line, false, first->imported, false, false, false, false};
            ahead[1] = (Token){TK_IDENT, first->pos, mt->names.data[0], first->pos.line, false, first->imported, false, false, false, false};
            hoist_apart(&ahead[0]);
            hoist_token(&ahead[0]);
            hoist_token(&ahead[1]);
            hoist_semi(&ahead[1]);
            mt->declared = true;
            continue;
        }
        if (mt->state || mt->seg > it->seg)
            continue; /* placed, as all written before the first being placed are, or past an import before it; one
                         written before this one and after that first, which this one is moved up past, is placed
                         before it too (#734) */
        /* a function that takes a struct written after an #inline C, which
           holds one of its C's types (#727, #807): the struct cannot move up
           past the C, so the function goes down, after the struct, where a
           prototype stands for it (#505) */
        bool held = false;
        for (int j = k + 1; !it->movable && j < m && !held; j++)
            held = toks[hoist_items[j].start].kind == TK_INLINE_C && !hoist_items[j].state &&
                   hoist_items[j].seg == it->seg && hoist_needs_c(m, j, 0);
        if (held) {
            if (m > after)
                after = m;
            continue;
        }
        hoist_depth++;
        hoist_place(m);
        hoist_depth--;
    }
    for (int j = k + 1; j <= after; j++)
        hoist_place(j);
    hoist_apart(&toks[it->start]);
    for (int i = it->start; i < it->end; i++)
        hoist_token(&toks[i]);
    if (hoist_depth) /* moved up: what follows it may be of an earlier line, a prototype (#505) too */
        hoist_semi(&toks[it->end - 1]);
    hoist_body_end = !it->movable && !hoist_depth && is_p(&toks[it->end - 1], "}");
    it->state = 2;
}

static void hoist_declarations(void) {
    int n = 0;
    while (toks[n].kind != TK_EOF)
        n++;
    if (!brackets_balance(n))
        return; /* the parser says what is open, where (#555) */
    List starts = {0};
    for (int i = 0, depth = 0; i < n; i++) {
        Token *t = &toks[i], *prev = i ? &toks[i - 1] : NULL;
        if (is_p(t, "{") || is_p(t, "(") || is_p(t, "["))
            depth++;
        else if (is_p(t, "}") || is_p(t, ")") || is_p(t, "]"))
            depth--;
        if (depth != 0 || is_p(t, "}"))
            continue;
        bool new_line = !prev || line_break(prev, t) || is_p(prev, ";");
        bool head = is_kw(t, "let") || is_kw(t, "var") || is_kw(t, "struct") || is_kw(t, "union") || is_kw(t, "enum") ||
                    storage_kw(t) || is_kw(t, "static_assert") || is_kw(t, "_Static_assert") || is_kw(t, "alignas") ||
                    is_kw(t, "inline") ||
                    (t->kind == TK_IDENT && (!strcmp(t->text, "extend") || !strcmp(t->text, "typealias"))) ||
                    t->kind == TK_IMPORT || t->kind == TK_IMPORT_K || t->kind == TK_FILE_END || t->kind == TK_INLINE_C;
        if (head && new_line)
            list_push(&starts, (void *)(intptr_t)i);
    }
    if (starts.len < 2)
        return;
    hoist_count = starts.len;
    hoist_items = xcalloc((size_t)hoist_count, sizeof *hoist_items);
    hoist_cap = 64;
    while (hoist_cap < 4 * hoist_count)
        hoist_cap *= 2;
    hoist_keys = xcalloc((size_t)hoist_cap, sizeof *hoist_keys);
    hoist_vals = xcalloc((size_t)hoist_cap, sizeof *hoist_vals);
    int seg = 0;
    for (int k = 0; k < hoist_count; k++) {
        HoistItem *it = &hoist_items[k];
        it->start = (int)(intptr_t)starts.data[k];
        it->end = k + 1 < hoist_count ? (int)(intptr_t)starts.data[k + 1] : n;
        Token *t = &toks[it->start];
        if (t->kind == TK_IMPORT || t->kind == TK_IMPORT_K || t->kind == TK_FILE_END)
            seg++;
        it->seg = seg;
        int h = it->start;
        while (storage_kw(&toks[h]))
            h++;
        Token *w = &toks[h], *name = &toks[h + 1];
        if ((is_kw(w, "struct") || is_kw(w, "union") || is_kw(w, "enum")) && name->kind == TK_IDENT) {
            it->movable = true;
            it->kw = is_kw(w, "enum") ? NULL : w->text;
            list_push(&it->names, name->text);
            if (is_kw(w, "enum") && is_p(&toks[h + 2], "{")) { /* its words, which the program reads bare */
                int end = skip_nested(h + 2);
                for (int i = h + 3, d = 0; i < end - 1; i++) {
                    if (is_p(&toks[i], "{") || is_p(&toks[i], "(") || is_p(&toks[i], "["))
                        d++;
                    else if (is_p(&toks[i], "}") || is_p(&toks[i], ")") || is_p(&toks[i], "]"))
                        d--;
                    else if (d == 0 && toks[i].kind == TK_IDENT &&
                             (i == h + 3 || is_p(&toks[i - 1], ",") || is_p(&toks[i - 1], ";") ||
                              line_break(&toks[i - 1], &toks[i])))
                        list_push(&it->names, toks[i].text);
                }
            }
        } else if (w->kind == TK_IDENT && !strcmp(w->text, "typealias") && name->kind == TK_IDENT) {
            it->movable = true;
            list_push(&it->names, name->text);
        } else if ((is_kw(w, "let") || is_kw(w, "var")) && name->kind == TK_IDENT && strcmp(name->text, "main") &&
                   (is_p(&toks[h + 2], ":") || is_p(&toks[h + 2], "=") || is_p(&toks[h + 2], ":="))) {
            it->movable = true; /* a global */
            list_push(&it->names, name->text);
        }
        for (int j = 0; it->movable && j < it->names.len; j++)
            hoist_put(it->names.data[j], k);
    }
    bool needed = false; /* is any named before it is written? */
    for (int k = 0; k < hoist_count && !needed; k++)
        for (int i = hoist_items[k].start; i < hoist_items[k].end && !needed; i++) {
            int m = toks[i].kind == TK_IDENT ? hoist_get(toks[i].text) : -1;
            needed = m > k && hoist_items[m].seg <= hoist_items[k].seg;
        }
    if (!needed)
        return;
    hoist_out = (List){0};
    for (int i = 0; i < hoist_items[0].start; i++)
        hoist_token(&toks[i]);
    for (int k = 0; k < hoist_count; k++)
        hoist_place(k);
    hoist_token(&toks[n]); /* the EOF */
    Token *all = xmalloc(sizeof(Token) * (size_t)hoist_out.len);
    for (int i = 0; i < hoist_out.len; i++)
        all[i] = *(Token *)hoist_out.data[i];
    toks = all;
}

static void fold_nested_heads(void) {
    List names = {0};
    for (int i = 0, depth = 0; toks[i].kind != TK_EOF; i++) {
        if (is_p(&toks[i], "{"))
            depth++;
        else if (is_p(&toks[i], "}"))
            depth--;
        if (!depth && (is_kw(&toks[i], "struct") || is_kw(&toks[i], "union")) && toks[i + 1].kind == TK_IDENT &&
            is_p(&toks[i + 2], "{"))
            nested_names(i + 2, toks[i + 1].text, &names);
    }
    if (!names.len)
        return;
    for (int i = 0, depth = 0; toks[i].kind != TK_EOF; i++) {
        if (is_p(&toks[i], "{"))
            depth++;
        else if (is_p(&toks[i], "}"))
            depth--;
        if (depth || !(is_kw(&toks[i], "let") || is_kw(&toks[i], "var") ||
                       (toks[i].kind == TK_IDENT && !strcmp(toks[i].text, "extend"))))
            continue;
        Token *t = &toks[i + 1];
        while (t->kind == TK_IDENT && is_p(&t[1], ".") && t[2].kind == TK_IDENT) {
            char *name = strfmt("%s__%s", t->text, t[2].text);
            if (!listed(&names, name))
                break;
            t->text = name;
            for (int k = 1;; k++) { /* the tokens after it two back, the EOF too */
                t[k] = t[k + 2];
                if (t[k].kind == TK_EOF)
                    break;
            }
        }
    }
}

/* ---------- every path of a function with a result returns (#625) ---------- */

/* the program's functions of no result that never return: each path of
   their bodies ends in a call of one that does not, or a loop with no
   way out. Found once every body is read, as a function may be called
   before it is written (#505) */
static List noreturn_fns;

static bool list_has(List *l, void *x) {
    for (int i = 0; i < l->len; i++)
        if (l->data[i] == x)
            return true;
    return false;
}

/* whether s returns anywhere in it */
static bool has_return(Stmt *s) {
    if (!s)
        return false;
    if (s->kind == S_RETURN)
        return true;
    for (int i = 0; s->kind == S_BLOCK && i < s->stmts.len; i++)
        if (has_return(s->stmts.data[i]))
            return true;
    return has_return(s->body) || has_return(s->els);
}

/* C's functions that never return, by name */
static bool c_noreturn(const char *n) {
    static const char *names[] = {"exit", "_Exit", "abort", "quick_exit", "thrd_exit", "pthread_exit",
                                  "longjmp", "siglongjmp", "_longjmp", "err", "errx", "verr", "verrx",
                                  "__builtin_unreachable", "__builtin_trap", NULL};
    for (int i = 0; names[i]; i++)
        if (!strcmp(n, names[i]))
            return true;
    return false;
}

/* whether e, a statement's expression, is a call that never returns */
static bool call_never_returns(Expr *e) {
    while (e && e->kind == E_CAST && e->a && !e->type) /* (f(x)) */
        e = e->a;
    if (!e || e->kind != E_CALL || !e->a || e->a->kind != E_IDENT)
        return false;
    if (e->target)
        return list_has(&noreturn_fns, e->target);
    return c_noreturn(e->a->text);
}

/* whether a break in s leaves what holds it: one not inside a loop or a
   switch of its own */
static bool breaks_out(Stmt *s) {
    if (!s)
        return false;
    switch (s->kind) {
    case S_BREAK:
        return true;
    case S_WHILE:
    case S_DO:
    case S_FOR:
    case S_FOR_IN:
    case S_FOR_EACH:
    case S_SWITCH:
        return false;
    case S_BLOCK:
        for (int i = 0; i < s->stmts.len; i++)
            if (breaks_out(s->stmts.data[i]))
                return true;
        return false;
    case S_IF:
        return breaks_out(s->body) || breaks_out(s->els);
    default:
        return false;
    }
}

/* whether a condition is true as written: while true, for ;; */
static bool always_true(Expr *e) {
    return !e || (e->kind == E_LITERAL && e->text && !strcmp(e->text, "true"));
}

static bool path_ends(Stmt *s);

/* the statements of a block from k on: whether they end, the last of
   them or one before it going on nowhere */
static bool stmts_end(List *l, int k) {
    for (int i = k; i < l->len; i++)
        if (path_ends(l->data[i]))
            return true;
    return false;
}

/* whether control never goes on past s: a return, a call that never
   returns, an if whose two branches end, a switch whose every case ends
   and none breaks out, a loop that never stops */
static bool path_ends(Stmt *s) {
    if (!s)
        return false;
    switch (s->kind) {
    case S_RETURN:
        return true;
    case S_EXPR:
        return call_never_returns(s->expr);
    case S_BLOCK:
        return stmts_end(&s->stmts, 0);
    case S_IF:
        return s->els && path_ends(s->body) && path_ends(s->els);
    case S_WHILE:
    case S_FOR:
        return always_true(s->expr) && !breaks_out(s->body);
    case S_DO:
        return (always_true(s->expr) && !breaks_out(s->body)) || path_ends(s->body);
    case S_SWITCH: {
        /* every switch handles every value (#63); its cases, each from its
           label to the next, end, or fall through into one that does */
        List *l = &s->body->stmts;
        bool next_ends = false, any = false;
        int end = l->len;
        for (int i = l->len - 1; i >= 0; i--) {
            Stmt *x = l->data[i];
            if (x->kind != S_CASE && x->kind != S_DEFAULT)
                continue;
            bool ends = false;
            for (int k = i + 1; k < end && !ends; k++) {
                Stmt *y = l->data[k];
                if (breaks_out(y))
                    return false;
                ends = path_ends(y) || (y->kind == S_FALLTHROUGH && next_ends);
            }
            if (!ends)
                return false;
            next_ends = true;
            any = true;
            end = i;
        }
        return any;
    }
    default:
        return false;
    }
}

/* whether s holds what kelvinc cannot follow: a goto, a label, C's own */
static bool unfollowed(Stmt *s) {
    if (!s)
        return false;
    if (s->kind == S_GOTO || s->kind == S_LABEL || s->kind == S_INLINE_C)
        return true;
    for (int i = 0; s->kind == S_BLOCK && i < s->stmts.len; i++)
        if (unfollowed(s->stmts.data[i]))
            return true;
    return unfollowed(s->body) || unfollowed(s->els) || (s->kind == S_FOR && unfollowed(s->init));
}

static const char *fn_shown(Decl *d) {
    if (d->anon)
        return "this anonymous function";
    if (d->recv_name && !strchr(d->name, '.'))
        return strfmt("'%s.%s'", d->recv_name, d->name);
    return strfmt("'%s'", d->name);
}

static void reject_missing_return(Decl *d) {
    if (d->kind != D_FN || !d->body || d->imported || d->task || d->lazy || d->iter_builtin || d->setter ||
        unfollowed(d->body))
        return;
    if ((!d->anon && !strncmp(d->name, "_kv_", 4)) || (d->recv_name && !strncmp(d->recv_name, "_kv_", 4)))
        return; /* kelvinc's own, a lazy Sequence's */
    if (!d->ret || (d->ret->kind == T_BASE && !strcmp(d->ret->name, "void")))
        return;
    if (!d->recv && !d->anon && !d->op && !strcmp(d->name, "main")) /* C's main returns 0 at its end */
        return;
    if (!path_ends(d->body))
        error_at(d->pos, "%s can reach the end of its body with no value: every path of a function with a result "
                         "returns one",
                 fn_shown(d));
}

/* a break outside a loop or a switch, and a continue outside a loop
   (#649): kelvinc's errors, where they were C's. A function's own body
   is walked, an anonymous function's apart, which a loop around it does
   not hold */
static void reject_stray_jumps(Stmt *s, int loops, int switches) {
    if (!s)
        return;
    switch (s->kind) {
    case S_BREAK:
        if (!loops && !switches)
            error_at(s->pos, "'break' leaves a loop or a switch, and this is in neither");
        return;
    case S_CONTINUE:
        if (!loops)
            error_at(s->pos, "'continue' goes on to the next turn of a loop, and this is in none");
        return;
    case S_WHILE:
    case S_DO:
    case S_FOR:
    case S_FOR_IN:
    case S_FOR_EACH:
        reject_stray_jumps(s->init, loops, switches);
        reject_stray_jumps(s->body, loops + 1, switches);
        return;
    case S_SWITCH:
        reject_stray_jumps(s->body, loops, switches + 1);
        return;
    default:
        for (int i = 0; s->kind == S_BLOCK && i < s->stmts.len; i++)
            reject_stray_jumps(s->stmts.data[i], loops, switches);
        reject_stray_jumps(s->body, loops, switches);
        reject_stray_jumps(s->els, loops, switches);
    }
}

static void reject_stray_jumps_all(void) {
    for (int i = 0; i < functions.len; i++) {
        Decl *d = functions.data[i];
        if (d->kind == D_FN && d->body && !d->imported)
            reject_stray_jumps(d->body, 0, 0);
    }
    for (int i = 0; i < anon_written.len; i++) {
        Decl *d = anon_written.data[i];
        if (!list_has(&functions, d) && d->body)
            reject_stray_jumps(d->body, 0, 0);
    }
}

static void reject_missing_returns(void) {
    noreturn_fns = (List){0};
    for (bool more = true; more;) { /* those that call one another, to the last */
        more = false;
        for (int i = 0; i < functions.len; i++) {
            Decl *d = functions.data[i];
            bool none = !d->ret || (d->ret->kind == T_BASE && !strcmp(d->ret->name, "void"));
            if (d->kind == D_FN && d->body && none && !d->anon && !list_has(&noreturn_fns, d) &&
                !unfollowed(d->body) && path_ends(d->body) && !has_return(d->body)) {
                list_push(&noreturn_fns, d);
                d->noreturn = true;
                more = true;
            }
        }
    }
    for (int i = 0; i < functions.len; i++)
        reject_missing_return(functions.data[i]);
    for (int i = 0; i < anon_written.len; i++)
        if (!list_has(&functions, anon_written.data[i]))
            reject_missing_return(anon_written.data[i]);
}

/* where a name was defined first, for #646's errors: its line, and its
   file where that is another */
static char *defined_at(Pos first, Pos later) {
    if (first.file && later.file && strcmp(first.file, later.file)) {
        const char *base = strrchr(first.file, '/');
        return strfmt(" (%s:%d)", base ? base + 1 : first.file, first.line);
    }
    return strfmt(" (line %d)", first.line);
}

/* whether a comes before b in what the program wrote: by position in a
   file, and by the order kelvinc read them across files (#646) */
static bool written_before(Pos a, int ia, Pos b, int ib) {
    if (a.file && b.file && !strcmp(a.file, b.file))
        return a.line < b.line || (a.line == b.line && a.col < b.col);
    return ia < ib;
}

/* a word of the program at the top level, for #646 */
typedef struct {
    const char *name, *what;
    Pos pos;
    int index;
    bool prelude, function, type;
} TopWord;

static void top_word(List *words, const char *name, const char *what, Pos pos, int index, bool prelude,
                     bool function, bool type) {
    if (!name || !strncmp(name, "_kv_", 4))
        return; /* a block's own, renamed in C, or one kelvinc makes */
    TopWord *w = xcalloc(1, sizeof *w);
    *w = (TopWord){name, what, pos, index, prelude, function, type};
    list_push(words, w);
}

/* two definitions of one name at the top level (#646): two functions, two
   methods or two functions of a type of the same parameters, both with a
   body; two types; a global, an enumerator, a type and a function of one
   name, whatever their kinds; and a member twice in a struct, a union or
   an enum. A prototype and its definition are one function, and overloads
   differ in their parameter types. C said each in its words. */
static void reject_duplicates(Program *prog) {
    for (int i = 0; i < functions.len; i++) {
        Decl *d = functions.data[i];
        if (!d->body || d->anon || d->task || d->nested_in)
            continue;
        for (int j = 0; j < i; j++) {
            Decl *e = functions.data[j];
            if (!e->body || e->anon || e->task || e->nested_in || e == d || e->prelude != d->prelude)
                continue;
            if ((!e->recv) != (!d->recv) || (e->recv && strcmp(e->recv_name, d->recv_name)))
                continue;
            if ((e->op ? !d->op || strcmp(e->op, d->op) : d->op || strcmp(e->name, d->name)))
                continue;
            if (e->setter != d->setter || e->attribute != d->attribute || e->subscript != d->subscript ||
                e->static_attr != d->static_attr || e->type_fn != d->type_fn || strcmp(signature(e), signature(d)))
                continue;
            Decl *first = e, *later = d;
            if (!written_before(e->pos, j, d->pos, i)) {
                first = d;
                later = e;
            }
            const char *what = later->op ? strfmt("operator %s", later->op)
                               : later->recv && !later->type_fn ? strfmt("%s.%s", later->recv_name, later->name)
                                                                : later->name;
            error_at(later->pos, "'%s' is defined already%s, with these parameter types: a function is defined once, "
                                 "and its overloads differ in their parameter types",
                     what, defined_at(first->pos, later->pos));
        }
    }
    List words = {0};
    for (int i = 0; i < prog->decls.len; i++) {
        Decl *d = prog->decls.data[i];
        bool prelude = prelude_file(d->pos.file);
        if (d->kind == D_FN && !d->recv && !d->type_fn && !d->op && !d->anon && !d->task && !d->nested_in)
            top_word(&words, d->name, "a function", d->pos, i, d->prelude || prelude, true, false);
        else if (d->kind == D_VAR && !(d->storage && !strcmp(d->storage, "extern")))
            for (int k = 0; k < d->members.len; k++) {
                Var *v = d->members.data[k];
                top_word(&words, v->name, "a global", v->pos.file ? v->pos : d->pos, i, prelude, false, false);
            }
        else if ((d->kind == D_STRUCT || d->kind == D_UNION || d->kind == D_ENUM) && d->has_body && !d->lazy &&
                 !d->spelling) {
            const char *kind = d->kind == D_UNION ? "union" : d->kind == D_STRUCT && !d->tagged ? "struct" : "enum";
            const char *shown = d->kelvin_name ? d->kelvin_name : d->name;
            if (d->name && !d->outer)
                top_word(&words, d->name, strfmt("%s %s", kind, shown), d->pos, i, prelude, false, true);
            for (int k = 0; k < d->members.len; k++) {
                Var *v = d->members.data[k];
                if (!v->name)
                    continue;
                for (int m = 0; m < k; m++) {
                    Var *u = d->members.data[m];
                    if (u->name && !strcmp(u->name, v->name))
                        error_at(v->pos.file ? v->pos : d->pos, "'%s' is %s of %s already%s: name this one otherwise",
                                 v->name, d->kind == D_ENUM || d->tagged ? "a case" : "a member",
                                 d->name ? strfmt("%s %s", kind, shown) : "this enum",
                                 defined_at(u->pos.file ? u->pos : d->pos, v->pos.file ? v->pos : d->pos));
                }
                if (d->kind == D_ENUM && !d->outer && !v->cname) /* a block's enumerator has a C name of its own */
                    top_word(&words, v->name,
                             d->name ? strfmt("a word of enum %s", shown) : "a word of an enum with no name",
                             v->pos.file ? v->pos : d->pos, i, prelude, false, false);
            }
        }
    }
    for (int i = 0; i < words.len; i++) {
        TopWord *b = words.data[i];
        for (int j = 0; j < i; j++) {
            TopWord *a = words.data[j];
            if (strcmp(a->name, b->name) || a->prelude != b->prelude || (a->function && b->function))
                continue;
            if ((a->function && b->type) || (a->type && b->function))
                continue; /* T(...), a function of its type's name, makes one (#57) */
            if (a->index == b->index && !strcmp(a->what, b->what) && a->pos.line == b->pos.line &&
                a->pos.col == b->pos.col)
                continue; /* one declaration, seen twice */
            TopWord *first = a, *later = b;
            if (!written_before(a->pos, a->index, b->pos, b->index)) {
                first = b;
                later = a;
            }
            error_at(later->pos, "'%s' is %s already%s, and this is %s: a name at the top level names one thing, "
                                 "so name this one otherwise",
                     later->name, first->what, defined_at(first->pos, later->pos), later->what);
        }
    }
}

/* whether a value of type t holds a target by value: itself, an element
   of a fixed array, a member of a struct or a union, a case of an enum
   with values, an Optional's or a Result's value (#659) */
static bool holds_by_value(Type *t, Decl *target, List *seen) {
    if (!t)
        return false;
    if (t->kind == T_ARRAY)
        return t->size && holds_by_value(t->elem, target, seen);
    if (t->kind != T_BASE)
        return false;
    Decl *r = variant_record(t);
    if (!r && type_class(t, &r) != 's')
        r = NULL;
    if (!r)
        return false;
    if (r == target)
        return true;
    if (list_has(seen, r))
        return false;
    list_push(seen, r);
    for (int i = 0; i < r->members.len; i++)
        if (holds_by_value(((Var *)r->members.data[i])->type, target, seen))
            return true;
    return false;
}

/* a struct, a union or an enum with values that holds itself by value,
   directly or through another: no size fits it, and kelvinc went round
   its members until its stack ran out (#659) */
static void reject_self_holding(void) {
    Decl *r = NULL; /* the first written of the members that do so: types are moved up before others (#626) */
    Var *m = NULL;
    for (int i = 0; i < records.len; i++) {
        Decl *ri = records.data[i];
        if ((ri->kind != D_STRUCT && ri->kind != D_UNION) || !ri->has_body || ri->lazy)
            continue;
        for (int k = 0; k < ri->members.len; k++) {
            Var *mk = ri->members.data[k];
            List seen = {0};
            if (!holds_by_value(mk->type, ri, &seen))
                continue;
            if (!m || (mk->pos.file && m->pos.file && !strcmp(mk->pos.file, m->pos.file) &&
                       (mk->pos.line < m->pos.line || (mk->pos.line == m->pos.line && mk->pos.col < m->pos.col)))) {
                r = ri;
                m = mk;
            }
        }
    }
    if (!m)
        return;
    bare_tags = true;
    Type self = {.kind = T_BASE, .name = strfmt("%s %s", r->kind == D_UNION ? "union" : "struct", r->name)};
    char *shown = kelvin_type(&self);
    bare_tags = false;
    error_at(m->pos, "'%s' makes %s hold itself, and a value that holds itself has no size: hold it by a pointer, %s^, "
                     "or in an Array<%s>",
             m->name, shown, shown, shown);
}

Program *parse(Token *tokens, int ntoks) {
    (void)ntoks;
    c_called = (List){0};
    literal_shifts = (List){0};
    toks = tokens;
    cur = 0;
    fold_nested_heads();
    hoist_declarations(); /* a type or a global before it is written (#626) */
    forward_prototypes(); /* a call before the definition (#505) */
    anon_fns = (List){0};
    anon_written = (List){0};
    proto_copies = (List){0};
    lazy_records = (List){0};
    lazy_serial = 0;
    anon_records = (List){0};
    anon_names = (List){0};
    top_name = NULL;
    anon_start = -1;
    fn_at = -1;
    trailing_end = -1;
    stmt_start = 0;
    pending_note = anon_note = NULL;
    body_after_call = block_after_call = -1;
    body_first = body_end = -1;
    init_depth = 0;
    in_signature = false;
    scope_names = (List){0};
    scope_types = (List){0};
    scope_lets = (List){0};
    scope_moved = (List){0};
    moves_pending = (List){0};
    expr_depth = 0;
    scope_marks = (List){0};
    records = (List){0};
    local_types = local_type_depths = local_enums = local_enum_at = hidden_names = ended_types = (List){0};
    inline_next = false;
    fn_aliases = (List){0};
    align_next = NULL;
    align_type_next = NULL;
    align_used = false;
    functions = (List){0};
    method_names = (List){0};
    for (int i = 0, depth = 0; toks[i].kind != TK_EOF; i++) {
        if (depth == 0 && toks[i].kind == TK_IDENT && !strcmp(toks[i].text, "extend")) {
            /* extend T { let f() {} } (#130): f is a method name, as T.f( is */
            int k = i + 1;
            if (is_p(&toks[k], "{"))
                k = skip_nested(k);
            else if ((is_kw(&toks[k], "enum") || is_kw(&toks[k], "union") || is_kw(&toks[k], "struct")) &&
                     is_p(&toks[k + 1], "{"))
                k = skip_nested(k + 1);
            else
                k++;
            if (is_p(&toks[k], "{"))
                for (int j = k + 1, d = 1; d > 0 && toks[j].kind != TK_EOF; j++) {
                    if (is_p(&toks[j], "{"))
                        d++;
                    else if (is_p(&toks[j], "}"))
                        d--;
                    else if (d == 1 && (is_kw(&toks[j], "let") || is_kw(&toks[j], "var")) && /* var m( (#318) */
                             toks[j + 1].kind == TK_IDENT && is_p(&toks[j + 2], "(") &&
                             !(j > 0 && is_kw(&toks[j - 1], "static")))
                        list_push(&method_names, toks[j + 1].text);
                }
        }
        if (is_p(&toks[i], "{"))
            depth++;
        else if (is_p(&toks[i], "}")) {
            depth--;
            if (depth == 0 && is_p(&toks[i + 1], ".") && toks[i + 2].kind == TK_IDENT && is_p(&toks[i + 3], "("))
                list_push(&method_names, toks[i + 2].text); /* enum{...}.name(, a method of a type with no tag (#121) */
        } else if (depth == 0 && (toks[i].kind == TK_IDENT || is_base_word(&toks[i])) && is_p(&toks[i + 1], ".") &&
                 toks[i + 2].kind == TK_IDENT && is_p(&toks[i + 3], "(") &&
                 !(i >= 2 && is_kw(&toks[i - 1], "let") && is_kw(&toks[i - 2], "static")))
            list_push(&method_names, toks[i + 2].text); /* not static let T.name(, a function of the type (#111) */
    }
    Program *prog = xcalloc(1, sizeof *prog);
    program = prog;
    while (peek()->kind != TK_EOF) {
        Token *t = peek();
        if (t->kind == TK_IMPORT_K) { /* where an imported file begins (#40): the module is in from here (#143) */
            char *name = xstrndup(t->text + 1, strlen(t->text) - 2);
            const char *slash = strrchr(name, '/');
            if (slash)
                name = (char *)slash + 1;
            if (strrchr(name, '.'))
                *strrchr(name, '.') = 0;
            list_push(&modules_imported, name);
            advance();
            continue;
        }
        if (t->kind == TK_FILE_END) { /* where an imported file ends (#40) */
            advance();
            continue;
        }
        if (t->kind == TK_IMPORT) {
            Decl *d = new_decl(D_IMPORT, t->pos, NULL);
            d->name = advance()->text;
            list_push(&prog->decls, d);
            continue;
        }
        if (t->kind == TK_INLINE_C) { /* C of the program's own (#197), written where it stands */
            Decl *d = new_decl(D_INLINE_C, t->pos, NULL);
            d->name = advance()->text;
            list_push(&prog->decls, d);
            continue;
        }
        stmt_start = cur;
        top_name = NULL;
        ended_types.len = 0; /* a function's own (#391) */
        if (is_kw(peek(), "static_assert") || is_kw(peek(), "_Static_assert")) { /* (#394) */
            Decl *d = new_decl(D_ASSERT, t->pos, NULL);
            parse_static_assert(&d->cond, &d->name);
            list_push(&prog->decls, d);
            continue;
        }
        if (is_kw(peek(), "_Thread_local"))
            error_at(peek()->pos, "'_Thread_local' is C's spelling: Kelvin writes 'thread_local var x' (#641)");
        const char *storage = parse_storage_inline();
        /* a function, a method and an operator are lets (#45) */
        bool binding = is_kw(peek(), "let") || is_kw(peek(), "var");
        if (thread_next && (!binding || !(peek2()->kind == TK_IDENT) || is_p(peek_at(2), "(") || is_p(peek_at(2), ".")))
            error_at(thread_tok->pos, "'thread_local' is of a variable, each thread's own: a function is every "
                                      "thread's already (#641)");
        if (!binding && !storage && peek()->kind == TK_IDENT && !strcmp(peek()->text, "typealias")) {
            parse_typealias(); /* typealias A = T (#149) */
            continue;
        }
        if (!binding && !storage && peek()->kind == TK_IDENT && !strcmp(peek()->text, "extend") &&
            (peek2()->kind == TK_IDENT || is_base_word(peek2()) || is_p(peek2(), "{") || is_kw(peek2(), "enum") ||
             is_kw(peek2(), "union") || is_kw(peek2(), "struct"))) {
            parse_extend(prog); /* extend T { ... } (#130) */
            continue;
        }
        int shape = function_shape(cur + binding);
        if (shape == 7) {
            /* let T[](i:I):R { } and var T[](i:I):R { get set } (#136) */
            if (!binding)
                error_at(peek()->pos, "a subscript is declared with let or var, as 'let %s[](i:I):R { ... }'", peek()->text);
            if (storage)
                error_at(t->pos, "a subscript has self, so it is not %s", storage);
            bool is_let = is_kw(advance(), "let");
            Token *recv = advance();
            parse_subscript(prog, t->pos, is_let, recv, NULL);
            continue;
        }
        if (shape == 6) {
            /* let T.x:R { }, var T.x:R { get set }, static let T.x = v (#131-#133) */
            if (!binding)
                error_at(peek()->pos, "an attribute is declared with let or var, as 'let %s.x:R { ... }'", peek()->text);
            bool is_let = is_kw(advance(), "let");
            Token *recv = peek();
            Type *spelled = NULL;
            if (spelled_receiver(cur) >= 0)
                spelled = parse_type();
            else
                advance();
            expect_p(".");
            Token *nm = peek(), *after = peek2();
            if (storage && !strcmp(storage, "static") && static_computed(nm, is_let)) {
                bool saved = in_extend; /* static let T.x:R { } (#595) */
                Token *saved_tok = ext_tok;
                Type *saved_spelled = ext_spelled;
                in_extend = true; /* parse_method then names no receiver: it is read */
                ext_tok = recv;
                ext_spelled = spelled;
                top_name = strfmt("%s_%s", recv->text, nm->text);
                add_top_decl(prog, parse_method(t->pos, storage));
                in_extend = saved;
                ext_tok = saved_tok;
                ext_spelled = saved_spelled;
            } else if (storage && !strcmp(storage, "static")) {
                parse_type_attribute(prog, t->pos, is_let, recv, spelled);
            } else if (storage) {
                error_at(t->pos, "extern is not for an attribute");
            } else if (is_p(after, "=")) {
                error_at(after->pos, "an instance attribute is computed, 'let %s.%s:R { ... }': a stored one is a member "
                                     "of the struct; a value of the type is 'static let %s.%s = ...'",
                         recv->text, nm->text, recv->text, nm->text);
            } else if (is_let) {
                bool saved = in_extend;
                Token *saved_tok = ext_tok;
                Type *saved_spelled = ext_spelled;
                in_extend = true; /* parse_method then names no receiver: it is read */
                ext_tok = recv;
                ext_spelled = spelled;
                top_name = strfmt("%s_%s", recv->text, nm->text);
                add_top_decl(prog, parse_method(t->pos, NULL));
                in_extend = saved;
                ext_tok = saved_tok;
                ext_spelled = saved_spelled;
            } else {
                top_name = strfmt("%s_%s", recv->text, nm->text);
                parse_var_attribute(prog, t->pos, recv, spelled);
            }
            continue;
        }
        if (shape && shape != 4) {
            if (shape == 2)
                reject_c_fn_pointer(cur + binding, "var ");
            Token *n = &toks[cur + binding];
            char *how = shape == 5 ? strfmt("%s%slet %s{...}.%s(...)", storage ? storage : "", storage ? " " : "",
                                            is_p(n, "{") ? "" : n->text, toks[spelled_receiver(cur + binding) + 1].text)
                                   : strfmt("%s%slet %s%s%s(...)", storage ? storage : "", storage ? " " : "", n->text,
                                            shape == 1 ? "." : "", shape == 1 ? n[2].text : "");
            if (!binding && shape != 5 && !params_ahead(cur + (shape == 1 ? 3 : 1)))
                error_at(n->pos, "expected a declaration (let name(...):type, let or var name, struct, union, enum), "
                                 "found %s: a statement goes in a function",
                         desc(n));
            if (!binding)
                error_at(n->pos, "a function is declared with let: write '%s'", how);
            if (is_kw(peek(), "var") && shape == 1 && !storage) /* var T.m(...) (#318): self is the caller's var */
                var_method_next = true;
            else if (is_kw(peek(), "var"))
                error_at(peek()->pos, "a function is a let: write '%s', or, for a variable holding a function, "
                                      "'var f:(T):R := g'",
                         how);
            advance();
        } else if (shape == 4 && binding) {
            advance();
        }
        if (spelled_receiver(cur) >= 0) { /* enum{...}.name(...), a method of a type with no tag (#121) */
            top_name = strfmt("anon_%s", toks[spelled_receiver(cur) + 1].text);
            add_top_decl(prog, parse_method(t->pos, storage));
        } else if ((peek()->kind == TK_IDENT || is_base_word(peek())) && is_p(peek2(), ".") &&
            (peek_at(2)->kind == TK_IDENT || is_kw(peek_at(2), "cstr")) && is_p(peek_at(3), "(")) {
            top_name = strfmt("%s_%s", peek()->text, peek_at(2)->text);
            add_top_decl(prog, parse_method(t->pos, storage));
        } else if (peek()->kind == TK_IDENT && is_p(peek2(), "(")) {
            reject_c_fn_pointer(cur, "var ");
            top_name = peek()->text;
            add_top_decl(prog, parse_fn(t->pos, storage));
        } else if ((overloadable_op(peek()) || compound_op(peek())) && is_p(peek2(), "(")) {
            add_top_decl(prog, parse_fn(t->pos, storage)); /* +(a:T, b:U):R { ... } (#42); +=(a:T^, b:U) (#518) */
        } else if (peek()->kind == TK_PUNCT && is_p(peek2(), "(") && !is_p(peek(), "(") && !is_p(peek(), ";")) {
            error_at(peek()->pos, "'%s' cannot be defined: an operator a struct defines is one of + - * / %% ** == != "
                                  "< <= > >= & | ~ << >>, unary - and ~, or x op= y of one of them (#518)",
                     peek()->text);
        } else if (is_kw(peek(), "let") || is_kw(peek(), "var") ||
                   (storage && !strcmp(storage, "extern") && peek()->kind == TK_IDENT && !strcmp(peek()->text, "lazy") &&
                    (is_kw(peek2(), "let") || is_kw(peek2(), "var")))) {
            /* one declaration per global, each after the anonymous
               functions' prototypes in its initializer (#32), so that
               those may use the globals before it; extern lazy, a module's
               global given its value at first use (#493), in its header */
            lazy_next = false;
            if (peek()->kind == TK_IDENT) {
                if (!in_kh(peek()->pos))
                    error_at(peek()->pos, "'extern lazy' is a module's header's, which kelvinc --lib writes: a global "
                                          "is given its value at its first use where C cannot initialize it (#493)");
                advance();
                lazy_next = true;
            }
            bool is_let = is_kw(advance(), "let");
            Expr *ae = align_next; /* (#396): each name takes it */
            Type *at = align_type_next;
            align_used = true;
            do {
                Decl *d = new_decl(D_VAR, t->pos, storage);
                top_name = peek()->kind == TK_IDENT ? peek()->text : NULL;
                parse_var_one(&d->members, is_let, storage);
                Var *v = d->members.data[d->members.len - 1];
                v->align = ae;
                v->align_type = at;
                /* a global C cannot initialize, one that owns or of a value that
                   is not a constant, is given its value at its first use, once
                   (#493); in a module's header, extern lazy says so */
                if ((v->init && (is_owner(v->type) || !const_init(v->init))) || lazy_next) {
                    if (!v->type)
                        error_at(v->init ? v->init->pos : v->pos,
                                 "'%s' is given its value at its first use, and kelvinc cannot see the type of "
                                 "this one: write it, 'var %s:T = ...'",
                                 v->name, v->name);
                    v->first_use = true;
                    list_push(&first_use_globals, v->name);
                }
                take_thread_local(v); /* (#641) */
                add_top_decl(prog, d);
            } while (accept_p(","));
            thread_next = false;
            end_statement();
        } else if (peek()->kind == TK_IDENT && (is_p(peek2(), ":") || is_p(peek2(), "=") || is_p(peek2(), ":="))) {
            error_at(peek()->pos, "declarations start with let or var: write 'var %s ...', or 'let %s ...' if it "
                                  "never changes",
                     peek()->text, peek()->text);
        } else if (!storage && accept_kw("struct")) {
            top_name = peek()->kind == TK_IDENT ? peek()->text : NULL;
            add_top_decl(prog, parse_record(t->pos, D_STRUCT));
        } else if (!storage && accept_kw("union")) {
            top_name = peek()->kind == TK_IDENT ? peek()->text : NULL;
            add_top_decl(prog, parse_record(t->pos, D_UNION));
        } else if (!storage && accept_kw("enum")) {
            top_name = peek()->kind == TK_IDENT ? peek()->text : NULL;
            Decl *d = parse_record(t->pos, D_ENUM);
            if (d) /* NULL: an enum with values and no tag, registered as a type and its words (#120) */
                add_top_decl(prog, d);
        } else {
            reject_typedef(peek());
            error_at(peek()->pos, "expected a declaration (let name(...):type, let or var name, struct, union, enum), found %s", desc(peek()));
        }
    }
    reject_self_holding(); /* (#659) */
    reject_literal_shifts(); /* (#665) */
    if (inline_next) /* (#392) */
        error_at(inline_tok->pos, "'inline' is for a function, a method or an operator");
    end_alignas(); /* (#396) */
    reject_unseen_overloads(); /* (#492) */
    reject_stray_jumps_all(); /* (#649) */
    reject_missing_returns(); /* (#625) */
    reject_duplicates(prog); /* (#646) */
    name_functions();
    /* a Dictionary has == where its values compare (#235), known once every
       enum's no_eq is: an enum of the values may hold the Dictionary */
    for (int i = 0; i < prog->arrays.len; i++) {
        Type *t = prog->arrays.data[i];
        if (is_dict_owner(t) || is_array_owner(t)) /* (#235, #247) */
            t->eq = eq_type(t->elem);
    }
    prog->modules = modules_imported; /* for the codegen (#143) */
    return prog;
}

/* ---------- kelvinc --lib: the module's header, M.kh (#146) ---------- */

/* the matching close of the group that opens at token i */
static int group_end(int i) {
    int depth = 0;
    for (; toks[i].kind != TK_EOF; i++) {
        if (is_p(&toks[i], "(") || is_p(&toks[i], "[") || is_p(&toks[i], "{"))
            depth++;
        else if ((is_p(&toks[i], ")") || is_p(&toks[i], "]") || is_p(&toks[i], "}")) && --depth == 0)
            return i;
    }
    return i;
}

/* Where the header of the declaration at token i ends, and what follows:
   'b' a body { } at token *end, 't' a type attribute's = at *end, 'p' a
   prototype, ending before *end. A { after a : or a struct, union or enum
   word is a type, skipped as a group */
static char header_end(int i, int *end) {
    int k = i;
    for (;; k++) {
        Token *t = &toks[k];
        if (t->kind == TK_EOF || t->kind == TK_FILE_END || (k > i && is_p(t, ";")) ||
            (k > i && t->pos.line > toks[k - 1].pos.line && !continues_expression(t))) {
            *end = k;
            return 'p';
        }
        if (is_p(t, "(") || is_p(t, "[")) {
            k = group_end(k);
            continue;
        }
        if (is_p(t, "{")) {
            Token *b = &toks[k - 1];
            if (is_p(b, ":") || is_kw(b, "struct") || is_kw(b, "union") || is_kw(b, "enum") || is_p(b, "$")) {
                k = group_end(k);
                continue;
            }
            *end = k;
            return 'b';
        }
        if (is_p(t, "=") || is_p(t, ":=")) {
            *end = k;
            return 't';
        }
    }
}

/* the end of the statement at token i: past its body, its initializer or
   its prototype */
static int decl_end(int i) {
    int end;
    char how = header_end(i, &end);
    if (how == 'b')
        return group_end(end) + 1;
    if (how == 'p')
        return end;
    for (int k = end;; k++) { /* an initializer, to the end of its line */
        Token *t = &toks[k];
        if (t->kind == TK_EOF || t->kind == TK_FILE_END || is_p(t, ";"))
            return k;
        if (is_p(t, "(") || is_p(t, "[") || is_p(t, "{")) {
            k = group_end(k);
            continue;
        }
        if (k > end && t->pos.line > toks[k - 1].pos.line && !continues_expression(t))
            return k;
    }
}

/* the source text of tokens i to end as written, templates, comments and
   lines included, for a header that reads as the source does */
static long offset_of(const char *src, Pos p) {
    const char *s = src;
    for (int line = 1; line < p.line && *s; s++)
        if (*s == '\n')
            line++;
    for (int col = 1; col < p.col && *s && *s != '\n'; s++)
        col++;
    return s - src;
}

static char *raw_text(int i, int end) {
    const char *src = source_text_of(toks[i].pos.file);
    if (!src || end <= i)
        return source_text(i, end);
    long a = offset_of(src, toks[i].pos), z = offset_of(src, toks[end - 1].pos);
    Token *last = &toks[end - 1];
    if (last->kind == TK_IDENT || last->kind == TK_KEYWORD) /* as written: Self was rewritten to T (#140) */
        while (isalnum((unsigned char)src[z]) || src[z] == '_')
            z++;
    else
        z += (long)strlen(last->text);
    return xstrndup(src + a, (size_t)(z - a));
}

/* the declaration of the type attribute at token i for a header (#148):
   static let T.x:R alone, or static let x:R in its extend block, with
   the type kelvinc saw; the library defines it */
static char *type_attribute_decl(Program *prog, int i, bool alone) {
    for (int j = 0; j < prog->decls.len; j++) {
        Decl *d = prog->decls.data[j];
        if (d->kind != D_VAR || d->members.len != 1 || d->pos.line != toks[i].pos.line ||
            strcmp(d->pos.file, toks[i].pos.file))
            continue;
        Var *v = d->members.data[0];
        const char *sep = strstr(v->name, "__");
        if (!sep)
            continue;
        return strfmt("static %s %.*s%s%s:%s", v->is_let ? "let" : "var", alone ? (int)(sep - v->name) : 0, v->name,
                      alone ? "." : "", sep + 2, kv_shown(kelvin_type(v->type)));
    }
    error_at(toks[i].pos, "a type attribute in a library: its declaration was not found");
}

static bool text_listed(List *l, const char *text) {
    for (int i = 0; i < l->len; i++)
        if (!strcmp(l->data[i], text))
            return true;
    return false;
}

/* Is the declaration at token i a function's, a method's, an operator's,
   an attribute's or a subscript's, after let, var, static let or static
   var? A global's otherwise */
static bool fn_like(int i) {
    Token *t = &toks[i];
    if (t->kind == TK_PUNCT && !is_p(t, "{") && !is_p(t, "$"))
        return true; /* an operator */
    if (is_p(t, "{") || is_kw(t, "enum") || is_kw(t, "struct") || is_kw(t, "union"))
        return true; /* a type with no tag's member, by its spelling (#121) */
    if (is_p(&toks[i + 1], "("))
        return true;
    if (is_p(&toks[i + 1], ".") && (is_p(&toks[i + 3], "(") || is_p(&toks[i + 3], ":")))
        return true;
    if (is_p(&toks[i + 1], "[") && is_p(&toks[i + 2], "]"))
        return true;
    return false;
}

/* ---------- the declarations of #inline C, for a module's .kh (#199) ---------- */

/* the C with its comments made blanks, its strings and characters kept */
static char *c_uncommented(const char *c) {
    Buf b = {0};
    for (const char *p = c; *p;) {
        if (p[0] == '/' && p[1] == '/') {
            while (*p && *p != '\n')
                p++;
        } else if (p[0] == '/' && p[1] == '*') {
            p += 2;
            while (*p && !(p[0] == '*' && p[1] == '/'))
                p++;
            p += *p ? 2 : 0;
            buf_puts(&b, " ");
        } else if (*p == '"' || *p == '\'') {
            const char *q = p + 1;
            while (*q && *q != *p && *q != '\n')
                q += q[0] == '\\' && q[1] ? 2 : 1;
            q += *q == *p;
            buf_putn(&b, p, (size_t)(q - p));
            p = q;
        } else {
            buf_putn(&b, p++, 1);
        }
    }
    return b.buf ? b.buf : xstrdup("");
}

/* past a string or a character at p, else p */
static const char *c_past_quote(const char *p) {
    if (*p != '"' && *p != '\'')
        return p;
    const char *q = p + 1;
    while (*q && *q != *p && *q != '\n')
        q += q[0] == '\\' && q[1] ? 2 : 1;
    return q + (*q == *p);
}

/* is the word w among the words of s[0..n) at depth 0 before a '(', '[', '{' or '=' */
static bool c_specifier(const char *s, size_t n, const char *w) {
    size_t wn = strlen(w);
    for (size_t i = 0; i < n; i++) {
        if (strchr("([{=", s[i]))
            return false;
        if ((i == 0 || !(isalnum((unsigned char)s[i - 1]) || s[i - 1] == '_')) && i + wn <= n &&
            !strncmp(s + i, w, wn) && (i + wn == n || !(isalnum((unsigned char)s[i + wn]) || s[i + wn] == '_')))
            return true;
    }
    return false;
}

static bool c_starts(const char *s, const char *w) {
    size_t n = strlen(w);
    return !strncmp(s, w, n) && !(isalnum((unsigned char)s[n]) || s[n] == '_');
}

/* one declaration of the C, s[0..n) with its ';' dropped, as a header has it */
static void c_declaration(Buf *out, const char *s, size_t n) {
    while (n && isspace((unsigned char)*s))
        s++, n--;
    while (n && isspace((unsigned char)s[n - 1]))
        n--;
    if (!n)
        return;
    char *d = xstrndup(s, n);
    /* a struct, union or enum, after the storage class and qualifiers:
       its body, where it has one, is the type's, and its declarators, if
       any, follow it (#200) */
    const char *t = d;
    static const char *const before[] = {"static", "extern", "const", "volatile", "_Thread_local", NULL};
    for (int i = 0; before[i];)
        if (c_starts(t, before[i])) {
            t += strlen(before[i]);
            while (isspace((unsigned char)*t))
                t++;
            i = 0;
        } else {
            i++;
        }
    bool tagged = c_starts(t, "struct") || c_starts(t, "union") || c_starts(t, "enum");
    const char *after = NULL;
    bool named = false, body = false;
    if (tagged) {
        const char *p = t;
        while (isalpha((unsigned char)*p))
            p++;
        while (isspace((unsigned char)*p))
            p++;
        const char *tag = p;
        while (isalnum((unsigned char)*p) || *p == '_')
            p++;
        named = p > tag;
        while (isspace((unsigned char)*p))
            p++;
        after = p;
        if (*p == '{') {
            body = true;
            int depth = 0;
            for (; *p; p = c_past_quote(p) == p ? p + 1 : c_past_quote(p)) {
                depth += (*p == '{') - (*p == '}');
                if (!depth) {
                    after = p + 1;
                    break;
                }
            }
        }
    }
    if (c_specifier(d, n, "static") || c_specifier(d, n, "inline")) {
        if (tagged && named && body) /* the file's own variable, but a type a program may need */
            buf_printf(out, "%.*s;\n", (int)(after - t), t);
        return;
    }
    if (c_starts(d, "typedef") || c_starts(d, "extern") || c_starts(d, "_Static_assert")) {
        buf_printf(out, "%s;\n", d);
        return;
    }
    if (tagged) { /* a type alone, unless a declarator follows it */
        while (isspace((unsigned char)*after))
            after++;
        if (!*after) {
            buf_printf(out, "%s;\n", d);
            return;
        }
    }
    /* a variable or a prototype: extern, without its initializers */
    buf_puts(out, "extern ");
    int depth = 0;
    for (const char *p = d; *p;) {
        const char *q = c_past_quote(p);
        if (q != p) {
            buf_putn(out, p, (size_t)(q - p));
            p = q;
            continue;
        }
        if (*p == '=' && !depth) {
            while (*p && !(*p == ',' && !depth)) {
                q = c_past_quote(p);
                if (q != p) {
                    p = q;
                    continue;
                }
                depth += (*p == '(' || *p == '[' || *p == '{') - (*p == ')' || *p == ']' || *p == '}');
                p++;
            }
            while (out->len && out->buf[out->len - 1] == ' ')
                out->buf[--out->len] = 0;
            continue;
        }
        depth += (*p == '(' || *p == '[' || *p == '{') - (*p == ')' || *p == ']' || *p == '}');
        buf_putn(out, p++, 1);
    }
    buf_puts(out, ";\n");
}

/* The declarations of an #inline C at the top level, for a module's .kh:
   its preprocessor lines; a function's prototype, its body dropped; a
   type; a global, extern, its initializer dropped; nothing of what is
   static or inline, which is the file's own; "" where nothing is left */
static char *c_declarations(const char *text) {
    char *c = c_uncommented(text);
    Buf out = {0};
    const char *item = NULL;
    int depth = 0;
    bool line_start = true;
    for (const char *p = c; *p;) {
        if (*p == '\n') {
            line_start = true;
            p++;
            continue;
        }
        if (line_start && isspace((unsigned char)*p)) {
            p++;
            continue;
        }
        if (line_start && *p == '#' && !depth) { /* a directive, with its continued lines */
            const char *q = p;
            while (*q && !(*q == '\n' && q[-1] != '\\'))
                q++;
            const char *e = q;
            while (e > p && (e[-1] == ' ' || e[-1] == '\t')) /* where a comment was */
                e--;
            buf_putn(&out, p, (size_t)(e - p));
            buf_puts(&out, "\n");
            p = q;
            continue;
        }
        line_start = false;
        if (!item && isspace((unsigned char)*p)) {
            p++;
            continue;
        }
        if (!item)
            item = p;
        const char *q = c_past_quote(p);
        if (q != p) {
            p = q;
            continue;
        }
        if (*p == '{' && !depth) {
            const char *b = p;
            while (b > item && isspace((unsigned char)b[-1]))
                b--;
            if (b > item && b[-1] == ')') { /* a function's body: its prototype */
                if (!c_specifier(item, (size_t)(b - item), "static") && !c_specifier(item, (size_t)(b - item), "inline"))
                    buf_printf(&out, "%.*s;\n", (int)(b - item), item);
                int d = 0;
                for (;;) {
                    if (!*p)
                        break;
                    q = c_past_quote(p);
                    if (q != p) {
                        p = q;
                        continue;
                    }
                    d += (*p == '{') - (*p == '}');
                    p++;
                    if (!d)
                        break;
                }
                item = NULL;
                continue;
            }
        }
        depth += (*p == '(' || *p == '[' || *p == '{') - (*p == ')' || *p == ']' || *p == '}');
        if (*p == ';' && !depth) {
            c_declaration(&out, item, (size_t)(p - item));
            item = NULL;
        }
        p++;
    }
    return out.buf ? out.buf : xstrdup("");
}

static char *gen_header_of(Program *prog);

/* M.kh of the module (#146), from its tokens as written, without the
   prototypes kelvinc wrote (#505, #507) */
char *gen_header(Program *prog) {
    Token *saved = toks;
    if (written_toks)
        toks = written_toks;
    char *h = gen_header_of(prog);
    toks = saved;
    return h;
}

static char *gen_header_of(Program *prog) {
    const char *file = toks[0].pos.file;
    Buf b = {0};
    buf_puts(&b, "");
    List seen = {0}, defined = {0};
    /* the headers of the functions defined here, so that a prototype of
       one is Kelvin's own and any other a C function's */
    for (int i = 0; toks[i].kind != TK_EOF;) {
        if (strcmp(toks[i].pos.file, file)) {
            i++;
            continue;
        }
        int k = i;
        k += is_kw(&toks[k], "inline"); /* (#392) */
        if (is_kw(&toks[k], "static") || is_kw(&toks[k], "extern"))
            k++;
        k += is_kw(&toks[k], "inline");
        if ((is_kw(&toks[k], "let") || is_kw(&toks[k], "var")) && fn_like(k + 1)) {
            int end;
            if (header_end(k + 1, &end) == 'b')
                list_push(&defined, raw_text(k, end));
        }
        i = toks[i].kind == TK_IMPORT || toks[i].kind == TK_IMPORT_K || toks[i].kind == TK_INLINE_C ? i + 1 : decl_end(i);
    }
    for (int i = 0; toks[i].kind != TK_EOF;) {
        Token *t = &toks[i];
        if (strcmp(t->pos.file, file)) {
            i++;
            continue;
        }
        if (t->kind == TK_IMPORT) {
            buf_printf(&b, "#import %s as C\n", t->text);
            i++;
            continue;
        }
        if (t->kind == TK_IMPORT_K) {
            if (!t->implied) /* the prelude's own, which every program has (#520) */
                buf_printf(&b, "#import %s\n", t->text);
            i++;
            continue;
        }
        if (t->kind == TK_INLINE_C) { /* in the module's object; its declarations in its header (#199) */
            char *decls = c_declarations(t->text);
            if (*decls)
                buf_printf(&b, "#inline C {\n%s}\n", decls);
            i++;
            continue;
        }
        int k = i;
        const char *storage = NULL;
        bool inl = is_kw(&toks[k], "inline"); /* inline let f(...) (#392): its body too, for the importer to inline */
        k += inl;
        if (is_kw(&toks[k], "static") || is_kw(&toks[k], "extern"))
            storage = toks[k++].text;
        if (is_kw(&toks[k], "inline")) {
            inl = true;
            k++;
        }
        if (is_kw(&toks[k], "struct") || is_kw(&toks[k], "union") || is_kw(&toks[k], "enum")) {
            int end = decl_end(i);
            buf_printf(&b, "%s\n", raw_text(i, end));
            i = end;
            continue;
        }
        if (toks[k].kind == TK_IDENT && !strcmp(toks[k].text, "typealias")) { /* an alias (#149), as written */
            int end = decl_end(i);
            buf_printf(&b, "%s\n", raw_text(i, end));
            i = end;
            continue;
        }
        if (toks[k].kind == TK_IDENT && !strcmp(toks[k].text, "extend")) {
            int open = k + 1;
            while (!is_p(&toks[open], "{") || is_p(&toks[open - 1], ":") || is_kw(&toks[open - 1], "enum") ||
                   is_kw(&toks[open - 1], "struct") || is_kw(&toks[open - 1], "union"))
                open = is_p(&toks[open], "{") ? group_end(open) + 1 : open + 1;
            int close = group_end(open);
            buf_printf(&b, "%s\n", raw_text(i, open + 1));
            List block_seen = {0}; /* a prototype and its definition are one, within the block (#168) */
            for (int m = open + 1; m < close;) {
                int end;
                int h = m + is_kw(&toks[m], "inline"); /* (#392) */
                h += is_kw(&toks[h], "static");
                h += is_kw(&toks[h], "inline");
                bool inl = h > m + is_kw(&toks[m], "static");
                char how = header_end(inl ? h : m, &end);
                char *text = how == 't' ? type_attribute_decl(prog, m, false) : raw_text(m, end);
                if (how == 'b' && (is_kw(&toks[m + 1], "cstr") || inl))
                    text = raw_text(m, group_end(end) + 1); /* T.cstr() (#53) is inline: its body too */
                else if (how == 'b' && h > m && is_kw(&toks[h - 1], "static") && is_kw(&toks[h], "let") &&
                         toks[h + 1].kind == TK_IDENT && is_p(&toks[h + 2], ":"))
                    text = strfmt("%s { get }", text); /* static let x:R { }, computed (#595): said so, as with
                                                          nothing after its type it is a stored one's */
                if (!text_listed(&block_seen, text)) {
                    list_push(&block_seen, text);
                    buf_printf(&b, "    %s\n", text);
                }
                m = how == 'b' ? group_end(end) + 1 : how == 't' ? decl_end(m) : end;
            }
            buf_puts(&b, "}\n");
            i = close + 1;
            continue;
        }
        if (is_kw(&toks[k], "let") || is_kw(&toks[k], "var")) {
            int end;
            char how = header_end(k + 1, &end);
            if (fn_like(k + 1)) {
                bool file_local = storage && !strcmp(storage, "static") && toks[k + 1].kind == TK_IDENT &&
                                  is_p(&toks[k + 2], "(");
                char *text = how == 't' ? type_attribute_decl(prog, i, true) : raw_text(i, end);
                if (how == 'b' && ((is_p(&toks[k + 2], ".") && is_kw(&toks[k + 3], "cstr")) || inl))
                    text = raw_text(i, group_end(end) + 1); /* let T.cstr():cstr { ... } (#53) is inline */
                else if (how == 'b' && storage && !strcmp(storage, "static") && is_kw(&toks[k], "let") &&
                         is_p(&toks[k + 2], ".") && toks[k + 3].kind == TK_IDENT && is_p(&toks[k + 4], ":"))
                    text = strfmt("%s { get }", text); /* static let T.x:R { }, computed (#595) */
                if (!file_local && !text_listed(&seen, text)) {
                    list_push(&seen, text);
                    if (how == 'b' || text_listed(&defined, text) || (storage && !strcmp(storage, "extern")))
                        buf_printf(&b, "%s\n", text);
                    else
                        buf_printf(&b, "extern %s\n", text); /* a C function's prototype */
                }
            } else if (!(storage && !strcmp(storage, "static"))) {
                /* a global: extern, with the type kelvinc inferred */
                for (int j = 0; j < prog->decls.len; j++) {
                    Decl *d = prog->decls.data[j];
                    if (d->kind != D_VAR || d->pos.line != toks[i].pos.line || strcmp(d->pos.file, file))
                        continue;
                    for (int m = 0; m < d->members.len; m++) {
                        Var *v = d->members.data[m];
                        buf_printf(&b, "extern %s%s %s:%s\n", v->first_use ? "lazy " : "", /* (#493) */
                                   is_kw(&toks[k], "let") ? "let" : "var",
                                   !strncmp(v->name, KV_OWN, strlen(KV_OWN)) ? v->name + strlen(KV_OWN) : v->name, /* as written (#604) */
                                   kv_shown(kelvin_type(v->type)));
                    }
                }
            }
            i = decl_end(i);
            continue;
        }
        i = decl_end(i);
    }
    return b.buf;
}
