#!/usr/bin/env python3
"""Measures the narrowing of NearDuplicate that AnalysisPlan.txt's Step 0c proposes (E9), on the command's own findings:

    python3 "HCP65-IDE/reports/Analysis prototypes/nearduplicates.py" <root> <findings.txt> <out.json>

<findings.txt> is what hcp65index -analyse printed and <root> the folder its files are relative to (its -root).  Each
NearDuplicate finding names a function and the body most like it; the other body's file is looked for under <root>
and the folder above it (a finding names it without its folder).  Two narrowings are measured, each leaving out a
pair that is alike only in its shape:

  switch: each body is one switch, or one chain of tests of constants, that only returns or sets values (calls
    nothing), and no case label or constant of one is in the other.
  names: the two share no name but their locals' and parameters': no function called, field, macro, enumerator
    or class of one is in the other (house style: a local or parameter starts with a small letter and isn't a
    field's m name); and they are in different folders and under 90% the same.  (Without those two it left out
    real copies that name nothing: a binary search written twice, a matrix's fills, two overloads.)

It prints how many pairs each leaves out, and writes them, and those kept, for a reader to judge.
"""
import json
import os
import re
import sys

from analysisfiles import read_text, strip_comments

FINDING = re.compile(r"^(.+?):(\d+):\d+: note: \[NearDuplicate\] (.+?)'s body is (\d+)% the same as (.+?) \(([^():]+):(\d+)\)")
WORDS = frozenset("switch case default return break if else true false NULL".split())


def body_at(text, line):
	"""The body of the function whose header is at the line: from the "{" in column 0 after it to the next "}" there."""
	lines = text.split("\n")
	start = line - 1
	while start < len(lines) and lines[start] != "{":
		start += 1
	end = start
	while end < len(lines) and lines[end] != "}":
		end += 1
	return "\n".join(lines[start + 1:end])


def is_shape_only(body):
	"""One switch, or a chain of tests, that calls nothing: its statements only return or set constants."""
	if re.search(r"\b(?!switch\b|if\b|return\b|sizeof\b)[A-Za-z_]\w*\s*\(", body):
		return False
	code = re.sub(r"^\t(?!return\b|break\b)\w[\w\* \t]*[ \t]\*?\w+;\n", "", body, flags=re.M).strip()  #Without its locals' declarations.
	if code.startswith("switch"):
		return code.count("switch") == 1
	return bool(re.fullmatch(r"(?:(?:else\s+)?if \([^{}]*\)\s*\{[^{}]*\}\s*|else\s*\{[^{}]*\}\s*)*return [^;]*;", code))


def values(body):
	return {w for w in re.findall(r"\b[A-Za-z_]\w*\b|'[^']*'|\"[^\"]*\"", body) if w not in WORDS and not re.match(r"[a-z]+[A-Z]|[a-z]+$", w)}


def names(body):
	"""What a body names that isn't its own: not a local or parameter, a keyword, a primitive type or NULL."""
	return {w for w in re.findall(r"\b[A-Za-z_]\w*\b", body) if re.match(r"[A-Z_]|m[a-z]*[A-Z]", w) and w not in ("NULL", "TRUE", "FALSE")}


def find_file(root, known, name):
	"""The findings name the other body's file without its folder: the files of that name under the root, and
	beside it (a body in another repository)."""
	if not known:
		for folder, _, files in os.walk(os.path.dirname(os.path.abspath(root))):
			if "/." not in folder and "/build" not in folder:
				for f in files:
					if f.endswith((".cpp", ".h", ".inl", ".c")):
						known.setdefault(f, []).append(os.path.join(folder, f))
	return known.get(name, [])


def main():
	root, findings, out = sys.argv[1:4]
	known = {}
	by_switch = []
	by_names = []
	kept = []
	seen = set()
	for line in open(findings, encoding="latin-1"):
		m = FINDING.match(line)
		if not m:
			continue
		first = body_at(strip_comments(read_text(os.path.join(root, m.group(1)))), int(m.group(2)))
		short = m.group(5).split("::")[-1].split("(")[0]
		others = []
		apart = int(m.group(4)) < 90
		for f in find_file(root, known, m.group(6)):
			apart = apart and os.path.dirname(os.path.abspath(f)) != os.path.dirname(os.path.abspath(os.path.join(root, m.group(1))))
			text = strip_comments(read_text(f))
			#Of the files of that name, the one whose line has the function's header.
			if short in (text.split("\n") + [""] * int(m.group(7)))[int(m.group(7)) - 1]:
				others.append(body_at(text, int(m.group(7))))
		pair = frozenset((m.group(3), m.group(5)))
		row = "%s:%s %s and %s (%s:%s), %s%%" % (m.group(1), m.group(2), m.group(3), m.group(5), m.group(6), m.group(7), m.group(4))
		if pair in seen or not others:
			continue
		seen.add(pair)
		if is_shape_only(first) and all(is_shape_only(o) and not (values(first) & values(o)) for o in others):
			by_switch.append(row)
		elif apart and all(not (names(first) & names(o)) for o in others):
			by_names.append(row)
		else:
			kept.append(row)
	print("NearDuplicate pairs: %d; left out by switch: %d, by names: %d; kept: %d" % (len(by_switch) + len(by_names) + len(kept), len(by_switch), len(by_names), len(kept)))
	with open(out, "w") as file:
		json.dump({"switch": by_switch, "names": by_names, "kept": kept}, file, indent=1)


if __name__ == "__main__":
	main()
