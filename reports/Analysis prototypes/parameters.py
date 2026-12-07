#!/usr/bin/env python3
"""Prototypes LongParameterList and DataClump (AnalysisPlan.txt, Step 0b S3 and S6):

    python3 "HCP65-IDE/reports/Analysis prototypes/parameters.py" <out.json>

A function is a definition in a .cpp whose header starts in column 0 and whose "{" is alone on the next line.
LongParameterList: those taking 8 or more parameters.  DataClump: 3 parameters, the same type and name, together in
3 or more functions; clumps with the same functions are joined.  Measured at 75% and 35% precision: S6 lists the
changes they need (a virtual and its overloads counted once; natural signatures such as pointer and size left out).
"""
import collections
import itertools
import json
import re
import sys

from analysisfiles import analysed_files, line_of, read_text

DEFINITION = re.compile(r"^[A-Za-z_][\w<>:\*& ]*\s[\*&]?((?:\w+::)?\w+)\(([^;{}()]*(?:\([^()]*\)[^;{}()]*)*)\)\s*(?:const)?\s*\n\{", re.M)


def definitions():
	"""Each definition: (file, line, name, its parameters as written)."""
	found = []
	for file_name in analysed_files((".cpp",)):
		text = read_text(file_name)
		for m in DEFINITION.finditer(text):
			parameters = m.group(2).strip()
			split = [] if parameters in ("", "void") else [re.sub(r"\s*=.*", "", re.sub(r"\s+", " ", p.strip())) for p in parameters.split(",")]
			found.append((file_name, line_of(text, m.start()), m.group(1), split))
	return found


def clumps(functions):
	together = collections.defaultdict(list)
	for function in functions:
		if len(function[3]) >= 3 and "(" not in "".join(function[3]):
			for three in itertools.combinations(sorted(set(function[3])), 3):
				together[three].append(function)
	by_functions = collections.defaultdict(set)
	for three, places in together.items():
		if len(places) >= 3:
			by_functions[frozenset((p[0], p[1]) for p in places)].update(three)
	result = [(sorted(parameters), sorted(places)) for places, parameters in by_functions.items()]
	result.sort(key=lambda c: (-len(c[1]), -len(c[0])))
	return result


def main():
	functions = definitions()
	counts = collections.Counter(min(len(f[3]), 12) for f in functions)
	long_lists = [(f[0], f[1], f[2], len(f[3])) for f in functions if len(f[3]) >= 8]
	clump_list = clumps(functions)
	print("functions:", len(functions), "by parameters:", dict(sorted(counts.items())))
	print("8 or more parameters:", len(long_lists), "clumps:", len(clump_list))
	with open(sys.argv[1], "w") as out:
		json.dump({"long": long_lists, "clumps": clump_list}, out)


if __name__ == "__main__":
	main()
