import re, sys, os, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from library_api import extract

MARK = "## Reference"

def split_top(s, sep=","):
    out, depth, cur = [], 0, ""
    for ch in s:
        if ch in "<([{": depth += 1
        elif ch in ">)]}": depth -= 1
        if ch == sep and depth == 0:
            out.append(cur.strip()); cur = ""
        else:
            cur += ch
    if cur.strip(): out.append(cur.strip())
    return out

def paren_span(s, start):
    depth = 0
    for k in range(start, len(s)):
        if s[k] == "(": depth += 1
        elif s[k] == ")":
            depth -= 1
            if depth == 0: return start, k
    return start, len(s)

def template_params(t):
    if not t: return ""
    m = re.match(r"template\s*<(.*)>", t.split(" requires ")[0].strip())
    if not m: return ""
    names = []
    for p in split_top(m.group(1)):
        p = p.split("=")[0].strip()
        p = re.sub(r"\.\.\.", "", p)
        w = p.split()
        if w: names.append(w[-1] + ("..." if "..." in m.group(1) and p.startswith("typename...") else ""))
    return "<" + ", ".join(names) + ">" if names else ""

def parse_callable(it):
    sig = it["sig"]
    sig = re.sub(r'\s+as\s+"[^"]*"', "", sig)
    if re.search(r"=\s*delete\b", sig): return None
    if it["kind"] == "operator":
        m = re.search(r"operator\s*\((.*?)\)\s*function\s*\(", sig)
        if not m: return None
        a, b = paren_span(sig, m.end() - 1)
    elif it["kind"] == "constructor":
        k = sig.find("constructor")
        a, b = paren_span(sig, sig.find("(", k))
    else:
        m = re.search(r"\bfunction\s+[~\w]+\s*(<[^()]*>)?\s*\(", sig)
        if not m: return None
        a, b = paren_span(sig, m.end() - 1)
    params = split_top(sig[a + 1:b])
    receiver = None
    if params and re.search(r"\bself\b", params[0]) and ":" not in params[0]:
        receiver = params.pop(0)
    rest = sig[b + 1:]
    ret = ""
    mr = re.search(r"->\s*(.*)$", rest)
    if mr:
        ret = re.split(r"\s+(?:requires|noexcept)\b", mr.group(1))[0].strip()
        ret = re.sub(r"\s*=\s*default$", "", ret)
    if it["kind"] == "operator" and not ret and it["name"].startswith("operator "):
        ret = it["name"][len("operator "):]
        mr = True
    if it["kind"] == "constructor": ret = ""
    elif not mr: ret = "void" if it["kind"] != "operator" else ""
    head = sig[:a]
    static = bool(re.search(r"\bstatic\b", head))
    return {"params": params, "ret": ret, "static": static, "receiver": receiver}

def esc(s):
    return s.replace("|", "\\|")

def code(s):
    s = s.strip()
    if not s: return ""
    if "`" in s: return "``" + esc(s) + "``"
    return "`" + esc(s) + "`"

def enum_values(path, line):
    lines = open(path).read().split("\n")[line - 1:]
    text = "\n".join(lines)
    a = text.find("{")
    if a < 0: return []
    depth = 0
    for k in range(a, len(text)):
        if text[k] == "{": depth += 1
        elif text[k] == "}":
            depth -= 1
            if depth == 0: break
    body = re.sub(r"//.*", "", text[a + 1:k])
    vals = []
    for part in split_top(body):
        part = part.strip()
        if not part: continue
        vals.append(part.split("=")[0].strip())
    return vals

DEFAULTS = {
    "operator==": "True when the two are equal",
    "operator!=": "True when the two differ",
    "operator<": "True when this one comes before the other",
    "operator<=": "True when this one comes before the other or equals it",
    "operator>": "True when this one comes after the other",
    "operator>=": "True when this one comes after the other or equals it",
    "operator+=": "`a += b` is `a = a + b`",
    "operator-=": "`a -= b` is `a = a - b`",
    "operator*=": "`a *= b` is `a = a * b`",
    "operator/=": "`a /= b` is `a = a / b`",
    "operator%=": "`a %= b` is `a = a % b`",
    "operator&=": "`a &= b` is `a = a & b`",
    "operator|=": "`a \\|= b` is `a = a \\| b`",
    "operator^=": "`a ^= b` is `a = a ^ b`",
    "operator<<=": "`a <<= b` is `a = a << b`",
    "operator>>=": "`a >>= b` is `a = a >> b`",
}


SI = {"LengthUnit": "m", "MassUnit": "kg", "TimeUnit": "s", "CurrentUnit": "A", "TemperatureUnit": "K", "TemperatureIntervalUnit": "K", "TemperaturePointUnit": "K", "AmountUnit": "mol", "LuminousUnit": "cd", "AngleUnit": "rad",
      "FrequencyUnit": "Hz", "ActivityUnit": "Bq", "VelocityUnit": "m/s", "AccelerationUnit": "m/s²", "AngularVelocityUnit": "rad/s", "AreaUnit": "m²", "VolumeUnit": "m³", "Density2DUnit": "kg/m²", "Density3DUnit": "kg/m³",
      "MomentumUnit": "kg·m/s", "ImpulseUnit": "N·s", "ForceUnit": "N", "EnergyUnit": "J", "TorqueUnit": "N·m", "PowerUnit": "W", "PressureUnit": "Pa", "AbsorbedDoseUnit": "Gy", "EquivalentDoseUnit": "Sv", "ChargeUnit": "C",
      "VoltageUnit": "V", "ResistanceUnit": "Ω", "ConductanceUnit": "S", "CapacitanceUnit": "F", "InductanceUnit": "H", "MagneticFluxUnit": "Wb", "MassFlowRateUnit": "kg/s", "VolumeFlowRateUnit": "m³/s", "AreaFlowRateUnit": "m²/s",
      "MolarFlowRateUnit": "mol/s", "MolarityVolumeUnit": "mol/m³", "MolarityMassUnit": "mol/kg", "SpecificAreaUnit": "m²/kg", "SpecificVolumeUnit": "m³/kg", "DimensionlessUnit": ""}

def unit_text(ty, val):
    t = re.sub(r"^(?:static\s+)?(?:constexpr|const)\s+", "", ty).strip()
    if t not in SI: return ""
    m = re.match(r"^\{\s*([^,]+?)\s*,\s*([^}]+?)\s*\}$", val)
    if not m: return ""
    scale, offset = m.group(1), m.group(2)
    try:
        sc = float(scale); off = float(offset)
    except ValueError:
        return ""
    def fmt(x):
        if x == int(x) and abs(x) < 1e15: return str(int(x))
        return ("%.10g" % x).replace("e+", "e")
    sym = SI[t]
    if off:
        lead = "x" if sc == 1 else fmt(sc) + "·x"
        return "x of these is " + lead + (" + " if off > 0 else " − ") + fmt(abs(off)) + " " + sym
    return "Equal to " + fmt(sc) + ((" " + sym) if sym else "")

def load_desc(path):
    d = {}
    prefix = ""
    if os.path.exists(path):
        for line in open(path):
            line = line.rstrip("\n")
            if line.startswith("## "):
                prefix = line[3:].strip(); continue
            if not line.strip() or "\t" not in line: continue
            k, v = line.split("\t", 1)
            k = k.strip()
            if prefix and not k.startswith("std::") and not k.startswith("::"):
                k = prefix + "::" + k
            d[k.lstrip(":")] = v.strip()
    return d

def render(module, walh, desc, missing):
    items = extract(walh)
    types = {}
    for it in items:
        if it["kind"] in ("class", "struct", "union", "enum"):
            key = (it["ctx"] + "::" if it["ctx"] else "") + it["name"]
            types[key] = it
    order, groups = [], {}
    for it in items:
        if it["kind"] in ("class", "struct", "union"):
            key = (it["ctx"] + "::" if it["ctx"] else "") + it["name"]
            if key not in groups: groups[key] = []; order.append(key)
            if it["ctx"] not in groups: groups[it["ctx"]] = []; order.insert(order.index(key), it["ctx"])
            continue
        c = it["ctx"]
        if c not in groups: groups[c] = []; order.append(c)
        groups[c].append(it)

    collapsed = {}
    by_parent = {}
    for key in order:
        if key in types and types[key]["kind"] != "enum":
            by_parent.setdefault(types[key]["ctx"], []).append(key)
    for parent, kids in by_parent.items():
        sigs = {}
        for k in kids:
            names = tuple(sorted({i["name"] for i in groups.get(k, [])}))
            sigs.setdefault(names, []).append(k)
        for names, ks in sigs.items():
            if len(ks) >= 6:
                for k in ks: collapsed[k] = (parent, ks)

    out = [MARK, ""]
    out.append(f"Every public name in `{module}`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.")
    out.append("")
    done_collapsed = set()

    def lookup(key):
        if key in desc: return re.sub(r"(?<!\\)\|", r"\\|", desc[key])
        scope_part, _, last = key.rpartition("::")
        if last in DEFAULTS: return DEFAULTS[last]
        if re.match(r"^std::errors::\w+$", scope_part):
            err = {"message": "What went wrong", "constructor": "Makes the error with its message", "what": "The message"}
            if last in err: return err[last]
        missing.append(key)
        return ""

    for key in order:
        rows = groups.get(key, [])
        t = types.get(key)
        if key in collapsed:
            parent, ks = collapsed[key]
            gid = (parent, tuple(ks))
            if gid in done_collapsed: continue
            done_collapsed.add(gid)
            label = parent + "::*" if parent else "*"
            out.append(f"### {code(parent)}: {len(ks)} types" + (" with the same members" if any(groups.get(k) for k in ks) else ""))
            out.append("")
            text = lookup(label)
            if text: out.append(text if text.endswith(".") else text + "."); out.append("")
            out.append("| Type | Made with | What it is |")
            out.append("|---|---|---|")
            for k in ks:
                ctors = [p for p in (parse_callable(g) for g in groups.get(k, []) if g["kind"] == "constructor") if p]
                made = "<br>".join(code("(" + esc(", ".join(p["params"])) + ")") for p in ctors)
                tp = template_params(types[k].get("template"))
                out.append(f"| {code(k.split('::')[-1] + tp)} | {made} | {lookup(k)} |")
            out.append("")
            sample = [g for g in groups.get(ks[0], []) if g["kind"] != "constructor"]
            if sample:
                out.append("Each of them has:")
                out.append("")
                out.extend(table(sample, label, lookup, walh, is_type=True))
            continue
        if t:
            kind = t["kind"]
            tp = template_params(t.get("template"))
            out.append(f"### {code(key + tp)} ({kind})")
            out.append("")
            text = lookup(key)
            if text: out.append(text if text.endswith((".", ")", "`")) else text + "."); out.append("")
            if kind == "enum":
                vals = enum_values(walh, t["line"])
                if vals:
                    out.append("Values: " + ", ".join(code(v) for v in vals) + ".")
                    out.append("")
                continue
            if rows:
                out.extend(table(rows, key, lookup, walh, is_type=True))
            continue
        rows = [r for r in rows if r["kind"] not in ("enum",)]
        enums = [r for r in groups.get(key, []) if r["kind"] == "enum"]
        if not rows and not enums: continue
        out.append(f"### {code(key) if key else 'Global'}")
        out.append("")
        if rows:
            out.extend(table(rows, key, lookup, walh, is_type=False))
        for e in enums:
            ek = key + "::" + e["name"]
            out.append(f"#### {code(e['name'])} (enum)")
            out.append("")
            text = lookup(ek)
            vals = enum_values(walh, e["line"])
            line = (text + " " if text else "") + ("Values: " + ", ".join(code(v) for v in vals) + "." if vals else "")
            out.append(line.strip()); out.append("")
    return "\n".join(out).rstrip() + "\n"

def table(rows, scope, lookup, walh, is_type):
    first = "Member" if is_type else "Name"
    out = [f"| {first} | Parameters | Returns | What it does |", "|---|---|---|---|"]
    merged, seen = [], {}
    for r in rows:
        if r["kind"] == "destructor": continue
        if r["kind"] == "enum":
            r = dict(r)
        k = r["name"]
        if k in seen:
            seen[k].append(r)
        else:
            seen[k] = [r]; merged.append(k)
    for name in merged:
        group = seen[name]
        kind = group[0]["kind"]
        key = (scope + "::" if scope else "") + name
        if kind in ("function", "operator", "constructor"):
            parsed = [p for p in (parse_callable(g) for g in group) if p]
            if not parsed: continue
        text = lookup(key)
        if kind in ("function", "operator", "constructor"):
            tp = template_params(group[0].get("template"))
            label = name
            if kind == "constructor": label = scope.split("::")[-1] + "(...)"
            elif kind == "operator": label = name
            else: label = name + tp
            tag = " (static)" if all(p["static"] for p in parsed) and kind == "function" else ""
            plist = []
            for p in parsed:
                one = "(" + ", ".join(p["params"]) + ")"
                if one not in plist: plist.append(one)
            params = "<br>".join(code(x) for x in plist)
            rets = []
            for p in parsed:
                if p["ret"] not in rets: rets.append(p["ret"])
            ret = "<br>".join(code(x) for x in rets if x) or ("—" if kind == "constructor" else "")
            out.append(f"| {code(label)}{tag} | {params} | {ret} | {text} |")
        elif kind == "field":
            sig = group[0]["sig"]
            m = re.match(r"^(.*?):\s*\w+\s*(=.*)?$", sig)
            ty = m.group(1).strip() if m else sig
            ty = re.sub(r"^(?:hoist\s+)", "", ty)
            out.append(f"| {code(name)} (field) | | {code(ty)} | {text} |")
        elif kind == "constant":
            sig = group[0]["sig"]
            m = re.match(r"^(.*?):\s*\w+\s*(?:=\s*(.*)|(\{.*\}))?$", sig)
            ty = re.sub(r"^(?:hoist\s+|export\s+)", "", m.group(1).strip()) if m else ""
            val = ((m.group(2) or m.group(3) or "").strip()) if m else ""
            if not text:
                text = unit_text(ty, val)
                if text and key in missing: missing.remove(key)
            shown = code(("= " if not val.startswith("{") else "") + val) if val and len(val) <= 40 and "std::traits::extend" not in val else ""
            tp = template_params(group[0].get("template"))
            label = "constant" if re.match(r"^(?:hoist\s+|export\s+)?(?:static\s+)?(?:constexpr|const)\b", sig) else "variable"
            out.append(f"| {code(name + tp)} ({label}) | {shown} | {code(ty)} | {text} |")
        elif kind in ("using", "typedef", "alias"):
            sig = group[0]["sig"]
            m = re.match(r"^.*?\busing\s+\w+\s*=\s*(.*)$", sig)
            target = m.group(1).strip() if m else ""
            tp = template_params(group[0].get("template"))
            out.append(f"| {code(name + tp)} (type) | | {code(target) if target and len(target) <= 60 else ''} | {text} |")
        elif kind == "concept":
            tp = template_params(group[0].get("template"))
            out.append(f"| {code(name + tp)} (concept) | | `bool` | {text} |")
    return out + [""]

def apply(md_path, block):
    s = open(md_path).read() if os.path.exists(md_path) else ""
    i = s.find("\n" + MARK + "\n")
    if i >= 0: s = s[:i + 1]
    s = s.rstrip() + "\n\n" + block
    open(md_path, "w").write(s)

if __name__ == "__main__":
    here = os.path.dirname(os.path.abspath(__file__))
    root = os.path.abspath(os.path.join(here, "..", ".."))
    mods = sys.argv[1:] or sorted(f[:-4] for f in os.listdir(os.path.join(here, "descriptions")) if f.endswith(".tsv"))
    total_missing = 0
    for m in mods:
        walh = os.path.join(root, "Library", m + ".walh")
        desc = load_desc(os.path.join(here, "descriptions", m + ".tsv"))
        missing = []
        block = render(m, walh, desc, missing)
        apply(os.path.join(root, "Documentation", "Library", m + ".md"), block)
        total_missing += len(missing)
        print(m, "missing", len(missing))
        if os.environ.get("SHOW_MISSING"):
            for k in missing: print("  ", k)
    print("total missing", total_missing)
