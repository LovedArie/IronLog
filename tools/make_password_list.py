#!/usr/bin/env python3
"""Build data/common-passwords.txt — leaked passwords the app refuses (arc42 §8.8).

NIST SP 800-63B-4 asks for new passwords to be checked against a list of
common and leaked ones. IronLog's password never reaches the server, so the
list ships inside the app and the check runs on the device.

Only 15-64 character entries are kept: shorter ones are refused by the length
rule anyway, so they would only make the file bigger.

Usage (run from the repo root):
    git clone --depth 1 --filter=blob:none --sparse https://github.com/danielmiessler/SecLists /tmp/seclists
    git -C /tmp/seclists sparse-checkout set Passwords/Common-Credentials
    python3 tools/make_password_list.py /tmp/seclists/Passwords/Common-Credentials
"""
import sys
import unicodedata
from pathlib import Path

SOURCES = [
    "Pwdb_top-1000000.txt",
    "xato-net-10-million-passwords-1000000.txt",
    "100k-most-used-passwords-NCSC.txt",
]

HEADER = """# Common and leaked passwords of 15 to 64 characters, lower-case, one per line.
# IronLog refuses a NEW password that is on this list (NIST SP 800-63B-4; arc42 §8.8).
# Made by tools/make_password_list.py from SecLists (MIT licence, Daniel Miessler):
#   Passwords/Common-Credentials/Pwdb_top-1000000.txt
#   Passwords/Common-Credentials/xato-net-10-million-passwords-1000000.txt
#   Passwords/Common-Credentials/100k-most-used-passwords-NCSC.txt
# Lines starting with "# " are comments.
"""


def load(path: Path) -> set:
    out = set()
    for raw in path.read_bytes().splitlines():
        try:
            s = raw.decode("utf-8")
        except UnicodeDecodeError:
            continue
        # The app compares NFKC-normalised, lower-cased passwords (same here).
        s = unicodedata.normalize("NFKC", s)
        if 15 <= len(s) <= 64 and "\t" not in s:
            out.add(s.lower())
    return out


def main() -> None:
    folder = Path(sys.argv[1])
    words = set()
    for name in SOURCES:
        words |= load(folder / name)
    lines = sorted(w for w in words if not w.startswith("#"))
    out = Path(__file__).resolve().parent.parent / "data" / "common-passwords.txt"
    out.write_text(HEADER + "\n".join(lines) + "\n", encoding="utf-8")
    print(f"{len(lines)} passwords -> {out}")


if __name__ == "__main__":
    main()
