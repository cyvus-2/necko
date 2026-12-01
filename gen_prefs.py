"""Generate mozilla/StaticPrefs_security.h and mozilla/StaticPrefs_network.h
directly from Mozilla Firefox's official StaticPrefList.yaml.
"""
from pathlib import Path
import re
import sys


def preprocess_yaml(text: str, platform_name: str = "linux") -> str:
    """Evaluate Mozilla preprocessor directives in StaticPrefList.yaml for Desktop Release."""
    defines = {
        "RELEASE_OR_BETA": "1",
        "MOZILLA_OFFICIAL": "1",
        "XP_UNIX": "1" if platform_name != "win32" else None,
        "XP_LINUX": "1" if platform_name == "linux" else None,
        "XP_WIN": "1" if platform_name == "win32" else None,
        "XP_MACOSX": "1" if platform_name == "darwin" else None,
    }
    defines = {k: v for k, v in defines.items() if v is not None}

    def eval_expr(expr: str) -> bool:
        expr = expr.strip()
        # Strip inline // comments if any
        expr = re.sub(r"//.*", "", expr).strip()
        # Replace defined(FOO)
        def rep_defined(m):
            return "1" if m.group(1) in defines else "0"
        expr = re.sub(r"defined\(\s*([A-Za-z0-9_]+)\s*\)", rep_defined, expr)
        # Replace C logical operators
        expr = expr.replace("&&", " and ").replace("||", " or ")
        expr = re.sub(r"!(?!=)", " not ", expr)
        # Replace remaining identifiers with their numeric value or 0
        def rep_ident(m):
            tok = m.group(0)
            if tok in ("and", "or", "not", "True", "False"):
                return tok
            val = defines.get(tok, "0")
            if val in ("true", "True"):
                return "1"
            if val in ("false", "False"):
                return "0"
            return val if val.isdigit() else "1"
        expr = re.sub(r"\b[A-Za-z_][A-Za-z0-9_]*\b", rep_ident, expr)
        # Guard against malformed macro expressions like '0(foo)' before eval
        if re.search(r"\d\s*\(", expr):
            return False
        try:
            return bool(eval(expr, {"__builtins__": {}}, {}))
        except Exception:
            return False

    out = []
    # Stack items: [parent_active, this_branch_active, any_branch_taken]
    stack = []

    def is_active() -> bool:
        return all(item[1] for item in stack)

    for raw in text.splitlines():
        line = raw
        if line.startswith("#ifdef "):
            sym = line[7:].strip().split()[0]
            p = is_active()
            cond = sym in defines
            stack.append([p, p and cond, cond])
            continue
        if line.startswith("#ifndef "):
            sym = line[8:].strip().split()[0]
            p = is_active()
            cond = sym not in defines
            stack.append([p, p and cond, cond])
            continue
        if line.startswith("#if "):
            p = is_active()
            cond = eval_expr(line[4:]) if p else False
            stack.append([p, p and cond, cond])
            continue
        if line.startswith("#elif "):
            p, _, taken = stack[-1]
            cond = (not taken) and eval_expr(line[6:]) if p else False
            stack[-1] = [p, p and cond, taken or cond]
            continue
        if line.startswith("#else"):
            p, _, taken = stack[-1]
            stack[-1] = [p, p and (not taken), True]
            continue
        if line.startswith("#endif"):
            stack.pop()
            continue
        if not is_active():
            continue
        if line.startswith("#define "):
            rest = line[8:].strip()
            parts = rest.split(None, 1)
            defines[parts[0]] = parts[1].strip() if len(parts) > 1 else "1"
            continue
        if line.startswith("#undef "):
            defines.pop(line[7:].strip().split()[0], None)
            continue
        # Substitute @MACRO@
        if "@" in line:
            line = re.sub(r"@([A-Za-z0-9_]+)@", lambda m: defines.get(m.group(1), m.group(0)), line)
        out.append(line)
    return "\n".join(out)


def parse_entries(yaml_text: str):
    entries = []
    cur = None
    for line in yaml_text.splitlines():
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        m_start = re.match(r"^- name:\s*(.+?)\s*$", line)
        if m_start:
            if cur:
                entries.append(cur)
            cur = {"name": m_start.group(1).strip().strip('"\'')}
            continue
        if cur is not None:
            m_kv = re.match(r"^\s+([a-z_]+):\s*(.*?)\s*$", line)
            if m_kv:
                k, v = m_kv.group(1), m_kv.group(2)
                # Strip trailing YAML comment unless inside quotes
                if v and v[0] not in ('"', "'"):
                    v = re.sub(r"\s+#.*$", "", v).strip()
                cur[k] = v
    if cur:
        entries.append(cur)
    return entries


def cpp_return_type(pref_type: str) -> str:
    if pref_type in ("bool", "RelaxedAtomicBool", "ReleaseAcquireAtomicBool", "SequentiallyConsistentAtomicBool"):
        return "bool"
    if pref_type in ("int32_t", "RelaxedAtomicInt32"):
        return "int32_t"
    if pref_type in ("uint32_t", "RelaxedAtomicUint32"):
        return "uint32_t"
    if pref_type in ("float", "AtomicFloat"):
        return "float"
    if pref_type in ("String", "DataMutexString"):
        return "nsCString"
    return "int32_t"


def format_value(pref_type: str, val: str) -> str:
    rt = cpp_return_type(pref_type)
    if rt == "bool":
        return "true" if val.lower() == "true" else "false"
    if rt == "nsCString":
        if val.startswith('"') and val.endswith('"'):
            return f"nsCString({val})"
        if val.startswith("'") and val.endswith("'"):
            inner = val[1:-1].replace("\\", "\\\\").replace('"', '\\"')
            return f'nsCString("{inner}")'
        return f'nsCString("{val}")'
    if rt == "float":
        if val.startswith('"') or val.startswith("'"):
            val = val.strip('"\'')
        return val + "f" if not val.endswith("f") else val
    # int32_t / uint32_t (may be C++ expr like 60 * 60 or 256 * 1024)
    val = val.strip('"\'')
    return f"static_cast<{rt}>({val})"


def generate(yaml_path: Path, out_dir: Path, platform_name: str = "linux"):
    raw = yaml_path.read_text(encoding="utf-8")
    preprocessed = preprocess_yaml(raw, platform_name)
    entries = parse_entries(preprocessed)

    groups = {"security": [], "network": []}
    for e in entries:
        prefix = e["name"].split(".", 1)[0]
        if prefix in groups:
            groups[prefix].append(e)

    (out_dir / "mozilla").mkdir(parents=True, exist_ok=True)
    for group, items in groups.items():
        lines = [
            f"// Auto-generated from official Firefox StaticPrefList.yaml ({len(items)} prefs).",
            "#pragma once",
            "#include <cstdint>",
            "#include <string>",
            '#include "nsString.h"',
            '#include "mozilla/Preferences.h"',
            "",
            "namespace mozilla::StaticPrefs {",
        ]
        seen = set()
        for e in items:
            name = e["name"]
            if name in seen:
                continue
            seen.add(name)
            ptype = e.get("type", "bool")
            val = e.get("value", "false")
            mirror = e.get("mirror", "always")
            if mirror == "never":
                continue
            ident = re.sub(r"[-.]", "_", name)
            if mirror == "once":
                ident += "_AtStartup"
            if e.get("do_not_use_directly", "false").lower() == "true":
                ident += "_DoNotUseDirectly"
            rt = cpp_return_type(ptype)
            # Skip prefs whose value references browser-only symbols not in standalone build
            if rt != "nsCString" and any(bad in val for bad in ("PR_UINT32_MAX", "UINT32_MAX", "INT32_MAX", "nsI", "NS_")):
                # Keep standard constants usable
                pass
            expr = format_value(ptype, val)
            if rt == "nsCString":
                lines.append(f"inline nsCString {ident}() {{ return {expr}; }}")
                lines.append(f"inline nsresult {ident}(nsACString& aOut) {{ aOut = {expr}; return NS_OK; }}")
            else:
                lines.append(f"inline {rt} {ident}() {{ return {expr}; }}")
        lines.append("}  // namespace mozilla::StaticPrefs")
        lines.append("")
        (out_dir / "mozilla" / f"StaticPrefs_{group}.h").write_text("\n".join(lines), encoding="utf-8")
        print(f"Generated StaticPrefs_{group}.h ({len(seen)} prefs)")


if __name__ == "__main__":
    yaml_path = Path(sys.argv[1])
    out_dir = Path(sys.argv[2])
    plat = sys.argv[3] if len(sys.argv) > 3 else sys.platform
    generate(yaml_path, out_dir, plat)
