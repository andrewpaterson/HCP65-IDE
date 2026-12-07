#!/usr/bin/env python3
"""Prototypes RepeatedValueSet and StringDispatch (AnalysisPlan.txt, Step 0b S3 and S6):

    python3 "HCP65-IDE/reports/Analysis prototypes/repeatedvaluesets.py" <out.json>

RepeatedValueSet: the same set of three or more values (enumerators, string or character literals) in a switch's
case group, an == or != chain over one expression, or a brace-initialised table, in several places; sets that
differ by one value are joined as near.  A group is kept with two or more places, or three in one file.
StringDispatch: a ladder of four or more string compares of one value against literals, written to <out.json>.ladders.
Text only, as the prototype was measured; the check proper uses the index and the syntax tree.
"""
import collections
import json
import re
import sys

from analysisfiles import analysed_files, line_of, read_text, strip_comments

VALUE = r"(?:[A-Z]\w*(?:::\w+)*|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])+')"
CASE_GROUP = re.compile(r"((?:\bcase\s+" + VALUE + r"\s*:\s*)+)")
CHAIN = re.compile(r"([A-Za-z_][\w.>\-\[\]()]*)\s*(==|!=)\s*(" + VALUE + r")(?:\s*\)?\s*(?:\|\||&&)\s*\(?\s*\1\s*\2\s*" + VALUE + r")+")
STRING = r"(\"(?:\\.|[^\"\\\n])*\")"
COMPARE_CALL = re.compile(r"\b(?:StringCompare|StringInsensitiveCompare|strcmp|stricmp|IsToken|IsOption|IsWord|IsNamed|Is)\s*\(\s*([^,()]+(?:\([^()]*\))?)\s*,\s*" + STRING)
COMPARE_MEMBER = re.compile(r"([\w\[\]]+(?:\.|->))(?:Equals|EqualsIgnoreCase)\s*\(\s*" + STRING)
TABLE = re.compile(r"=\s*\{([^{};]*)\}\s*;")


def occurrences(file_name, text):
	"""Each set of values in the file: (values, file, line, form)."""
	found = []
	for m in CASE_GROUP.finditer(text):
		values = frozenset(re.findall(r"case\s+(" + VALUE + ")", m.group(1)))
		if len(values) >= 3:
			found.append((values, file_name, line_of(text, m.start()), "case"))
	for m in CHAIN.finditer(text):
		values = frozenset(re.findall(r"[=!]=\s*(" + VALUE + ")", m.group(0)))
		if len(values) >= 3:
			found.append((values, file_name, line_of(text, m.start()), "chain"))
	for m in TABLE.finditer(text):
		items = [x.strip() for x in m.group(1).split(",") if x.strip()]
		if len(items) >= 3 and all(re.fullmatch(VALUE, x) for x in items):
			found.append((frozenset(items), file_name, line_of(text, m.start()), "table"))
	return found


def ladders(file_name, text):
	"""Runs of string compares of one value, each within 12 lines of the last."""
	calls = [(m.group(1).strip(), m.group(2), m.start()) for m in COMPARE_CALL.finditer(text)]
	calls += [(m.group(1).strip(), m.group(2), m.start()) for m in COMPARE_MEMBER.finditer(text)]
	calls.sort(key=lambda c: c[2])
	found = []
	i = 0
	while i < len(calls):
		j = i
		while j + 1 < len(calls) and calls[j + 1][0] == calls[i][0] and line_of(text, calls[j + 1][2]) - line_of(text, calls[j][2]) <= 12:
			j += 1
		if j - i + 1 >= 3:
			found.append((frozenset(c[1] for c in calls[i:j + 1]), file_name, line_of(text, calls[i][2]), "strladder"))
		i = j + 1
	return found


def groups(found):
	"""Exact sets grouped, then groups whose sets differ by one value joined."""
	exact = collections.defaultdict(list)
	for o in found:
		exact[o[0]].append(o)
	parent = {k: k for k in exact}

	def root(k):
		while parent[k] != k:
			parent[k] = parent[parent[k]]
			k = parent[k]
		return k
	by_subset = collections.defaultdict(list)
	for k in exact:
		for x in k:
			by_subset[k - {x}].append(k)
		by_subset[k].append(k)
	for subset, keys in by_subset.items():
		if len(subset) >= 3:
			for k in keys[1:]:
				parent[root(k)] = root(keys[0])
	joined = collections.defaultdict(list)
	for k in exact:
		joined[root(k)] += exact[k]
	result = []
	for k, places in joined.items():
		if len(places) >= 2 and not (len(set(p[1] for p in places)) == 1 and len(places) < 3):
			result.append({"size": len(k), "near": len(set(p[0] for p in places)) > 1, "places": [(p[1], p[2], p[3], sorted(p[0])) for p in places]})
	result.sort(key=lambda g: -len(g["places"]) * g["size"])
	return result


def main():
	found = []
	string_ladders = []
	for file_name in analysed_files():
		text = strip_comments(read_text(file_name))
		found += occurrences(file_name, text)
		for ladder in ladders(file_name, text):
			found.append(ladder)
			if len(ladder[0]) >= 4:
				string_ladders.append((sorted(ladder[0]), ladder[1], ladder[2]))
	result = groups(found)
	print("sets:", len(found), "groups:", len(result), "places:", sum(len(g["places"]) for g in result), "near groups:", sum(g["near"] for g in result), "string ladders of 4 or more:", len(string_ladders))
	with open(sys.argv[1], "w") as out:
		json.dump(result, out)
	with open(sys.argv[1] + ".ladders", "w") as out:
		json.dump(string_ladders, out)


if __name__ == "__main__":
	main()
