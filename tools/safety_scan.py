#!/usr/bin/env python3
"""Conservative static safety scan for the Nightmare Engine Geode mod.

This is a guardrail, not a proof of runtime safety. It scans C/C++ source for
persistence, file, network, account, and gameplay-hook surfaces.
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

# APIs that can persist data, touch files, communicate externally, or interact
# with account state. Keep this list intentionally conservative.
RISK_PATTERNS = {
    "SAVE/PERSISTENCE": re.compile(
        r"\b(?:CCUserDefault|GameStatsManager|saveGame|saveLevel|saveData|"
        r"saveToFile|saveToString|writeToFile|setGameVariable|setBoolForKey|"
        r"setIntegerForKey|setStringForKey|flush|loadFromFile|loadFromString|loadGame|loadData)\b",
        re.IGNORECASE,
    ),
    "FILE ACCESS": re.compile(
        r"\b(?:fopen|freopen|open|write|remove|rename|unlink|mkdir|rmdir)\s*\(|"
        r"\b(?:ofstream|ifstream|fstream)\b",
        re.IGNORECASE,
    ),
    "FILESYSTEM": re.compile(
        r"\bstd::filesystem\b|\bfilesystem::|"
        r"\b(?:CCFileUtils|FileUtils)::|\bgetWritablePath\s*\(|"
        r"\b(?:createDirectories|removeAll|copyFile|moveFile)\s*\(",
        re.IGNORECASE,
    ),
    "DATABASE": re.compile(
        r"\b(?:sqlite3_|sqlite_open|sqlite3_open|sqlite3_exec|"
        r"NSUserDefaults|SharedPreferences|DataStore)\b",
        re.IGNORECASE,
    ),
    "PLATFORM PERSISTENCE": re.compile(
        r"\b(?:AAssetManager|ANativeActivity|JNIEnv|"
        r"getFilesDir|getNoBackupFilesDir|openFileOutput)\b",
        re.IGNORECASE,
    ),
    "NETWORK": re.compile(
        r"\b(?:curl_easy_|socket\s*\(|connect\s*\(|send\s*\(|recv\s*\(|"
        r"URLRequest|CCHttpClient|HttpClient|web::request)\b",
        re.IGNORECASE,
    ),
    "ACCOUNT/PROFILE": re.compile(
        r"\b(?:GJAccountManager|accountID|accountId|userID|userId|"
        r"loginAccount|backupAccount|syncAccount)\b",
        re.IGNORECASE,
    ),
}

# Only the opt-in main-menu entry hook is currently approved.
HOOK_RE = re.compile(r"\$modify\s*\((.*?)\)", re.DOTALL)


def strip_comments(text: str) -> str:
    """Remove comments while preserving line numbers and string literals well enough for scanning."""
    text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.DOTALL)
    text = re.sub(r"^[ \t]*//.*$", "", text, flags=re.MULTILINE)
    return text


def approved_hook(declaration: str) -> bool:
    # Geode's $modify(TypeName, BaseClass) form: only MenuLayer is approved.
    parts = [part.strip() for part in declaration.split(",")]
    return bool(parts) and parts[-1] == "MenuLayer"


def scan(root: Path) -> list[str]:
    findings: list[str] = []
    files = sorted(p for p in root.rglob("*") if p.suffix in {".cpp", ".cc", ".c", ".hpp", ".h"})
    for path in files:
        raw = path.read_text(encoding="utf-8", errors="replace")
        source = strip_comments(raw)
        rel = path.as_posix()
        for category, pattern in RISK_PATTERNS.items():
            for match in pattern.finditer(source):
                line = source.count("\n", 0, match.start()) + 1
                findings.append(f"{rel}:{line}: {category}: {match.group(0)}")
        for match in HOOK_RE.finditer(source):
            declaration = " ".join(match.group(1).split())
            if not approved_hook(declaration):
                line = source.count("\n", 0, match.start()) + 1
                findings.append(f"{rel}:{line}: UNAPPROVED HOOK: {declaration}")
    return findings


def self_test() -> None:
    safe = "class $modify(MyMenu, MenuLayer) { void init() {} };"
    unsafe = "void f() { CCUserDefault::sharedUserDefault(); std::ofstream out; }"
    assert not any(p.search(strip_comments(safe)) for p in RISK_PATTERNS.values())
    assert approved_hook(HOOK_RE.search(safe).group(1))
    unsafe_hook = HOOK_RE.search("class $modify(MyPlay, PlayLayer) {};")
    assert unsafe_hook and not approved_hook(unsafe_hook.group(1))
    assert any(p.search(strip_comments(unsafe)) for p in RISK_PATTERNS.values())
    assert RISK_PATTERNS["SAVE/PERSISTENCE"].search("saveData()")
    assert RISK_PATTERNS["SAVE/PERSISTENCE"].search("loadFromFile()")
    print("Safety scanner self-tests passed.")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("source", nargs="?", default="src", help="source directory to scan")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        self_test()
    findings = scan(Path(args.source))
    if findings:
        print("SAFETY SCAN FAILED — review every finding:")
        print("\n".join(findings))
        return 1
    print("Safety scan passed: no configured risky APIs or unapproved hooks found.")
    print("This is static analysis only; it does not prove runtime safety.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
