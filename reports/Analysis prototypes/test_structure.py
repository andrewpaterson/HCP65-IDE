#!/usr/bin/env python3
"""Tests structure.py's and nearduplicates.py's rules on small sources: for each check, code it must report and code
like it that it must leave.

    python3 "HCP65-IDE/reports/Analysis prototypes/test_structure.py"
"""
import unittest

import nearduplicates
import structure


def function(header, body):
	return header + "\n{\n" + body + "}\n\n"


def source(cpp="", h=""):
	return structure.Source({"A.cpp": cpp, "A.h": h})


def ladder(count, body):
	return "".join("\tif (Is(%d))\n\t{\n%s\t}\n" % (i, body % {"i": i}) for i in range(count))


class TestStructure(unittest.TestCase):
	def test_optional_collaborator(self):
		h = "class CRunner\n{\n\tCMachine*\tmpcMachine;\n\tCThing*\tmpcThing;\n};\n"
		either = "\tif (mpcMachine)\n\t{\n\t\tmpcMachine->%s();\n\t}\n\telse\n\t{\n\t\tmpcOne->%s();\n\t}\n"
		cpp = function("void CRunner::Reset(void)", either % ("Reset", "Reset"))
		cpp += function("void CRunner::Run(void)", either % ("Run", "Run"))
		cpp += function("bool CRunner::IsStopped(void)", "\treturn mpcMachine ? mpcMachine->IsStopped() : mpcOne->IsStopped();\n")
		#Not the same member in the other branch, so not a choice between two objects.
		cpp += function("void CRunner::Other(void)", "\tif (mpcThing)\n\t{\n\t\tmpcThing->Stop();\n\t}\n\telse\n\t{\n\t\tmpcOne->Start();\n\t}\n" * 3)
		found = structure.optional_collaborator(source(cpp, h))
		self.assertEqual(len(found), 1)
		self.assertIn("CMachine is optional in 3 branches", found[0])
		#Two branches are under the three.
		self.assertEqual(structure.optional_collaborator(source(function("void CRunner::Reset(void)", either % ("Reset", "Reset")) * 2, h)), [])

	def test_forwarding_cluster(self):
		forwards = "".join(function("int CBig::Get%d(void)" % i, "\treturn mpcMain->Get%d();\n" % i) for i in range(5))
		others = "".join(function("int CBig::Do%d(void)" % i, "\tmiCount += %d;\n\treturn miCount;\n" % i) for i in range(40))
		self.assertEqual(len(structure.forwarding_cluster(source(forwards))), 1)
		self.assertEqual(structure.forwarding_cluster(source(forwards[:-len(function("int CBig::Get4(void)", "\treturn mpcMain->Get4();\n"))])), [])
		#Narrowed: an adapter (all of it forwards) is left, a large class a few of whose members forward isn't.
		self.assertEqual(structure.forwarding_cluster(source(forwards), 40, 0.25), [])
		self.assertEqual(len(structure.forwarding_cluster(source(forwards + others), 40, 0.25)), 1)

	def test_class_cohesion_and_size(self):
		def group(prefix, field, count):
			return "".join(function("void CBig::%s%d(void)" % (prefix, i), "\t%s = %d;\n\tmcAll.Touch();\n" % (field, i)) for i in range(count))
		three = group("A", "miA", 14) + group("B", "miB", 14) + group("C", "miC", 14)
		init = function("void CBig::Init(void)", "\tmiA = 0;\n\tmiB = 0;\n\tmiC = 0;\n")
		#A third of the members use each field here, so only the field all of them use is taken as a hub.
		found = structure.class_cohesion(source(three + init), hub_share=0.5)
		self.assertEqual(len(found), 1)
		self.assertIn("3 groups of 3 or more", found[0])
		self.assertIn("mcAll", found[0])  #The hub every member uses is left out, or they are one group.
		#One function using two of the fields joins their groups: two are left.
		joined = function("void CBig::Join(void)", "\tmiA = miB;\n")
		self.assertEqual(structure.class_cohesion(source(three + init + joined), hub_share=0.5), [])
		#At the measure's own share a job that many members do is all hubs: the limit Step 0c's results record.
		self.assertEqual(structure.class_cohesion(source(three + init)), [])
		self.assertEqual(structure.large_class(source(three)), [])
		self.assertEqual(len(structure.large_class(source(three + group("D", "miD", 40)))), 1)

	def test_boundary_count(self):
		def members(passed):
			text = ""
			for i in range(3):
				use = "\treturn Peek(uiSpace - muiMPUs, %d);\n" % i if passed else "\tuiSpace = uiSpace - muiMPUs;\n\treturn uiSpace;\n"
				text += function("int CTarget::F%d(size uiSpace)" % i, "\tif (uiSpace < muiMPUs)\n\t{\n\t\treturn 0;\n\t}\n" + use)
			return text
		self.assertEqual(len(structure.boundary_count(source(members(False)))), 1)
		self.assertEqual(structure.boundary_count(source(members(False)), True), [])
		self.assertEqual(len(structure.boundary_count(source(members(True)), True)), 1)
		#A loop's bound isn't a comparison with an index.
		loops = "".join(function("int CTarget::L%d(void)" % i, "\tfor (i = 0; i < muiMPUs; i++)\n\t{\n\t\tUse(i - muiMPUs);\n\t}\n") for i in range(3))
		self.assertEqual(structure.boundary_count(source(loops)), [])

	def test_base_knows_derived(self):
		h = "class CBoard;\nclass CDevice\n{\npublic:\n\tvirtual CBoard*\tAsBoard(void);\n\tvirtual CDevice*\tNext(void);\n\tvirtual COther*\tOther(void);\n};\n\n"
		h += "class CBoard : public CDevice\n{\n\tint\tmiX;\n};\n\nclass COther\n{\n\tint\tmiY;\n};\n"
		found = structure.base_knows_derived(source("void F(CDevice* pc)\n{\n\tpc->AsBoard();\n\tpc->AsBoard();\n}\n", h))
		self.assertEqual(len(found), 1)
		self.assertIn("CDevice::AsBoard() returns its derived CBoard*; 2 calls", found[0])

	def test_repeated_branch(self):
		create = "\t\tpc%(i)d = New%(i)d();\n\t\tpc%(i)d->Init();\n\t\treturn pc%(i)d;\n"
		self.assertEqual(len(structure.repeated_branch(source(function("void* Create(void)", ladder(4, create))))), 1)
		self.assertEqual(structure.repeated_branch(source(function("void* Create(void)", ladder(3, create)))), [])
		#A fourth body of another shape ends the run.
		self.assertEqual(structure.repeated_branch(source(function("void* Create(void)", ladder(3, create) + ladder(1, "\t\tpc = Other(1, 2);\n\t\tpc->Init();\n\t\treturn pc;\n")))), [])
		table = function("void Facts(int i)", "\tswitch (i)\n\t{\n" + "".join("\tcase %d:\n\t\tiA = %d;\n\t\tiB = %d;\n\t\tbreak;\n" % (i, i, i) for i in range(5)) + "\t}\n")
		guard = function("bool Guard(void)", ladder(4, "\t\tPop(%(i)d);\n\t\treturn false;\n"))
		calls = function("void Do(int i)", "\tswitch (i)\n\t{\n" + "".join("\tcase %d:\n\t\tInit(%d);\n\t\tAdd(%d);\n\t\tbreak;\n" % (i, i, i) for i in range(5)) + "\t}\n")
		self.assertEqual(len(structure.repeated_branch(source(table))), 1)
		#Narrowed: a table of values and a run of guards are left; cases that call aren't.
		self.assertEqual(structure.repeated_branch(source(table + guard), calls=True), [])
		self.assertEqual(len(structure.repeated_branch(source(calls), calls=True)), 1)

	def test_shared_string_macros(self):
		defines = "".join('#define NAME_%d "n%d"\n' % (i, i) for i in range(6))
		uses = function("void Use(void)", "".join("\tSay(NAME_%d);\n" % i for i in range(6)))
		texts = {"Names.h": defines, "Names.cpp": uses, "One.cpp": uses, "Two.cpp": uses, "Few.cpp": function("void Use(void)", "\tSay(NAME_1);\n")}
		found = structure.shared_string_macros(structure.Source(texts))
		self.assertEqual(len(found), 1)  #Not Names.cpp, the macros' own file, nor Few.cpp.
		self.assertIn("One.cpp and Two.cpp both name 6 string macros", found[0])

	def test_lookup_downcast(self):
		h = "class CDevice\n{\n\tint\tmiX;\n};\n\nclass CAudio : public CDevice\n{\n\tint\tmiY;\n};\n\n"
		h += "class CMainboard\n{\npublic:\n\tCDevice*\tFindBoard(const char* sz);\n\tCAudio*\tFindAudio(void);\n\tvoid*\tFindAny(void);\n};\n"
		cast = "\tpc = (CAudio*)mcMainboard.FindBoard(\"A\");\n"
		self.assertEqual(len(structure.lookup_downcast(source(function("void F(void)", cast * 2 + "\tpc = static_cast<CAudio*>(FindBoard(\"A\"));\n"), h))), 1)
		self.assertEqual(structure.lookup_downcast(source(function("void F(void)", cast * 2), h)), [])
		#A cast to the type returned, or of a void*, isn't a downcast.
		self.assertEqual(structure.lookup_downcast(source(function("void F(void)", "\tpc = (CAudio*)FindAudio();\n\tpc = (CAudio*)FindAny();\n" * 3), h)), [])

	def test_class_fields_missing(self):
		h = "class CApp : public CObject\n{\n\tPtr<CWindow>\tmpWindow;\n\tPtr<CMenu>\tmapMenus[2];\n\tWeak<CThing>\tmwThing;\n\tCChars\tmszName;\n};\n"
		named = "\tM_Pointer(mpWindow);\n\tM_Pointer(mapMenus[0]);\n\tM_Pointer(mapMenus[1]);\n"
		found = structure.class_fields_missing(source(function("void CApp::Class(void)", named), h))
		self.assertEqual(len(found), 1)  #mszName is unmanaged: not asked for.
		self.assertIn("CApp::mwThing", found[0])
		self.assertEqual(structure.class_fields_missing(source(function("void CApp::Class(void)", named + "\tW_Pointer(mwThing);\n"), h)), [])

	def test_long_function(self):
		rows = function("void Table(void)", "\tAdd(1);\n" * 120)
		branches = function("void Logic(void)", "\tif (a)\n\t{\n\t\tDo();\n\t}\n" * 30)
		short = function("void Short(void)", "\tDo();\n")
		self.assertEqual(len(structure.long_function(source(rows + branches + short))), 2)
		found = structure.long_function(source(rows + branches + short), tables=False)
		self.assertEqual(len(found), 1)  #Narrowed: the table is data.
		self.assertIn("Logic", found[0])

	def test_plan_reference(self):
		cpp = "//As decided (MultiprocessingPlan.txt B8).\nchar* gsz = \"SomePlan.txt\";\n//A plan of work.\n/* CleanupPlan3.txt */\n"
		found = structure.plan_reference(source(cpp))
		self.assertEqual(len(found), 1)  #A // comment's only: not a string's, nor a sentence about plans.
		self.assertTrue(found[0].startswith("A.cpp:1 "))

	def test_definitions(self):
		cpp = "static const int gai[2] =\n{\n\t1, 2\n};\n\n" + function("uint8* CThing::Get(int i) const", "\treturn NULL;\n") + function("CThing::~CThing()", "\tKill();\n")
		names = [f.full_name() for f in source(cpp).functions]
		self.assertEqual(names, ["CThing::Get"])  #Not the array; a destructor has no return type, so isn't read.


class TestNearDuplicates(unittest.TestCase):
	def test_shape_only(self):
		switch = "\tswitch (i)\n\t{\n\tcase A:\n\tcase B:\n\t\treturn true;\n\tdefault:\n\t\treturn false;\n\t}\n"
		self.assertTrue(nearduplicates.is_shape_only(switch))
		self.assertTrue(nearduplicates.is_shape_only("\tint\ti;\n\n\tif (a == 1)\n\t{\n\t\treturn 2;\n\t}\n\treturn 3;\n"))
		self.assertFalse(nearduplicates.is_shape_only(switch.replace("return true", "return Check(i)")))
		self.assertFalse(nearduplicates.is_shape_only("\tfor (i = 0; i < 3; i++)\n\t{\n\t\tn++;\n\t}\n\treturn n;\n"))
		self.assertEqual(nearduplicates.values(switch) & nearduplicates.values(switch.replace("A", "C").replace("B", "D")), set())

	def test_names(self):
		count = "\tiCount = 0;\n\tfor (i = 0; i < %s; i++)\n\t{\n\t\tif (%s[i])\n\t\t{\n\t\t\tiCount++;\n\t\t}\n\t}\n\treturn iCount;\n"
		self.assertEqual(nearduplicates.names(count % ("NUM_A", "mabA")) & nearduplicates.names(count % ("NUM_B", "uiSaved")), set())
		self.assertEqual(nearduplicates.names("\tpcTag->GetAttribute(szName);\n") & nearduplicates.names("\tsz = pc->GetAttribute(sz);\n"), {"GetAttribute"})

	def test_body_at(self):
		text = "int F(void)\n{\n\treturn 1;\n}\n\nint G(void)\n{\n\treturn 2;\n}\n"
		self.assertEqual(nearduplicates.body_at(text, 6), "\treturn 2;")


if __name__ == "__main__":
	unittest.main()
