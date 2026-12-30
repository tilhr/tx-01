"""Read-only checks of a proposed TX-01 repository tree; no release or credentials."""
import csv
import hashlib
import json
import re
import subprocess
import sys
from decimal import Decimal, InvalidOperation
from pathlib import Path, PurePosixPath
from urllib.parse import urlsplit, unquote

MANIFEST = "release/public-files.json"
V010 = "55fe57d5986b467075d525fff0c79d6fc7834138"
SECRET_PATTERNS = (
    re.compile(r"-----BEGIN (?:[A-Z0-9 ]+ )?PRIVATE KEY-----"),
    re.compile(r"\b(?:ghp|gho|ghu|ghs|ghr)_[A-Za-z0-9]{30,}\b"),
    re.compile(r"\bgithub_pat_[A-Za-z0-9_]{30,}\b"),
    re.compile(r"\b(?:AKIA|ASIA)[A-Z0-9]{16}\b"),
    re.compile(r"(?i)\b(?:password|api[_-]?key|access[_-]?token|client[_-]?secret)\s*[:=]\s*['\"][^'\"]{12,}['\"]"),
)
BINARY = {
    "docs/tx01-v014-styles.jpg": "2ba3bf7212f0db3f38098b028ea414aed2d11f4efc057fd022f6e2c0a1d89a41",
    "TX-01-concept.jpg": "63d228d4c182aaf6ba28db85f503d9e802899b1fd905a3837377c7a726f3ce6c",
    "TX-01-public-design.pdf": "8aeb4bb64eaf4b80e4e170d908797db074ed0d1075458ead5832bb1a09ba7a9c",
}
LINK = re.compile(r"!?\[[^\]]*\]\(([^\s)]+)(?:\s+[^)]*)?\)")
ALLOWED_TEXT = {".md", ".csv", ".json", ".py", ".yml", ".yaml", ".hpp", ".cpp", ".h", ".c", ".txt", ".ino"}

def require(condition, message):
    if not condition:
        raise ValueError(message)

def git(root, *args):
    return subprocess.check_output(["git", "-C", str(root), *args], stderr=subprocess.STDOUT)

def safe_path(path):
    pure = PurePosixPath(path)
    return bool(path and not pure.is_absolute() and "\\" not in path and
                pure.as_posix() == path and all(p not in ("", ".", "..") for p in pure.parts))

def inventory(root):
    staged = {}
    for row in git(root, "ls-files", "--stage", "-z").decode().split("\0"):
        if not row:
            continue
        meta, path = row.split("\t", 1)
        mode, _, stage = meta.split()
        require(stage == "0" and mode == "100644", f"unexpected Git file type: {path}")
        require(path not in staged, f"duplicate tracked path: {path}")
        staged[path] = mode
    return set(staged)

def verify_bom(path):
    with path.open(newline="", encoding="utf-8") as handle:
        reader = csv.DictReader(handle)
        require(reader.fieldnames == ["id","item","quantity","planning_usd","notes"], "BOM schema mismatch")
        rows = list(reader)
    require(len(rows) >= 2 and rows[-1]["id"] == "TOTAL", "BOM missing final total")
    ids = set()
    total = Decimal("0")
    for row in rows[:-1]:
        require(row["id"] and row["id"] != "TOTAL" and row["id"] not in ids and row["item"], "BOM duplicate/empty row")
        ids.add(row["id"])
        n = Decimal(row["planning_usd"])
        require(n.is_finite() and n >= 0 and n.as_tuple().exponent >= -2, "BOM invalid cost")
        total += n
    shown = Decimal(rows[-1]["planning_usd"])
    require(shown.is_finite() and shown == total, "BOM arithmetic mismatch")
    return total

def validate(root, paths=None, verify_tag=True):
    paths = inventory(root) if paths is None else set(paths)
    data = json.loads((root / MANIFEST).read_text(encoding="utf-8"))
    expected = data["paths"]
    require(data["schema"] == 1 and isinstance(expected,list) and all(isinstance(p,str) and safe_path(p) for p in expected), "invalid allowlist")
    require(len({p.casefold() for p in expected}) == len(expected), "duplicate allowlist path")
    require(set(expected) == paths, f"allowlist mismatch: extra={sorted(paths-set(expected))!r}, missing={sorted(set(expected)-paths)!r}")
    require(MANIFEST in paths and set(BINARY).issubset(paths) and "BOM.csv" in paths, "required artifacts missing")
    digest = {}
    for path in sorted(paths):
        p = root / path
        require(safe_path(path) and p.is_file() and not p.is_symlink() and not any(q.is_symlink() for q in p.parents if q != root.parent), f"nonregular path: {path}")
        payload = p.read_bytes()
        digest[path] = hashlib.sha256(payload).hexdigest()
        if path in BINARY:
            require(digest[path] == BINARY[path], f"pinned public artifact changed: {path}")
            continue
        require(p.suffix in ALLOWED_TEXT or p.name == ".gitignore", f"unapproved file type: {path}")
        text = payload.decode("utf-8")
        require(not any(pattern.search(text) for pattern in SECRET_PATTERNS), f"potential credential in {path}")
        if p.suffix == ".md":
            for match in LINK.finditer(text):
                target = urlsplit(match.group(1).strip("<>"))
                if target.scheme or target.netloc or not target.path:
                    continue
                local = (p.parent / unquote(target.path)).resolve()
                require(local.is_relative_to(root.resolve()) and (local.is_file() and local.relative_to(root.resolve()).as_posix() in paths or local.is_dir() and any(str(x).startswith(local.relative_to(root.resolve()).as_posix()+"/") for x in paths)), f"unresolved repository link in {path}: {target.path}")
    total = verify_bom(root / "BOM.csv")
    if verify_tag:
        actual = git(root, "rev-parse", "refs/tags/v0.1.0^{commit}").decode().strip()
        require(actual == V010, "original release tag changed")
    return {"schema": 1, "status": "PASS", "bom_planning_usd": str(total), "files": digest}

def main():
    try:
        root = Path(git(Path.cwd(), "rev-parse", "--show-toplevel").decode().strip()).resolve()
        print(json.dumps(validate(root), sort_keys=True, indent=2))
    except (ValueError, OSError, UnicodeError, KeyError, TypeError, InvalidOperation, subprocess.CalledProcessError) as exc:
        print(f"FAIL: {exc}", file=sys.stderr)
        return 1
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
