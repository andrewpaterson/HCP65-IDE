#!/usr/bin/env python3
"""Prototypes HelperBypassed (AnalysisPlan.txt, Step 0b S3 and S6):

    python3 "HCP65-IDE/reports/Analysis prototypes/helperbypassed.py" <out.json>

A helper is a function whose body is one return of an expression with a comparison or a logical operator in it.
Its expression, with each parameter a hole and a member matched with or without an object before it, is looked
for in every file: a place that writes it out instead of calling the helper.  Only lines holding the expression's
longest name are searched, which keeps it to a minute or so.  Measured at 70% precision: S6 lists the changes it
needs (members bound only in the helper's class; "move the helper down" where it can't be called).
"""
import collections
import json
import re
import sys

from analysisfiles import analysed_files, line_of, read_text

FUNCTION = re.compile(r"(?:^|\n)[ \t]*(?:inline\s+|static\s+)*(?:bool|int|size|BOOL)\s+(?:(\w+)::)?(\w+)\s*\(([^()]*)\)\s*(?:const)?\s*\{?\s*\n?\s*\{?\s*return\s+([^;]{12,200});\s*\}", re.S)
TOKEN = re.compile(r"\"(?:\\.|[^\"\\])*\"|\w+|->|::|&&|\|\||[=!<>]=|\S")
HOLE = r"\s*([\w\[\].>\-]+(?:\(\))?)"


def helpers(texts):
	"""Each helper: (file, line, name, expression, pattern, the name searched for)."""
	found = []
	for file_name, text in texts.items():
		for m in FUNCTION.finditer(text):
			class_name, name, parameters, expression = m.groups()
			if not re.search(r"\|\||&&|==|!=|<=|>=", expression):
				continue
			names = [re.findall(r"(\w+)\s*(?:\[\])?$", p.strip()) for p in parameters.split(",") if p.strip() and p.strip() != "void"]
			names = [n[0] for n in names if n]
			tokens = TOKEN.findall(expression)
			if len(tokens) < 7:
				continue
			pattern = ""
			for token in tokens:
				if token in names:
					pattern += HOLE
				elif re.fullmatch(r"m[a-z]{1,5}[A-Z]\w*", token):
					pattern += r"\s*(?:[\w\[\]]+(?:->|\.))?" + token
				else:
					pattern += r"\s*" + re.escape(token)
			words = [t for t in tokens if re.fullmatch(r"[A-Za-z_]\w{3,}", t) and t not in names and t not in ("NULL", "true", "false", "return")]
			if words:
				full_name = (class_name + "::" if class_name else "") + name
				found.append((file_name, line_of(text, m.start()) + 1, full_name, expression.strip(), re.compile(pattern), max(words, key=len)))
	return found


def bypasses(texts, helper_list):
	found = []
	seen = set()
	for file_name, text in texts.items():
		lines = text.split("\n")
		for helper_file, helper_line, name, expression, pattern, key in helper_list:
			if key not in text:
				continue
			for i in [i for i, line in enumerate(lines) if key in line]:
				first = max(0, i - 2)
				window = "\n".join(lines[first:i + 3])
				for m in pattern.finditer(window):
					line = first + 1 + window.count("\n", 0, m.start())
					if (file_name, line, name) in seen or (file_name == helper_file and abs(line - helper_line) <= 3):
						continue
					seen.add((file_name, line, name))
					offset = len("\n".join(lines[:first])) + (1 if first else 0) + m.start()
					if re.search(r"return\s*$", text[max(0, offset - 60):offset]) and re.search(r"\b" + re.escape(name.split("::")[-1]) + r"\s*\(", text[max(0, offset - 400):offset]):
						continue		#The helper itself, defined again (in a header and a .cpp, or for another class).
					found.append((file_name, line, name, helper_file.split("/")[-1] + ":" + str(helper_line), m.group(0).strip()[:120]))
	return found


def main():
	texts = {f: re.sub(r"//[^\n]*", "", read_text(f)) for f in analysed_files()}
	helper_list = helpers(texts)
	found = bypasses(texts, helper_list)
	print("helpers:", len(helper_list), "places:", len(found), "helpers with places:", len(set(f[2] for f in found)))
	for name, count in collections.Counter(f[2] for f in found).most_common(10):
		print(count, name)
	with open(sys.argv[1], "w") as out:
		json.dump(found, out)


if __name__ == "__main__":
	main()
