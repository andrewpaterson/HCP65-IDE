#!/usr/bin/env python3
"""Prototypes HiddenArgumentMember (AnalysisPlan.txt, Step 0b S3 and S6):

    python3 "HCP65-IDE/reports/Analysis prototypes/hiddenarguments.py" <out.json>

A member used as a hidden argument to code called while it is set, in one function body (column 0 "{" to "}"):
saved to a local, set, and put back from the local after a call; or set to true, 1 or 0 and reset to the opposite
after a call.  Measured at 30% precision: S6 lists the changes it needs (leave out event guards, the reset on the
same path as the call).
"""
import collections
import json
import re
import sys

from analysisfiles import analysed_files, line_of, read_text

MEMBER = r"((?:\w+(?:->|\.))*m[a-z]{1,5}[A-Z]\w*)"
BODY = re.compile(r"\n\{\n(.*?)\n\}\n", re.S)
SAVED = re.compile(r"\b([a-z]\w*)\s*=\s*" + MEMBER + r"\s*;")
SET = re.compile(MEMBER + r"\s*=\s*(true|false|NULL|0|1)\s*;")
OPPOSITE = {"true": "false", "false": "true", "1": "0", "0": "1"}
CALL = re.compile(r"\w\s*\(")


def hidden_arguments(file_name, text):
	found = []
	for body_match in BODY.finditer(text):
		body = body_match.group(1)
		base = line_of(text, body_match.start(1))
		for m in SAVED.finditer(body):
			local, member = m.group(1), m.group(2)
			rest = body[m.end():]
			restore = re.search(re.escape(member) + r"\s*=\s*" + re.escape(local) + r"\s*;", rest)
			if restore and re.search(re.escape(member) + r"\s*=\s*(?!" + re.escape(local) + r"\b)", rest[:restore.start()]) and CALL.search(rest[:restore.start()]):
				found.append((file_name, base + body.count("\n", 0, m.start()), member, "saved"))
		for m in SET.finditer(body):
			member, value = m.group(1), m.group(2)
			if value not in ("true", "1", "0"):
				continue
			rest = body[m.end():m.end() + 1500]
			reset = re.search(re.escape(member) + r"\s*=\s*(" + OPPOSITE[value] + r")\s*;", rest)
			if reset and CALL.search(rest[:reset.start()]) and not re.search(re.escape(member) + r"\s*=", rest[:reset.start()]):
				found.append((file_name, base + body.count("\n", 0, m.start()), member, "setreset"))
	return found


def main():
	found = []
	for file_name in analysed_files((".cpp",)):
		found += hidden_arguments(file_name, re.sub(r"//[^\n]*", "", read_text(file_name)))
	print("places:", len(found), dict(collections.Counter(f[3] for f in found)), "files:", len(set(f[0] for f in found)))
	for member, count in collections.Counter(re.sub(r".*(->|\.)", "", f[2]) for f in found).most_common(10):
		print(count, member)
	with open(sys.argv[1], "w") as out:
		json.dump(found, out)


if __name__ == "__main__":
	main()
