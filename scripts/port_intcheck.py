#!/usr/bin/env python3
"""Find the expressions of src/decompiled whose value depends on the width of `int`.

The game was compiled by Turbo C, whose int is 16 bits; the SDL3 port compiles the same C with
MSVC, whose int is 32 bits.  Where only 8- and 16-bit values meet, the two compilers can disagree:

  * Turbo C does arithmetic on unsigned int (uint16_t) unsigned and modulo 65536; MSVC promotes a
    uint16_t to a signed 32-bit int.  `u == -1`, `u - v < 0`, `(u - v) / 2`, `s < u` with a negative
    s, `(u - v) >> 1`: different results.
  * Turbo C's hexadecimal constants 0x8000-0xFFFF are unsigned int; MSVC's are int.  `s == 0xFFFF`
    with an int16_t s is true for -1 in Turbo C only.
  * a 16-bit product, sum or shift wraps in Turbo C before it is widened to 32 bits (an int32_t
    variable or parameter, an operand next to a long); MSVC computes it in 32 bits.

The checker preprocesses each game source with the port's own flags (port/build.py), parses it
and types every expression twice, by the Turbo C rules and the MSVC rules, and reports the sites
where the two can give different results: a comparison, a division, a remainder or a right shift
of a value the two compilers may see differently, and a 16-bit result widened to 32 bits.

    python scripts/port_intcheck.py                  # every game source
    python scripts/port_intcheck.py bldinfo_constrct   # one module

A reported site is not always a bug (the values may never reach the range where the compilers
differ); fix those where they can, with code that means the same to both compilers: compare a
uint16_t with 0xFFFF rather than -1, cast a result to (uint16_t)/(int16_t) where Turbo C truncates.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "port"))
import build as B                                            # noqa: E402

GAME = B.GAME
GAME_DIRS = (os.path.normcase(GAME), os.path.normcase(os.path.join(ROOT, "port", "include")))

# ---------------------------------------------------------------------------------------------
# types: integer classes as Turbo C sees them

INT_RANK = {"S8": 1, "U8": 1, "S16": 2, "U16": 2, "S32": 3, "U32": 3}


class T:
    """kind: an integer class (S8 U8 S16 U16 S32 U32), 'ptr', 'arr', 'func', 'struct', 'void',
    'float' or '?'."""
    __slots__ = ("kind", "sub", "name", "params")

    def __init__(self, kind, sub=None, name=None, params=None):
        self.kind, self.sub, self.name, self.params = kind, sub, name, params

    def __repr__(self):
        return "%s(%s)" % (self.kind, self.sub or self.name or "")


UNK = T("?")
VOID = T("void")


def is_int(t):
    return t is not None and t.kind in INT_RANK


def promote(k):
    """Turbo C integer promotion of class k."""
    return "S16" if k in ("S8", "U8") else k


def tc_common(a, b):
    """Turbo C's usual arithmetic conversions of two promoted classes."""
    if "U32" in (a, b):
        return "U32"
    if "S32" in (a, b):
        return "S32"
    if "U16" in (a, b):
        return "U16"
    return "S16"


# ---------------------------------------------------------------------------------------------
# tokens

TOKRE = re.compile(r"""
    (?P<ws>[ \t\r\f\v]+) |
    (?P<nl>\n) |
    (?P<line>\#[ \t]*line[ \t]+(?P<ln>\d+)[ \t]*(?P<lf>"[^"\n]*")?[^\n]*) |
    (?P<pp>\#[^\n]*) |
    (?P<str>L?"(?:\\.|[^"\\\n])*") |
    (?P<chr>L?'(?:\\.|[^'\\\n])+') |
    (?P<num>(?:0[xX][0-9a-fA-F]+|\d+\.\d*(?:[eE][-+]?\d+)?|\.\d+(?:[eE][-+]?\d+)?|\d+(?:[eE][-+]?\d+)?)[uUlLfF]*) |
    (?P<id>[A-Za-z_]\w*) |
    (?P<op>\.\.\.|<<=|>>=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|[][(){};:,.?~!<>=+\-*/%&|^])
    """, re.X)


class Tok:
    __slots__ = ("k", "v", "f", "l")

    def __init__(self, k, v, f, l):
        self.k, self.v, self.f, self.l = k, v, f, l

    def __repr__(self):
        return "%s@%d" % (self.v, self.l)


def tokenize(text):
    out = []
    f, l = "?", 1
    pos = 0
    n = len(text)
    while pos < n:
        m = TOKRE.match(text, pos)
        if not m:
            pos += 1
            continue
        pos = m.end()
        k = m.lastgroup
        if k == "ws":
            continue
        if k == "nl":
            l += 1
            continue
        if m.group("line"):
            l = int(m.group("ln")) - 1             # the directive names the next line
            if m.group("lf"):
                f = m.group("lf")[1:-1].replace("\\\\", "\\")
            continue
        if k == "pp":
            continue
        if k in ("ln", "lf"):
            continue
        out.append(Tok(k if k != "line" else "op", m.group(0), f, l))
    return out


# ---------------------------------------------------------------------------------------------
# the parser

BASE_WORDS = {"void", "char", "short", "int", "long", "signed", "unsigned", "float", "double",
              "struct", "union", "enum", "_Bool", "__int64", "__int32", "__int16", "__int8"}
QUALS = {"const", "volatile", "static", "extern", "register", "auto", "inline", "__inline",
         "__forceinline", "__cdecl", "__stdcall", "__fastcall", "restrict", "__restrict",
         "__unaligned", "__ptr32", "__ptr64", "far", "near", "huge", "_far", "_near", "__far"}


class ParseError(Exception):
    pass


class Finding:
    def __init__(self, tok, cat, msg):
        self.f, self.l, self.cat, self.msg = tok.f, tok.l, cat, msg


class V:
    """A value: its Turbo C class (tc), a constant value when known (c), and the risk that MSVC
    sees another number: 'wrap' (a 16-bit result Turbo C wraps: a difference, product, sum,
    shift or complement) or 'mixed' (Turbo C made it unsigned from a signed operand)."""
    __slots__ = ("t", "c", "risk", "why", "tok")

    def __init__(self, t, c=None, risk=None, why="", tok=None):
        self.t, self.c, self.risk, self.why, self.tok = t, c, risk, why, tok

    @property
    def k(self):
        return self.t.kind


class Parser:
    def __init__(self, toks, ctx):
        self.toks, self.i, self.ctx = toks, 0, ctx
        self.scopes = [ctx.globals]
        self.ret = None
        self.findings = []
        self.resyncs = []                     # statements not understood (skipped)
        self.untyped = 0                      # comparisons with an operand of unknown type

    # -- helpers -------------------------------------------------------------------------------
    def peek(self, o=0):
        j = self.i + o
        return self.toks[j] if j < len(self.toks) else Tok("eof", "", "?", 0)

    def next(self):
        t = self.peek()
        self.i += 1
        return t

    def accept(self, v):
        if self.peek().v == v:
            self.i += 1
            return True
        return False

    def expect(self, v):
        t = self.next()
        if t.v != v:
            raise ParseError("expected %s, got %s at %s:%d" % (v, t.v, t.f, t.l))
        return t

    def skip_balanced(self):
        """skip a () [] or {} group starting at the current token"""
        o = self.peek().v
        c = {"(": ")", "[": "]", "{": "}"}[o]
        depth = 0
        while True:
            t = self.next()
            if t.k == "eof":
                return
            if t.v == o:
                depth += 1
            elif t.v == c:
                depth -= 1
                if depth == 0:
                    return

    def lookup(self, name):
        for s in reversed(self.scopes):
            if name in s:
                return s[name]
        return None

    def is_type_start(self, t=None):
        t = t or self.peek()
        if t.k != "id":
            return False
        if t.v in BASE_WORDS or t.v in QUALS or t.v in ("__declspec", "typedef"):
            return True
        return t.v in self.ctx.typedefs and self.lookup(t.v) is None

    def report(self, tok, cat, msg):
        if os.path.normcase(os.path.dirname(os.path.abspath(tok.f))) == os.path.normcase(GAME) \
                and not os.path.basename(tok.f).startswith("st_"):
            self.findings.append(Finding(tok, cat, msg))

    # -- declarations ----------------------------------------------------------------------------
    def decl_specs(self):
        """the type of a declaration's specifiers; (type, is_typedef)"""
        words, base, is_td = [], None, False
        while True:
            t = self.peek()
            if t.k != "id":
                break
            if t.v == "typedef":
                is_td = True
                self.i += 1
            elif t.v == "__declspec":
                self.i += 1
                self.skip_balanced()
            elif t.v in QUALS:
                self.i += 1
            elif t.v in ("struct", "union"):
                self.i += 1
                name = None
                if self.peek().k == "id":
                    name = self.next().v
                if self.peek().v == "{":
                    name = name or "anon%d" % id(t)
                    self.struct_body(name)
                base = T("struct", name=name)
            elif t.v == "enum":
                self.i += 1
                if self.peek().k == "id":
                    self.i += 1
                if self.peek().v == "{":
                    self.enum_body()
                base = T("S16")
            elif t.v in BASE_WORDS:
                words.append(t.v)
                self.i += 1
            elif t.v in self.ctx.typedefs and base is None and not words and self.lookup(t.v) is None:
                base = self.ctx.typedefs[t.v]
                self.i += 1
            else:
                break
        if base is None:
            base = words_type(words)
        return base, is_td

    def struct_body(self, name):
        fields = {}
        self.ctx.structs[name] = fields
        self.expect("{")
        while not self.accept("}"):
            if self.peek().k == "eof":
                return
            base, _ = self.decl_specs()
            while True:
                if self.peek().v == ":":           # unnamed bit-field
                    self.i += 1
                    self.cond_expr()
                else:
                    fname, ft = self.declarator(base)
                    if self.accept(":"):
                        self.cond_expr()
                    if fname:
                        fields[fname] = ft
                if not self.accept(","):
                    break
            self.expect(";")

    def enum_body(self):
        self.expect("{")
        val = 0
        while not self.accept("}"):
            name = self.next().v
            if self.accept("="):
                v = self.cond_expr()
                val = v.c if v.c is not None else val
            self.ctx.globals[name] = ("const", val)
            val += 1
            self.accept(",")

    def declarator(self, base):
        """returns (name, type)"""
        ptrs = 0
        while True:
            t = self.peek()
            if t.v == "*":
                ptrs += 1
                self.i += 1
            elif t.k == "id" and (t.v in QUALS or t.v in ("__cdecl", "cdecl")):
                self.i += 1
            elif t.v == "__declspec":
                self.i += 1
                self.skip_balanced()
            else:
                break
        name, inner = None, None
        if self.peek().v == "(" and not self.looks_like_params():
            self.i += 1
            inner_start = self.i
            depth = 1
            while depth:                         # find the inner declarator's extent
                t = self.next()
                if t.v == "(":
                    depth += 1
                elif t.v == ")":
                    depth -= 1
            inner = (inner_start, self.i - 1)
        elif self.peek().k == "id" and not self.is_type_start():
            name = self.next().v
        typ = base
        for _ in range(ptrs):
            typ = T("ptr", typ)
        suffixes = []
        while True:
            if self.peek().v == "[":
                self.i += 1
                if self.peek().v != "]":
                    self.cond_expr()
                self.expect("]")
                suffixes.append(("arr", None))
            elif self.peek().v == "(":
                suffixes.append(("func", self.param_list()))
            else:
                break
        for kind, ps in reversed(suffixes):
            typ = T("arr", typ) if kind == "arr" else T("func", typ, params=ps)
        if inner:
            save = self.i
            self.i = inner[0]
            sub_toks = self.toks
            name, typ = self.declarator(typ)
            self.i = save
            del sub_toks
        return name, typ

    def looks_like_params(self):
        t = self.peek(1)
        return t.v == ")" or self.is_type_start(t)

    def param_list(self):
        self.expect("(")
        ps = []
        if self.accept(")"):
            return ps
        while True:
            if self.accept("..."):
                ps.append(None)
            else:
                base, _ = self.decl_specs()
                name, t = self.declarator(base)
                if t.kind == "void" and name is None:
                    pass
                else:
                    if t.kind == "arr":
                        t = T("ptr", t.sub)
                    ps.append((name, t))
            if not self.accept(","):
                break
        self.expect(")")
        return ps

    def initializer(self):
        if self.peek().v == "{":
            self.skip_balanced()
        else:
            self.assign_expr()

    def external(self):
        """one top-level declaration or function definition"""
        if self.accept(";"):
            return
        if self.peek().v == "__pragma":
            self.i += 1
            self.skip_balanced()
            return
        base, is_td = self.decl_specs()
        if self.accept(";"):
            return
        while True:
            name, t = self.declarator(base)
            if is_td:
                if name:
                    self.ctx.typedefs[name] = t
            elif name:
                self.ctx.globals[name] = t
                if t.kind == "func" and self.peek().v == "{":
                    self.function(name, t)
                    return
                if t.kind == "func" and self.peek().k == "id":   # K&R parameter declarations
                    while self.peek().v != "{":
                        self.next()
                    self.function(name, t)
                    return
            if self.accept("="):
                self.initializer()
            if not self.accept(","):
                break
        self.expect(";")

    # -- functions and statements ----------------------------------------------------------------
    def function(self, name, ft):
        scope = {}
        for p in ft.params or []:
            if p and p[0]:
                scope[p[0]] = p[1]
        self.scopes.append(scope)
        self.ret = ft.sub
        self.fname = name
        try:
            self.compound()
        finally:
            self.scopes.pop()
            self.ret = None

    def compound(self):
        self.expect("{")
        self.scopes.append({})
        try:
            while not self.accept("}"):
                if self.peek().k == "eof":
                    raise ParseError("eof in block")
                self.statement()
        finally:
            self.scopes.pop()

    def local_decl(self):
        base, is_td = self.decl_specs()
        if self.accept(";"):
            return
        while True:
            name, t = self.declarator(base)
            if is_td:
                self.ctx.typedefs[name] = t
            elif name:
                self.scopes[-1][name] = t
            if self.accept("="):
                if self.peek().v == "{":
                    self.skip_balanced()
                else:
                    tok = self.peek()
                    v = self.assign_expr()
                    self.convert(v, t, tok, "initialiser of %s" % name)
            if not self.accept(","):
                break
        self.expect(";")

    def statement(self):
        t = self.peek()
        start = self.i
        try:
            self._statement()
        except ParseError as e:
            # resynchronise at the end of the statement
            self.resyncs.append(str(e))
            self.i = start
            depth = 0
            while True:
                x = self.next()
                if x.k == "eof":
                    return
                if x.v in "({[":
                    depth += 1
                elif x.v in ")}]":
                    depth -= 1
                    if depth < 0:
                        self.i -= 1
                        return
                elif x.v == ";" and depth == 0:
                    return

    def _statement(self):
        t = self.peek()
        v = t.v
        if v == "{":
            self.compound()
        elif v == ";":
            self.i += 1
        elif v == "if":
            self.i += 1
            self.expect("(")
            self.expr()
            self.expect(")")
            self.statement()
            if self.accept("else"):
                self.statement()
        elif v == "while":
            self.i += 1
            self.expect("(")
            self.expr()
            self.expect(")")
            self.statement()
        elif v == "do":
            self.i += 1
            self.statement()
            self.expect("while")
            self.expect("(")
            self.expr()
            self.expect(")")
            self.expect(";")
        elif v == "for":
            self.i += 1
            self.expect("(")
            if not self.accept(";"):
                if self.is_type_start():
                    self.local_decl()
                else:
                    self.expr()
                    self.expect(";")
            if not self.accept(";"):
                self.expr()
                self.expect(";")
            if self.peek().v != ")":
                self.expr()
            self.expect(")")
            self.statement()
        elif v == "switch":
            self.i += 1
            self.expect("(")
            tok = self.peek()
            sv = self.expr()
            self.consume(sv, tok, "switch")
            self.expect(")")
            self.statement()
        elif v == "case":
            self.i += 1
            self.cond_expr()
            self.expect(":")
        elif v == "default":
            self.i += 1
            self.expect(":")
        elif v in ("break", "continue"):
            self.i += 1
            self.expect(";")
        elif v == "goto":
            self.i += 2
            self.expect(";")
        elif v == "return":
            self.i += 1
            if not self.accept(";"):
                tok = self.peek()
                rv = self.expr()
                if self.ret is not None:
                    self.convert(rv, self.ret, tok, "return value")
                self.expect(";")
        elif v == "__asm":
            self.i += 1
            if self.peek().v == "{":
                self.skip_balanced()
            else:
                while self.peek().v not in (";", "}"):
                    self.i += 1
        elif t.k == "id" and self.peek(1).v == ":" and self.lookup(v) is None:
            self.i += 2                          # a label
        elif self.is_type_start():
            self.local_decl()
        else:
            self.expr()
            self.expect(";")

    # -- expressions ---------------------------------------------------------------------------
    def expr(self):
        v = self.assign_expr()
        while self.accept(","):
            v = self.assign_expr()
        return v

    def assign_expr(self):
        tok = self.peek()
        lhs = self.cond_expr()
        op = self.peek().v
        if op in ("=", "+=", "-=", "*=", "/=", "%=", "<<=", ">>=", "&=", "|=", "^="):
            self.i += 1
            rtok = self.peek()
            rhs = self.assign_expr()
            if op == "=":
                self.convert(rhs, lhs.t, rtok, "assignment")
            else:
                res = self.binary(op[:-1], lhs, rhs, tok)
                self.convert(res, lhs.t, rtok, "compound assignment %s" % op)
            return V(lhs.t, tok=tok)
        return lhs

    def cond_expr(self):
        tok = self.peek()
        c = self.binop_expr(0)
        if self.accept("?"):
            a = self.expr()
            self.expect(":")
            b = self.cond_expr()
            if is_int(a.t) and is_int(b.t):
                k = tc_common(promote(a.k), promote(b.k))
                risk = a.risk or b.risk
                return V(T(k), risk=risk, why=a.why or b.why, tok=tok)
            return V(a.t if a.t.kind != "?" else b.t, tok=tok)
        return c

    PREC = [("||",), ("&&",), ("|",), ("^",), ("&",), ("==", "!="), ("<", ">", "<=", ">="),
            ("<<", ">>"), ("+", "-"), ("*", "/", "%")]

    def binop_expr(self, level):
        if level == len(self.PREC):
            return self.cast_expr()
        tok = self.peek()
        lhs = self.binop_expr(level + 1)
        while self.peek().v in self.PREC[level]:
            op = self.next().v
            rhs = self.binop_expr(level + 1)
            lhs = self.binary(op, lhs, rhs, tok)
        return lhs

    def cast_expr(self):
        if self.peek().v == "(" and self.is_type_start(self.peek(1)):
            tok = self.next()
            base, _ = self.decl_specs()
            _, t = self.declarator(base)
            self.expect(")")
            if self.peek().v == "{":             # compound literal
                self.skip_balanced()
                return V(t, tok=tok)
            v = self.cast_expr()
            if is_int(t) and is_int(v.t):
                c = v.c
                if c is not None:
                    c = wrap_to(t.kind, c)
                if INT_RANK[t.kind] >= 3 and v.risk:
                    self.report(tok, v.risk, "(%s) cast widens a 16-bit result Turbo C wraps: %s"
                                % (t.kind, v.why))
                # a cast to 8/16 bits truncates in both compilers
                return V(t, c=c, risk=None if INT_RANK[t.kind] <= 2 else v.risk, tok=tok)
            return V(t, tok=tok)
        return self.unary_expr()

    def unary_expr(self):
        tok = self.peek()
        v = tok.v
        if v in ("++", "--"):
            self.i += 1
            x = self.unary_expr()
            return V(x.t, tok=tok)
        if v == "sizeof":
            self.i += 1
            if self.peek().v == "(" and self.is_type_start(self.peek(1)):
                self.i += 1
                base, _ = self.decl_specs()
                self.declarator(base)
                self.expect(")")
            else:
                self.unary_expr()
            return V(T("SZ"), tok=tok)
        if v in ("-", "+", "~", "!", "*", "&"):
            self.i += 1
            x = self.cast_expr()
            if v == "*":
                return V(deref(x.t), tok=tok)
            if v == "&":
                return V(T("ptr", x.t), tok=tok)
            if v == "!":
                return V(T("S16"), c=(None if x.c is None else int(not x.c)), tok=tok)
            if not is_int(x.t):
                return V(x.t if x.t.kind == "float" else UNK, tok=tok)
            k = promote(x.k)
            if v == "+":
                return V(T(k), c=x.c, risk=x.risk, why=x.why, tok=tok)
            if x.c is not None:
                c = -x.c if v == "-" else ~x.c
                if k == "U16":
                    c &= 0xFFFF
                elif k == "U32":
                    c &= 0xFFFFFFFF
                return V(T(k), c=c, tok=tok)
            risk = x.risk
            why = x.why
            if k == "U16" or (v == "~" and x.k == "U8"):
                risk, why = "wrap", "%s of a %s" % (v, x.k)
            return V(T(k), risk=risk, why=why, tok=tok)
        return self.postfix_expr()

    def postfix_expr(self):
        x = self.primary()
        while True:
            t = self.peek()
            if t.v == "[":
                self.i += 1
                self.expr()
                self.expect("]")
                x = V(deref(x.t), tok=t)
            elif t.v == "(":
                x = self.call(x, t)
            elif t.v in (".", "->"):
                self.i += 1
                name = self.next().v
                st = x.t if t.v == "." else deref(x.t)
                x = V(self.field(st, name), tok=t)
            elif t.v in ("++", "--"):
                self.i += 1
                x = V(x.t, tok=t)
            else:
                return x

    def field(self, st, name):
        if st.kind == "struct" and st.name in self.ctx.structs:
            f = self.ctx.structs[st.name].get(name)
            if f is not None:
                return f
        return UNK

    def call(self, fv, tok):
        ft = fv.t
        if ft.kind == "ptr":
            ft = ft.sub
        self.expect("(")
        args = []
        if not self.accept(")"):
            while True:
                atok = self.peek()
                args.append((atok, self.assign_expr()))
                if not self.accept(","):
                    break
            self.expect(")")
        if ft.kind != "func":
            return V(UNK, tok=tok)
        for n, (atok, a) in enumerate(args):
            ps = ft.params or []
            if n < len(ps) and ps[n] is not None:
                self.convert(a, ps[n][1], atok, "argument %d" % (n + 1))
        return V(ft.sub, tok=tok)

    def primary(self):
        t = self.next()
        if t.k == "num":
            return V(*num_const(t.v), tok=t)
        if t.k == "chr":
            return V(T("S16"), c=char_value(t.v), tok=t)
        if t.k == "str":
            while self.peek().k == "str":
                self.i += 1
            return V(T("ptr", T("S8")), tok=t)
        if t.v == "(":
            v = self.expr()
            self.expect(")")
            return v
        if t.k == "id":
            d = self.lookup(t.v)
            if isinstance(d, tuple) and d[0] == "const":
                return V(T("S16"), c=d[1], tok=t)
            if isinstance(d, T):
                return V(d, tok=t)
            return V(UNK, tok=t)
        raise ParseError("unexpected %s at %s:%d" % (t.v, t.f, t.l))

    # -- the rules -----------------------------------------------------------------------------
    def binary(self, op, a, b, tok):
        if op in ("&&", "||"):
            return V(T("S16"), tok=tok)
        if a.k == "SZ" or b.k == "SZ":           # size_t is unsigned in both compilers
            return V(T("S16") if op in ("==", "!=", "<", ">", "<=", ">=") else T("U16"), tok=tok)
        if not (is_int(a.t) and is_int(b.t)):
            if op in ("==", "!=", "<", ">", "<=", ">=") and "?" in (a.k, b.k):
                self.untyped += 1
                if os.environ.get("INTCHECK_DEBUG"):
                    print("untyped %s:%d %s %s %s" % (os.path.basename(tok.f), tok.l, a.k, op, b.k))
            if op in ("==", "!=", "<", ">", "<=", ">="):
                return V(T("S16"), tok=tok)
            if op == "-" and a.t.kind in ("ptr", "arr") and b.t.kind in ("ptr", "arr"):
                return V(T("S16"), tok=tok)
            if a.t.kind in ("ptr", "arr"):
                return V(T("ptr", a.t.sub), tok=tok)
            if b.t.kind in ("ptr", "arr"):
                return V(T("ptr", b.t.sub), tok=tok)
            return V(UNK, tok=tok)
        pa, pb = promote(a.k), promote(b.k)
        if op in ("<<", ">>"):
            k = pa
            if op == ">>":
                self.consume(a, tok, "right shift")
            c = None
            if a.c is not None and b.c is not None:
                c = wrap_to(k, a.c << b.c if op == "<<" else a.c >> b.c)
            risk, why = a.risk, a.why
            if op == "<<" and INT_RANK[k] == 2 and c is None:
                risk, why = "wrap", "16-bit left shift of %s" % a.k
            return V(T(k), c=c, risk=risk if op == "<<" else None, why=why, tok=tok)
        k = tc_common(pa, pb)
        if op in ("==", "!=", "<", ">", "<=", ">="):
            self.compare(op, a, b, k, tok)
            return V(T("S16"), tok=tok)
        if k in ("U32", "S32"):
            for x in (a, b):
                if x.risk:
                    self.report(tok, x.risk, "a 16-bit result Turbo C wraps meets a 32-bit "
                                "operand of %s: %s" % (op, x.why))
            c = None
            if a.c is not None and b.c is not None:
                c = const_op(op, a.c, b.c, k)
            return V(T(k), c=c, tok=tok)
        # 16-bit arithmetic
        if op in ("/", "%"):
            self.consume(a, tok, "operand of %s" % op)
            self.consume(b, tok, "operand of %s" % op)
            if k == "U16":
                self.mixed(a, b, op, tok)
        c = None
        if a.c is not None and b.c is not None:
            c = const_op(op, a.c, b.c, k)
        risk, why = a.risk or b.risk, a.why or b.why
        if c is None:
            if op == "-" and k == "U16":
                risk, why = "wrap", "16-bit unsigned difference %s - %s" % (a.k, b.k)
            elif op in ("*", "+") and not (a.c is not None and b.c is not None):
                small = (op == "+" and k == "S16") or (op == "*" and k == "S16" and
                                                         (a.k in ("U8", "S8") and b.k in ("U8", "S8")))
                if not small:
                    risk, why = "wrap", "16-bit %s %s %s %s" % ("product" if op == "*" else "sum", a.k, op, b.k)
            elif op in ("&",):
                # a mask keeps the value within 16 bits in both compilers if it is a small constant
                for x in (a, b):
                    if x.c is not None and 0 <= x.c <= 0x7FFF:
                        risk = None
            if k == "U16" and op in ("+", "-", "*", "&", "|", "^") and signed_operand(a, b):
                if op not in ("&",) or not any(x.c is not None and 0 <= x.c <= 0x7FFF for x in (a, b)):
                    risk = risk or "mixed"
                    why = why or "unsigned/signed mix %s %s %s" % (a.k, op, b.k)
        return V(T(k), c=c, risk=risk, why=why, tok=tok)

    def mixed(self, a, b, op, tok):
        for x, y in ((a, b), (b, a)):
            if x.c is None and promote(x.k) == "S16" and x.k != "U8":
                self.report(tok, "signed", "%s: Turbo C does it unsigned (the other operand is "
                            "%s), MSVC signed: a negative %s differs" % (op, y.k, x.k))

    def compare(self, op, a, b, k, tok):
        if k == "U16":
            for x, y in ((a, b), (b, a)):
                if x.c is not None and x.c < 0:
                    self.report(tok, "negconst", "%s against %d: Turbo C compares it as %d (unsigned), "
                                "MSVC as %d" % (op, x.c, x.c & 0xFFFF, x.c))
                elif x.c is None and promote(x.k) == "S16" and x.k != "U8":
                    self.report(tok, "signed", "%s of a signed %s with an unsigned %s%s: Turbo C "
                                "compares unsigned, MSVC signed" % (op, x.k, y.k,
                                                                    " constant" if y.c is not None else ""))
        for x in (a, b):
            if x.risk:
                self.report(tok, x.risk, "%s compares a value the compilers see differently: %s"
                            % (op, x.why))

    def consume(self, v, tok, what):
        if v.risk:
            self.report(tok, v.risk, "%s takes a value the compilers see differently: %s" % (what, v.why))

    def convert(self, v, t, tok, what):
        if t is None or not is_int(t) or not is_int(v.t):
            return
        if INT_RANK[t.kind] >= 3 and v.risk and INT_RANK[promote(v.k)] <= 2:
            self.report(tok, v.risk, "%s widens to %s a 16-bit result Turbo C wraps: %s"
                        % (what, t.kind, v.why))


def signed_operand(a, b):
    for x in (a, b):
        if x.c is not None:
            if x.c < 0:
                return True
        elif promote(x.k) == "S16" and x.k != "U8":
            return True
    return False


def deref(t):
    if t.kind in ("ptr", "arr"):
        return t.sub
    return UNK


def words_type(words):
    s = set(words)
    if "void" in s:
        return VOID
    if "float" in s or "double" in s:
        return T("float")
    uns = "unsigned" in s
    if "char" in s:
        return T("U8" if uns else "S8")
    if "long" in s or "__int32" in s:
        return T("U32" if uns else "S32")
    if "__int64" in s:
        return T("?")
    if "short" in s or "int" in s or "signed" in s or uns or "__int16" in s:
        return T("U16" if uns else "S16")
    if "_Bool" in s:
        return T("U8")
    return UNK


def wrap_to(k, c):
    bits = {"S8": 8, "U8": 8, "S16": 16, "U16": 16, "S32": 32, "U32": 32}[k]
    c &= (1 << bits) - 1
    if k[0] == "S" and c >= 1 << (bits - 1):
        c -= 1 << bits
    return c


def const_op(op, a, b, k):
    try:
        r = {"+": a + b, "-": a - b, "*": a * b, "/": int(a / b) if b else None,
             "%": a % b if b else None, "&": a & b, "|": a | b, "^": a ^ b}[op]
    except KeyError:
        return None
    return None if r is None else wrap_to(k, r)


def num_const(s):
    m = re.match(r"(0[xX][0-9a-fA-F]+|\d+)([uUlL]*)$", s)
    if not m:
        return T("float"), None
    body, suf = m.group(1), m.group(2).lower()
    hexoct = body.lower().startswith("0x") or (len(body) > 1 and body[0] == "0")
    v = int(body, 16) if body.lower().startswith("0x") else int(body, 8) if hexoct else int(body)
    if "l" in suf:
        return T("U32" if "u" in suf else "S32"), v
    if "u" in suf:
        return T("U16" if v <= 0xFFFF else "U32"), v
    if v <= 0x7FFF:
        return T("S16"), v
    if hexoct and v <= 0xFFFF:
        return T("U16"), v
    if v <= 0x7FFFFFFF:
        return T("S32"), v
    return T("U32"), v


def char_value(s):
    s = s.lstrip("L")[1:-1]
    if s.startswith("\\"):
        esc = {"n": 10, "t": 9, "r": 13, "0": 0, "\\": 92, "'": 39, '"': 34, "a": 7, "b": 8, "f": 12, "v": 11}
        if s[1] == "x":
            return int(s[2:], 16)
        if s[1].isdigit():
            return int(s[1:], 8)
        return esc.get(s[1], 0)
    return ord(s[0]) if s else 0


# ---------------------------------------------------------------------------------------------

class Ctx:
    def __init__(self):
        self.typedefs = {"int8_t": T("S8"), "uint8_t": T("U8"), "int16_t": T("S16"),
                         "uint16_t": T("U16"), "int32_t": T("S32"), "uint32_t": T("U32"),
                         "size_t": T("SZ"), "bool": T("U8"), "BOOL": T("S16")}
        self.structs = {}
        self.globals = {}
        # the C library's functions (their headers are not parsed): int and size_t results
        for f in ("abs", "strcmp", "memcmp", "stricmp", "strncmp", "_fstrcmp", "_fmemcmp", "toupper",
                  "tolower", "isdigit", "isalpha", "isspace", "atoi", "read", "write", "open", "close",
                  "creat", "_creat", "sprintf", "printf"):
            self.globals[f] = T("func", T("S16"), params=None)
        for f in ("strlen", "_fstrlen"):
            self.globals[f] = T("func", T("SZ"), params=None)


def preprocess(src):
    env = B.msvc_env()
    flags = [B.tool(env, "cl"), "/nologo", "/E", "/TC", "/FI" + os.path.join(B.PORT, "include", "port_pre.h"),
             "/DPORT_GAME=1", "/DPORT=1", "/D_CRT_SECURE_NO_WARNINGS", "/I" + os.path.join(B.PORT, "include"),
             "/I" + GAME, "/I" + os.path.join(B.SDL, "include"), src]
    r = subprocess.run(flags, env=env, capture_output=True, text=True)
    return r.stdout


def game_tokens(text):
    """the tokens of the game's own files (system headers dropped)"""
    toks = tokenize(text)
    out = []
    for t in toks:
        d = os.path.normcase(os.path.dirname(os.path.abspath(t.f)))
        if d in GAME_DIRS:
            out.append(t)
    return out


def check(src):
    toks = game_tokens(preprocess(src))
    ctx = Ctx()
    p = Parser(toks, ctx)
    errors = 0
    while p.peek().k != "eof":
        start = p.i
        try:
            p.external()
        except ParseError as e:
            errors += 1
            p.i = max(start + 1, p.i)
            depth = 0
            while p.peek().k != "eof":          # skip to the end of the declaration
                t = p.next()
                if t.v in "({[":
                    depth += 1
                elif t.v in ")}]":
                    depth -= 1
                elif depth <= 0 and t.v in (";", "}"):
                    break
    if os.environ.get("INTCHECK_DEBUG"):
        for r in p.resyncs:
            print("resync", r)
    print("%s: %d statements skipped, %d comparisons untyped" % (os.path.basename(src), len(p.resyncs),
                                                                 p.untyped), file=sys.stderr)
    return p.findings, errors


def main():
    names = sys.argv[1:]
    srcs = []
    for f in sorted(os.listdir(GAME)):
        if not f.endswith(".c") or f in B.SKIP or f.startswith(B.SKIP_PREFIX):
            continue
        if names and os.path.splitext(f)[0] not in names:
            continue
        srcs.append(os.path.join(GAME, f))
    total = 0
    seen = set()
    for src in srcs:
        found, errs = check(src)
        lines = io_lines(src)
        for fd in sorted(found, key=lambda x: (x.f, x.l)):
            key = (os.path.basename(fd.f), fd.l, fd.msg)
            if key in seen:
                continue
            seen.add(key)
            total += 1
            text = lines.get(os.path.normcase(os.path.abspath(fd.f)), {}).get(fd.l, "").strip()
            print("%s:%d: [%s] %s\n    %s" % (os.path.basename(fd.f), fd.l, fd.cat, fd.msg, text))
        if errs:
            print("%s: %d declarations not understood (skipped)" % (os.path.basename(src), errs),
                  file=sys.stderr)
    print("%d sites" % total)


_LINES = {}


def io_lines(src):
    key = os.path.normcase(os.path.abspath(src))
    if key not in _LINES:
        with open(src, encoding="latin-1") as f:
            _LINES[key] = dict(enumerate(f.read().splitlines(), 1))
    return {key: _LINES[key]}


if __name__ == "__main__":
    main()
