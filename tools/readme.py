"""README.md from its template and the repository's own records.

  python tools/readme.py           # write README.md
  python tools/readme.py --check   # exit 1 when README.md differs from what it would write

README.md is generated: edit tools/readme/README.in.md. Placeholders filled here:
  {{version}}    newest released version in CHANGELOG.md (the first "## vX.Y.Z (date)" heading)
  {{date}}       its date
  {{summary}}    its summary paragraph
  {{downloads}}  its "### Downloads" table, file names linked to the release's downloads
  {{options}}    the CMake options of CMakeLists.txt: name, default, description
  {{status}}     the milestones of docs/ROADMAP.md's table (done, in progress, planned) and the
                 notable (bold-led) entries of CHANGELOG.md's "## Unreleased"
A release only needs its CHANGELOG section; CI runs --check, so a README left behind fails.
"""
import argparse, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEMPLATE = os.path.join(ROOT, "tools", "readme", "README.in.md")
README = os.path.join(ROOT, "README.md")
REPO = "https://github.com/Torisutan/rayman2-pc-sdl"


def read(path):
    with open(path, encoding="utf-8", newline="") as f:
        return f.read().replace("\r\n", "\n")


def release(changelog):
    """The newest released section of CHANGELOG.md: version, date, summary, downloads table."""
    m = re.search(r"^## v(\d+\.\d+\.\d+) \((\d{4}-\d{2}-\d{2})\)\n(.*?)(?=^## |\Z)",
                  changelog, re.M | re.S)
    if not m:
        sys.exit("CHANGELOG.md: no released section (## vX.Y.Z (YYYY-MM-DD))")
    version, date, body = m.groups()
    summary = body.strip().split("\n\n")[0]
    if summary.startswith("#"):
        sys.exit("CHANGELOG.md v%s: no summary paragraph under the heading" % version)
    d = re.search(r"^### Downloads\n\n((?:\|.*\n)+)", body, re.M)
    if not d:
        sys.exit("CHANGELOG.md v%s: no ### Downloads table" % version)
    url = "%s/releases/download/v%s/" % (REPO, version)
    table = re.sub(r" \(new\)", "", d.group(1).rstrip("\n"))
    table = re.sub(r"`(rayman2-pc-sdl[^`]*)`", lambda f: "[`%s`](%s%s)" % (f.group(1), url, f.group(1)),
                   table)
    return dict(version=version, date=date, summary=" ".join(summary.split()), downloads=table)


def option_text(desc):
    """An option's description for readers: the build macro and plan references dropped."""
    m = re.match(r"(.*?)\s*\((.*)\)$", desc)
    if not m:
        return desc
    text, notes = m.groups()
    kept = []
    for part in re.split(r"[;,]\s*", notes):
        if re.fullmatch(r"(no )?_?[A-Z0-9_]+", part) or part.startswith(("docs/PLAN.md", "src/")):
            continue
        if re.fullmatch(r"docs/\w+\.md", part):
            part = "[%s](%s)" % (part, part)
        kept.append(part)
    return "%s (%s)" % (text, "; ".join(kept)) if kept else text


def options(cmake):
    rows = ["| Option | Default | Effect |", "|---|---|---|"]
    for name, desc, default in re.findall(r'^\s*option\((R2_\w+) "([^"]*)" (ON|OFF)\)', cmake, re.M):
        rows.append("| `%s` | %s | %s |" % (name, default.lower(), option_text(desc)))
    return "\n".join(rows)


def unreleased(changelog):
    """The notable entries of "## Unreleased": bullets that start in bold, by their bold text
    (a bold text ending in ':' keeps what follows up to its full stop, parentheses dropped)."""
    m = re.search(r"^## Unreleased\n(.*?)(?=^## |\Z)", changelog, re.M | re.S)
    out = []
    for b in re.findall(r"^- \*\*(.+?)\*\*(.*)$", m.group(1) if m else "", re.M):
        lead, rest = b
        if lead.endswith(":"):
            rest = re.sub(r"\s*\([^)]*\)", "", rest.strip()).replace("**", "")
            rest = re.split(r"\. |\.$", rest)[0]
            lead = lead + " " + rest
        out.append(lead.rstrip(".:"))
    return out


def status(roadmap, changelog, version):
    """The README's status list from the roadmap table and the unreleased changes."""
    done, doing, planned = [], [], []
    for row in re.findall(r"^\|(.+)\|$", roadmap, re.M):
        cells = [c.strip() for c in row.split("|")]
        if len(cells) != 4 or cells[0] in ("Milestone", "---"):
            continue
        content, state, shipped = cells[1], cells[2], cells[3]
        plain = state.replace("**", "")
        if plain.startswith("done") or plain.startswith("mostly done"):
            text = content + (" (mostly)" if plain.startswith("mostly") else "")
            if shipped:
                text += ", in the next release" if shipped == "next release" else ", released in " + shipped
            done.append(text)
        elif plain.startswith(("planned", "open", "in scope")):
            planned.append(content)
        else:
            plain = re.sub(r"^in progress:?\s*", "", plain)
            doing.append(content + (": " + plain if plain else ""))
    lines = ["**Done:**", ""] + ["- " + x for x in done]
    new = unreleased(changelog)
    if new:
        lines += ["", "**New since v%s** (in the next release):" % version, ""] + ["- " + x for x in new]
    lines += ["", "**In progress:**", ""] + ["- " + x for x in doing]
    lines += ["", "**Planned:** " + "; ".join(planned) + "."] if planned else []
    return "\n".join(lines)


def generate():
    changelog = read(os.path.join(ROOT, "CHANGELOG.md"))
    fields = release(changelog)
    fields["options"] = options(read(os.path.join(ROOT, "CMakeLists.txt")))
    fields["status"] = status(read(os.path.join(ROOT, "docs", "ROADMAP.md")), changelog, fields["version"])
    text = read(TEMPLATE)
    out = re.sub(r"\{\{(\w+)\}\}", lambda m: fields[m.group(1)], text)
    return ("<!-- Generated by tools/readme.py from tools/readme/README.in.md, CHANGELOG.md, "
            "docs/ROADMAP.md and CMakeLists.txt: edit those. -->\n" + out)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true", help="only compare, exit 1 on a difference")
    a = ap.parse_args()
    text = generate()
    if a.check:
        if read(README) != text:
            sys.exit("README.md is out of date: run python tools/readme.py")
        print("README.md up to date")
        return
    with open(README, "w", encoding="utf-8", newline="") as f:
        f.write(text)
    print("README.md written (v%s)" % release(read(os.path.join(ROOT, "CHANGELOG.md")))["version"])


if __name__ == "__main__":
    main()
