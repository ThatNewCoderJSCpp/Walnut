import re, sys, json, os

HIDDEN_NS = {"detail", "details", "internal", "impl", "native", "extend"}

def strip_code(src):
    out = []
    i, n = 0, len(src)
    while i < n:
        c = src[i]
        if src.startswith("//", i):
            j = src.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i)); i = j; continue
        if src.startswith("/*", i):
            j = src.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r"[^\n]", " ", src[i:j])); i = j; continue
        if c == '"' or (c == "'" and i + 2 < n and (src[i+2] == "'" or src[i+1] == "\\")):
            q = c; j = i + 1
            while j < n and src[j] != q:
                if src[j] == "\\": j += 1
                j += 1
            j += 1
            out.append(q + "_" * max(0, j - i - 2) + q); i = j; continue
        out.append(c); i += 1
    return "".join(out)

DECL_START = re.compile(r"^\s*(?:(?:public|private|protected|hidden|hoist|export|inline|static|constexpr|consteval|virtual|override|pure|async|unsafe|const|final|explicit|friend|nodiscard|extern)\s+)*(function\b|operator\s*\(|constructor\b|destructor\b|class\b|struct\b|enum\b|union\b|concept\b|using\b|typedef\b|alias\b)")
FIELD = re.compile(r"^\s*((?:static\s+|constexpr\s+|const\s+|inline\s+|hoist\s+|final\s+)*)([A-Za-z_][\w:<>,\s\*&\[\]]*?):\s*([A-Za-z_]\w*)\s*(=[^;]*)?;\s*$")

def extract(path):
    return extract_text(open(path).read())

def extract_text(raw, macros_in=None):
    macros = {} if macros_in is None else macros_in
    if macros_in is None:
        out_lines = []
        cur = None
        for ln in raw.split("\n"):
            m = re.match(r"^#define\s+(\w+)\(\s*(\w*)\s*\)\s*\\\s*$", ln)
            if m:
                cur = [m.group(1), m.group(2), []]
                out_lines.append("")
                continue
            if cur is not None:
                body = ln[:-1] if ln.rstrip().endswith("\\") else ln
                cur[2].append(body.rstrip().rstrip("\\"))
                out_lines.append("")
                if not ln.rstrip().endswith("\\"):
                    macros[cur[0]] = (cur[1], "\n".join(cur[2]))
                    cur = None
                continue
            out_lines.append(ln)
        raw = "\n".join(out_lines)
    src = strip_code(raw)
    rawlines = raw.split("\n")
    lines = src.split("\n")
    stack = []
    items = []
    pending_template = None
    access_default = {"class": "private", "struct": "public", "union": "public", "enum": "public", "namespace": "public"}
    i = 0
    while i < len(lines):
        line = lines[i]
        s = line.strip()
        if not s:
            i += 1; continue
        top = stack[-1] if stack else None
        in_body = any(f["kind"] in ("function", "block") for f in stack)
        hidden = any(f["kind"] == "namespace" and f["name"] in HIDDEN_NS for f in stack) or any(f.get("hidden") for f in stack)
        m_mac = re.match(r"^(\w+)\(\s*(\w*)\s*\)\s*;?\s*$", s)
        if m_mac and m_mac.group(1) in macros and top and top["kind"] in ("class", "struct", "union") and not hidden and top.get("access", "public") == "public":
            param, body = macros[m_mac.group(1)]
            if param: body = re.sub(r"\b" + re.escape(param) + r"\b", m_mac.group(2), body)
            ctx = "::".join(f["name"] for f in stack if f["kind"] in ("namespace", "class", "struct", "union", "enum"))
            for sub in extract_text("class __Macro {\npublic:\n" + body + "\n}", macros):
                if sub["ctx"].startswith("__Macro"):
                    sub = dict(sub); sub["ctx"] = ctx + sub["ctx"][len("__Macro"):]; sub["line"] = i + 1
                    items.append(sub)
            i += 1; continue
        m_acc = re.match(r"^(public|private|protected)\s*:\s*$", s)
        if m_acc and top and top["kind"] in ("class", "struct", "union"):
            top["access"] = m_acc.group(1); i += 1; continue
        if not in_body and re.match(r"^template\s*<", s):
            buf = s; j = i
            depth = buf.count("<") - buf.count(">")
            while depth > 0 and j + 1 < len(lines):
                j += 1; buf += " " + lines[j].strip(); depth = buf.count("<") - buf.count(">")
            pending_template = buf
            rest_line = None
            i = j + 1
            continue
        if not in_body and re.match(r"^requires\b", s) and pending_template is not None:
            pending_template += " " + s
            i += 1; continue
        kind = None; name = None
        m_ns = re.match(r"^(?:hoist\s+|export\s+|hidden\s+)*namespace\s+([\w:]+)", s)
        m_dec = DECL_START.match(line)
        start = i
        if not in_body and (m_ns or m_dec):
            buf = line; j = i
            one_line = bool(m_dec) and m_dec.group(1).strip() in ("concept", "using", "typedef", "alias")
            while not one_line and not re.search(r"[{;]", buf) and j + 1 < len(lines) and j - i < 12:
                j += 1; buf += "\n" + lines[j]
            sig_end = min([p for p in (buf.find("{"), buf.find(";")) if p >= 0] or [len(buf)])
            rawbuf = "\n".join(rawlines[i:j+1])
            sig = " ".join(rawbuf[:sig_end].split()) if len(rawbuf) == len(buf) else " ".join(buf[:sig_end].split())
            visible = (not hidden) and (not top or top.get("access", "public") == "public") and not re.match(r"^(?:\w+\s+)*hidden\s", s)
            if m_ns:
                kind = "namespace"; name = m_ns.group(1)
                if re.match(r"^(?:\w+\s+)*hidden\s", s): visible = False
            else:
                k = m_dec.group(1)
                kind = "operator" if k.startswith("operator") else k
                if kind in ("class", "struct", "enum", "union", "concept"):
                    mm = re.search(r"\b(?:class|struct|enum(?:\s+class)?|union|concept)\s+([A-Za-z_]\w*)", sig)
                    name = mm.group(1) if mm else "?"
                elif kind == "function":
                    mm = re.search(r"\bfunction\s+([A-Za-z_~]\w*)", sig)
                    name = mm.group(1) if mm else "?"
                elif kind == "operator":
                    mm = re.search(r"operator\s*\(\s*(.*?)\s*\)\s*function", sig)
                    opn = mm.group(1) if mm else "?"
                    name = "operator" + (" " + opn if opn[:1].isalpha() or opn[:1] == "_" else opn)
                elif kind in ("constructor", "destructor"):
                    name = kind
                else:
                    mm = re.search(r"\b(?:using|typedef|alias)\s+([A-Za-z_]\w*)\s*=", sig)
                    name = mm.group(1) if mm else None
            ctx = [f["name"] for f in stack if f["kind"] in ("namespace", "class", "struct", "union", "enum")]
            if kind != "namespace" and visible and name and not name.startswith("_"):
                items.append({"kind": kind, "name": name, "ctx": "::".join(ctx), "sig": sig, "template": pending_template, "line": i + 1})
            pending_template = None
            opened = buf[:sig_end + 1].endswith("{") if sig_end < len(buf) else False
            scope_kind = {"namespace": "namespace", "class": "class", "struct": "struct", "union": "union", "enum": "enum"}.get(kind, "function")
            for jj in range(i, j + 1):
                pass
            text = "\n".join(lines[i:j+1])
            first = text.find("{")
            semi = text.find(";")
            if first >= 0 and (semi < 0 or first < semi):
                frame = {"kind": scope_kind, "name": name, "depth": 1, "hidden": not visible and kind in ("class", "struct", "union", "enum", "namespace")}
                if scope_kind in access_default:
                    frame["access"] = access_default[scope_kind]
                stack.append(frame)
                remaining = text[first + 1:]
                for ch in remaining:
                    if ch == "{": stack[-1]["depth"] += 1
                    elif ch == "}":
                        stack[-1]["depth"] -= 1
                        if stack[-1]["depth"] == 0: stack.pop()
                        if not stack: break
            i = j + 1
            continue
        if not in_body and top and top["kind"] in ("class", "struct", "union") and top.get("access") == "public" and not hidden:
            mf = FIELD.match(line)
            if mf and "(" not in mf.group(2):
                ctx = [f["name"] for f in stack if f["kind"] in ("namespace", "class", "struct", "union", "enum")]
                if not mf.group(3).startswith("_"):
                    items.append({"kind": "field", "name": mf.group(3), "ctx": "::".join(ctx), "sig": " ".join(rawlines[i].strip().rstrip(";").split()), "template": None, "line": i + 1})
        if not in_body and top and top["kind"] == "namespace" and not hidden:
            mv = re.match(r"^\s*((?:hoist\s+|export\s+)?(?:constexpr|const|static|inline)\s+.*?):\s*([A-Za-z_]\w*)\s*=", line) or re.match(r"^\s*((?:hoist\s+|export\s+)?[A-Za-z_][\w:<>, \*&]*?):\s*([A-Za-z_]\w*)\s*(?:=[^;]*|\{[^;]*\})?;\s*$", line)
            if mv:
                ctx = [f["name"] for f in stack if f["kind"] in ("namespace", "class", "struct", "union", "enum")]
                items.append({"kind": "constant", "name": mv.group(2), "ctx": "::".join(ctx), "sig": " ".join(rawlines[i].strip().rstrip(";").split()), "template": None, "line": i + 1})
        if not in_body and top and top["kind"] == "enum" and not hidden:
            pass
        m_ext = re.match(r'^\s*extern\s+"C(\+\+)?"', line)
        if m_ext and "{" in line:
            stack.append({"kind": "block", "name": "extern", "depth": line.count("{") - line.count("}"), "hidden": True})
            if stack[-1]["depth"] <= 0: stack.pop()
            i += 1
            continue
        for ch in line:
            if ch == "{":
                if stack: stack[-1]["depth"] += 1
                if m_ext or not stack or stack[-1]["kind"] not in ("namespace",):
                    pass
            elif ch == "}":
                if stack:
                    stack[-1]["depth"] -= 1
                    if stack[-1]["depth"] == 0: stack.pop()
        if re.match(r"^safe\s*\(", s) and "{" in line and not stack:
            pass
        i += 1
    return items
