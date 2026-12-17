#!/usr/bin/env python3
"""Prototypes the checks of AnalysisPlan.txt's Step 0c (what a read of the HCP65 emulator found), step 13a:

    python3 "HCP65-IDE/reports/Analysis prototypes/structure.py" <out.json> [<folder for samples>]

Run from the folder holding the checkouts.  It reads the tracked .cpp and .h of CommonLibraries/Libraries, HCP65-IDE
and HCP65 without their tests, as house-style text: a function is a definition whose header starts in column 0 with
"{" alone on the next line and "}" in column 0; a class's declaration ends at "};" in column 0; a field's name
starts with m and its type's letters.  Each check's candidates are counted and written to <out.json> by the
check's name, each a line of text starting with its place; with a folder, 20 of each are drawn (the seed is the
day) into sample_<Check>.txt there, for a reader to judge as sample.py's are.

The checks, as Step 0c has them: OptionalCollaborator (E1), ClassCohesion and ForwardingCluster (E2),
LargeClass (E2 by size), BoundaryCount (E3), BaseKnowsDerived (E4), RepeatedBranch and SharedStringMacros (E5: RepeatedValueSet widened),
LookupDowncast (E6), ClassFieldsMissing (E7), LongFunction and PlanReference (E8).  E9 is nearduplicates.py's.
"""
import collections
import json
import os
import random
import re
import sys

from analysisfiles import LEFT_OUT_0C, REPOSITORIES_0C, analysed_files, line_of, read_text, strip_comments

SAMPLE = 20
SEED = 20261217

DEFINITION = re.compile(r"^(?!(?:class|struct|enum|union|namespace|typedef|extern|static const|const)\b)([A-Za-z_][\w<>:\*&, ]*?[\s\*&])((?:(\w+)::)?(~?\w+))\(([^;{}]*)\)\s*(const)?\s*\n\{\n(.*?)^\}", re.M | re.S)
CLASS = re.compile(r"^(?:class|struct)\s+(\w+)\s*(?::\s*([^{;]*?))?\s*\n?\{\n(.*?)^\};", re.M | re.S)
FIELD_USE = re.compile(r"\bm[a-z]{1,5}[A-Z]\w*")
KEYWORDS = frozenset("if else for while do switch case default return break continue goto sizeof new delete NULL true false this const static void int char bool float double unsigned signed long short".split())


class Function:
	def __init__(self, file_name, line, klass, name, returns, body):
		self.file_name = file_name
		self.line = line
		self.klass = klass
		self.name = name
		self.returns = returns.strip()
		self.body = body

	def place(self):
		return "%s:%d" % (self.file_name, self.line)

	def full_name(self):
		return (self.klass + "::" if self.klass else "") + self.name


class Source:
	"""What the checks read: every file's text without comments, its functions and its classes."""

	def __init__(self, texts):
		self.raw = texts
		self.texts = {name: strip_comments(text) for name, text in texts.items()}
		self.functions = []
		self.classes = {}  #name -> (file, line, bases, body)
		for name, text in sorted(self.texts.items()):
			for m in DEFINITION.finditer(text):
				self.functions.append(Function(name, line_of(text, m.start()), m.group(3), m.group(4), m.group(1), m.group(7)))
			for m in CLASS.finditer(text):
				bases = re.findall(r"(?:public|protected|private)?\s*(\w+)\s*(?:<[^>]*>)?\s*(?:,|$)", m.group(2) or "")
				self.classes.setdefault(m.group(1), (name, line_of(text, m.start()), bases, m.group(3)))

	def derives_from(self, derived, base):
		seen = set()
		pending = [derived]
		while pending:
			name = pending.pop()
			if name in seen or name not in self.classes:
				continue
			seen.add(name)
			for b in self.classes[name][2]:
				if b == base:
					return True
				pending.append(b)
		return False

	def by_class(self):
		grouped = collections.defaultdict(list)
		for f in self.functions:
			if f.klass:
				grouped[f.klass].append(f)
		return grouped

	def field_types(self):
		"""Each pointer field's class, by the field's name: the names that have one class only."""
		types = collections.defaultdict(set)
		for name, (_, _, _, body) in self.classes.items():
			for m in re.finditer(r"^\t+(\w+)\s*\*\s*(m\w+);", body, re.M):
				types[m.group(2)].add(m.group(1))
		return {field: next(iter(t)) for field, t in types.items() if len(t) == 1}


def optional_collaborator(source):
	"""E1: a pointer tested for NULL, one branch calling its member and the other the same member of another object."""
	types = source.field_types()
	ternary = re.compile(r"\b(\w+)\s*\?\s*\1->(\w+)\([^;]*?\)\s*:\s*([\w\.\[\]>-]+?)(?:->|\.)\2\(")
	if_else = re.compile(r"if \((!?)(\w+)\)\s*\{([^{}]*)\}\s*else\s*\{([^{}]*)\}")
	by_type = collections.defaultdict(list)
	for f in source.functions:
		found = set()
		for m in ternary.finditer(f.body):
			if m.group(3) != m.group(1):
				found.add((m.group(1), m.group(2)))
		for m in if_else.finditer(f.body):
			pointer = m.group(2)
			own, other = (m.group(4), m.group(3)) if m.group(1) else (m.group(3), m.group(4))
			for call in re.finditer(r"\b%s->(\w+)\(" % re.escape(pointer), own):
				if re.search(r"\b(?!%s\b)[\w\.\[\]>-]+(?:->|\.)%s\(" % (re.escape(pointer), call.group(1)), other):
					found.add((pointer, call.group(1)))
		for pointer, member in sorted(found):
			by_type[types.get(pointer, "?" + pointer)].append("%s %s: %s->%s() or another's" % (f.place(), f.full_name(), pointer, member))
	return ["%s %s is optional in %d branches: %s" % (places[0].split(" ")[0], t, len(places), "; ".join(places[:8])) for t, places in sorted(by_type.items()) if len(places) >= 3]


def forwarding_cluster(source, least_members=0, most_share=1.0):
	"""E2: five members or more of a class whose whole body calls a member of one field.  Narrowed (an adapter or a
	decorator is mostly such members, and is right to be): only in a class of least_members or more, the cluster
	at most most_share of them."""
	whole = re.compile(r"\s*(?:return\s+)?(m\w+)(?:->|\.)\w+\([^;{}]*\);\s*$")
	found = []
	for klass, functions in sorted(source.by_class().items()):
		by_field = collections.defaultdict(list)
		for f in functions:
			m = whole.match(f.body)
			if m:
				by_field[m.group(1)].append(f)
		for field, members in sorted(by_field.items()):
			if len(members) >= 5 and len(functions) >= least_members and len(members) <= most_share * len(functions):
				found.append("%s %s: %d members only call %s's: %s" % (members[0].place(), klass, len(members), field, ", ".join(x.name for x in members[:10])))
	return found


LIFECYCLE = re.compile(r"^(?:Init|Kill|Reset|Class|Free|Save|Load|Clear|Dump|Validate)")


def components(functions, hub_share):
	"""LCOM4's groups: the class's functions joined by a field both use or a call of one by the other.  Left out: a
	field that more than hub_share of them use, and the functions that start and end the object (they use every
	field, so join every group).  Returns (the groups, the hubs)."""
	functions = [f for f in functions if not LIFECYCLE.match(f.name)]
	names = {f.name for f in functions}
	uses = {}
	counts = collections.Counter()
	for f in functions:
		fields = set(FIELD_USE.findall(f.body))
		calls = {c for c in re.findall(r"(?<![\.>\w])(\w+)\(", f.body) if c in names and c != f.name}
		uses[f] = (fields, calls)
		counts.update(fields)
	hubs = {field for field, n in counts.items() if n > hub_share * len(functions)}
	parent = {f.name: f.name for f in functions}

	def find(x):
		while parent[x] != x:
			parent[x] = parent[parent[x]]
			x = parent[x]
		return x

	by_field = {}
	for f in functions:
		fields, calls = uses[f]
		for field in fields - hubs:
			if field in by_field:
				parent[find(f.name)] = find(by_field[field])
			by_field[field] = f.name
		for call in calls:
			parent[find(f.name)] = find(call)
	groups = collections.defaultdict(set)
	for f in functions:
		if uses[f][0] - hubs or uses[f][1]:
			groups[find(f.name)].add(f.name)
	return sorted(groups.values(), key=len, reverse=True), hubs


def class_cohesion(source, least=40, hub_share=0.15):
	"""E2: a class of 40 member functions or more that falls into three groups of three or more."""
	found = []
	for klass, functions in sorted(source.by_class().items()):
		if len(functions) < least:
			continue
		groups, hubs = components(functions, hub_share)
		big = [g for g in groups if len(g) >= 3]
		if len(big) >= 3:
			found.append("%s %s: %d members in %d groups of 3 or more (%s), hubs left out: %s" % (functions[0].place(), klass, len(functions), len(big), "; ".join("%d: %s" % (len(g), " ".join(sorted(g)[:4])) for g in big[:5]), " ".join(sorted(hubs)) or "none"))
	return found


def large_class(source, least=80):
	"""E2, by size alone: a class of 80 member functions or more."""
	return ["%s %s: %d members" % (functions[0].place(), klass, len(functions)) for klass, functions in sorted(source.by_class().items()) if len(functions) >= least]


def boundary_count(source, passed_on=False):
	"""E3: a count field compared with an index in three functions or more and taken from one in three or more.
	Narrowed (passed_on: elapsed times and widths are compared and subtracted too): the index less the count is an
	argument of a call, in two functions or more, and the count is compared in two or more."""
	found = []
	for klass, functions in sorted(source.by_class().items()):
		compared = collections.defaultdict(list)
		offset = collections.defaultdict(list)
		for f in functions:
			body = re.sub(r"\bfor \([^\n]*\)", "", f.body)
			for field in set(re.findall(r"\bmu?i[A-Z]\w*", body)):
				e = re.escape(field)
				if re.search(r"\w\s*(?:<|>=|>|<=)\s*%s\b(?!\s*[\*\(\[\.])|\b%s\s*(?:<|>=|>|<=)\s*\w" % (e, e), body):
					compared[field].append(f)
				if passed_on:
					if re.search(r"[\(,]\s*[\w\.>\-\[\]]+\s*-\s*%s\s*[,\)]" % e, body):
						offset[field].append(f)
				elif re.search(r"[\w\)\]]\s*-\s*%s\b|\b%s\s*\+\s*\w|\w\s*\+\s*%s\b" % (e, e, e), body):
					offset[field].append(f)
		for field in sorted(compared):
			if len(compared[field]) >= (2 if passed_on else 3) and len(offset[field]) >= (2 if passed_on else 3):
				found.append("%s %s::%s is compared with an index in %d functions and offsets one in %d: %s" % (offset[field][0].place(), klass, field, len(compared[field]), len(offset[field]), ", ".join(x.name for x in offset[field][:6])))
	return found


def base_knows_derived(source):
	"""E4: a virtual of a base class returning a pointer to one of its derived classes."""
	found = []
	for klass, (file_name, line, _, body) in sorted(source.classes.items()):
		for m in re.finditer(r"virtual\s+(?:const\s+)?(\w+)\s*\*\s*(\w+)\(", body):
			if m.group(1) != klass and source.derives_from(m.group(1), klass):
				calls = sum(len(re.findall(r"(?:->|\.)%s\(" % m.group(2), text)) for text in source.texts.values())
				found.append("%s:%d %s::%s() returns its derived %s*; %d calls" % (file_name, line + body.count("\n", 0, m.start()) + 2, klass, m.group(2), m.group(1), calls))
	return found


def shape(text):
	"""A body's text with each name and literal replaced by its kind: what two branches the same but for names share."""
	text = re.sub(r'"(?:[^"\\\n]|\\.)*"', "S", text)
	text = re.sub(r"'(?:[^'\\\n]|\\.)*'", "C", text)
	text = re.sub(r"\b(?:0[xX][0-9a-fA-F]+|\d+)[uUlLfF]*\b", "N", text)
	text = re.sub(r"\b[A-Za-z_]\w*\b", lambda m: m.group(0) if m.group(0) in KEYWORDS else "I", text)
	return re.sub(r"\s+", "", text)


def statements_of(body):
	"""A branch's statements, not counting the break or continue that ends it."""
	return body.count(";") - len(re.findall(r"\b(?:break|continue)\s*;", body))


def repeated_branch(source, least=4, statements=3, calls=False):
	"""E5: four if, else if or case bodies or more, one after another, the same but for names and literals, each
	of three statements or more.  Narrowed (calls: a switch setting two values a case is a table, and right): each
	body calls something and has two statements or more besides its break; an if's three, since two are mostly
	a guard's (clean up, return the error)."""
	found = []
	for f in source.functions:
		lines = f.body.split("\n")
		branches = []  #(indent, line index, body)
		i = 0
		while i < len(lines):
			m = re.match(r"^(\t+)(?:else )?if \(.*\)\s*$", lines[i])
			if m and i + 1 < len(lines) and lines[i + 1] == m.group(1) + "{":
				j = i + 2
				while j < len(lines) and lines[j] != m.group(1) + "}":
					j += 1
				branches.append((m.group(1), i, "\n".join(lines[i + 2:j]), "if"))
				i += 2  #Into the body: an if inside is a branch of its own run.
				continue
			m = re.match(r"^(\t+)(?:case .*|default\s*):\s*$", lines[i])
			if m:
				j = i + 1
				while j < len(lines) and not re.match(r"^%s(?:case .*:|default\s*:|\})\s*$" % m.group(1), lines[j]):
					j += 1
				if j > i + 1:
					branches.append((m.group(1), i, "\n".join(lines[i + 1:j]), "case"))
			i += 1
		by_indent = collections.defaultdict(list)
		for b in branches:
			by_indent[(b[0], b[3])].append(b)
		for run in by_indent.values():
			start = 0
			while start < len(run):
				s = shape(run[start][2])
				end = start + 1
				while end < len(run) and shape(run[end][2]) == s:
					end += 1
				body = run[start][2]
				enough = (statements_of(body) >= (3 if run[start][3] == "if" else 2) and re.search(r"\w\(", body)) if calls else body.count(";") >= statements
				if end - start >= least and enough:
					found.append("%s:%d %s: %d %s bodies one after another the same but for names, %d statements each" % (f.file_name, f.line + 2 + run[start][1], f.full_name(), end - start, run[start][3], run[start][2].count(";")))
				start = end
	return found


def shared_string_macros(source, least=6):
	"""E5: six string macros or more named in two files or more (not the file that defines them, nor its .cpp)."""
	defined = {}
	for name, text in source.texts.items():
		for m in re.finditer(r'^#define\s+(\w+)\s+"', text, re.M):
			defined.setdefault(m.group(1), name)
	used = {}
	for name, text in source.texts.items():
		if not name.endswith(".cpp"):
			continue
		macros = frozenset(w for w in set(re.findall(r"\b[A-Z][A-Z0-9_]{3,}\b", text)) if w in defined and os.path.splitext(defined[w])[0] != os.path.splitext(name)[0])
		if len(macros) >= least:
			used[name] = macros
	found = []
	names = sorted(used)
	for i, a in enumerate(names):
		for b in names[i + 1:]:
			both = used[a] & used[b]
			if len(both) >= least:
				found.append("%s and %s both name %d string macros: %s" % (a, b, len(both), " ".join(sorted(both)[:8])))
	return found


def lookup_downcast(source):
	"""E6: a cast to a derived class of a call returning its base, three times or more for one function."""
	returns = collections.defaultdict(set)
	for klass, (_, _, _, body) in source.classes.items():
		for m in re.finditer(r"^\t+(?:virtual\s+|static\s+)?(?:const\s+)?(\w+)\s*\*\s*(\w+)\(", body, re.M):
			returns[m.group(2)].add(m.group(1))
	cast = re.compile(r"(?:\(\s*(\w+)\s*\*\s*\)|static_cast<\s*(\w+)\s*\*\s*>\()\s*(?:[\w\.\[\]]+(?:->|\.))*(\w+)\(")
	places = collections.defaultdict(list)
	for name, text in sorted(source.texts.items()):
		for m in cast.finditer(text):
			to = m.group(1) or m.group(2)
			for base in returns.get(m.group(3), ()):
				if base != to and source.derives_from(to, base):
					places[(m.group(3), base)].append("%s:%d to %s" % (name, line_of(text, m.start()), to))
	return ["%s cast %d times: %s() returns %s*: %s" % (p[0].split(" ")[0], len(p), function, base, "; ".join(p[:8])) for (function, base), p in sorted(places.items()) if len(p) >= 3]


def class_fields_missing(source):
	"""E7: a Ptr<> or Weak<> field that the class's Class() doesn't name."""
	found = []
	for f in source.functions:
		if f.name != "Class" or f.klass not in source.classes:
			continue
		file_name, line, _, body = source.classes[f.klass]
		for m in re.finditer(r"^\t+(?:Ptr|Weak)<[^;\n]*>\s+(\w+)(?:\[[^\]]*\])?;", body, re.M):
			if not re.search(r"\b%s\b" % m.group(1), f.body):
				found.append("%s:%d %s::%s is a managed field that Class() (%s) doesn't name" % (file_name, line + body.count("\n", 0, m.start()) + 2, f.klass, m.group(1), f.place()))
	return found


def long_function(source, lines=100, branches=25, tables=True):
	"""E8: a function of over 100 lines, or 25 branches (if, for, while, case, && and ||).  Narrowed (not tables: a
	long list of rows with no branches is data): over 100 lines with a branch for every ten, or over 40 branches."""
	found = []
	for f in source.functions:
		length = f.body.count("\n")
		count = len(re.findall(r"\b(?:if|for|while|case)\b|&&|\|\|", f.body))
		if (length > lines or count > branches) if tables else ((length > lines and count * 10 >= length) or count > 40):
			found.append("%s %s: %d lines, %d branches" % (f.place(), f.full_name(), length, count))
	return found


def plan_reference(source):
	"""E8: a comment citing a plan's file."""
	found = []
	for name, text in sorted(source.raw.items()):
		for m in re.finditer(r"//[^\n]*?\b(\w+Plan\d*\.txt)[^\n]*", text):
			found.append("%s:%d %s" % (name, line_of(text, m.start()), m.group(0).strip()[:160]))
	return found


#Each check as Step 0c first had it, and (Narrowed) as the first sample's reading narrowed it.
CHECKS = (
	("OptionalCollaborator", optional_collaborator),
	("ForwardingCluster", forwarding_cluster),
	("ForwardingClusterNarrowed", lambda source: forwarding_cluster(source, 40, 0.25)),
	("ClassCohesion", class_cohesion),
	("LargeClass", large_class),
	("BoundaryCount", boundary_count),
	("BoundaryCountNarrowed", lambda source: boundary_count(source, True)),
	("BaseKnowsDerived", base_knows_derived),
	("RepeatedBranch", repeated_branch),
	("RepeatedBranchNarrowed", lambda source: repeated_branch(source, calls=True)),
	("SharedStringMacros", shared_string_macros),
	("LookupDowncast", lookup_downcast),
	("ClassFieldsMissing", class_fields_missing),
	("LongFunction", long_function),
	("LongFunctionNarrowed", lambda source: long_function(source, tables=False)),
	("PlanReference", plan_reference),
)


def main():
	files = analysed_files(repositories=REPOSITORIES_0C, left_out=LEFT_OUT_0C)
	source = Source({name: read_text(name) for name in files})
	print("files:", len(files), "functions:", len(source.functions), "classes:", len(source.classes))
	results = {}
	random.seed(SEED)
	for check, function in CHECKS:
		results[check] = function(source)
		by_repository = collections.Counter(row.split("/")[0] for row in results[check])
		print("%s: %d (%s)" % (check, len(results[check]), ", ".join("%s %d" % x for x in sorted(by_repository.items()))))
		if len(sys.argv) > 2:
			rows = random.sample(results[check], min(SAMPLE, len(results[check])))
			with open(os.path.join(sys.argv[2], "sample_" + check + ".txt"), "w") as out:
				out.write("".join("%d. %s\n" % (i + 1, row) for i, row in enumerate(rows)))
	with open(sys.argv[1], "w") as out:
		json.dump(results, out, indent=1)


if __name__ == "__main__":
	main()
