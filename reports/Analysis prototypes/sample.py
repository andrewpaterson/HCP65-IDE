#!/usr/bin/env python3
"""Draws the samples read for the prototypes' precision (AnalysisPlan.txt, Step 0b S6):

    python3 "HCP65-IDE/reports/Analysis prototypes/sample.py" <folder>

<folder> holds the other prototypes' output: valuesets.json (and .ladders), hidden.json, helpers.json and
parameters.json.  20 findings of each check are drawn (the seed is the day they were first drawn) and written to
sample_<Check>.txt there, one a line, for a reader to judge against the code: TP (a change a reviewer of this code
would want), weak (real but small), idiom (matched but right as it is) or tool (matched wrongly).
"""
import json
import os
import random
import sys

SAMPLE = 20
SEED = 20261207


def write(folder, check, rows):
	with open(os.path.join(folder, "sample_" + check + ".txt"), "w") as out:
		out.write("".join("%d. %s\n" % (i + 1, row) for i, row in enumerate(rows)))


def load(folder, name):
	with open(os.path.join(folder, name)) as source:
		return json.load(source)


def main():
	folder = sys.argv[1]
	random.seed(SEED)
	groups = load(folder, "valuesets.json")
	write(folder, "RepeatedValueSet", ["%d places%s: " % (len(g["places"]), " (near: sets differ by one)" if g["near"] else "") + "; ".join("%s:%d [%s] %s" % (p[0], p[1], p[2], " ".join(p[3][:8])) for p in g["places"][:8]) for g in random.sample(groups, SAMPLE)])
	ladders = load(folder, "valuesets.json.ladders")
	write(folder, "StringDispatch", ["%s:%d ladder of %d compares: %s" % (x[1], x[2], len(x[0]), " ".join(x[0][:8])) for x in random.sample(ladders, SAMPLE)])
	hidden = load(folder, "hidden.json")
	write(folder, "HiddenArgumentMember", ["%s:%d member %s (%s)" % (x[0], x[1], x[2], "saved to a local, changed, put back" if x[3] == "saved" else "set, then reset to the opposite value after a call") for x in random.sample(hidden, SAMPLE)])
	helpers = load(folder, "helpers.json")
	write(folder, "HelperBypassed", ["%s:%d writes inline what helper %s (%s) returns: %s" % tuple(x) for x in random.sample(helpers, SAMPLE)])
	parameters = load(folder, "parameters.json")
	write(folder, "DataClump", ["params (%s) together in %d functions: " % (", ".join(c[0]), len(c[1])) + "; ".join("%s:%d" % (a, b) for a, b in c[1][:6]) for c in random.sample(parameters["clumps"], SAMPLE)])
	write(folder, "LongParameterList", ["%s:%d %s takes %d parameters" % tuple(x) for x in random.sample(parameters["long"], SAMPLE)])


if __name__ == "__main__":
	main()
