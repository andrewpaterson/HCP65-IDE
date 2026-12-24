#The IDE checks of the other refactorings: Change Signature, Encapsulate, templates, macros, enums, pointers,
#qualifiers, definitions, #includes, exceptions, Reformat, context actions.
#IDEChecks.py runs them, and its constants and the fixtures several areas use are theirs (CleanupPlan2 K4).
import atexit, os, shutil, tempfile
from IDEChecks import *


def MakeReformatCopy():
	#A copy of the navigation checks' project whose Shapes.cpp is Input/Reformat/Messy.cpp: the same functions, laid
	#out against the house style.
	asCopy = MakeNavigationCopy()
	shutil.copyfile(os.path.join(HERE, 'Input', 'Reformat', 'Messy.cpp'), os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Shapes.cpp'))
	return asCopy


def MakeReformatIncludesCopy():
	#MakeReformatCopy's, where Shapes.cpp #includes Spare.h, an item of the project it needs nothing of.
	asCopy = MakeReformatCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	szText = open(os.path.join(szFolder, 'Shapes.cpp'), newline='').read()
	open(os.path.join(szFolder, 'Shapes.cpp'), 'w', newline='').write(szText.replace('#include "Shapes.h"\n', '#include "Shapes.h"\n#include "Spare.h"\n', 1))
	open(os.path.join(szFolder, 'Spare.h'), 'w', newline='').write('#ifndef __SPARE_H__\n#define __SPARE_H__\n\n\nint Spare(void);\n\n\n#endif // __SPARE_H__\n')
	szProject = open(asCopy['SOLUTION'], newline='').read()
	open(asCopy['SOLUTION'], 'w', newline='').write(szProject.replace('<ClInclude Include="Shapes.h" />', '<ClInclude Include="Shapes.h" /><ClInclude Include="Spare.h" />'))
	return asCopy


def MakeMergeCopiesCopy():
	#A copy of Input/MergeCopies: functions whose bodies are the same, in Tally.cpp and Far.cpp, to merge.  Main.cpp
	#prints what they give, so that what is merged can be built and compared by hand.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'MergeCopies')
	shutil.copytree(os.path.join(HERE, 'Input', 'MergeCopies'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'MergeCopies.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeMergeRunsCopy():
	#A copy of Input/MergeRuns: runs of six statements written again, in two functions of no class in Mixer.cpp, and in
	#two of CMixer's there, one of its in MixerMore.cpp and one of CShaker's.  Main.cpp prints what they give.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'MergeRuns')
	shutil.copytree(os.path.join(HERE, 'Input', 'MergeRuns'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'MergeRuns.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeMergeRunsLiteralsCopy():
	#MakeMergeRunsCopy's where a literal of Squeeze's run, of Fold's and of Later's isn't the other places'.
	asCopy = MakeMergeRunsCopy()
	for szName, szOld, szNew in (('Mixer.cpp', 'iFrom % 3', 'iFrom % 5'), ('Mixer.cpp', 'iFold & 15', 'iFold & 7'), ('MixerMore.cpp', 'iLate * 3', 'iLate * 4')):
		szPath = os.path.join(os.path.dirname(asCopy['SOLUTION']), szName)
		with open(szPath, newline='') as cFile:
			szText = cFile.read()
		with open(szPath, 'w', newline='') as cFile:
			cFile.write(szText.replace(szOld, szNew, 1))
	return asCopy


def MakeMergeTotalCopy():
	#MakeMergeCopiesCopy's where a literal of Total's isn't Sum's.
	asCopy = MakeMergeCopiesCopy()
	szPath = os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Tally.cpp')
	with open(szPath, newline='') as cFile:
		szText = cFile.read()
	with open(szPath, 'w', newline='') as cFile:
		cFile.write(szText.replace('iTotal += aiData[j] * 2;', 'iTotal += aiData[j] * 5;', 1))
	return asCopy


def MakeMergeCallsCopy(bLocal):
	#MakeMergeCopiesCopy's with a call of Total where Sum is something else: in a member function of a class with a Sum of
	#its own, or (bLocal) after a local variable of the name.  And a call of Limited in another's arguments.
	asCopy = MakeMergeCopiesCopy()
	szPath = os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Main.cpp')
	with open(szPath, newline='') as cFile:
		szText = cFile.read()
	if bLocal:
		szCall = 'int Local(int* aiValues)\n{\n\tint\tSum;\n\n\tSum = 3;\n\treturn Total(Sum, aiValues);\n}\n\n\n'
	else:
		szCall = 'class CSummer\n{\npublic:\n\tint\tSum(int iFirst, int iSecond);\n\tint\tBoth(int* aiValues);\n};\n\n\nint CSummer::Both(int* aiValues)\n{\n\treturn Total(2, aiValues);\n}\n\n\n'
	szText = szText.replace('int main(void)', szCall + 'int main(void)', 1).replace('cTally.Limited(2)', 'cTally.Limited(cTally.Limited(2), 8)', 1)
	with open(szPath, 'w', newline='') as cFile:
		cFile.write(szText)
	return asCopy


def MakeNamespacesInnerCopy():
	#A copy of Input/Namespaces where Geometry::Detail has a class CDot and Geometry a function DotX that takes one
	#(Shapes.h:35), defined in Shapes.cpp's Geometry block (CleanupPlan3 W1).
	asCopy = MakeNamespacesCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	def Edit(szName, szOld, szNew):
		szPath = os.path.join(szFolder, szName)
		with open(szPath, newline='') as cFile:
			szText = cFile.read()
		assert szOld in szText
		with open(szPath, 'w', newline='') as cFile:
			cFile.write(szText.replace(szOld, szNew, 1))
	Edit('Shapes.h', '\t\tint\tTwice(int i);\n\t}\n}', '\t\tint\tTwice(int i);\n\n\t\tclass CDot\n\t\t{\n\t\tpublic:\n\t\t\tint\tmiX;\n\t\t};\n\t}\n\n\tint\tDotX(Detail::CDot* pcDot);\n}')
	Edit('Shapes.cpp', '\tint\tgiCount = 1;\n', '\tint\tgiCount = 1;\n\n\n\tint DotX(Detail::CDot* pcDot)\n\t{\n\t\treturn pcDot->miX;\n\t}\n')
	return asCopy


def MakeDefinitionsMoreCopy():
	#A copy of Input/Definitions where CValve has a hidden friend, FlowOf (Valve.h:15), and Valve.h namespace Pipes's
	#Measure, declared and not defined (:23); Valve.cpp defines Taps::Drain in a block (Valve.cpp:50) and the static
	#Leak (:61), declared nowhere; and Tank.cpp defines the pure virtual CTank::Vent (Tank.cpp:72) (CleanupPlan3 R12).
	asCopy = MakeDefinitionsCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	szPath = os.path.join(szFolder, 'Valve.h')
	with open(szPath, newline='') as cFile:
		szText = cFile.read()
	szText = szText.replace('\tint\t\t\t\tTurn(int iAngle, bool bFast) const;\n', '\tint\t\t\t\tTurn(int iAngle, bool bFast) const;\n\tfriend int\t\tFlowOf(const CValve& cValve) { return cValve.miFlow; }\n', 1)
	szText = szText.replace('};\n\n\n#endif', '};\n\n\nnamespace Pipes\n{\n\ttypedef int\tTFlow;\n\n\tTFlow\tMeasure(int iAmount);\n}\n\n\n#endif', 1)
	with open(szPath, 'w', newline='') as cFile:
		cFile.write(szText)
	szBanner = '\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n//////////////////////////////////////////////////////////////////////////\n'
	with open(os.path.join(szFolder, 'Valve.cpp'), 'a', newline='') as cFile:
		cFile.write(szBanner + 'namespace Taps\n{\n\tint Drain(int iAmount)\n\t{\n\t\treturn iAmount;\n\t}\n}\n' + szBanner + 'static int Leak(int i)\n{\n\treturn i;\n}\n')
	with open(os.path.join(szFolder, 'Tank.cpp'), 'a', newline='') as cFile:
		cFile.write(szBanner + 'void CTank::Vent(void)\n{\n}\n')
	return asCopy


def MakeDefinitionsOneLineCopy():
	#A copy of Input/Definitions where Valve.h has CCap, a class on one line declaring Size (class CCap { public: int
	#Size(void); };), and Valve.cpp defines CCap::Width, which it doesn't declare (CleanupPlan3 R14).
	asCopy = MakeDefinitionsCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	def Edit(szName, szOld, szNew):
		szPath = os.path.join(szFolder, szName)
		with open(szPath, newline='') as cFile:
			szText = cFile.read()
		assert szOld in szText
		with open(szPath, 'w', newline='') as cFile:
			cFile.write(szText.replace(szOld, szNew, 1))
	Edit('Valve.h', '};\n\n\n#endif', '};\n\n\nclass CCap { public: int Size(void); };\n\n\n#endif')
	with open(os.path.join(szFolder, 'Valve.cpp'), 'a', newline='') as cFile:
		cFile.write('\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n//////////////////////////////////////////////////////////////////////////\n'
			'int CCap::Width(void)\n{\n\treturn 1;\n}\n')
	return asCopy


def MakeExceptionsCopy(bExceptions=True):
	#A copy of Input/Exceptions (ExceptionsPlan.txt stage 10), a solution whose project is compiled with C++ exceptions
	#(its HCP65Compile group's Exceptions, false without bExceptions): CFault is thrown by Check (declared throw(CFault)) and Choose, caught by Guarded,
	#Wrapped's body is a function-try-block, Promise is noexcept and calls Check, Safe is noexcept and calls nothing.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'Exceptions')
	shutil.copytree(os.path.join(HERE, 'Input', 'Exceptions'), szFolder)
	if not bExceptions:
		szFile = os.path.join(szFolder, 'Exceptions.vcxproj')
		szText = open(szFile, newline='').read().replace('<Exceptions>true</Exceptions>', '<Exceptions>false</Exceptions>')
		open(szFile, 'w', newline='').write(szText)
	return {'SOLUTION': os.path.join(szFolder, 'Exceptions.sln'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeEncapsulateTankCopy():
	#A copy of Input/EncapsulateField with STank, a struct with no access labels: miLevel, miCount, the static siTanks
	#and SetCount (Dial.h:36-43); UseTank multiplies miLevel by a sum and reads siTanks (Dial.cpp:53, 54)
	#(CleanupPlan3 R6).
	asCopy = MakeEncapsulateFieldCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	szHeader = os.path.join(szFolder, 'Dial.h')
	with open(szHeader, newline='') as cFile:
		szText = cFile.read()
	szText = szText.replace('};\n\n\n#endif', '};\n\n\nstruct STank\n{\n\tint\t\tmiLevel;\n\tint\t\tmiCount;\n\tstatic int\tsiTanks;\n\n\tvoid\tSetCount(int iCount) { miCount = iCount; }\n};\n\n\n#endif')
	with open(szHeader, 'w', newline='') as cFile:
		cFile.write(szText)
	szBanner = '\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n//////////////////////////////////////////////////////////////////////////\n'
	with open(os.path.join(szFolder, 'Dial.cpp'), 'a', newline='') as cFile:
		cFile.write(szBanner + 'int STank::siTanks = 0;\n' + szBanner + 'int UseTank(STank* psTank, int iA, int iB)\n{\n\tpsTank->miLevel *= iA + iB;\n\treturn psTank->miLevel + STank::siTanks;\n}\n')
	return asCopy


def MakeEncapsulateFieldCopy():
	#A copy of Input/EncapsulateField (CDial, whose public fields a function outside it reads, assigns, adds to,
	#steps and takes the addresses of; CKnob, which has a protected part), to encapsulate fields in.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'EncapsulateField')
	shutil.copytree(os.path.join(HERE, 'Input', 'EncapsulateField'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'EncapsulateField.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeIncludesCopy():
	#A copy of Input/Includes, to put #includes right in: CTank's header #includes a header it names nothing of, one
	#it only needs a forward declaration from and one it only uses a macro of, and the files that #include it get
	#names through those; CDrum's header #includes nothing and compiles where its source has what it needs first;
	#Flow.cpp names a class whose header it hasn't; Sink.cpp has an #include only the header after it needs.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'Includes')
	shutil.copytree(os.path.join(HERE, 'Input', 'Includes'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'Includes.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeIncludesKeptCopy():
	#MakeIncludesCopy's, with a noinspection comment above three #includes: Tank.h's that would become a forward
	#declaration and the one that would go, and one put in at the top of Build.cpp, which names a class whose header,
	#in a library, it hasn't.
	asCopy = MakeIncludesCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	for szName, aszKept in (('Tank.h', ['Gauge.h', 'Spare.h']), ('Build.cpp', ['Rig.h'])):
		with open(os.path.join(szFolder, szName), newline='') as cFile:
			szText = cFile.read()
		for szKept in aszKept:
			szText = szText.replace('#include "%s"' % szKept, '//noinspection IncludeHygiene: %s is for another build.\n#include "%s"' % (szKept, szKept))
		with open(os.path.join(szFolder, szName), 'w', newline='') as cFile:
			cFile.write(szText)
	return asCopy


def MakeIncludesLooseCopy():
	#MakeIncludesCopy, with a file the project doesn't have, open.
	aFields = MakeIncludesCopy()
	aFields['OPEN'] = os.path.join(os.path.dirname(aFields['SOLUTION']), 'Loose.cpp')
	with open(aFields['OPEN'], 'w', newline='\n') as File:
		File.write('#include "Units.h"\n#include "Spare.h"\n\nint Loose(void) { return 1; }\n')
	return aFields


def MakeIncludeNoiseCopy():
	#A copy of Input/IncludeNoise: Use.cpp calls Noisy.h's NoisyValue by a name made by ## pasting, and Noisy.h has
	#code the IDE's check refuses that g++ compiles, so taking its #include away takes Noisy.h's errors from Use.cpp's
	#check and adds one, no more errors than there were (IncludesPlan.txt fault 8, H3).  Chunk.h's CHUNK_SIZE uses
	#Units.h's MB without #including it, and Pad.cpp expands it (H2); Alone.cpp #includes Chunk.h and expands nothing.
	#Mine.cpp declares a CPairs of its own, a typedef of Grid.h's template, and calls its members; Pairs.h declares a class
	#of that name, whose members PairsUse.cpp defines (H5).  Sub's files find only their own folder: Sub/Hall.h brings
	#../Lamp.h to Sub/Dim.cpp, which Sub/Dark.h's LampLevel needs, and neither can #include Lamp.h itself (H6).  Bulb.h
	##includes Lamp.h and names nothing of it, and three units #include Bulb.h (H8).
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'IncludeNoise')
	shutil.copytree(os.path.join(HERE, 'Input', 'IncludeNoise'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'IncludeNoise.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeIncludeFaultsCopy():
	#A copy of Input/IncludeFaults, one or two files for each fault Optimise #includes had when it was run over the
	#repositories (IncludesPlan.txt): code included as text (Table.cpp), #include lines in strings (Text.cpp), test
	#data (SampleUnit.cpp, its solution's settings say), names in a macro's body (Scale.h), a template's body (Box.h) and code
	#an #if leaves out (Port.cpp), a class converted to its base's (Draw.h) or measured in a macro (Size.h), a
	#header's #include that brought a macro to a file that #includes it (Rack.h, Shelf.cpp), and one whose function a
	#file that #includes it calls by a name made by ## pasting (Pump.h, Station.cpp).
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'IncludeFaults')
	shutil.copytree(os.path.join(HERE, 'Input', 'IncludeFaults'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'IncludeFaults.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeIncludeFaultsExportedCopy():
	#A copy of Input/IncludeFaults whose solution's settings name Rack.h an exported header (IncludesPlan.txt B4): its
	##includes are what it gives the files that #include it.
	asCopy = MakeIncludeFaultsCopy()
	szPath = os.path.join(os.path.dirname(asCopy['SOLUTION']), 'IncludeFaults.hcp65solution')
	with open(szPath, 'w', newline='') as cFile:
		cFile.write('<?xml version="1.0" encoding="utf-8"?>\n<HCP65Solution TestData="Sample*.cpp" Exported="Rack.h"/>\n')
	return asCopy


def MakeIncludesSeparatorCopy():
	#A copy of Input/Includes (MakeIncludesCopy) whose Tank.h has, after its #includes, a #define of 1'000 with a /*
	#after it on its line, and an #include "Pipe.h" in that comment (CleanupPlan3 A16).
	asCopy = MakeIncludesCopy()
	szPath = os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Tank.h')
	with open(szPath, newline='') as cFile:
		szText = cFile.read()
	szOld = '#include "Units.h"\n'
	assert szOld in szText
	with open(szPath, 'w', newline='') as cFile:
		cFile.write(szText.replace(szOld, szOld + "#define TANK_LITRES 1'000 /*\n#include \"Pipe.h\"\n*/\n", 1))
	return asCopy


def MakeSeparatorMacrosCopy():
	#A copy of Input/Macros with SEP_SCALE, whose body has a digit separator, and SEP_BIG, a separated number with a
	#comment after it (Macros.h lines 39, 40), and UseSeparators using them, once with a separated argument and a comment
	#holding ) and , (Use.cpp lines 53, 54) (CleanupPlan3 R3).
	asCopy = MakeMacrosCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	szHeader = os.path.join(szFolder, 'Macros.h')
	with open(szHeader, newline='') as cFile:
		szText = cFile.read()
	szText = szText.replace('\n\n\n#endif', "\n#define SEP_SCALE(x, y)\t((x) * 1'000 + (y))\n#define SEP_BIG\t\t\t1'000\t//a thousand\n\n\n#endif")
	with open(szHeader, 'w', newline='') as cFile:
		cFile.write(szText)
	with open(os.path.join(szFolder, 'Use.cpp'), 'a', newline='') as cFile:
		cFile.write("\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n//////////////////////////////////////////////////////////////////////////\n"
			"int UseSeparators(int iA, int iB)\n{\n\tint\tiX;\n\n\tiX = SEP_SCALE(iA, iB) + SEP_BIG + iB;\n\tiX = SEP_SCALE(1'000, iB /* a ) comment, */);\n\treturn iX;\n}\n")
	return asCopy


def MakeEnumRunMacrosCopy():
	#A copy of Input/Macros with Liquid.cpp, which uses KIND_LIQUID, not KIND_SOLID, in a way only an int can be: auto,
	#then assigned an int.  It is a unit of its own after Flags.cpp, the unit Macros.h is checked in (CleanupPlan3 R3).
	asCopy = MakeMacrosCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	with open(os.path.join(szFolder, 'Liquid.cpp'), 'w', newline='') as cFile:
		cFile.write('#include "Macros.h"\n\n\nint UseLiquid(void)\n{\n\tauto\tiKind = KIND_LIQUID;\n\n\tiKind = 7;\n\treturn iKind;\n}\n')
	szProject = os.path.join(szFolder, 'Macros.vcxproj')
	with open(szProject, 'rb') as cFile:
		abText = cFile.read()
	abText = abText.replace(b'<ClCompile Include="Use.cpp" />', b'<ClCompile Include="Liquid.cpp" />\r\n    <ClCompile Include="Use.cpp" />')
	with open(szProject, 'wb') as cFile:
		cFile.write(abText)
	return asCopy


def MakeMacrosCopy():
	#A copy of Input/Macros, to convert and inline macros in: Macros.h #defines values (a number, an expression of
	#another, a string, a float), a run of whole numbers, names an #if and an #ifdef use, and macros with parameters
	#(one used with ints and with floats, one whose argument does something, one without brackets, one that changes
	#its argument, one that makes a string, one that is statements, one used inside itself, one of several lines);
	#Use.cpp uses them all.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'Macros')
	shutil.copytree(os.path.join(HERE, 'Input', 'Macros'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'Macros.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeEnumsEffectsCopy():
	#A copy of Input/Enums where Use.cpp has UseFlagArray, whose aeFlags[i++] |= EF_Write (Use.cpp:71) steps i in its
	#left side (CleanupPlan3 R9).
	asCopy = MakeEnumsCopy()
	szBanner = '\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n//////////////////////////////////////////////////////////////////////////\n'
	with open(os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Use.cpp'), 'a', newline='') as cFile:
		cFile.write(szBanner + 'int UseFlagArray(int i)\n{\n\tEFlag\taeFlags[2];\n\n\taeFlags[0] = EF_Read;\n\taeFlags[i++] |= EF_Write;\n\treturn i;\n}\n')
	return asCopy


def MakeEnumsCopy():
	#A copy of Input/Enums, to make enums enum classes in: EMode and ELevel in Modes.h, EState in CMotor, and what
	#names their enumerators in Modes.cpp and Use.cpp (ELevel's as an integer too).
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'Enums')
	shutil.copytree(os.path.join(HERE, 'Input', 'Enums'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'Enums.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeTemplateInterfaceCopy():
	#A copy of Input/TemplateInterface: CRunner<M>, which calls three functions of M (one in a function defined
	#outside it, where the parameter is T), used with CDiesel; and Poke<M>, which nothing uses.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'TemplateInterface')
	shutil.copytree(os.path.join(HERE, 'Input', 'TemplateInterface'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'TemplateInterface.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeConstructorsCopy():
	#A copy of Input/Constructors: CBox, whose constructor takes two arguments, made as a variable (with ( and with
	#{), with new, as a temporary, as a base and as a member of CCrate.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'Constructors')
	shutil.copytree(os.path.join(HERE, 'Input', 'Constructors'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'Constructors.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakePointersMoreCopy():
	#A copy of Input/Pointers where Vat.cpp has Ratio, whose reference iRef is divided by (Vat.cpp:137, 139), and
	#Chain, which calls itself with its SLevel* (:147), declared in Vat.h (CleanupPlan3 R15).
	asCopy = MakePointersCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	szPath = os.path.join(szFolder, 'Vat.h')
	with open(szPath, newline='') as cFile:
		szText = cFile.read()
	szText = szText.replace('int\t\tDepth(SLevel* psLevel);\n', 'int\t\tDepth(SLevel* psLevel);\nint\t\tChain(SLevel* psLevel, int iTimes);\n', 1)
	with open(szPath, 'w', newline='') as cFile:
		cFile.write(szText)
	szBanner = '\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n//////////////////////////////////////////////////////////////////////////\n'
	with open(os.path.join(szFolder, 'Vat.cpp'), 'a', newline='') as cFile:
		cFile.write(szBanner + 'int Ratio(int iA)\n{\n\tint&\tiRef = iA;\n\n\treturn 100/iRef;\n}\n' +
			szBanner + 'int Chain(SLevel* psLevel, int iTimes)\n{\n\treturn (iTimes > 0) ? Chain(psLevel, iTimes - 1) : psLevel->miDepth;\n}\n')
	return asCopy


def MakePointersMacroCopy():
	#A copy of Input/Pointers where Vat.cpp has Peek, which reads its SLevel* through a macro whose body has the *
	#(DEREF, Vat.cpp:135; its use :144).
	asCopy = MakePointersCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	szBanner = '\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n//////////////////////////////////////////////////////////////////////////\n'
	with open(os.path.join(szFolder, 'Vat.cpp'), 'a', newline='') as cFile:
		cFile.write(szBanner + '#define DEREF(p)\t(*p)\n' + szBanner + 'int Peek(SLevel* psLevel)\n{\n\treturn DEREF(psLevel).miDepth;\n}\n')
	return asCopy


def MakeConstructorsMacroCopy():
	#A copy of Input/Constructors where Box.cpp has MacroBox, which makes a CBox with both arguments from one macro
	#(BOX_SIZE, "3, 4").
	asCopy = MakeConstructorsCopy()
	szBanner = '\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n//////////////////////////////////////////////////////////////////////////\n'
	with open(os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Box.cpp'), 'a', newline='') as cFile:
		cFile.write(szBanner + '#define BOX_SIZE\t3, 4\n' + szBanner + 'int MacroBox(void)\n{\n\tCBox\tcBox(BOX_SIZE);\n\n\treturn cBox.miWidth;\n}\n')
	return asCopy


def MakePointersTwoUnitsCopy(szBroken='Probe.cpp', szFine='Vat.cpp'):
	#A copy of Input/Pointers with Peek, declared in Vat.h: szBroken defines it, reading its SLevel* through a macro
	#whose body has the * (DEREF), and szFine calls it from PeekFine.
	asCopy = MakePointersCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	szPath = os.path.join(szFolder, 'Vat.h')
	with open(szPath, newline='') as cFile:
		szText = cFile.read()
	szText = szText.replace('int\t\tDepth(SLevel* psLevel);\n', 'int\t\tDepth(SLevel* psLevel);\nint\t\tPeek(SLevel* psLevel);\n', 1)
	with open(szPath, 'w', newline='') as cFile:
		cFile.write(szText)
	szBanner = '\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n//////////////////////////////////////////////////////////////////////////\n'
	with open(os.path.join(szFolder, szFine), 'a', newline='') as cFile:
		cFile.write(szBanner + 'int PeekFine(SLevel* psMine)\n{\n\treturn Peek(psMine);\n}\n')
	with open(os.path.join(szFolder, szBroken), 'a', newline='') as cFile:
		cFile.write(szBanner + '#define DEREF(p)\t(*p)\n' + szBanner + 'int Peek(SLevel* psLevel)\n{\n\treturn DEREF(psLevel).miDepth;\n}\n')
	return asCopy


def MakePointersCopy():
	#A copy of Input/Pointers, to make pointers references in and back: CVat's functions take SLevel by pointer and
	#by reference (one overridden, one that calls itself, one that tests its pointer, one that steps it), and Use
	#calls them with addresses, pointers and NULL and has pointer and reference locals.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'Pointers')
	shutil.copytree(os.path.join(HERE, 'Input', 'Pointers'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'Pointers.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeRemoveVariableCopy(szName='RemoveVariable'):
	#A copy of Input/RemoveVariable, to remove fields and locals that are written but never read from: CTank's fields
	#are written as statements, in an initialiser list, in a for statement's increment and in an if's body, some with
	#calls in what they are given; SHeader's size is written to a file.  RemoveVariableKept's are those whose writes do
	#something though nothing reads them, whose class is given its values in order, and whose writes are several calls.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, szName)
	shutil.copytree(os.path.join(HERE, 'Input', szName), szFolder)
	return {'SOLUTION': os.path.join(szFolder, szName + '.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeQualifiersNameCopy():
	#A copy of Input/Qualifiers where Meter.h has CTabText, whose Show calls Text, a member whose name ends its class's
	#(Meter.h:46) (CleanupPlan3 R15).
	asCopy = MakeQualifiersCopy()
	szPath = os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Meter.h')
	with open(szPath, newline='') as cFile:
		szText = cFile.read()
	szText = szText.replace('};\n\n\n#endif', '};\n\n\nclass CTabText\n{\npublic:\n\tint\tmiSize;\n\n\tint\tText(void) { miSize++; return miSize; }\n\tint\tShow(void) { return Text(); }\n};\n\n\n#endif', 1)
	with open(szPath, 'w', newline='') as cFile:
		cFile.write(szText)
	return asCopy


def MakeQualifiersHiddenCopy():
	#A copy of Input/Qualifiers where Meter.cpp has CGauge, whose Ref is called on a const CGauge (an error making it
	#const takes away) and whose body takes this for a CGauge* (an error making it const brings) (IncludesPlan.txt
	#H11).
	asCopy = MakeQualifiersCopy()
	szPath = os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Meter.cpp')
	with open(szPath, 'a', newline='') as cFile:
		cFile.write('\n\nclass CGauge\n{\npublic:\n\tint\tmiLevel;\n\n\tint&\tRef(void);\n};\n\n'
					'int& CGauge::Ref(void)\n{\n\tCGauge*\tpcSelf;\n\n\tpcSelf = this;\n\treturn pcSelf->miLevel;\n}\n\n'
					'int Peek(const CGauge& cGauge)\n{\n\treturn cGauge.Ref();\n}\n')
	return asCopy


def MakeMacrosHiddenCopy():
	#A copy of Input/Macros where Macros.h #defines READ_DIAL, whose body calls a member that isn't const and Limit,
	#declared after it, and Use.cpp uses it on a const CDial five times as a statement and once for its value: as a
	#function its body's error is one, not five, and the use for its value is a new one (IncludesPlan.txt H11).
	asCopy = MakeMacrosCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	szPath = os.path.join(szFolder, 'Macros.h')
	with open(szPath, newline='') as cFile:
		szText = cFile.read()
	szText = szText.replace('#endif // __MACROS_H__', 'class CDial\n{\npublic:\n\tint\tmiLevel;\n\n\tint\tGet(void) { return miLevel; }\n};\n\n'
							'#define READ_DIAL(d) (Limit((d).Get()))\n\nint Limit(int i);\n\n\n#endif // __MACROS_H__', 1)
	with open(szPath, 'w', newline='') as cFile:
		cFile.write(szText)
	with open(os.path.join(szFolder, 'Use.cpp'), 'a', newline='') as cFile:
		cFile.write('\n\nvoid Many(const CDial& cDial)\n{\n' + '\tREAD_DIAL(cDial);\n' * 5 + '}\n\nint One(const CDial& cDial)\n{\n\treturn READ_DIAL(cDial);\n}\n')
	return asCopy


def MakeQualifiersCopy():
	#A copy of Input/Qualifiers, to make member functions const and static in: CMeter's functions read its fields,
	#assign them (one an array's element, one a struct's member), call each other, change what a pointer field
	#points to, and use nothing of the object at all; one is virtual and overridden.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'Qualifiers')
	shutil.copytree(os.path.join(HERE, 'Input', 'Qualifiers'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'Qualifiers.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeTemplatesTextCopy():
	#A copy of Input/Templates where CLone::Hold names its parameter M in a comment and a string (Pair.h:47, 48)
	#(CleanupPlan3 R16).
	asCopy = MakeTemplatesCopy()
	szPath = os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Pair.h')
	with open(szPath, newline='') as cFile:
		szText = cFile.read()
	szText = szText.replace('\tmp = p;\n}', '\tmp = p;\t//M is held\n\tconst char*\tszName = "M";\n}', 1)
	with open(szPath, 'w', newline='') as cFile:
		cFile.write(szText)
	return asCopy


def MakeTemplatesCommentCopy():
	#A copy of Input/Templates where both uses of CPair have a comment with a comma in their arguments (Pair.cpp:10,
	#11) (CommonLibraries ExistingFacilitiesPlan question 11).
	asCopy = MakeTemplatesCopy()
	szPath = os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Pair.cpp')
	with open(szPath, newline='') as cFile:
		szText = cFile.read()
	szText = szText.replace('CPair<CGauge, ', 'CPair<CGauge /* a gauge, read */, ')
	with open(szPath, 'w', newline='') as cFile:
		cFile.write(szText)
	return asCopy


CHECKS = [
	('change-signature-back', dict(MakeConstructorsCopy(), **{
		#A parameter given and then taken out again: the function as it was before the first change is no longer in
		#the code, so it isn't "another with these parameters" (RefactoringGapsPlan.txt D1).
		'WAIT_INDEX': '1', 'OPEN': 'Box.h', 'CARET': '20:3',
		'DEBUG': 'edit:renamesearch:---s,edit:changesignature:+int|iSize|7|,editsdone,edit:changesignature:-,printdisklines:Box.h'}),
		[r'^20\|\tCLid\(void\);$'],
		[r'^Conflict', r'not changed']),
	('change-signature-constructor-bare', dict(MakeConstructorsCopy(), **{
		#A constructor that takes nothing given a parameter: an object made with no brackets (a variable, new) gets
		#them with the value, as one made with empty brackets does.
		'WAIT_INDEX': '1', 'OPEN': 'Box.h', 'CARET': '20:3',
		'DEBUG': 'edit:renamesearch:---s,edit:changeable,edit:changesignature:+int|iSize|7|,printdisklines:Box.h,printdisklines:Box.cpp'}),
		[r'^Change Signature: CLid::CLid \[CLid::CLid\(\)\]  \(\): 2 declarations and definitions, 0 overrides, 0 family, 3 calls, 0 other uses$',
		 r'^Status: Changed CLid::CLid.s signature: 2 declarations and definitions, 3 calls in 2 files\.$',
		 r'^20\|\tCLid\(int iSize\);$', r'^44\|CLid::CLid\(int iSize\)$', r'^56\|\tCLid\tcLid\(7\);$', r'^57\|\tCLid\*\tpcLid;$', r'^58\|\tCLid\tcOther = CLid\(7\);$', r'^60\|\tpcLid = new CLid\(7\);$'],
		[]),
	('change-signature-constructor', dict(MakeConstructorsCopy(), **{
		#Change Signature of a constructor: an object made with arguments is changed as a call is, however it is
		#made: a variable's ( and {, new, a temporary, a base's and a member's initialiser.
		'WAIT_INDEX': '1', 'OPEN': 'Box.h', 'CARET': '11:3',
		'DEBUG': 'edit:renamesearch:---s,edit:changeable,edit:changesignature:1;0;+int|iDepth|9|,printdisklines:Box.h,printdisklines:Box.cpp'}),
		[r'^Change Signature: CBox::CBox \[CBox::CBox\(int, int\)\]  \(int iWidth, int iHeight\): 2 declarations and definitions, 0 overrides, 0 family, 7 calls, 0 other uses$',
		 r'^Status: Changed CBox::CBox.s signature: 2 declarations and definitions, 7 calls in 2 files\.$',
		 r'^11\|\tCBox\(int iHeight, int iWidth, int iDepth\);$',
		 r'^8\|CBox::CBox\(int iHeight, int iWidth, int iDepth\)$', r'^19\|CCrate::CCrate\(int iSize\) : CBox\(iSize, iSize, 9\), mcInner\(2, 1, 9\)$',
		 r'^30\|\tCBox\tcBox\(4, 3, 9\);$', r'^31\|\tCBox\tcOther\{6, 5, 9\};$', r'^33\|\tCBox\tcThird = CBox\(8, 7, 9\);$', r'^35\|\tpcBox = new CBox\(10, 9, 9\);$',
		 r'CBox\(12, 11, 9\)\.miHeight;$'],
		[]),
	('change-signature-constructor-macro', dict(MakeConstructorsMacroCopy(), **{
		#An object made with arguments a macro makes ("CBox cBox(BOX_SIZE);") can't be changed as a call: it is one
		#of the constructor's other uses, as a call with such arguments is (it was counted as neither).
		'WAIT_INDEX': '1', 'OPEN': 'Box.h', 'CARET': '11:3',
		'DEBUG': 'edit:renamesearch:---s,edit:changeable'}),
		[r'^Change Signature: CBox::CBox \[CBox::CBox\(int, int\)\]  \(int iWidth, int iHeight\): 2 declarations and definitions, 0 overrides, 0 family, 7 calls, 1 other uses$'],
		[]),
	('unify-parameter-names', dict(MakeChangeSignatureCopy(), **{
		#Unify Parameter Names: the definition calls its parameters iR, iG and iB where the class declares iRed, iGreen
		#and iBlue.  From the declaration the definition takes its names, in its body too; one whose names are the
		#same already is left.  Show Context Actions offers it on a function declared and defined apart.
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:11:9,edit:contextactions,edit:unifynames,edit:caret:12:18,edit:unifynames,printdisklines:Paint.h,printdisklines:Paint.cpp'}),
		[r'^Context actions: Rename\.\.\. \| Change Signature\.\.\. \| Unify Parameter Names \| ',
		 r"^Status: Unified the names of CBrush::Mix's parameters: 3 were named differently, and are as they are named here now\.$",
		 r'^Status: The parameters of CBrush::Draw have the same names wherever it is declared and defined\.$',
		 r'^11\|\tint\t\t\t\tMix\(int iRed, int iGreen, int iBlue\);$', r'^19\|int CBrush::Mix\(int iRed, int iGreen, int iBlue\)$', r'^23\|\tiTotal = iRed \+ iGreen \* 2;$',
		 r'^24\|\treturn iTotal \+ iBlue \+ iRed;$'],
		[]),
	('unify-parameter-names-recursive', dict(MakeRecursiveSignatureCopy(), **{
		#A parameter renamed where the function calls itself with it: the rename is inside the call's arguments, which
		#are written again, and is made in what they are written as (CleanupPlan3 R2; R1 refused it, where it used to
		#write Fact(iNn - 1)).
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:27:7,edit:unifynames,printdisklines:Paint.cpp'}),
		[r"^Status: Unified the names of Fact's parameters: 1 was named differently, and is as it is named here now\.$",
		 r'^92\|int Fact\(int iN\)$', r'^94\|\treturn \(iN <= 1\) \? 1 : iN \* Fact\(iN - 1\);$'],
		[r'iNn', r'overlap']),
	('change-signature-nested-call', dict(MakeRecursiveSignatureCopy(), **{
		#A parameter added to a function called in a call of itself: the inner call's new arguments are in the outer's
		#(CleanupPlan3 R2: they overlapped, and were written Sum(Sum(iA, iB), iC, 0iA, iB, 0)).
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:28:7,edit:changesignature:0;1;+int|iC|0|,printdisklines:Paint.cpp'}),
		[r"^Status: Changed Sum's signature: ", r'^114\|\treturn Sum\(Sum\(iA, iB, 0\), iC, 0\);$'],
		[r'overlap', r'0iA']),
	('change-signature-unparsed-unit', dict(MakeSafeDeleteUnparsedCopy(), **{
		#A unit that didn't parse names the function in its code (RefactoringGapsPlan.txt A1): a conflict, as the call
		#there isn't changed, and nothing is.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '26:9', 'DEBUG': 'edit:renamesearch:---s,edit:changesignature:0;+int|iMore|1|,printdisklines:Shape.h'}),
		[r"^Conflict: Broken\.cpp didn't parse and names it at Broken\.cpp:8: what is there isn't changed\.$", r'^26\|\tint\t\tUnused\(int iScale\);$'],
		[r'^Status: Changed']),
	('change-signature-returns-void', dict(MakeReturnsVoidCopy(), **{
		#To return nothing (RefactoringGapsPlan.txt B1), asked for with "return=void" alone, which keeps the parameters
		#(B2): the body's returns are written again.  A literal goes ("return;"); a call stays as a statement, in
		#braces where the return was all an if ran, on its line or on lines of their own; "a && F()" and "a || F()" are
		#ifs; the last statement's return goes with its line and the empty one before it.  The variable only the return
		#read, left assigned, and the comment that says what it returned are lines of the Build tab, counted on the
		#status line (question 5): each has its place as the edits left it, and a double click goes there.
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:27:7,edit:changesignature:return=void,printbuild,printdisklines:Paint.h,printdisklines:Paint.cpp,'
				 'edit:outputdoubleclick:build:bResult is now,edit:printselection,edit:print'}),
		[r'^New signature: void Settle\(int iLevel\)$',
		 r"^Status: Changed Settle's signature: 2 declarations and definitions, 1 call in 2 files\.  2 things left to look at, in the Build tab\.$",
		 r'Paint\.cpp:96:\d+: note: \[ChangeSignature\] bResult is now only assigned in Settle\.$',
		 r'Paint\.cpp:88:1: note: \[ChangeSignature\] This comment says what Settle returned\.$',
		 r'^27\|void\tSettle\(int iLevel\);$', r'^94\|void Settle\(int iLevel\)$',
		 r'^99\|\tif \(iLevel < 0\)$', r'^100\|\t\{$', r'^101\|\t\treturn;$', r'^102\|\t\}$',
		 r'^103\|\tif \(iLevel == 1\) \{ Flush\(\); return; \}$',
		 r'^104\|\tif \(iLevel == 2\)$', r'^105\|\t\{$', r'^106\|\t\tFlush\(\);$', r'^107\|\t\treturn;$', r'^108\|\t\}$',
		 r'^111\|\t\tif \(iLevel > 0\)$', r'^112\|\t\t\{$', r'^113\|\t\t\tFlush\(\);$', r'^114\|\t\t\}$', r'^115\|\t\treturn;$',
		 r'^119\|\t\tif \(!\(iLevel > 9\)\)$', r'^120\|\t\t\{$', r'^121\|\t\t\tFlush\(\);$', r'^122\|\t\t\}$', r'^123\|\t\treturn;$',
		 r'^125\|\tbResult = iLevel > 7;$', r'^126\|\}$', r'^155\|\tSettle\(1\);$',
		 r'^Selection: \[bResult\] on line 96, caret line 96$', r'Paint\.cpp \(focus\) line 96: \[\tbool\tbResult;\]$'],
		[r'^Conflict', r'overlap']),
	('change-signature-call-layout', dict(MakeReturnsVoidCopy(), **{
		#A call keeps its layout (RefactoringGapsPlan.txt B8): one whose arguments don't change isn't written again (its
		#arguments stay on lines of their own), and with an argument taken out the others keep what was before them.
		#"-" takes every parameter out (B2), here refused for the argument that is a call.  The last statement's
		#"return Flush();" is "Flush();".
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:29:7,edit:changesignature:return=void,printdisklines:Paint.cpp,edit:changesignature:1,printdisklines:Paint.cpp,'
		         'edit:changesignature:-'}),
		[r'^New signature: void Pour\(int iAmount, int iTimes\)$', r"^Status: Changed Pour's signature: 2 declarations and definitions, 2 calls in 2 files\.$",
		 r'^134\|void Pour\(int iAmount, int iTimes\)$', r'^136\|\tFlush\(\);$', r'^137\|\}$',
		 r'^147\|\tPour\($', r'^148\|\t\t1,$', r'^149\|\t\t2\);$', r'^150\|\tPour\(3, Next\(\)\);$',
		 r'^New signature: void Pour\(int iTimes\)$', r'^147\|\tPour\($', r'^148\|\t\t2\);$', r'^149\|\tPour\(Next\(\)\);$',
		 r'^New signature: void Pour\(void\)$', r'^Conflict: The argument taken out of the call at Paint\.cpp:149 does something', r'^Change Signature: not changed$'],
		[r'overlap']),
	('change-signature-at-parameter', dict(MakeReturnsVoidCopy(), **{
		#The caret on a parameter of a definition, or in a call's arguments, finds the function (RefactoringGapsPlan.txt
		#B3); in an if's brackets, on a variable, there is no function.
		'WAIT_INDEX': '1', 'OPEN': 'Paint.cpp',
		'DEBUG': 'edit:caret:94:19,edit:changeable,edit:caret:148:5,edit:changeable,edit:caret:103:8,edit:changeable'}),
		[r'^Change Signature: Settle \[Settle\(int\)\] bool \(int iLevel\): 2 declarations and definitions, 0 overrides, 0 family, 1 calls, 0 other uses$',
		 r'^Change Signature: Pour \[Pour\(int, int\)\] bool \(int iAmount, int iTimes\): 2 declarations and definitions, 0 overrides, 0 family, 2 calls, 0 other uses$',
		 r"^Change Signature: .*iLevel\] can't be changed: it isn't a function$"],
		[r'nothing at the caret']),
	('change-signature-macro-arguments', dict(MakeReturnsVoidCopy(), **{
		#What a macro makes is read as it is written (RefactoringGapsPlan.txt B4, B5): a default value (= NOTHING) no
		#longer refuses the change, a call with the macro as an argument is a call and not "named without being called",
		#and "return NOTHING;" is a return that can go.
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:32:7,edit:changeable,edit:changesignature:1;return=void,printdisklines:Paint.h,printdisklines:Paint.cpp'}),
		[r'^Change Signature: Tip \[Tip\(int, char const\*\)\] int \(int iAngle, const char\* szName = NOTHING\): 2 declarations and definitions, 0 overrides, 0 family, 2 calls, 0 other uses$',
		 r'^New signature: void Tip\(const char\* szName = NOTHING\)$', r"^Status: Changed Tip's signature: 2 declarations and definitions, 2 calls in 2 files\.$",
		 r'^32\|void\tTip\(const char\* szName = NOTHING\);$', r'^158\|void Tip\(const char\* szName\)$', r'^159\|\{$', r'^160\|\}$',
		 r'^169\|\tTip\(NOTHING\);$', r'^170\|\tTip\(\);$'],
		[r'^Conflict', r"can't be changed", r'  named ']),
	('open-step-path', dict(MakeReturnsVoidCopy(), **{
		#The open step takes the end of a path with either separator, and says when the solutions have no such file
		#(RefactoringGapsPlan.txt D2: a path with a backslash used to open nothing, silently).
		'WAIT_INDEX': '1', 'OPEN': 'Paint.cpp',
		'DEBUG': 'edit:open:ChangeSignature\\Main.cpp,printtabs,edit:open:ChangeSignature/Paint.h,printtabs,edit:open:Nothing.cpp'}),
		[r'^Tabs: Paint\.cpp >Main\.cpp$', r'^Tabs: Paint\.cpp Main\.cpp >Paint\.h$', r'^Open: no file Nothing\.cpp$'],
		[]),
	('unify-parameter-names-definition', dict(MakeChangeSignatureCopy(), **{
		#From the definition, the declaration takes the definition's names.
		'WAIT_INDEX': '1', 'OPEN': 'Paint.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:19:14,edit:unifynames,printdisklines:Paint.h,printdisklines:Paint.cpp'}),
		[r"^Status: Unified the names of CBrush::Mix's parameters: 3 were named differently, and are as they are named here now\.$",
		 r'^11\|\tint\t\t\t\tMix\(int iR, int iG, int iB\);$', r'^19\|int CBrush::Mix\(int iR, int iG, int iB\)$', r'^23\|\tiTotal = iR \+ iG \* 2;$'],
		[]),
	('change-signature-reorder', dict(MakeChangeSignatureCopy(), **{
		#Change Signature (Refactorings.txt, 2): a function's parameters put in another order and one renamed.  The
		#declaration and the definition each keep what they wrote (the definition names them iR, iG and iB), the renamed
		#one is renamed where the body uses it, and the call's arguments follow their parameters.
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h', 'CARET': '11:9',
		'DEBUG': 'edit:renamesearch:---s,edit:changesignature:2;0=iR2;1,printdisklines:Paint.h,printdisklines:Paint.cpp,printdisklines:Main.cpp'}),
		[r'^Change Signature: CBrush::Mix \[CBrush::Mix\(int, int, int\)\] int \(int iRed, int iGreen, int iBlue\): 2 declarations and definitions, 0 overrides, 0 family, 1 calls, 0 other uses$',
		 r'^  declared Paint\.h:11 ', r'^  defined Paint\.cpp:19 ', r'^  called Main\.cpp:16 with 3 arguments$',
		 r'^New signature: int CBrush::Mix\(int iBlue, int iR2, int iGreen\)$',
		 r"^Status: Changed CBrush::Mix's signature: 2 declarations and definitions, 1 call in 3 files\.$",
		 r'^11\|\tint\t\t\t\tMix\(int iBlue, int iR2, int iGreen\);$', r'^19\|int CBrush::Mix\(int iBlue, int iR2, int iGreen\)$', r'^23\|\tiTotal = iR2 \+ iGreen \* 2;$',
		 r'^24\|\treturn iTotal \+ iBlue \+ iR2;$', r'^16\|\tiMixed = cBrush\.Mix\(3, 1, Next\(\)\);$'],
		[r'^Conflict', r'not changed']),
	('change-signature-bookmark', dict(MakeChangeSignatureCopy(), **{
		#What is kept by its line between two of a refactoring's edits of a file stays on its text: a bookmark in Mix's
		#body, between its signature (19) and its parameters' uses (23, 24).
		'WAIT_INDEX': '1', 'OPEN': 'Paint.cpp', 'CARET': '21:1',
		'DEBUG': 'edit:renamesearch:---s,command:Bookmarks.Toggle,placesshown,edit:printbookmarks,edit:open:Paint.h,edit:caret:11:9,edit:changesignature:2;0=iR2;1,placesshown,edit:printbookmarks'}),
		[r'^Bookmarks: 1$', r'^  Paint\.cpp:21$', r"^Status: Changed CBrush::Mix's signature: ", r'^Bookmarks: 1$', r'^  Paint\.cpp:21$'],
		[r'not changed']),
	('change-signature-from-call', dict(MakeChangeSignatureCopy(), **{
		#From a call of it: the same function, the same change.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '16:19',
		'DEBUG': 'edit:renamesearch:---s,edit:changesignature:2;0;1,printdisklines:Paint.h,printdisklines:Main.cpp'}),
		[r'^Change Signature: CBrush::Mix ', r'^11\|\tint\t\t\t\tMix\(int iBlue, int iRed, int iGreen\);$', r'^16\|\tiMixed = cBrush\.Mix\(3, 1, Next\(\)\);$'],
		[r'^Conflict']),
	('change-signature-add', dict(MakeChangeSignatureCopy(), **{
		#A new parameter between two: its type and name in the declaration and the definition, and the value given for it
		#in each call, where its place is.  A parameter added to one that had none replaces (void).
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:10:9,edit:changesignature:0;+bool|bFast|true|;1,edit:caret:13:9,edit:changesignature:+int|iValue|7|,'
		         'printdisklines:Paint.h,printdisklines:Paint.cpp,printdisklines:Main.cpp'}),
		[r'^New signature: void CBrush::Init\(int iSize, bool bFast, const char\* szName = 0\)$', r'^New signature: void CBrush::Clear\(int iValue\)$',
		 r'^10\|\tvoid\t\t\tInit\(int iSize, bool bFast, const char\* szName = 0\);$', r'^13\|\tvoid\t\t\tClear\(int iValue\);$',
		 r'^8\|void CBrush::Init\(int iSize, bool bFast, const char\* szName\)$', r'^42\|void CBrush::Clear\(int iValue\)$',
		 r'^14\|\tcBrush\.Init\(4, true\);$', r'^15\|\tcSpray\.Init\(2, true, "wide"\);$', r'^20\|\tcBrush\.Clear\(7\);$'],
		[r'^Conflict']),
	('change-signature-override', dict(MakeChangeSignatureCopy(), **{
		#A virtual function is changed with what overrides it, from either of them, in the calls on both classes.  A new
		#parameter's default value is in each one's declaration (a call on the derived class uses that one's), not in
		#the definitions; the calls there are leave it to the default.
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h', 'CARET': '20:8',
		'DEBUG': 'edit:renamesearch:---s,edit:changesignature:0;1;+int|iZ||9,printdisklines:Paint.h,printdisklines:Paint.cpp,printdisklines:Main.cpp'}),
		[r'^Change Signature: CSpray::Draw \[CSpray::Draw\(int, int\)\] void \(int iX, int iY\): 4 declarations and definitions, 1 overrides, 0 family, 2 calls, 0 other uses$',
		 r"^Status: Changed CSpray::Draw's signature: 4 declarations and definitions \(1 override\), 2 calls in 3 files\.$",
		 r'^12\|\tvirtual void\tDraw\(int iX, int iY, int iZ = 9\);$', r'^20\|\tvoid\tDraw\(int iX, int iY, int iZ = 9\) override;$',
		 r'^32\|void CBrush::Draw\(int iX, int iY, int iZ\)$', r'^52\|void CSpray::Draw\(int iX, int iY, int iZ\)$',
		 r'^18\|\tpcBrush->Draw\(iMixed, 2\);$', r'^19\|\tcSpray\.Draw\(3, 4\);$'],
		[r'^Conflict']),
	('change-signature-conflicts', dict(MakeChangeSignatureCopy(), **{
		#What stands in the way stops it: a parameter taken out that the bodies still use, an argument taken out that
		#does something.  Anyway, it is changed.
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:12:15,edit:changesignature:1,edit:caret:11:9,edit:changesignature:0;2,edit:changesignatureanyway:0;2,'
		         'printdisklines:Paint.h,printdisklines:Paint.cpp,printdisklines:Main.cpp'}),
		[r'^Conflict: CBrush::Draw still uses the parameter taken out, iX, at Paint\.cpp:34\.$', r'^Conflict: CSpray::Draw still uses the parameter taken out, iX, at Paint\.cpp:54\.$',
		 r'^Change Signature: not changed$',
		 r'^Conflict: CBrush::Mix still uses the parameter taken out, iG, at Paint\.cpp:23\.$',
		 r'^Conflict: The argument taken out of the call at Main\.cpp:16 does something \(a call, an assignment or the like\), which goes with it\.$',
		 r'^Change Signature: not changed$', r"^Status: Changed CBrush::Mix's signature: ",
		 r'^11\|\tint\t\t\t\tMix\(int iRed, int iBlue\);$', r'^12\|\tvirtual void\tDraw\(int iX, int iY\);$', r'^19\|int CBrush::Mix\(int iRed, int iBlue\)$',
		 r'^16\|\tiMixed = cBrush\.Mix\(1, 3\);$'],
		[]),
	('change-signature-defaults', dict(MakeChangeSignatureCopy(), **{
		#A default value taken away is written into the call that left its argument to it; one given to a parameter is
		#written in the declaration, not the definition; a parameter with a default value before one without stands in
		#the way.
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:10:9,edit:changesignature:1;0,edit:changesignature:0;1|||,edit:caret:11:9,edit:changesignature:0;1;2|||3,'
		         'printdisklines:Paint.h,printdisklines:Paint.cpp,printdisklines:Main.cpp'}),
		[r'^Conflict: A parameter with a default value is before one without: iSize needs one, or to come first\.$', r'^Change Signature: not changed$',
		 r'^New signature: void CBrush::Init\(int iSize, const char\* szName\)$', r'^New signature: int CBrush::Mix\(int iRed, int iGreen, int iBlue = 3\)$',
		 r'^10\|\tvoid\t\t\tInit\(int iSize, const char\* szName\);$', r'^11\|\tint\t\t\t\tMix\(int iRed, int iGreen, int iBlue = 3\);$',
		 r'^19\|int CBrush::Mix\(int iRed, int iGreen, int iBlue\)$', r'^14\|\tcBrush\.Init\(4, 0\);$', r'^15\|\tcSpray\.Init\(2, "wide"\);$'],
		[]),
	('change-signature-return-name', dict(MakeChangeSignatureCopy(), **{
		#What it returns, its name, and a parameter's type and default value, with the rest: the return type where each
		#writes it (the declaration's name stays in its column), the name by Rename, the type where each declares the
		#parameter, each with its own name unless it is renamed.
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h', 'CARET': '11:9',
		'DEBUG': 'edit:renamesearch:---s,edit:changesignature:0|iRedder|long|;1;2||short|5;return=long;name=Stir,'
		         'printdisklines:Paint.h,printdisklines:Paint.cpp,printdisklines:Main.cpp'}),
		[r'^New signature: long CBrush::Stir\(long iRedder, int iGreen, short iBlue = 5\)$',
		 r"^Status: Changed CBrush::Mix's signature: 2 declarations and definitions, 1 call in 3 files\.  It is now Stir\.$",
		 r'^11\|\tlong\t\t\tStir\(long iRedder, int iGreen, short iBlue = 5\);$', r'^19\|long CBrush::Stir\(long iRedder, int iGreen, short iBlue\)$',
		 r'^23\|\tiTotal = iRedder \+ iGreen \* 2;$', r'^16\|\tiMixed = cBrush\.Stir\(1, Next\(\), 3\);$'],
		[r'^Conflict', r'\|.*Mix\(']),
	('change-signature-other-conflicts', dict(MakeChangeSignatureCopy(), **{
		#Another function of its name with the new parameters; a function named without being called (a pointer to it);
		#a call whose value is used when it is to return nothing.  With none of its parameters left ("-") a declaration
		#says (void) and a call ().
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:24:7,edit:changesignature:0;1;+int|iExtra|0|,edit:caret:26:7,edit:changesignature:return=void,'
		         'edit:caret:25:7,edit:changesignatureanyway:-,printdisklines:Paint.h,printdisklines:Main.cpp'}),
		[r'^Conflict: There is another Blend with these parameters: Blend\(int, int, int\)\.$', r'^Change Signature: not changed$',
		 r"^Conflict: It is named without being called at Main\.cpp:4 \(its address, or a pointer to it\): what it is used as there isn't changed\.$",
		 r'^Conflict: What it returns is used by the call at Main\.cpp:16\.$', r'^Change Signature: not changed$',
		 r'^New signature: int Blend\(void\)$', r'^Conflict: Blend still uses the parameter taken out, iFirst, at Paint\.cpp:74\.$',
		 r'^24\|int\t\tBlend\(int iFirst, int iSecond\);$', r'^25\|int\t\tBlend\(void\);$', r'^26\|int\t\tNext\(void\);$', r'^21\|\treturn Blend\(1, 2\) \+ Blend\(\);$'],
		[]),
	('change-signature-refused', dict(MakeChangeSignatureCopy(), **{
		#What isn't a function, and what can't be a signature.
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h',
		'DEBUG': 'edit:caret:8:8,edit:changeable,edit:caret:10:9,edit:changesignature:5,edit:changesignature:0;0,edit:changesignature:0;1;+int||1|,'
		         'edit:changesignature:0;1=iSize,edit:changesignature:0=2x;1,edit:changesignature:name=9lives'}),
		[r"^Change Signature: CBrush::miSize \[CBrush::miSize\] can't be changed: it isn't a function$", r'^Change Signature: The function has no such parameter: 5$',
		 r'^Change Signature: A parameter is given twice\.$', r'^Change Signature: A new parameter needs a type and a name\.$',
		 r'^Change Signature: Two parameters are named iSize\.$', r"^Change Signature: A parameter's name isn't a name: 2x$", r"^Change Signature: The function's name isn't a name\.$"],
		[r'^Status: Changed']),
	('change-signature-template-family', dict(MakeRenameTemplateCopy(), **{
		#In a template (Refactorings.txt, T2): CHolder<M>'s body calls CFoo::Init and CBar::Init by one name, so
		#they are changed together, from either, and the template's call is changed once.  CLone::Init, which no instance
		#calls, is left.
		'WAIT_INDEX': '1', 'OPEN': 'Foo.h', 'CARET': '10:8',
		'DEBUG': 'edit:renamesearch:---s,edit:changesignature:+int|iLevel|3|,printdisklines:Holder.h,printdisklines:Foo.h,printdisklines:Bar.h,printdisklines:Bar.cpp,'
		         'printdisklines:Lone.h,printdisklines:Main.cpp'}),
		[r'^Change Signature: CFoo::Init \[CFoo::Init\(\)\] void \(\): 4 declarations and definitions, 0 overrides, 1 family, 3 calls, 0 other uses$',
		 r"^Status: Changed CFoo::Init's signature: 4 declarations and definitions, 3 calls in 6 files\.  With CBar::Init, which a template calls with it by one name\.$",
		 r'^11\|\tvoid\tStart\(void\) \{ mp->Init\(3\); \}$', r'^Disk lines Foo\.h:$', r'^10\|\tvoid\tInit\(int iLevel\);$', r'^Disk lines Bar\.h:$', r'^10\|\tvoid\tInit\(int iLevel\);$',
		 r'^4\|void CBar::Init\(int iLevel\)$', r'^Disk lines Lone\.h:$', r'^10\|\tvoid\tInit\(void\);$',
		 r'^15\|\tcFoo\.Init\(3\);$', r'^16\|\tcBar\.Init\(3\);$', r'^17\|\tcLone\.Init\(\);$'],
		[r'^Conflict']),
	('change-signature-undo', dict(MakeChangeSignatureCopy(), **{
		#One Undo Across Files takes all of it back, in every file.
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h', 'CARET': '11:9',
		'DEBUG': 'edit:changesignature:2;0=iR2;1,edit:undoall,edit:renamesearch:---s,edit:caret:13:9,edit:changesignature:+int|iValue|7|,'
		         'printdisklines:Paint.h,printdisklines:Paint.cpp,printdisklines:Main.cpp'}),
		[r"^Status: Changed CBrush::Mix's signature: ", r"^Status: Changed CBrush::Clear's signature: ",
		 r'^11\|\tint\t\t\t\tMix\(int iRed, int iGreen, int iBlue\);$', r'^19\|int CBrush::Mix\(int iR, int iG, int iB\)$', r'^23\|\tiTotal = iR \+ iG \* 2;$',
		 r'^16\|\tiMixed = cBrush\.Mix\(1, Next\(\), 3\);$'],
		[r'^[0-9]+[|].*iR2']),
	('change-signature-dialog', dict(MakeChangeSignatureCopy(), **{
		#The dialog: the parameters in its table, edited where they are, and the signature as it would be, as they are
		#changed (SIGNATURE_EDITS does what a user would); then the change.
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h', 'CARET': '10:9', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK',
		'SIGNATURE_EDITS': 'print;select:0;name:iWidth;add;type:bool;name:bFast;value:true;print;check;function:Start;return:int;print',
		'DEBUG': 'changesignature,answered:1,printstatus,command:File.SaveAll,printdisklines:Paint.h,printdisklines:Paint.cpp,printdisklines:Main.cpp'}),
		[r'^Signature dialog: >int iSize \| const char\* szName = 0$', r'^Signature shown: void CBrush::Init\(int iSize, const char\* szName = 0\)$',
		 r'^Signature dialog: int iWidth \| >bool bFast \| const char\* szName = 0$', r'^Signature shown: void CBrush::Init\(int iWidth, bool bFast, const char\* szName = 0\)$',
		 r'^Signature dialog: OK \[\]$', r'^Signature shown: int CBrush::Start\(int iWidth, bool bFast, const char\* szName = 0\)$',
		 r'^Dialog \[Change Signature\] answered OK$', r"^Status line: Changed CBrush::Init's signature: 2 declarations and definitions, 2 calls in 3 files\.  It is now Start\.$",
		 r'^10\|\tint\t\t\t\tStart\(int iWidth, bool bFast, const char\* szName = 0\);$', r'^8\|int CBrush::Start\(int iWidth, bool bFast, const char\* szName\)$',
		 r'^10\|\tmiSize = iWidth \+ \(szName \? 1 : 0\);$', r'^14\|\tcBrush\.Start\(4, true\);$', r'^15\|\tcSpray\.Start\(2, true, "wide"\);$'],
		[r'^Conflict', r'Problems Detected']),
	('change-signature-dialog-moves', dict(MakeChangeSignatureCopy(), **{
		#Up, Down and Remove in the dialog, and what it refuses: a new parameter without a type, no name for the function.
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h', 'CARET': '11:9', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'Cancel',
		'SIGNATURE_EDITS': 'select:2;up;up;print;down;print;select:0;remove;print;add;check;type:int;name:iNew;check;function:;check',
		'DEBUG': 'changesignature,answered:1,printstatus'}),
		[r'^Signature dialog: >int iBlue \| int iRed \| int iGreen$', r'^Signature dialog: int iRed \| >int iBlue \| int iGreen$', r'^Signature dialog: >int iBlue \| int iGreen$',
		 r'^Signature dialog: refused \[A new parameter needs a type and a name\.\]$', r'^Signature dialog: OK \[\]$', r'^Signature dialog: refused \[The function needs a name\.\]$',
		 r'^Dialog \[Change Signature\] answered Cancel$'],
		[r'Changed CBrush']),
	('change-signature-dialog-problems', dict(MakeChangeSignatureCopy(), **{
		#What stands in the way is shown in Problems Detected: Cancel there changes nothing, Continue changes it.
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h', 'CARET': '12:15', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK|Cancel|OK|OK',
		'SIGNATURE_EDITS': 'select:0;remove',
		'DEBUG': 'changesignature,answered:2,printstatus,changesignature,answered:4,printstatus'}),
		[r'^Dialog \[Change Signature\] answered OK$', r'^Conflict: CBrush::Draw still uses the parameter taken out, iX, at Paint\.cpp:34\.$', r'^Dialog \[Problems Detected\] answered Cancel$',
		 r'^Dialog \[Problems Detected\] answered OK$', r"^Status line: Changed CBrush::Draw's signature: 4 declarations and definitions \(1 override\), 2 calls in 3 files\.$"],
		[]),
	('change-signature-assembly', dict(MakeChangeSignatureCopy(), **{
		#Hand written assembly names a function by the compiler's label, which has its parameters' types in it where it
		#isn't a member or is overloaded: with a W65C816 configuration the labels are asked of the compiler (printlabel
		#prints one) before and after, and the assembly's are changed.  Blend(int, int)'s becomes _Blend__Fiic and
		#Blend(int, int, int)'s is left; a member that isn't overloaded keeps its label whatever its parameters.
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h', 'CONFIGURATION': 'Debug|HCP65C816',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:24:7,edit:printlabel,edit:changesignature:0;1;+char|cMode|\'a\'|,edit:caret:24:7,edit:printlabel,'
		         'edit:caret:11:9,edit:changesignature:2;0;1,printdisklines:PaintW65C816.asm,printdisklines:Main.cpp'}),
		[r'^Label: _Blend__Fii$', r"^Status: Changed Blend's signature: 2 declarations and definitions, 1 call in 3 files\.  2 labels in assembly\.$", r'^Label: _Blend__Fiic$',
		 r"^Status: Changed CBrush::Mix's signature: 2 declarations and definitions, 1 call in 3 files\.$",
		 r'^6\|\t\tjsr _CBrush__Init$', r'^7\|\t\tjsr _CBrush__Mix$', r'^8\|\t\tjsr _Blend__Fiic$', r'^9\|\t\tjsr _Blend__Fiii$', r'^10\|\t\tjsr _Next$',
		 r"^21\|\treturn Blend\(1, 2, 'a'\) \+ Blend\(1, 2, 3\);$"],
		[r'^Conflict']),
	('change-signature-assembly-host', dict(MakeChangeSignatureCopy(), **{
		#Whatever configuration is selected, both processors' labels are asked of the compiler and changed: the
		#W65C816's in its assembly and the 65C64's in its own (an int is i on both, though 16 bits on one).
		'WAIT_INDEX': '1', 'OPEN': 'Paint.h', 'CONFIGURATION': 'Debug|Win32', 'CARET': '24:7',
		'DEBUG': 'edit:renamesearch:---s,edit:printlabel,edit:changesignature:0;1;+char|cMode|\'a\'|,printdisklines:PaintW65C816.asm,printdisklines:Paint65C64.asm'}),
		[r'^Label: none$', r"^Status: Changed Blend's signature: 2 declarations and definitions, 1 call in 3 files\.  2 labels in assembly\.$",
		 r'^8\|\t\tjsr _Blend__Fiic$', r'^9\|\t\tjsr _Blend__Fiii$', r'^7\|\t\tjsr _Blend__Fiic$', r'^8\|\t\tjsr _Blend__Fiii$'],
		[]),
	('definitions-generate', dict(MakeDefinitionsCopy(), **{
		#Generate Definition: Fill is declared in CTank and defined nowhere.  Its definition goes in the file CTank's
		#others are in, after Init's (declared before it), two blank lines from what is around it, under a comment
		#like Init's, without its default value.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h', 'CARET': '14:8',
		'DEBUG': 'edit:renamesearch:---s,edit:generatedefinition,printdisklines:Tank.h,printdisklines:Tank.cpp'}),
		[r'^Status: Defined CTank::Fill in Tank\.cpp\.$', r'^Definitions: done$',
		 r'^14\|\tvoid\tFill\(int iAmount, int iRate = 1\);$',
		 r'^21\|\}$', r'^22\|$', r'^23\|$', r'^24\|/{74}$', r'^25\|//$', r'^26\|//$', r'^27\|/{74}$', r'^28\|void CTank::Fill\(int iAmount, int iRate\)$', r'^29\|\{$', r'^30\|\}$',
		 r'^31\|$', r'^32\|$', r'^33\|/{74}$', r'^35\|// Whether it holds all it can\.$', r'^38\|bool CTank::IsFull\(void\) const$'],
		[r'^Definitions: refused']),
	('definitions-generate-scheme', dict(MakeDefinitionsCopy([('Code', 'New Function Body', '## A comment of the template\'s.\n\t//To do: $FUNCTION_NAME.\n')]), **{
		#Generate Definition with the Workspace scheme's New Function Body (fileTemplates beside the solution): Fill's
		#body is that template's, its ## comment not written.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h', 'CARET': '14:8',
		'DEBUG': 'edit:renamesearch:---s,edit:generatedefinition,printdisklines:Tank.cpp'}),
		[r'^Status: Defined CTank::Fill in Tank\.cpp\.$', r'^28\|void CTank::Fill\(int iAmount, int iRate\)$', r'^29\|\{$', r'^30\|\t//To do: (CTank::)?Fill\.$', r'^31\|\}$'],
		[r'^Definitions: refused', r'A comment']),
	('definitions-generate-scheme-error', dict(MakeDefinitionsCopy([('Code', 'New Function Body', '#if ($BODY)\n$BODY\n')]), **{
		#A template with an error (an #if with no #end) stops Generate Definition, which says where the error is, and
		#nothing is written.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h', 'CARET': '14:8',
		'DEBUG': 'edit:renamesearch:---s,edit:generatedefinition,printdisklines:Tank.cpp'}),
		[r'The New Function Body template has an error: Line 1, column 1: #if has no #end', r'^21\|\}$'],
		[r'^Status: Defined', r'void CTank::Fill']),
	('definitions-generate-template', dict(MakeDefinitionsCopy(), **{
		#A function outside any class goes at the end of its header's source file; a class template's member in the
		#header, under the class's template<...>, after the member defined before it.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:49:8,edit:generatedefinition,edit:caret:38:8,edit:generatedefinition,printdisklines:Tank.h,printdisklines:Tank.cpp'}),
		[r'^Status: Defined MeasureTank in Tank\.cpp\.$', r'^Status: Defined CStore::Get in Tank\.h\.$',
		 r'^46\|\}$', r'^47\|$', r'^48\|$', r'^49\|/{74}$', r'^52\|/{74}$', r'^53\|template<class M>$', r'^54\|M\* CStore<M>::Get\(void\)$', r'^55\|\{$', r'^56\|\}$', r'^57\|$', r'^58\|$',
		 r'^59\|int\t\tMeasureTank\(CTank\* pcTank\);$',
		 r'^65\|\}$', r'^66\|$', r'^67\|$', r'^68\|/{74}$', r'^71\|/{74}$', r'^72\|int MeasureTank\(CTank\* pcTank\)$', r'^73\|\{$', r'^74\|\}$', r'^74 lines$'],
		[r'^Definitions: refused']),
	('definitions-move-out', dict(MakeDefinitionsCopy(), **{
		#Move Definition out of Class: a body on the declaration's line is opened out, one of several lines loses the
		#class's indentation, and const goes with it.  They are defined in the order the class declares them.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:16:8,edit:movedefinitionout,edit:caret:15:8,edit:movedefinitionout,printdisklines:Tank.h,printdisklines:Tank.cpp'}),
		[r"^Status: Moved CTank::Drain's definition out of its class, to Tank\.cpp\.$", r"^Status: Moved CTank::GetLevel's definition out of its class, to Tank\.cpp\.$",
		 r'^15\|\tint\t\tGetLevel\(void\) const;$', r'^16\|\tint\t\tDrain\(int iAmount\);$', r'^17\|\tbool\tIsFull\(void\) const;$',
		 r'^28\|int CTank::GetLevel\(void\) const$', r'^29\|\{$', r'^30\|\treturn miLevel;$', r'^31\|\}$', r'^32\|$', r'^33\|$', r'^34\|/{74}$',
		 r'^38\|int CTank::Drain\(int iAmount\)$', r'^39\|\{$', r'^40\|\tint\tiTaken;$', r'^41\|$', r'^42\|\tiTaken = \(iAmount < miLevel\) \? iAmount : miLevel;$',
		 r'^44\|\treturn iTaken;$', r'^45\|\}$', r'^53\|bool CTank::IsFull\(void\) const$'],
		[r'^Definitions: refused']),
	('definitions-move-out-template', dict(MakeDefinitionsCopy(), **{
		#A class template's member stays in the header, under the class's template<...>.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h', 'CARET': '39:8',
		'DEBUG': 'edit:renamesearch:---s,edit:movedefinitionout,printdisklines:Tank.h'}),
		[r"^Status: Moved CStore::Set's definition out of its class, to Tank\.h\.$",
		 r'^39\|\tvoid\tSet\(M\* pcItem\);$', r'^53\|template<class M>$', r'^54\|void CStore<M>::Set\(M\* pcItem\)$', r'^55\|\{$', r'^56\|\tmcItem = \*pcItem;$', r'^57\|\}$',
		 r'^60\|int\t\tMeasureTank\(CTank\* pcTank\);$'],
		[r'^Definitions: refused']),
	('definitions-move-in', dict(MakeDefinitionsCopy(), **{
		#Move Definition into Class: one statement stays on the declaration's line, more go under it indented with the
		#class; a constructor's initialisers come with it and its parameter takes the name the definition gave it.
		#The definitions outside go with the comments over them.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:25:8,edit:movedefinitionin,edit:caret:24:8,edit:movedefinitionin,edit:caret:12:5,edit:movedefinitionin,'
		         'printdisklines:Tank.h,printdisklines:Tank.cpp'}),
		[r"^Status: Moved CTank::Empty's definition into its class, from Tank\.cpp\.$", r"^Status: Moved CTank::IsFull's definition into its class, from Tank\.cpp\.$",
		 r"^Status: Moved CTank::CTank's definition into its class, from Tank\.cpp\.$",
		 r'^12\|\t\t\tCTank\(int iCapacity\) : miLevel\(0\), miSize\(iCapacity\) \{\}$',
		 r'^24\|\tbool\tIsFull\(void\) const \{ return miLevel >= miSize; \}$',
		 r'^25\|\tvoid\tEmpty\(void\)$', r'^26\|\t\{$', r'^27\|\t\tif \(miLevel > 0\)$', r'^28\|\t\t\{$', r'^29\|\t\t\tmiLevel = 0;$', r'^30\|\t\t\}$', r'^31\|\t\}$', r'^32\|\tvirtual void\tVent\(void\) =0;$',
		 r'^1\|#include "Tank\.h"$', r'^3\|$', r'^4\|/{74}$', r'^8\|void CTank::Init\(int iSize\)$', r'^12\|\}$', r'^13\|$', r'^14\|$', r'^15\|/{74}$', r'^19\|int CountTanks\(CTank\* pacTanks, int iCount\)$'],
		[r'^Definitions: refused', r'Whether it holds', r'CTank::CTank\(int', r'CTank::Empty\(']),
	('definitions-move-in-template', dict(MakeDefinitionsCopy(), **{
		#A class template's member comes in from under its template<...>, which goes with it; an empty body is {}.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h', 'CARET': '37:8',
		'DEBUG': 'edit:renamesearch:---s,edit:movedefinitionin,printdisklines:Tank.h'}),
		[r"^Status: Moved CStore::Init's definition into its class, from Tank\.h\.$",
		 r'^37\|\tvoid\tInit\(void\) \{\}$', r'^40\|\};$', r'^41\|$', r'^42\|$', r'^43\|int\t\tMeasureTank\(CTank\* pcTank\);$', r'^46 lines$'],
		[r'^Definitions: refused', r'CStore<M>::Init']),
	('definitions-generate-declaration', dict(MakeDefinitionsCopy(), **{
		#Generate Declaration: a function defined in a source file is declared in its header, after the functions it
		#declares.  A member defined that its class doesn't declare (which is nothing to the compiler: the file says
		#what it is) is declared in the class, after its last function and lined up with it.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:52:5,edit:generatedeclaration,edit:caret:62:14,edit:generatedeclaration,printdisklines:Tank.h'}),
		[r'^Status: Declared CountTanks in Tank\.h\.$', r'^Status: Declared CTank::Reset in Tank\.h\.$',
		 r'^26\|\tvirtual void\tVent\(void\) =0;$', r'^27\|\tvoid\t\t\tReset\(int iLevel\);$', r'^28\|\};$',
		 r'^50\|int\t\tMeasureTank\(CTank\* pcTank\);$', r'^51\|int\t\tCountTanks\(CTank\* pacTanks, int iCount\);$', r'^52\|$', r'^54\|#endif // __TANK_H__$'],
		[r'^Definitions: refused']),
	('definitions-refused', dict(MakeDefinitionsCopy(), **{
		#What can't be done, and why: nothing is changed.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:26:18,edit:generatedefinition,edit:caret:13:8,edit:generatedefinition,edit:caret:24:8,edit:movedefinitionout,'
		         'edit:caret:15:8,edit:movedefinitionin,edit:caret:8:7,edit:generatedefinition,edit:caret:14:8,edit:generatedeclaration,edit:caret:14:8,edit:movedefinitionin,'
		         'edit:caret:3:1,edit:generatedeclaration,printdisklines:Tank.h,printdisklines:Tank.cpp'}),
		[r"^Status: Can't generate a definition of CTank::Vent: it is pure virtual\.$", r"^Status: Can't generate a definition of CTank::Init: it is defined already\.$",
		 r"^Status: Can't move the definition of CTank::IsFull: it isn't defined in its class\.$", r"^Status: Can't move the definition of CTank::GetLevel: it is defined in its class already\.$",
		 r"^Status: Can't generate a definition: it isn't a function\.$", r"^Status: Can't generate a declaration of CTank::Fill: it is declared already\.$",
		 r"^Status: Can't move the definition of CTank::Fill: it has no definition\.$", r"^Status: Can't generate a declaration: there is no function at the caret\.$",
		 r'^52 lines$', r'^65 lines$'],
		[r'^Definitions: done']),
	('definitions-undo', dict(MakeDefinitionsCopy(), **{
		#One Undo Across Files takes it back in both files (the first press says where: the other file isn't in view).
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h', 'CARET': '16:8',
		'DEBUG': 'edit:renamesearch:---s,edit:movedefinitionout,edit:undoall,edit:undoall,edit:saveall,printdisklines:Tank.h,printdisklines:Tank.cpp'}),
		[r"^Status: Moved CTank::Drain's definition out of its class, to Tank\.cpp\.$", r'^Status: Ctrl\+Z again to undo the change in Tank\.cpp', r'^16\|\tint\t\tDrain\(int iAmount\)$', r'^23\|\t\}$', r'^52 lines$', r'^65 lines$'],
		[r'CTank::Drain\(']),
	('definitions-function-in', dict(MakeDefinitionsCopy(), **{
		#Move Definition into Class for a function outside any class: a header declares it and a source file defines
		#it, so it is defined in the header, inline, as the source file wrote it and last in the header (what its body
		#names is declared by there); it stays declared where it was, with its default value.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.h', 'CARET': '5:8',
		'DEBUG': 'edit:renamesearch:---s,edit:movedefinitionin,printdisklines:Gauge.h,printdisklines:Gauge.cpp'}),
		[r"^Status: Moved ReadGauge's definition into its header, Gauge\.h, from Gauge\.cpp\.$",
		 r'^5\|int\t\tReadGauge\(int iGauge, int iScale = 1\);$', r'^13\|inline int ClampGauge\(int iValue, int iMax = 100\)$', r'^24\|M MaxGauge\(M a, M b\)$',
		 r'^27\|\}$', r'^28\|$', r'^29\|$', r'^30\|/{74}$', r'^33\|/{74}$', r'^34\|inline int ReadGauge\(int iIndex, int iScale\)$', r'^35\|\{$', r'^36\|\treturn ClampGauge\(iIndex \* iScale, 100\);$', r'^37\|\}$',
		 r'^38\|$', r'^39\|$', r'^40\|#endif // __GAUGE_H__$',
		 r'^1\|#include "Gauge\.h"$', r'^3\|$', r'^4\|/{74}$', r'^8\|int ResetGauge\(int iGauge\)$', r'^11 lines$'],
		[r'^Definitions: refused']),
	('definitions-function-out', dict(MakeDefinitionsCopy(), **{
		#Move Definition out of Class for a function outside any class that a header defines: it is defined in the
		#header's source file, after the functions declared before it, without its inline or its default value, and
		#declared where it was.  A function template stays in its header.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:24:4,edit:movedefinitionout,edit:caret:13:14,edit:movedefinitionout,printdisklines:Gauge.h,printdisklines:Gauge.cpp'}),
		[r"^Status: Can't move the definition of MaxGauge: a function template is defined in its header\.$", r"^Status: Moved ClampGauge's definition out of its header, to Gauge\.cpp\.$",
		 r'^6\|int\t\tResetGauge\(int iGauge\);$', r'^7\|$', r'^8\|$', r'^9\|int ClampGauge\(int iValue, int iMax = 100\);$', r'^10\|$', r'^11\|$', r'^12\|/{74}$', r'^16\|template<class M>$', r'^23 lines$',
		 r'^18\|int ResetGauge\(int iGauge\)$', r'^21\|\}$', r'^22\|$', r'^23\|$', r'^24\|/{74}$', r'^28\|int ClampGauge\(int iValue, int iMax\)$', r'^29\|\{$',
		 r'^30\|\treturn \(iValue > iMax\) \? iMax : iValue;$', r'^31\|\}$', r'^31 lines$'],
		[r'inline int ClampGauge']),
	('definitions-match-declaration', dict(MakeDefinitionsCopy(), **{
		#A member's definition was edited (what it returns, its parameters' names, no const), so its class declares
		#one nothing defines: Generate Declaration on the definition changes that declaration to match.  It keeps its
		#virtual, its default value (the parameter after which every one has one) and its name's column.
		'WAIT_INDEX': '1', 'OPEN': 'Valve.cpp', 'CARET': '18:15',
		'DEBUG': 'edit:renamesearch:---s,edit:generatedeclaration,printdisklines:Valve.h,printdisklines:Valve.cpp'}),
		[r"^Status: Changed CValve::Open's declaration in Valve\.h to match its definition\.$",
		 r'^11\|\tvoid\t\t\tInit\(void\);$', r'^12\|\tvirtual long\tOpen\(int iFlow, int iTime = 5\);$', r'^13\|\tvoid\t\t\tClose\(int iDelay\);$', r'^18 lines$',
		 r'^18\|long CValve::Open\(int iFlow, int iTime\)$', r'^41 lines$'],
		[r'^Definitions: refused']),
	('definitions-match-definition', dict(MakeDefinitionsCopy(), **{
		#A member's declaration was edited: Generate Definition on it changes the definition it had to match, and
		#makes no second one.  A parameter whose type is as it was keeps the name the body uses (iDegrees).
		'WAIT_INDEX': '1', 'OPEN': 'Valve.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:14:10,edit:generatedefinition,edit:open:Valve.h,edit:caret:13:10,edit:generatedefinition,'
		         'printdisklines:Valve.h,printdisklines:Valve.cpp'}),
		[r"^Status: Changed CValve::Turn's definition in Valve\.cpp to match its declaration\.$", r"^Status: Changed CValve::Close's definition in Valve\.cpp to match its declaration\.$",
		 r'^13\|\tvoid\t\t\tClose\(int iDelay\);$', r'^14\|\tint\t\t\t\tTurn\(int iAngle, bool bFast\) const;$', r'^18 lines$',
		 r'^18\|long CValve::Open\(int iFlow, int iTime\)$', r'^28\|void CValve::Close\(int iDelay\)$', r'^38\|int CValve::Turn\(int iDegrees, bool bFast\) const$', r'^40\|\treturn iDegrees \+ miFlow;$', r'^41 lines$'],
		[r'^Definitions: refused']),
	('convert-member-assembly', dict(MakeMoveAssemblyCopy(), **{
		#Convert to Function, and back to a member, where hand written assembly calls the function by the compiler's
		#label: the label has the function's class and its parameters in it, so the compiler is asked for it as it
		#is and as it becomes.
		'WAIT_INDEX': '1', 'OPEN': 'Tun.cpp', 'CARET': '58:13',
		'DEBUG': 'edit:renamesearch:---s,edit:membertofunction,printdisklines:TunW65C816.asm,edit:open:Tun.cpp,edit:caret:58:7,edit:functiontomember,printdisklines:TunW65C816.asm'}),
		[r'^Status: Converted CTun::Stir to the function Stir\(CTun\* pcTun, \.\.\.\): 0 calls changed, 1 label in assembly\.$',
		 r'^7\|\t\tjsr _CTun__Fill$', r'^8\|\t\tjsr _Stir__FPC4CTun$', r'^9\|\t\tjsr _CTun__Drain__Fi$',
		 r'^Status: Converted Stir .*1 label in assembly\.$', r'^8\|\t\tjsr _CTun__Stir$'],
		[]),
	('definitions-one-line-class', dict(MakeDefinitionsOneLineCopy(), **{
		#Generate Declaration in a class on one line: its line is broken before its }, the declaration inside it
		#(CleanupPlan3 R14: it went after the class).
		'WAIT_INDEX': '1', 'OPEN': 'Valve.cpp', 'CARET': '48:12',
		'DEBUG': 'edit:renamesearch:---s,edit:generatedeclaration,printdisklines:Valve.h'}),
		[r'^Status: Declared CCap::Width in Valve\.h\.$', r'^\d+\|class CCap \{ public: int Size\(void\); ?$', r'^\d+\|\tint\t+Width\(void\);$', r'^\d+\|\};$'],
		[r'\};\tint']),
	('definitions-namespace', dict(MakeDefinitionsMoreCopy(), **{
		#Generate Definition of Pipes::Measure: outside the namespace's blocks it is written with the namespace's name,
		#and so is what it returns; Generate Declaration of Taps::Drain: in a block of Taps in the header (CleanupPlan3
		#R12: both were global functions, a link error).
		'WAIT_INDEX': '1', 'OPEN': 'Valve.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:23:9,edit:generatedefinition,edit:open:Valve.cpp,edit:caret:50:7,edit:generatedeclaration,printdisklines:Valve.h,printdisklines:Valve.cpp'}),
		[r'^Disk lines Valve\.h:$', r'^\d+\|namespace Taps$', r'^\d+\|\{$', r'^\d+\|\tint\tDrain\(int iAmount\);$', r'^\d+\|\}$',
		 r'^Disk lines Valve\.cpp:$', r'^\d+\|Pipes::TFlow Pipes::Measure\(int iAmount\)$'],
		[r'^\d+\|TFlow Measure', r'^\d+\|int\tDrain']),
	('definitions-refused-static-pure', dict(MakeDefinitionsMoreCopy(), **{
		#Generate Declaration of a static function: refused, its own file's alone; Move Definition into Class of a pure
		#virtual's definition: refused, as it would lose its = 0 (CleanupPlan3 R12).  (A hidden friend, FlowOf, isn't
		#a symbol the caret finds, so Move Definition out of Class can't be asked of it.)
		'WAIT_INDEX': '1', 'OPEN': 'Valve.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:61:13,edit:generatedeclaration,edit:open:Tank.cpp,edit:caret:72:14,edit:movedefinitionin,'
		         'printdisklines:Valve.h,printdisklines:Tank.h'}),
		[r"it is static: only its own file can call it", r"it is pure virtual: a definition in the class can't say so",
		 r'^15\|\tfriend int\t\tFlowOf\(const CValve& cValve\) \{ return cValve\.miFlow; \}$', r'^\d+\|\tvirtual void\tVent\(void\) =0;$'],
		[r'Leak\(int i\);', r'CValve::FlowOf']),
	('function-to-member-inner-namespace', dict(MakeNamespacesInnerCopy(), **{
		#Function to Member of Geometry's DotX, which takes a Geometry::Detail::CDot: defined in Geometry's block, it is
		#named with the namespace inside it, Detail::CDot::DotX (CleanupPlan3 W1: GetIDESymbolName emptied the Detail::
		#written before CDot, so it was CDot::DotX, which nothing there declares).
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:35:7,edit:functiontomember,printdisklines:Shapes.cpp'}),
		[r'^\d+\|\tint Detail::CDot::DotX\(void\)$'],
		[r'^\d+\|\tint CDot::DotX']),
	('member-from-function-namespace', dict(MakeNamespacesCopy(), **{
		#Convert Function to Member Function of a function in a namespace (Refactorings.txt 21 h): Geometry::Area is
		#CPoint's; its definition, written with its namespace, is Geometry::CPoint::Area; Main.cpp's call, found
		#through its using-directive, is cOther.Area(); its label is CPoint's.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:21:10,edit:functiontomember,printdisklines:Shapes.h,printdisklines:Shapes.cpp,printdisklines:Main.cpp,printdisklines:ShapesW65C816.asm'}),
		[r'^Status: Converted Geometry::Area to the member function Geometry::CPoint::Area: 1 call changed, 1 label in assembly\.$',
		 r'^18\|\t\tTLength\tArea\(void\);$', r'^19\|\t\};$', r'^22\|\textern int\tgiCount;$',
		 r'^35\|Geometry::TLength Geometry::CPoint::Area\(void\)$', r'^37\|\treturn Sum\(\) \* giCount;$',
		 r'^21\|\ti = cOther\.Area\(\) \+ Geometry::Detail::Twice\(giCount\);$', r'^7\|_Geometry__CPoint__Area:$'],
		[r'Area\(CPoint\*']),
	('member-from-function-other-namespace', dict(MakeNamespacesCopy(), **{
		#Drawing::Plot, whose parameter is a Geometry::CPoint*: Geometry::CPoint::Plot; the using-declaration of it in
		#Main.cpp goes, and the call through it is cPoint.Plot().
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:35:9,edit:functiontomember,printdisklines:Shapes.h,printdisklines:Shapes.cpp,printdisklines:Main.cpp,printdisklines:ShapesW65C816.asm'}),
		[r'^Status: Converted Drawing::Plot to the member function Geometry::CPoint::Plot: 1 call changed, 1 label in assembly\.$',
		 r'^18\|\t\tvoid\tPlot\(void\);$', r'^34\|\ttypedef long\tTLength;$', r'^35\|$', r'^36\|\textern "C" void\tClear\(void\);$',
		 r'^55\|void Geometry::CPoint::Plot\(void\)$', r'^57\|\tInit\(1, 2\);$',
		 r'^4\|using namespace Geometry;$', r'^5\|$', r'^19\|\tcPoint\.Plot\(\);$', r'^13\|_Geometry__CPoint__Plot:$'],
		[r'using Drawing::Plot', r'Plot\(Geometry::CPoint\*']),
	('template-parameter-namespace', dict(MakeNamespacesCopy(), **{
		#Extract Template Parameter of a function in a namespace (Refactorings.txt 21 h): Geometry::Area's declaration
		#in the Geometry block stays, template<class M> over it; its definition, written with its namespace, comes to
		#the header after the namespace's block (inside it, it couldn't be written with its namespace, and what it
		#uses may be declared after it).
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:21:15,edit:templateparameter,edit:extracttemplate:M,printdisklines:Shapes.h,printdisklines:Shapes.cpp'}),
		[r"^Extract Template Parameter: CPoint in Geometry::Area, the calls' arguments say it$",
		 r'^Status: Extracted the template parameter M from CPoint in Geometry::Area: its definition is in Shapes\.h now\.$',
		 r'^21\|\ttemplate<class M>$', r'^22\|\tTLength\tArea\(M\* pcPoint\);$', r'^23\|\textern int\tgiCount;$', r'^29\|\}$', r'^30\|$', r'^31\|$', r'^32\|///',
		 r'^36\|template<class M>$', r'^37\|Geometry::TLength Geometry::Area\(M\* pcPoint\)$', r'^39\|\treturn pcPoint->Sum\(\) \* giCount;$', r'^40\|\}$', r'^41\|$', r'^42\|$', r'^43\|namespace Drawing$'],
		[r'^\d+\|.*Area\(CPoint\*']),
	('template-parameter-qualified', dict(MakeNamespacesCopy(), **{
		#A type written with its namespace (Geometry::CPoint) is M as a whole; Main.cpp's using-declaration of Plot
		#names the function template as well, so it doesn't stop it.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:35:22,edit:templateparameter,edit:extracttemplate:M,printdisklines:Shapes.h,printdisklines:Shapes.cpp'}),
		[r"^Extract Template Parameter: CPoint in Drawing::Plot, the calls' arguments say it$",
		 r'^Status: Extracted the template parameter M from CPoint in Drawing::Plot: its definition is in Shapes\.h now\.$',
		 r'^35\|\ttemplate<class M>$', r'^36\|\tvoid\tPlot\(M\* pcPoint\);$', r'^39\|\}$', r'^40\|$', r'^41\|$', r'^\d+\|template<class M>$', r'^\d+\|void Drawing::Plot\(M\* pcPoint\)$'],
		[r'Geometry::M', r'^\d+\|void Drawing::Plot\(Geometry::CPoint']),
	('member-to-function-namespace', dict(MakeNamespacesCopy(), **{
		#Convert Member Function to Function of a class in a namespace: Geometry::CPoint::Sum is Geometry::Sum, declared
		#after the class at its indent in the Geometry block, defined where it was in Shapes.cpp's block; its label is
		#the function's.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:17:11,edit:membertofunction,printdisklines:Shapes.h,printdisklines:Shapes.cpp,printdisklines:ShapesW65C816.asm'}),
		[r'^Status: Converted Geometry::CPoint::Sum to the function Sum\(CPoint\* pcPoint, \.\.\.\): 1 call changed, 2 labels in assembly\.$',
		 r'^17\|\t\};$', r'^18\|$', r'^19\|$', r'^20\|\tTLength\tSum\(CPoint\* pcPoint\);$',
		 r'^24\|\tTLength Sum\(CPoint\* pcPoint\)$', r'^26\|\t\treturn pcPoint->miX \+ pcPoint->miY;$', r'^37\|\treturn Sum\(pcPoint\) \* giCount;$',
		 r'^5\|_Geometry__Sum__FPC16Geometry__CPoint:$', r'^8\|\t\tjsr _Geometry__Sum__FPC16Geometry__CPoint$'],
		[r'^[0-9]+[|].*CPoint::Sum']),
	('names-keywords', dict(MakeExtractMethodMoreCopy(), **{
		#A name given that is a keyword, or an alternative token (or): refused, as Rename refuses one (CleanupPlan3 R17:
		#Extract Method named int wrote code that doesn't compile).
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:173:1-174:15,edit:extract:int,edit:selecttext:173:1-174:15,edit:extract:or,printdisklines:Mix.cpp'}),
		[r"^Status: Extract Method: It isn't a name\.$", r"^Status: Extract Method: It isn't a name\.$", r'^\d+\|\tiX = iA;$'],
		[r'^Status: Extracted', r'void int\(', r'void or\(']),
	('names-keyword-extensions', dict(MakeExtractMethodMoreCopy(), **{
		#A name given that is an extension keyword the tokeniser knows (__int64): refused; final, contextual, is a name
		#(CleanupPlan3 W4: the IDE's list was the standard's words only).
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:173:1-174:15,edit:extract:__int64,printstatus,edit:selecttext:173:1-174:15,edit:extract:final,printdisklines:Mix.cpp'}),
		[r"^Status: Extract Method: It isn't a name\.$", r'^Status: Extracted ', r'\bfinal\('],
		[r'void __int64\(']),
	('exceptions-check-options', dict(MakeExceptionsCopy(), **{
		#The code model checks a file with its build configuration's compile options, made by the code the build makes
		#them with (CBuildConfiguration::SetCompileOptions; ExceptionsPlan.txt 10a, question 17): with Exceptions="true"
		#the throws are no errors.
		'WAIT_INDEX': '1', 'OPEN': 'Fault.cpp', 'DEBUG': 'edit:printcheckerrors'}),
		[r'^Check errors: 0$'],
		[r"can't be used"]),
	('exceptions-check-options-off', dict(MakeExceptionsCopy(False), **{
		#The same solution built without exceptions: each throw and each try is the error the build reports (CommonLibraries
		#f00e5ab36).
		'WAIT_INDEX': '1', 'OPEN': 'Fault.cpp', 'DEBUG': 'edit:printcheckerrors'}),
		[r'^Check errors: 6$', r"^  line 20: throw can't be used: the program is built without exceptions", r"^  line 30: try can't be used",
		 r"^  line 49: throw can't be used", r"^  line 54: try can't be used", r"^  line 84: try can't be used", r"^  line 88: throw can't be used"],
		[]),
	('exceptions-usages-throw', dict(MakeExceptionsCopy(), **{
		#A program built with exceptions is read as it is built (ExceptionsPlan.txt 10a): a throw's operand is checked,
		#so what it names are usages.  iLimit is used in Check's throw, and CFault is named in two throws, a handler and
		#a throw(CFault).
		'WAIT_INDEX': '1', 'OPEN': 'Fault.cpp', 'CARET': '16:15', 'EDIT': 'usages'}),
		[r'^Usages of iLimit  3 usages$', r'^\s+20: throw CFault\(iLimit\);$'],
		[]),
	('exceptions-usages-class', dict(MakeExceptionsCopy(), **{
		#CFault, named in throws, a handler's type and throw(CFault) lists: each is a usage.
		'WAIT_INDEX': '1', 'OPEN': 'Fault.h', 'CARET': '5:8', 'EDIT': 'usages'}),
		[r'^Usages of CFault  7 usages$', r'^\s+34: catch \(CFault& cFault\)$', r'^\s+16: int Check\(int iLimit\) throw\(CFault\)$',
		 r'^\s+15: int Check\(int iLimit\) throw\(CFault\);$', r'^\s+20: throw CFault\(iLimit\);$', r'^\s+49: throw CFault\(iValue\);$'],
		[]),
	('exceptions-rename-handler', dict(MakeExceptionsCopy(), **{
		#A handler's parameter is a local of the handler: renamed where it is declared and where it is used.
		'WAIT_INDEX': '1', 'OPEN': 'Fault.cpp', 'CARET': '34:18',
		'DEBUG': 'edit:renamesearch:---s,edit:rename:cError,printdisklines:Fault.cpp'}),
		[r'^34\|\tcatch \(CFault& cError\)$', r'^36\|\t\tiResult = cError\.GetCode\(\) \+ 1;$'],
		[r'^\d+\|.*cFault']),
	('exceptions-extract-method', dict(MakeExceptionsCopy(), **{
		#Extract Method (ExceptionsPlan.txt 10b): statements that return and end with a throw leave on every path, so
		#they are extracted and called as return Picked(iValue);.  Statements in a handler that use its parameter are
		#given it, as a local is.
		'WAIT_INDEX': '1', 'OPEN': 'Fault.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:45:1-49:23,edit:extract:Picked,edit:selecttext:36:1-37:25,edit:extract:Recovered,printdisklines:Fault.cpp'}),
		[r'^Extract Method: statements that return, \[int X\(int iValue\)\], called \[X\(iValue\)\]$', r'^Status: Extracted int Picked\(int iValue\)\.$',
		 r'^Extract Method: statements, \[int X\(CFault& cFault\)\], called \[X\(cFault\)\]$', r'^  cFault: a parameter$',
		 r'^Status: Extracted int Recovered\(CFault& cFault\)\.$',
		 r'^\d+\|int Recovered\(CFault& cFault\)$', r'^\d+\|\tiResult = cFault\.GetCode\(\) \+ 1;$', r'^\d+\|\tcatch \(CFault& cFault\)$',
		 r'^\d+\|\t\tiResult = Recovered\(cFault\);$', r'^\d+\|int Picked\(int iValue\)$', r'^\d+\|\tthrow CFault\(iValue\);$', r'^\d+\|\treturn Picked\(iValue\);$'],
		[r"can't be"]),
	('exceptions-inline-refused', dict(MakeExceptionsCopy(), **{
		#Inline Function (ExceptionsPlan.txt 10c): a function-try-block can't be inlined, nor a noexcept function whose
		#body may throw; a noexcept one whose body can't (Safe) can.
		'WAIT_INDEX': '1', 'OPEN': 'Fault.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:53:6,edit:inlinablefunction,edit:caret:64:6,edit:inlinablefunction,edit:caret:70:6,edit:inlinablefunction'}),
		[r"^Inline Function: Wrapped can't be inlined: its body is a function-try-block: its handlers can't be written where it is called$",
		 r"^Inline Function: Promise can't be inlined: it has an exception specification \(noexcept or throw\(\)\) and its body may throw: inlined, an exception would no longer stop at it$",
		 r'^Inline Function: Safe, an expression, 3 calls$', r'^  Fault\.cpp line 99: in an expression$'],
		[r"Safe can't be"]),
	('exceptions-change-signature', dict(MakeExceptionsCopy(), **{
		#Change Signature (ExceptionsPlan.txt 10e) keeps what comes after the parameters: throw(CFault) on Check's
		#declaration and definition.
		'WAIT_INDEX': '1', 'OPEN': 'Fault.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:15:6,edit:changesignature:0;+int|iBase|0|,printdisklines:Fault.h,printdisklines:Fault.cpp'}),
		[r'^15\|int\tCheck\(int iLimit, int iBase\) throw\(CFault\);$', r'^16\|int Check\(int iLimit, int iBase\) throw\(CFault\)$', r'^\d+\|\t\tiResult = Check\(iValue, 0\);$'],
		[r'^Conflict']),
	('exceptions-introduce-variable', dict(MakeExceptionsCopy(), **{
		#Introduce Variable inside a handler, on an expression that uses the handler's parameter: declared with the
		#function's declarations and given its value in the handler, before the statement that used it.
		'WAIT_INDEX': '1', 'OPEN': 'Fault.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:36:13-36:29,edit:introduce:iCode,printdisklines:Fault.cpp'}),
		[r'^Status: Introduced int iCode = cFault\.GetCode\(\): 1 occurrence replaced\.$', r'^\d+\|\tint\tiCode;$', r'^35\|\tcatch \(CFault& cFault\)$',
		 r'^37\|\t\tiCode = cFault\.GetCode\(\);$', r'^38\|\t\tiResult = iCode \+ 1;$'],
		[]),
	('exceptions-usages-noexcept', dict(MakeExceptionsCopy(), **{
		#A function named in noexcept(e), which isn't run, is still a usage of it (ExceptionsPlan.txt 10d).
		'WAIT_INDEX': '1', 'OPEN': 'Fault.h', 'CARET': '20:6', 'EDIT': 'usages'}),
		[r'^Usages of Safe  ', r'^\s+99: int Relayed\(int iValue\) noexcept\(noexcept\(Safe\(iValue\)\)\)$', r'^\s+101: return Safe\(iValue\);$'],
		[]),
	('exceptions-safe-delete', dict(MakeExceptionsCopy(), **{
		#Safe Delete (ExceptionsPlan.txt 10e): a class that is only thrown and caught is used: its throw and its handler
		#are its usages.
		'WAIT_INDEX': '1', 'OPEN': 'Fault.h', 'CARET': '25:8', 'DEBUG': 'edit:safedelete'}),
		[r'^Safe Delete: CTimeout \[CTimeout\]', r'^  used at Fault\.cpp 88:10$', r'^  used at Fault\.cpp 91:9$', r'^Safe Delete: not deleted, it is used$'],
		[r'^Status: Deleted']),
	('exceptions-move-function', dict(MakeExceptionsCopy(), **{
		#Move to File (ExceptionsPlan.txt 10e) on a function whose body is a function-try-block: its definition goes
		#whole, the handler too, and the declaration with it.
		'WAIT_INDEX': '1', 'OPEN': 'Fault.h', 'CARET': '18:6',
		'DEBUG': 'edit:renamesearch:---s,edit:movefunction:Other.h,printdisklines:Other.h,printdisklines:Other.cpp,printdisklines:Fault.cpp'}),
		[r'^Status: Moved Wrapped to Other\.h and Other\.cpp', r'^Disk lines Other\.h:$', r'^\d+\|int\tWrapped\(int iValue\);$',
		 r'^Disk lines Other\.cpp:$', r'^\d+\|int Wrapped\(int iValue\)$', r'^\d+\|try$', r'^\d+\|\treturn Check\(iValue\);$', r'^\d+\|catch \(\.\.\.\)$', r'^\d+\|\treturn 0;$',
		 r'^Disk lines Fault\.cpp:$'],
		[r'^Move to File: can']),
	('encapsulate-field', dict(MakeEncapsulateFieldCopy(), **{
		#Encapsulate Field: every place the field is named, and how (the compiler says).  The class declares GetValue
		#(const) and SetValue at the end of its public part and its source file defines them at its bottom, a line
		#each; the field goes to a protected part made at the class's start, and
		#outside the class a read is the getter, an assignment the setter (what is assigned may read the field too),
		#and a += or a ++ the setter of the getter's value changed.  The class's own functions still name the field.
		'WAIT_INDEX': '1', 'OPEN': 'Dial.h', 'CARET': '14:8',
		'DEBUG': 'edit:renamesearch:---s,edit:encapsulable,edit:encapsulate:gsp,printdisklines:Dial.h,printdisklines:Dial.cpp'}),
		[r'^Encapsulate Field: CDial::miValue, \[int\], public, GetValue and SetValue\(iValue\)$', r'^  Dial\.h line 20: read, in the class$', r'^  Dial\.cpp line 10: assigned, in the class$',
		 r'^  Dial\.cpp line 28: assigned$', r'^  Dial\.cpp line 28: read$', r'^  Dial\.cpp line 29: changed with an operator$', r'^  Dial\.cpp line 30: stepped$',
		 r'^Status: Encapsulated CDial::miValue: GetValue and SetValue, 6 places changed\.$',
		 r'^11\|class CDial$', r'^12\|\{$', r'^13\|protected:$', r'^14\|\tint\t\tmiValue;$', r'^15\|$', r'^16\|public:$', r'^17\|\tint\t\tmiStep;$', r'^22\|\tint\t\tTwice\(void\) \{ return miValue \* 2; \}$',
		 r'^23\|\tint\t\tGetValue\(void\) const;$', r'^24\|\tvoid\tSetValue\(int iValue\);$', r'^25\|\};$',
		 r'^10\|\tmiValue = 0;$', r'^28\|\tcOther\.SetValue\(pcDial->GetValue\(\) \+ 1\);$', r'^29\|\tpcDial->SetValue\(pcDial->GetValue\(\) \+ 2\);$', r'^30\|\tpcDial->SetValue\(pcDial->GetValue\(\) \+ 1\);$',
		 r'^31\|\tiRead = cOther\.GetValue\(\) \* pcDial->GetValue\(\);$', r'^32\|\tpiStep = &pcDial->miStep;$',
		 r'^38\|$', r'^39\|$', r'^40\|int CDial::GetValue\(void\) const \{ return miValue; \}$', r'^41\|void CDial::SetValue\(int iValue\) \{ miValue = iValue; \}$', r'^41 lines$'],
		[r'^Conflict']),
	('encapsulate-field-struct', dict(MakeEncapsulateTankCopy(), **{
		#Encapsulate Field in a struct with no access labels: after the protected part made at its start the rest is
		#public again; and a *= of a sum gives the setter the getter's value times the bracketed sum (CleanupPlan3 R6:
		#the rest became protected, and the sum lost its brackets).
		'WAIT_INDEX': '1', 'OPEN': 'Dial.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:38:8,edit:encapsulate:gsp,printdisklines:Dial.h,printdisklines:Dial.cpp'}),
		[r'^Status: Encapsulated STank::miLevel: GetLevel and SetLevel, ', r'^36\|struct STank$', r'^37\|\{$', r'^38\|protected:$', r'^39\|\tint\t\tmiLevel;$', r'^40\|$', r'^41\|public:$',
		 r'^42\|\tint\t\tmiCount;$', r'^53\|\tpsTank->SetLevel\(psTank->GetLevel\(\) \* \(iA \+ iB\)\);$'],
		[r'^Conflict', r'overlap']),
	('encapsulate-field-static', dict(MakeEncapsulateTankCopy(), **{
		#Encapsulate Field of a static field: its getter and setter are static, and the getter isn't const; static isn't
		#their type (CleanupPlan3 R6: static int was the getter's type, and it was const).
		'WAIT_INDEX': '1', 'OPEN': 'Dial.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:40:14,edit:encapsulate:gsp,printdisklines:Dial.h,printdisklines:Dial.cpp'}),
		[r'^Status: Encapsulated STank::siTanks: GetTanks and SetTanks, ', r'^\d+\|\tstatic int\tGetTanks\(void\)', r'^\d+\|\tstatic void\tSetTanks\(int \w+\)',
		 r'^54\|\treturn psTank->miLevel \+ STank::GetTanks\(\);$'],
		[r'GetTanks\(void\) const', r'static static', r'\(static int']),
	('encapsulate-field-setter-taken', dict(MakeEncapsulateTankCopy(), **{
		#Encapsulate Field where the class has a function of the setter's name and parameter: refused, as for the
		#getter's (CleanupPlan3 R6: only the getter's was checked, and a second SetCount was written).
		'WAIT_INDEX': '1', 'OPEN': 'Dial.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:39:8,edit:encapsulate:gsp,printdisklines:Dial.h'}),
		[r"The class has a function of the setter's name already\.", r'^39\|\tint\t\tmiCount;$'],
		[r'^Status: Encapsulated', r'SetCount\(int iCount\);']),
	('encapsulate-field-object', dict(MakeEncapsulateFieldCopy(), **{
		#A field that is an object has a getter that gives a pointer to it, and no setter: a member named through it
		#goes through the getter, and its address is the getter.  And a field of a class that has a protected part
		#goes to the end of that part; with i its class's own functions use the getter and setter too.
		'WAIT_INDEX': '1', 'OPEN': 'Dial.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:30:8,edit:encapsulate:gspi,edit:caret:16:9,edit:encapsulable,edit:encapsulate:gs,edit:encapsulate:gp,printdisklines:Dial.h,printdisklines:Dial.cpp'}),
		[r'^Status: Encapsulated CKnob::miGrip: GetGrip and SetGrip, 1 place changed\.$',
		 r'^Encapsulate Field: CDial::msMark, \[SMark\], public, GetMark and SetMark\(sMark\)$', r'^  Dial\.cpp line 12: a member of it named, in the class$', r'^  Dial\.cpp line 33: a member of it named$',
		 r'^  Dial\.cpp line 34: its address taken$', r'^Encapsulate Field: A field that is an object has no setter: its getter gives a pointer to it\.$',
		 r'^Status: Encapsulated CDial::msMark: GetMark, 2 places changed\.$',
		 r'^13\|protected:$', r'^14\|\tSMark\tmsMark;$', r'^16\|public:$', r'^23\|\tSMark\*\tGetMark\(void\);$',
		 r'^\d+\|class CKnob$', r'^\d+\|protected:$', r'^\d+\|\tint\t\tmiTurn;$', r'^\d+\|\tint\t\tmiGrip;$', r'^\d+\|$', r'^\d+\|public:$', r'^\d+\|\tvoid\tInit\(void\) \{ miTurn = 0; \}$',
		 r'^36\|\tint\t\tGetGrip\(void\) const;$', r'^37\|\tvoid\tSetGrip\(int iGrip\);$',
		 r'^12\|\tmsMark\.iAt = 0;$', r'^33\|\tpcDial->GetMark\(\)->iAt = iRead;$', r'^34\|\tpsMark = cOther\.GetMark\(\);$', r'^35\|\tpcKnob->SetGrip\(\*piStep \+ psMark->iAt\);$',
		 r'^40\|int CKnob::GetGrip\(void\) const \{ return miGrip; \}$', r'^41\|void CKnob::SetGrip\(int iGrip\) \{ miGrip = iGrip; \}$', r'^42\|SMark\* CDial::GetMark\(void\) \{ return &msMark; \}$'],
		[r'^Conflict']),
	('encapsulate-field-namespace', dict(MakeNamespacesCopy(), **{
		#Encapsulate Field of a public field of a class in a namespace: the protected: and public: written for it are
		#indented as the class is.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '13:12', 'DEBUG': 'edit:encapsulate:gsp,edit:saveall,printdisklines:Shapes.h'}),
		[r'^Status: Encapsulated Geometry::CPoint::miX: GetX and SetX', r'^11\|\t\{$', r'^12\|\tprotected:$', r'^13\|\t\tTLength\tmiX;$',
		 r'^14\|$', r'^15\|\tpublic:$', r'^16\|\t\tTLength\tmiY;$'],
		[r'^[0-9]+\|(protected|public|private):']),
	('encapsulate-field-refused', dict(MakeEncapsulateFieldCopy(), **{
		#A place that uses the field in a way no getter or setter stands for (its address is taken) stays, and is
		#in the way if the field is to be protected: nothing is done.  A field declared with another is refused, and
		#a function is no field.  The dialog is Encapsulate's.
		'WAIT_INDEX': '1', 'OPEN': 'Dial.h', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'edit:caret:15:8,edit:encapsulate:gsp,edit:caret:17:8,edit:encapsulable,edit:caret:20:8,edit:encapsulable,edit:caret:14:8,encapsulatefield,answered:1,printstatus,printdisklines:Dial.h'}),
		[r"^Conflict: miStep is used in Dial\.cpp at line 32 in a way a getter or a setter can't stand for: it stays, and won't compile once the field is protected\.$",
		 r"^Encapsulate Field: CDial::miRange can't be: it is declared with others in one declaration$", r'^Encapsulate Field: no field$', r'^Dial\.h|^Dialog \[Encapsulate CDial::miValue\] answered Cancel$',
		 r'^15\|\tint\t\tmiStep;$', r'^36 lines$'],
		[r'^Status: Encapsulated']),
	('includes-in-comment-after-separator', dict(MakeIncludesSeparatorCopy(), **{
		#An #include in a comment opened after a digit separator (1'000 /*) is no #include (CleanupPlan3 A16: the ' was
		#taken for a character's quote, which hid the /*, so the #include was listed).
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h', 'DEBUG': 'edit:renamesearch:---s,edit:includes'}),
		[r'^Optimise #includes: Tank\.h$', r'^  "Units\.h" \(line 6\): kept'], [r'"Pipe\.h"']),
	('includes-optimise', dict(MakeIncludesCopy(), **{
		#Optimise #includes on a header: the #include nothing it names comes from goes, the one only a class named as
		#a pointer comes from becomes the class's forward declaration, the one whose macro it uses stays, and the files
		#that got names through those that went are given their own #includes.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h',
		'DEBUG': 'edit:renamesearch:---s,edit:includes,edit:optimiseincludes,printdisklines:Tank.h,printdisklines:Tank.cpp,printdisklines:Main.cpp'}),
		[r'^Optimise #includes: Tank\.h$', r'^  "Gauge\.h" \(line 3\): a forward declaration: class CGauge;$', r'^  "Valve\.h" \(line 4\): kept, CValve comes from it$',
		 r'^  "Spare\.h" \(line 5\): removed, nothing named here comes from it$', r'^  "Units\.h" \(line 6\): kept, its macro MAX_UNITS is used$',
		 r'^  Main\.cpp is given #include "Gauge\.h"$', r'^  Main\.cpp is given #include "Spare\.h"$', r'^  Tank\.cpp is given #include "Gauge\.h"$',
		 r'^Status: Optimised the #includes of Tank\.h: 1 removed, 1 made a forward declaration; 2 files that got names through it given their own #includes\.$',
		 r'^2\|#define __TANK_H__$', r'^3\|#include "Valve\.h"$', r'^4\|#include "Units\.h"$', r'^5\|$', r'^6\|$', r'^7\|class CGauge;$', r'^8\|$', r'^9\|$', r'^10\|class CTank$',
		 r'^1\|#include "Tank\.h"$', r'^2\|#include "Gauge\.h"$', r'^3\|#include "Holder\.h"$', r'^4\|#include "Gauge\.h"$', r'^5\|#include "Spare\.h"$'],
		[r'^\d+\|#include "Spare\.h"\n(.*\n)*Disk lines Tank\.cpp']),
	('includes-added', dict(MakeIncludesCopy(), **{
		#A header that #includes nothing and compiles where its source has what it needs first: the header of the
		#class it has a member of is given an #include, and the class it only points to a forward declaration.  Its
		#source's #includes, all of its own directory, stay in the order they are, its own header where it is.  A
		#template's header isn't given the header of
		#what its instances are made with.  A source that names a class whose header it hasn't is given the #include.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h',
		'DEBUG': 'edit:renamesearch:---s,edit:includes,edit:optimiseincludes,edit:open:Drum.cpp,edit:optimiseincludes,edit:open:Holder.h,edit:optimiseincludes,edit:open:Flow.cpp,edit:optimiseincludes,printdisklines:Drum.h,printdisklines:Drum.cpp,printdisklines:Flow.cpp'}),
		[r'^Optimise #includes: Drum\.h$', r'^  added: #include "Pipe\.h", CPipe comes from it$', r'^  added: class CGauge;$',
		 r'^Status: Optimised the #includes of Drum\.h: 1 added, 1 forward declaration added\.$', r'^Status: The #includes of Drum\.cpp are as they should be\.$',
		 r'^Status: The #includes of Holder\.h are as they should be\.$', r'^Status: Optimised the #includes of Flow\.cpp: 1 added\.$', r'^  added: #include "Valve\.h", CValve comes from it$',
		 r'^2\|#define __DRUM_H__$', r'^3\|#include "Pipe\.h"$', r'^6\|class CGauge;$', r'^9\|class CDrum$',
		 r'^1\|#include "Pipe\.h"$', r'^2\|#include "Gauge\.h"$', r'^3\|#include "Drum\.h"$', r'^2\|#include "Valve\.h"$'],
		[]),
	('includes-needed', dict(MakeIncludesCopy(), **{
		#An #include nothing the file names comes from, that the header after it needs: the file is checked as it
		#would be, and it stays.  A <> #include, one inside an
		#if and one whose file isn't found are left as they are.
		'WAIT_INDEX': '1', 'OPEN': 'Sink.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:includes,edit:optimiseincludes,edit:open:Drum.cpp,edit:optimiseincludes,edit:includes,edit:open:Wide.cpp,edit:includes,edit:optimiseincludes,printdisklines:Sink.cpp,printdisklines:Drum.cpp'}),
		[r'^Optimise #includes: Sink\.cpp$', r'^  "Units\.h" \(line 1\): removed, nothing named here comes from it$', r'^  "Spare\.h" \(line 3\): removed, nothing named here comes from it$',
		 r"^Status: Optimised the #includes of Sink\.cpp: 1 removed; 1 kept that nothing named here comes from: the file doesn't compile without it\.$",
		 r"^  \"Units\.h\" \(line 1\): needed, the file doesn't compile without it$",
		 r'^Status: The #includes of Drum\.cpp are as they should be\.$',
		 r'^  "Drum\.h" \(line 3\): kept, the file\'s own header$',
		 r'^  <string\.h> \(line 1\): left, a <> #include$', r'^  "Spare\.h" \(line 4\): left, inside an #if$', r"^  \"Missing\.h\" \(line 6\): left, its file isn't found$",
		 r'^Status: The #includes of Wide\.cpp are as they should be\.$',
		 r'^1\|#include "Units\.h"$', r'^2\|#include "Order\.h"$', r'^3\|$', r'^1\|#include "Pipe\.h"$', r'^3\|#include "Drum\.h"$'],
		[]),
	('includes-needed-kept', dict(MakeIncludesCopy(), **{
		#The #include Optimise #includes found the file needs, though nothing it names comes from it, is kept in the
		#solution's settings, and IncludeHygiene, which reported it before, doesn't after (RefactoringGapsPlan.txt C3).
		'WAIT_INDEX': '1', 'OPEN': 'Sink.cpp',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,resultstool:inspections:Expand All,printshownresults:inspections,printbuild,edit:optimiseincludes,edit:printincludesettings,command:Build.Analyse,analysed,printshownresults:inspections,printbuild'}),
		[r'^      1  Nothing this file names comes from "Units\.h"', r'^  IncludeHygiene \(review\): 5$',
		 r"^  \"Units\.h\" \(line 1\): needed, the file doesn't compile without it$",
		 r'^Solution Includes\.vcxproj: settings, test data \[\], exported \[\]$', r'^  needed \[Sink\.cpp>Units\.h\]$',
		 r'^  IncludeHygiene \(review\): 3, last run 5$'],
		[]),
	('includes-kept-by-comment', dict(MakeIncludesKeptCopy(), **{
		#An #include with a "//noinspection IncludeHygiene" comment above it is left as it is, whether it would go or
		#become a forward declaration, and stays under its comment: the #includes are put in order, and one is added,
		#after it.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h',
		'DEBUG': 'edit:renamesearch:---s,edit:includes,edit:optimiseincludes,edit:open:Build.cpp,edit:optimiseincludes,printdisklines:Tank.h,printdisklines:Build.cpp'}),
		[r'^Optimise #includes: Tank\.h$', r'^  "Gauge\.h" \(line 4\): left, the noinspection comment above it keeps it$', r'^  "Valve\.h" \(line 5\): kept, CValve comes from it$',
		 r'^  "Spare\.h" \(line 7\): left, the noinspection comment above it keeps it$', r'^Status: The #includes of Tank\.h are as they should be\.$',
		 r'^Status: Optimised the #includes of Build\.cpp: 1 added, put in order\.$', r'^  "Rig\.h" \(line 2\): left, the noinspection comment above it keeps it$',
		 r'^3\|//noinspection IncludeHygiene: Gauge\.h is for another build\.$', r'^4\|#include "Gauge\.h"$', r'^5\|#include "Valve\.h"$',
		 r'^6\|//noinspection IncludeHygiene: Spare\.h is for another build\.$', r'^7\|#include "Spare\.h"$', r'^8\|#include "Units\.h"$',
		 r'^1\|//noinspection IncludeHygiene: Rig\.h is for another build\.$', r'^2\|#include "Rig\.h"$', r'^3\|#include <string\.h>$', r'^4\|#include "Low/Nut\.h"$',
		 r'^5\|#include "Low/Washer\.h"$', r'^6\|#include "High/Frame\.h"$'],
		[r'a forward declaration', r'removed']),
	('includes-dependant-header', dict(MakeIncludeChainCopy(), **{
		#A header's #include that goes is given to a header that got a name through it, and the plan is tried in a unit
		#that reaches both: the trial compiles the unit with both headers as the plan leaves them, so the #include
		#goes.  With only the changed header's text in the trial, Top.h had no SBase there and the #include was kept
		#as needed (RefactoringGapsPlan.txt, question 9).
		'WAIT_INDEX': '1', 'OPEN': 'Mid.h',
		'DEBUG': 'edit:renamesearch:---s,edit:optimiseincludes,edit:printincludesettings,printdisklines:Mid.h,printdisklines:Top.h'}),
		[r'^Status: Optimised the #includes of Mid\.h: 1 removed; 1 file that got a name through it given its own #include\.$',
		 r'^  "Base\.h" \(line 3\): removed, nothing named here comes from it$', r'^  Top\.h is given #include "Base\.h"$',
		 r'^3\|#include "Mid\.h"$', r'^4\|#include "Base\.h"$'],
		[r'needed', r"doesn't compile"]),
	('includes-order', dict(MakeIncludesCopy(), **{
		#Optimise #includes puts them in order: the <> one first, then each library's (the directory its name is
		#written with), the library another's headers reach before it, then the file's own directory's; one added
		#goes after the last of its library.  A file that doesn't compile with them in order (a header needs what
		#the one before it declares) is left as it is.
		'WAIT_INDEX': '1', 'OPEN': 'Build.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:optimiseincludes,edit:open:Odd.cpp,edit:optimiseincludes,printdisklines:Build.cpp,printdisklines:Odd.cpp'}),
		[r'^Status: Optimised the #includes of Build\.cpp: 1 added, put in order\.$', r'^  added: #include "Low/Washer\.h", SWasher comes from it$',
		 r"^Status: The #includes of Odd\.cpp are as they should be; left in the order they are: the file doesn't compile with them in order \(a header needs another before it\); 1 kept ",
		 r'^1\|#include <string\.h>$', r'^2\|#include "Low/Nut\.h"$', r'^3\|#include "Low/Washer\.h"$', r'^4\|#include "High/Frame\.h"$', r'^5\|#include "Rig\.h"$', r'^6\|$',
		 r'^1\|#include "Units\.h"$', r'^2\|#include "High/Span\.h"$'],
		[]),
	('includes-ask', dict(MakeIncludesCopy(), **{
		#The command asks before it changes other files than the one in the editor: what each is given is shown as
		#Problems Detected.  Cancel changes nothing; Continue does it all.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'Cancel|OK',
		'DEBUG': 'edit:renamesearch:---s,command:Refactor.OptimiseIncludes,answered:1,printstatus,printdisklines:Tank.h,command:Refactor.OptimiseIncludes,answered:2,printstatus,printdisklines:Tank.h'}),
		[r'^Dialog \[Problems Detected\] answered Cancel$', r'^Status: The #includes of Tank\.h are left as they were\.$', r'^3\|#include "Gauge\.h"$',
		 r'^Dialog \[Problems Detected\] answered OK$',
		 r'^Status: Optimised the #includes of Tank\.h: 1 removed, 1 made a forward declaration; 2 files that got names through it given their own #includes\.$'],
		[]),
	('includes-no-project', dict(MakeIncludesLooseCopy(), **{
		#A file no project has can't be read as one compiles it: it is left as it is, and the status says so.
		'WAIT_INDEX': '1',
		'DEBUG': 'edit:renamesearch:---s,edit:optimiseincludes,command:Refactor.OptimiseIncludes,printstatus,printdisklines:Loose.cpp'}),
		[r'^Optimise #includes: no file$', r"^Status: Optimise #includes: the file can't be read as a project compiles it, so it is left as it is\.$",
		 r'^1\|#include "Units\.h"$', r'^2\|#include "Spare\.h"$'],
		[r'removed']),
	('includes-code-as-text', dict(MakeIncludeFaultsCopy(), **{
		#Code included as text is left as it is: an .inl, an .inc and an #include inside braces (an X-macro list in an
		#enum), nothing the file names coming from them (IncludesPlan.txt B1: TypeConverter.cpp's .inl was removed).
		'WAIT_INDEX': '1', 'OPEN': 'Table.cpp', 'DEBUG': 'edit:renamesearch:---s,edit:includes,edit:optimiseincludes,printdisklines:Table.cpp'}),
		[r'^  "Table\.inl" \(line 3\): left, code included as text: not a header of declarations$', r'^  "Ops\.h" \(line 10\): left, code included as text: inside braces$',
		 r'^  "Sum\.inc" \(line 25\): left, code included as text: not a header of declarations$', r'^Status: The #includes of Table\.cpp are as they should be\.$',
		 r'^3\|#include "Table\.inl"$', r'^10\|#include "Ops\.h"$', r'^25\|#include "Sum\.inc"$'],
		[r'removed']),
	('includes-in-string', dict(MakeIncludeFaultsCopy(), **{
		#Lines of strings continued with \ that start #include aren't #includes: the one added goes in place of the
		#one removed, not after the <> line in the string (IncludesPlan.txt B2: TestPreprocessor.cpp).
		'WAIT_INDEX': '1', 'OPEN': 'Text.cpp', 'DEBUG': 'edit:renamesearch:---s,edit:includes,edit:optimiseincludes,printdisklines:Text.cpp'}),
		[r'^Optimise #includes: Text\.cpp$', r'^  "Spare\.h" \(line 1\): removed, nothing named here comes from it$', r'^  added: #include "Shape\.h", CShape comes from it$',
		 r'^Status: Optimised the #includes of Text\.cpp: 1 removed, 1 added\.$', r'^1\|#include "Shape\.h"$', r'^9\|#include <Lost\.h>\\n";$', r'^10\|$'],
		[r'Lost\.h" \(line', r'Lost\.h> \(line']),
	('includes-test-data', dict(MakeIncludeFaultsCopy(), **{
		#A file its solution's settings name as test data (IncludeFaults.hcp65solution's TestData="Sample*.cpp") is left
		#as it is: a test reads it (IncludesPlan.txt B3: TestCppCompilerLib's TestUnit*.cpp).
		'WAIT_INDEX': '1', 'OPEN': 'SampleUnit.cpp', 'DEBUG': 'edit:renamesearch:---s,edit:includes,edit:optimiseincludes,printdisklines:SampleUnit.cpp'}),
		[r'^  "Spare\.h" \(line 1\): left, its solution\'s test data$', r'^  "Numbers\.h" \(line 2\): left, its solution\'s test data$',
		 r"^Status: The #includes of SampleUnit\.cpp are left as they are: it is its solution's test data \(its \.hcp65solution says\)\.$",
		 r'^1\|#include "Spare\.h"$', r'^2\|#include "Numbers\.h"$'],
		[]),
	('includes-exported', dict(MakeIncludeFaultsExportedCopy(), **{
		#An exported header's #includes are left as they are (IncludesPlan.txt B4): Rack.h's Slots.h, which Rack.h
		#names nothing of, stays, and Shelf.cpp, which uses its macro through Rack.h, isn't given its own.
		'WAIT_INDEX': '1', 'OPEN': 'Rack.h', 'DEBUG': 'edit:renamesearch:---s,edit:includes,edit:optimiseincludes,printdisklines:Rack.h,printdisklines:Shelf.cpp'}),
		[r'^  "Slots\.h" \(line 3\): left, an exported header$',
		 r'^Status: The #includes of Rack\.h are left as they are: it is an exported header \(its \.hcp65solution says\)\.$',
		 r'^3\|#include "Slots\.h"$', r'^1\|#include "Rack\.h"$'],
		[r'Shelf\.cpp is given', r'^2\|#include "Slots\.h"$']),
	('solution-settings', dict(MakeIncludeFaultsCopy(), **{
		#Settings' Solution page: the open solution's test data and exported headers (a project opened alone is a
		#solution of its own), written to its .hcp65solution by OK (IncludesPlan.txt B3, B4).  The edits write a
		#list's ; as ,.
		'SETTINGS': MakeSettingsFile(), 'SOLUTION_EDITS': 'solution:IncludeFaults.vcxproj;testdata:Sample*.cpp,Input/;exported:Rack.h', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:printincludesettings,clickmenu:File/Settings...,answered:1,edit:printincludesettings,printdisklines:IncludeFaults.hcp65solution'}),
		[r'^Solution IncludeFaults\.vcxproj: settings, test data \[Sample\*\.cpp\], exported \[\]$', r'^Dialog \[Settings\] answered OK$',
		 r'^Solution IncludeFaults\.vcxproj: settings, test data \[Sample\*\.cpp;Input/\], exported \[Rack\.h\]$',
		 r'^\d+\|<HCP65Solution TestData="Sample\*\.cpp;Input/" Exported="Rack\.h"/>$'],
		[]),
	('solution-settings-needed', dict(MakeIncludesCopy(), **{
		#Settings' Solution page shows the #includes Optimise #includes found needed, and writes them as edited
		#(RefactoringGapsPlan.txt question 10): the entry the command wrote for Sink.cpp is taken out, and
		#IncludeHygiene, which left that #include out, reports it again (4 findings where it had 3).
		'WAIT_INDEX': '1', 'OPEN': 'Sink.cpp', 'SETTINGS': MakeSettingsFile(), 'SOLUTION_EDITS': 'solution:Includes.vcxproj;needed:', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:renamesearch:---s,edit:optimiseincludes,edit:printincludesettings,command:Build.Analyse,analysed,resultstool:inspections:Expand All,printshownresults:inspections,printbuild,'
				 'clickmenu:File/Settings...,answered:1,edit:printincludesettings,command:Build.Analyse,analysed,printshownresults:inspections,printbuild'}),
		[r'^  needed \[Sink\.cpp>Units\.h\]$', r'^  IncludeHygiene \(review\): 3', r'^Dialog \[Settings\] answered OK$',
		 r'^Solution Includes\.vcxproj: settings, test data \[\], exported \[\]$',
		 r'^      1  Nothing this file names comes from "Units\.h"', r'^  IncludeHygiene \(review\): 4, last run 3$'],
		[]),
	('solution-settings-needed-kept', dict(MakeIncludesCopy(), **{
		#The page writes the list as it shows it: another field edited, the entries stay, and one typed in is added.
		'WAIT_INDEX': '1', 'OPEN': 'Sink.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK|OK',
		'SOLUTION_EDITS': 'solution:Includes.vcxproj;testdata:Odd.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:optimiseincludes,clickmenu:File/Settings...,answered:1,edit:printincludesettings,printdisklines:Includes.hcp65solution'}),
		[r'^Dialog \[Settings\] answered OK$', r'^Solution Includes\.vcxproj: settings, test data \[Odd\.cpp\], exported \[\]$', r'^  needed \[Sink\.cpp>Units\.h\]$',
		 r'^\d+\|<HCP65Solution TestData="Odd\.cpp" Needed="Sink\.cpp&gt;Units\.h"/>$'],
		[]),
	('includes-word-net', dict(MakeIncludeFaultsCopy(), **{
		#An #include is kept while the file writes the name of something it brings that the index has no use of here:
		#code an #if leaves out (NativeCall, VcxPath.cpp's Windows code) (IncludesPlan.txt C1).  A name in a macro's
		#body that a unit expands (Kilo, ScratchPad.h's MB) is the index's own reference since C2, and one in a
		#template's body that every instance resolves the same (CountOne) since C3: each comes from its #include.
		'WAIT_INDEX': '1', 'OPEN': 'Scale.h',
		'DEBUG': 'edit:renamesearch:---s,edit:includes,edit:optimiseincludes,edit:open:Box.h,edit:optimiseincludes,edit:open:Port.cpp,edit:optimiseincludes,printdisklines:Scale.h,printdisklines:Box.h,printdisklines:Port.cpp'}),
		[r'^  "Numbers\.h" \(line 3\): kept, Kilo comes from it$', r'^Status: The #includes of Scale\.h are as they should be\.$',
		 r'^Status: The #includes of Box\.h are as they should be\.$', r'^Status: The #includes of Port\.cpp are as they should be\.$',
		 r'^  "Native\.h" \(line 1\): kept, NativeCall is written here \(in a macro, a template or code an #if leaves out\)$',
		 r'^3\|#include "Numbers\.h"$', r'^3\|#include "Count\.h"$', r'^1\|#include "Native\.h"$'],
		[r'removed', r'needed']),
	('includes-dependant-macro', dict(MakeIncludeFaultsCopy(), **{
		#A header's #include that goes brought a macro to a file that #includes the header: that file is given its own
		##include of the macro's header (IncludesPlan.txt C4).
		'WAIT_INDEX': '1', 'OPEN': 'Rack.h', 'DEBUG': 'edit:renamesearch:---s,edit:includes,edit:optimiseincludes,printdisklines:Rack.h,printdisklines:Shelf.cpp'}),
		[r'^  "Slots\.h" \(line 3\): removed, nothing named here comes from it$', r'^  Shelf\.cpp is given #include "Slots\.h"$',
		 r'^Status: Optimised the #includes of Rack\.h: 1 removed; 1 file that got a name through it given its own #include\.$',
		 r'^1\|#include "Rack\.h"$', r'^2\|#include "Slots\.h"$'],
		[r'Rack\.cpp is given']),
	('includes-whole-class', dict(MakeIncludeFaultsCopy(), **{
		#A class the file only points to but converts to its base (Draw.h): the plan tries the forward declaration in the
		#file's check, and keeps the #include (IncludesPlan.txt D2).  One it measures in a macro (Size.h) is the index's
		#own use of the whole class since C2 (the macro's body is a reference where a unit expands it).
		'WAIT_INDEX': '1', 'OPEN': 'Draw.h', 'DEBUG': 'edit:renamesearch:---s,edit:includes,edit:open:Size.h,edit:includes,edit:optimiseincludes,printdisklines:Size.h'}),
		[r"^  \"Circle\.h\" \(line 3\): needed, a forward declaration doesn't do: the file uses the whole class$",
		 r"^  \"Circle\.h\" \(line 3\): kept, CCircle comes from it$",
		 r'^Status: The #includes of Size\.h are as they should be\.$', r'^3\|#include "Circle\.h"$'],
		[r'forward declaration: class']),
	('includes-explorer', dict(MakeIncludeFaultsCopy(), **{
		#Solution Explorer's Optimise #includes on a project: each C and C++ file in turn, the headers first, and the
		#test data left; the files that changed are left open and changed, the others closed again, but for one that
		#was open (IncludesPlan.txt G2).  On one file, that file.
		'WAIT_INDEX': '1', 'OPEN': 'Box.h', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:explorerselect:IncludeFaults,command:Explorer.OptimiseIncludes,printstatus,printtabs,edit:explorerselect:Text.cpp,command:Explorer.OptimiseIncludes,printstatus'}),
		[r'^Status: Optimised the #includes of Rack\.h: 1 removed; 1 file that got a name through it given its own #include\.$',
		 r'^Status: The #includes of SampleUnit\.cpp are left as they are: it is its solution\'s test data \(its \.hcp65solution says\)\.$',
		 r'^Status: Optimised the #includes of Text\.cpp: 1 removed, 1 added\.$',
		 r"^Status line: Optimise #includes: 3 of 32 files changed; 1 left as it is, its solution's test data\.  Save All keeps them\.$",
		 r'^Tabs: >Box\.h Rack\.h\* Shelf\.cpp\* Text\.cpp\*$', r'^Status line: Optimise #includes: Text\.cpp is as it should be\.$'],
		[]),
	('includes-unit-checked', dict(MakeIncludeFaultsCopy(), **{
		#A header's change is checked in the units that #include it: Station.cpp calls Hose.h's function by a name made by
		### pasting, which the index doesn't see, so the forward declaration that would do for Pump.h is not made
		#(IncludesPlan.txt E1).  The unit the header is checked in first is the one that indexed it, Pump.cpp or
		#Station.cpp, whichever was first: in Station.cpp the plan finds it needed itself (D2).
		'WAIT_INDEX': '1', 'OPEN': 'Pump.h', 'DEBUG': 'edit:renamesearch:---s,edit:includes,edit:optimiseincludes,printdisklines:Pump.h'}),
		[r"^  \"Hose\.h\" \(line 3\): (a forward declaration: class CHose;|needed, a forward declaration doesn't do: the file uses the whole class)$",
		 r"^Status: The #includes of Pump\.h are as they should be(; 1 kept that nothing named here comes from: Station\.cpp, which #includes this file, doesn't compile without it)?\.$",
		 r"^  \"Hose\.h\" \(line 3\): needed, (Station\.cpp, which #includes this file, doesn't compile without it|a forward declaration doesn't do: the file uses the whole class)$", r'^3\|#include "Hose\.h"$'],
		[r'^5\|class CHose;$']),
	('includes-errors-compared', dict(MakeIncludeNoiseCopy(), **{
		#A plan is worse when its check has an error the file's check hasn't, not when it has more (IncludesPlan.txt
		#H3): without Noisy.h, Use.cpp's check loses Noisy.h's errors and gains NoisyValue's, so the #include is kept.
		'WAIT_INDEX': '1', 'OPEN': 'Use.cpp', 'DEBUG': 'edit:renamesearch:---s,edit:printcheckerrors,edit:optimiseincludes,printdisklines:Use.cpp'}),
		[r'^Check errors: [1-9]', r"^  \"Noisy\.h\" \(line 1\): needed, the file doesn't compile without it$", r'^1\|#include "Noisy\.h"$'],
		[r'removed, nothing named here comes from it']),
	('includes-macro-body-kept', dict(MakeIncludeNoiseCopy(), **{
		#A file that expands a macro keeps the #include of a macro the body uses, while the macro's header lacks it
		#(IncludesPlan.txt H2).
		'WAIT_INDEX': '1', 'OPEN': 'Pad.cpp', 'DEBUG': 'edit:renamesearch:---s,edit:optimiseincludes,printdisklines:Pad.cpp'}),
		[r'^  "Units\.h" \(line 2\): kept, its macro MB is used, through CHUNK_SIZE$', r'^2\|#include "Units\.h"$'],
		[r'removed, nothing named here comes from it']),
	('includes-macro-body-added', dict(MakeIncludeNoiseCopy(), **{
		#The macro's header is given the #include (the index places MB at CHUNK_SIZE's body though Alone.cpp, which
		#expands nothing, may have indexed Chunk.h first), and then the file that expands it no longer needs its own.
		'WAIT_INDEX': '1', 'OPEN': 'Chunk.h,Pad.cpp', 'DEBUG': 'edit:renamesearch:---s,edit:open:Chunk.h,edit:optimiseincludes,edit:open:Pad.cpp,edit:optimiseincludes,printdisklines:Chunk.h,printdisklines:Pad.cpp'}),
		[r'^  added: #include "Units\.h", its macro MB is used here$', r'^  "Units\.h" \(line 2\): removed, nothing named here comes from it$',
		 r'^Disk lines Chunk\.h:$', r'^\d+\|#include "Units\.h"$', r'^Disk lines Pad\.cpp:$', r'^1\|#include "Chunk\.h"$'],
		[r'^2\|#include "Units\.h"$']),
	('includes-added-tried', dict(MakeIncludeNoiseCopy(), **{
		#A name the file declares itself with a typedef is never a reason to add an #include (IncludesPlan.txt H12):
		#Pairs.h's CPairs would conflict with Mine.cpp's own.  The index makes the typedef and the class one symbol, of
		#the kind of whichever unit it read first; the typedef's place is marked, so Pairs.h isn't wanted in either
		#order, not even to be tried and taken back (H5's trial, which caught it before).
		'WAIT_INDEX': '1', 'OPEN': 'Mine.cpp', 'DEBUG': 'edit:renamesearch:---s,edit:optimiseincludes,printdisklines:Mine.cpp'}),
		[r'^Disk lines Mine\.cpp:$', r'^1\|#include "Grid\.h"$',
		 r'^5\|typedef CGrid<int> CPairs;$'],
		[r'"Pairs\.h"']),
	('includes-spelling-dependant', dict(MakeIncludeNoiseCopy(), **{
		#A header's #include stays when a file that got a name through it couldn't be given its own: its build doesn't
		#find the header (IncludesPlan.txt H6).
		'WAIT_INDEX': '1', 'OPEN': 'Hall.h', 'DEBUG': 'edit:renamesearch:---s,edit:optimiseincludes,printdisklines:Sub/Hall.h'}),
		[r'^  "\.\./Lamp\.h" \(line 3\): kept, it brings Lamp\.h to Dim\.cpp, whose build doesn\'t find it to #include it itself$',
		 r'^3\|#include "\.\./Lamp\.h"$'],
		[r'is given #include']),
	('includes-spelling-added', dict(MakeIncludeNoiseCopy(), **{
		#An #include the file's build wouldn't find isn't added, and the status says so (IncludesPlan.txt H6).
		'WAIT_INDEX': '1', 'OPEN': 'Dark.h', 'DEBUG': 'edit:renamesearch:---s,edit:optimiseincludes,printdisklines:Sub/Dark.h'}),
		[r'not given #include of Lamp\.h: its project\'s include directories don\'t find it',
		 r'^  not added: #include "Lamp\.h", its project\'s include directories don\'t find it$', r'^Disk lines Sub/Dark\.h:$'],
		[r'^  added: ', r'^\d+\|#include']),
	('includes-units-limit', dict(MakeIncludeNoiseCopy(), **{
		#A header's change checked in fewer units than #include it: the status says how many of how many (IncludesPlan.txt
		#H8).  One of Bulb.h's three units is the one it was indexed through; the limit, 1, leaves one of the other two out.
		'WAIT_INDEX': '1', 'OPEN': 'Bulb.h',
		'SETTINGS': MakeSettingsFile('<?xml version="1.0" encoding="UTF-8"?>\n<Settings>\n  <OptimiseIncludes UnitsChecked="1"/>\n</Settings>\n'),
		'DEBUG': 'edit:renamesearch:---s,edit:optimiseincludes'}),
		[r'^Status: Optimised .*; checked in 1 of 2 files that #include it \(Settings, Refactoring\)\.$'],
		[]),
	('includes-units-all', dict(MakeIncludeNoiseCopy(), **{
		#No limit: nothing to say.
		'WAIT_INDEX': '1', 'OPEN': 'Bulb.h',
		'SETTINGS': MakeSettingsFile('<?xml version="1.0" encoding="UTF-8"?>\n<Settings>\n  <OptimiseIncludes UnitsChecked="0"/>\n</Settings>\n'),
		'DEBUG': 'edit:renamesearch:---s,edit:optimiseincludes'}),
		[r'^Status: Optimised '],
		[r'checked in \d+ of']),
	('macro-found', dict(MakeMacrosCopy(), **{
		#Convert Macro: the macro at the caret, its #define and every place its name is written, and what it would
		#become or why it can't: one an #if or an #ifdef names, one whose body has no brackets round it, one that
		#changes its argument, one that makes a string of it, one whose parameter's type is declared after it.  One
		#whose argument is a call the body has twice is shown as a conflict; one used with ints and with floats would
		#be a function template.
		'WAIT_INDEX': '1', 'OPEN': 'Macros.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:9:10,edit:macro,edit:caret:10:10,edit:macro,edit:caret:18:10,edit:macro,edit:caret:19:10,edit:macro,edit:caret:20:10,edit:macro,edit:caret:21:10,edit:macro,edit:caret:17:10,edit:macro,edit:caret:16:10,edit:macro'}),
		[r'^Macro: LIMIT \[4\], Macros\.h line 9$', r'^  Flags\.cpp line 7: on an #if$', r'^  Flags\.cpp line 8: used$', r"^Convert Macro: LIMIT can't be: an #if names it \(Flags\.cpp line 7\)$", r'^Enum of: LIMIT$',
		 r"^Convert Macro: DEBUG_UNITS can't be: an #if names it \(Flags\.cpp line 4\)$",
		 r'^Macro: ADD\(a, b\) \[a \+ b\], Macros\.h line 18$', r'^  Use\.cpp line 33: used with \[iCount\], \[1\]$',
		 r"^Convert Macro: ADD can't be: what it makes isn't one value or one statement where it is used: its body needs brackets round it \(Use\.cpp line 33\)$",
		 r"^Convert Macro: BUMP can't be: it changes its argument: a function would change its own copy$",
		 r"^Convert Macro: NAME_OF can't be: its body has # or ##: only a macro can make a string or a name of its arguments$",
		 r"^Convert Macro: RESET can't be: the code doesn't compile with it a function: its body or its parameters' types name something that isn't declared where it is #defined, or a use gives it what a function can't take$",
		 r'^Macro: SQUARE\(x\) \[\(\(x\) \* \(x\)\)\], Macros\.h line 17$', r'^Converted: inline int SQUARE\(int x\) \{ return \(\(x\) \* \(x\)\); \}$',
		 r'^Conflict: Next\(psUnit\), in Use\.cpp at line 32, is worked out 2 times by the macro and would be once by a function\.$',
		 r'^  Use\.cpp line 29: used with \[iCount\], \[MAX_UNITS\]$', r'^  Use\.cpp line 30: used with \[fRate\], \[2\.0f\]$', r'^Converted: template<class T>$',
		 r'^inline T BIGGER\(T a, T b\) \{ return \(\(a\) > \(b\) \? \(a\) : \(b\)\); \}$'],
		[r'^Status']),
	('macro-convert-hidden-error', dict(MakeMacrosHiddenCopy(), **{
		#Convert Macro of READ_DIAL: as a function its body's error is one where it was five, and One's use of its
		#value is a new error (a void function: Limit is declared after it).  Compared, not counted, it is refused;
		#the body's error is the same error in the macro and in the function (IncludesPlan.txt H11).
		'WAIT_INDEX': '1', 'OPEN': 'Macros.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:49:10,edit:macroconvert,printdisklines:Macros.h'}),
		[r"^Convert Macro: READ_DIAL can't be: the code doesn't compile with it a function", r'^49\|#define READ_DIAL\(d\) \(Limit\(\(d\)\.Get\(\)\)\)$'],
		[r'^Status: Converted the macro READ_DIAL']),
	('macro-convert', dict(MakeMacrosCopy(), **{
		#Convert Macro done: #defines of values become constants of the types the compiler gives them (a string a
		#char array), a run of #defines of whole numbers one enum, and macros with parameters inline functions with
		#the types their uses give them (a function template where those differ; void for one that is statements;
		#one of several lines on one).
		'WAIT_INDEX': '1', 'OPEN': 'Macros.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:38:10,edit:macroconvert,edit:caret:23:10,edit:macroconvert,edit:caret:22:10,edit:macroconvert,edit:caret:17:10,edit:macroconvert,edit:caret:16:10,edit:macroconvert,edit:caret:13:10,edit:macroenum:EKind,edit:caret:8:10,edit:macroconvert,edit:caret:7:10,edit:macroconvert,edit:caret:6:10,edit:macroconvert,edit:caret:5:10,edit:macroconvert,printdisklines:Macros.h'}),
		[r'^Status: Converted the macro CLEAR to a function\.$', r'^Status: Converted the macro LONGER to a function\.$', r'^Status: Converted the macro TWICE to a function\.$',
		 r'^Conflict: Next\(psUnit\), in Use\.cpp at line 32, is worked out 2 times by the macro and would be once by a function\.$', r'^Status: Converted the macro SQUARE to a function\.$',
		 r'^Status: Converted the macro BIGGER to a function template\.$', r'^Status: Converted 3 #defines to the enum EKind\.$', r'^Status: Converted the macro RATE to a constant\.$',
		 r'^Status: Converted the macro TITLE to a constant\.$', r'^Status: Converted the macro SCALE to a constant\.$', r'^Status: Converted the macro MAX_UNITS to a constant\.$',
		 r'^5\|const int MAX_UNITS = 8;  //The most there are\.$', r'^6\|const int SCALE = \(MAX_UNITS \* 2\);$', r'^7\|const char TITLE\[\] = "Units";$', r'^8\|const float RATE = 1\.5f;$',
		 r'^9\|#define LIMIT\t\t4$', r'^12\|enum EKind$', r'^13\|\{$', r'^14\|\tKIND_NONE,\t\t//Nothing\.$', r'^15\|\tKIND_SOLID,$', r'^16\|\tKIND_LIQUID,$', r'^17\|\};$',
		 r'^19\|template<class T>$', r'^20\|inline T BIGGER\(T a, T b\) \{ return \(\(a\) > \(b\) \? \(a\) : \(b\)\); \}$', r'^21\|inline int SQUARE\(int x\) \{ return \(\(x\) \* \(x\)\); \}$',
		 r'^22\|#define ADD\(a, b\)\t\ta \+ b$', r'^26\|inline int TWICE\(int x\) \{ return \(\(x\) \+ \(x\)\); \}$', r'^27\|inline int LONGER\(int a, int b\) \{ return \(\(a\) \+ \(b\)\); \}$',
		 r'^\d+\|inline void CLEAR\(SUnit\* p\) \{ \(p\)->miCount = 0; \(p\)->miKind = KIND_NONE; \}$'],
		[r"can't be"]),
	('macro-inline-separators', dict(MakeSeparatorMacrosCopy(), **{
		#Inline Macro where numbers have digit separators: a ' between digits is no character's start, so the body's
		#parameters after it are replaced and a comment after it isn't the body, and a use's argument may have one; a )
		#or , in a comment in a use's arguments is neither (CleanupPlan3 R3: the body ran to the line's end from the ',
		#taking (y) and the comment with it).
		'WAIT_INDEX': '1', 'OPEN': 'Use.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:53:28,edit:macroinline:all,edit:caret:53:8,edit:macroinline:this,edit:caret:54:8,edit:macroinline:this,'
		         'printdisklines:Use.cpp,printdisklines:Macros.h'}),
		[r'^Status: Inlined the macro SEP_BIG at 1 use and took its #define out\.$', r'^Status: Inlined the macro SEP_SCALE here\.$', r'^Status: Inlined the macro SEP_SCALE here\.$',
		 r"^53\|\tiX = \(\(iA\) \* 1'000 \+ \(iB\)\) \+ \(?1'000\)? \+ iB;$", r"^54\|\tiX = \(\(1'000\) \* 1'000 \+ \(iB /\* a \) comment, \*/\)\);$",
		 r"^39\|#define SEP_SCALE\(x, y\)\t\(\(x\) \* 1'000 \+ \(y\)\)$"],
		[r'a thousand \+', r'^5[34]\|.*\(y\)', r'^\d+\|.*SEP_BIG']),
	('macro-enum-run-uses', dict(MakeEnumRunMacrosCopy(), **{
		#Convert to Enum checks the files that use any #define of the run: Liquid.cpp uses only KIND_LIQUID, as an int
		#an enumerator can't be (auto, then given an int), so the run isn't converted (CleanupPlan3 R3: only the
		#caret's KIND_SOLID's files were checked, and the enum broke Liquid.cpp).
		'WAIT_INDEX': '1', 'OPEN': 'Macros.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:13:10,edit:macroenum:EKind,printdisklines:Macros.h'}),
		[r"^Status: Can't make an enum of KIND_SOLID and the #defines with it: ", r'^13\|#define KIND_SOLID\t1$'],
		[r'^\d+\|enum']),
	('macro-inline', dict(MakeMacrosCopy(), **{
		#Inline Macro: every use replaced by what the preprocessor makes of it and the #define taken out (a use in
		#another's argument with it), or only the use at the caret (a string made of its argument; a macro of several
		#lines; arguments put in the body).  A name that is no macro is none; one an #if names can't go from all its
		#uses, and at its #define there is no use to inline.
		'WAIT_INDEX': '1', 'OPEN': 'Use.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:39:24,edit:macro,edit:macroinline:all,edit:caret:39:16,edit:macroinline:this,edit:caret:35:13,edit:macroinline:this,edit:caret:40:16,edit:macroinline:all,edit:caret:30:10,edit:macroinline:this,edit:caret:19:6,edit:macro,edit:open:Macros.h,edit:caret:9:10,edit:macroinline:all,edit:macroinline:this,printdisklines:Use.cpp,printdisklines:Macros.h'}),
		[r'^Macro: TWICE\(x\) \[\(\(x\) \+ \(x\)\)\], Macros\.h line 22$', r'^  Use\.cpp line 39: used with \[TWICE\(iCount\)\], at the caret$', r'^  Use\.cpp line 39: used with \[iCount\]$',
		 r'^Status: Inlined the macro TWICE at 2 uses and took its #define out\.$', r'^Status: Inlined the macro SCALE here\.$', r'^Status: Inlined the macro NAME_OF here\.$',
		 r'^Status: Inlined the macro LONGER at 1 use and took its #define out\.$', r'^Status: Inlined the macro BIGGER here\.$', r'^Macro: none$',
		 r'^Inline Macro: An #if names it: only a macro can be there \(Flags\.cpp line 7\)\.$', r"^Inline Macro: The caret isn't on a use of it\.$",
		 r'^30\|\tfBig = \(\(fRate\) > \(2\.0f\) \? \(fRate\) : \(2\.0f\)\);$', r'^35\|\tszTitle = "iBig";$',
		 r'^39\|\taiUnits\[0\] = \(MAX_UNITS \* 2\) \+ \(\(\(\(iCount\) \+ \(iCount\)\)\) \+ \(\(\(iCount\) \+ \(iCount\)\)\)\);$', r'^40\|\taiUnits\[1\] = \(\(iBig\) \+ \(2\)\);$',
		 r'^21\|#define RESET\(p\)', r'^22\|$', r'^23\|$', r'^24\|struct SUnit$'],
		[r'#define TWICE', r'#define LONGER']),
	('macro-dialogs', dict(MakeMacrosCopy(), **{
		#Convert Macro's dialog, and Inline...'s for a macro (the key that inlines a variable or a function).
		'WAIT_INDEX': '1', 'OPEN': 'Macros.h', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'edit:caret:5:10,convertmacro,answered:1,edit:caret:22:10,inlinevariable,answered:2,edit:caret:19:10,convertmacro,printstatus,printdisklines:Macros.h'}),
		[r'^Dialog \[Convert Macro MAX_UNITS\] answered Cancel$', r'^Dialog \[Inline Macro TWICE\] answered Cancel$',
		 r"^Status: Can't convert the macro BUMP: it changes its argument: a function would change its own copy\.$", r'^5\|#define MAX_UNITS\t8\t//The most there are\.$'],
		[r'^Status: Converted', r'^Status: Inlined']),
	('macro-index', dict(MakeMacroSymbolsCopy(), **{
		#Convert Macro finds a macro's #define and uses in the index (NavigationGapsPlan.txt L7): a use ## pasting makes is
		#counted, keeps Inline Macro from taking the #define out, and still works once it is a constant; a #define in
		#inactive code isn't seen, so LIST_SIZE is #defined once (decision 5).
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:19:9,edit:macro,edit:macroinline:all,edit:macroconvert,edit:open:Limits.h,edit:caret:9:9,edit:macro,printdisklines:Main.cpp'}),
		[r'^Macro: SIZE_A \[2\], Main\.cpp line 19, made by ## pasting 1 time$', r'^Converted: const int SIZE_A = 2;$',
		 r'^Inline Macro: A use of it is made by ## pasting: its #define must stay\.$', r'^Status: Converted the macro SIZE_A to a constant\.$',
		 r'^Macro: LIST_SIZE \[MAX_ITEMS\], Limits\.h line 9$', r'^  List\.cpp line 4: used$', r'^19\|const int SIZE_A = 2;$', r'^20\|int\tgiJoined = JOIN\(SIZE, _A\);$'],
		[r'#defined 2 times', r"can't be"]),
	('template-interface', dict(MakeRenameTemplateCopy(), **{
		#Write Template's Interface: CHolder<M> calls mp->Init() and reads mp->miCount, which the classes it is used
		#with declare.  Written as a comment over the template; as a class it is refused for the data member.
		'WAIT_INDEX': '1', 'OPEN': 'Holder.h', 'CARET': '10:1',
		'DEBUG': 'edit:renamesearch:---s,edit:templateinterface:class:CHolderItem,edit:templateinterface:comment,printdisklines:Holder.h'}),
		[r'^Template Interface: CHolder, 2 members$', r'^  M: void\tInit\(void\)$', r'^  M: int\tmiCount$',
		 r'^Status: Write Template.s Interface: A class can ask for functions only: the template needs a data member\.$',
		 r'^Status: Wrote what CHolder needs of its parameters as a comment: 2 members\.$',
		 r'^4\|$', r'^5\|//M must have:$', r'^6\|//\tvoid\tInit\(void\);$', r'^7\|//\tint\t\tmiCount;$', r'^8\|template<class M>$', r'^19 lines$'],
		[]),
	('template-interface-derive', dict(MakeTemplateInterfaceCopy(), **{
		#As an abstract class, with the classes the template is used with made to derive from it: CDiesel gets
		#": public CRunnable", its three functions override, and Diesel.h an #include of Runner.h.
		'WAIT_INDEX': '1', 'OPEN': 'Runner.h', 'CARET': '12:8',
		'DEBUG': 'edit:renamesearch:---s,edit:templateinterface:derive:CRunnable,printdisklines:Diesel.h,printdisklines:Runner.h'}),
		[r'^Status: Wrote what CRunner needs of M as the class CRunnable: 3 members; CDiesel derives from it\.$',
		 r'^3\|#include "Runner\.h"$', r'^6\|class CDiesel : public CRunnable$', r'^11\|\tvoid\t\t\tStart\(int iSpeed\) override \{ miRuns = iSpeed; \}$',
		 r'^12\|\tvirtual void\tStop\(void\) override \{ miRuns = 0; \}$', r'^13\|\tint\t\t\t\tCount\(void\) const override \{ return miRuns; \}$', r'^17 lines$',
		 r'^5\|class CRunnable$', r'^8\|\tvirtual void\tStart\(int iSpeed\) =0;$'],
		[]),
	('template-interface-dialog', dict(MakeTemplateInterfaceCopy(), **{
		#The command's dialog shows the members and asks how to write them; as it opens, a comment.
		'WAIT_INDEX': '1', 'OPEN': 'Runner.h', 'CARET': '12:8', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'command:Refactor.TemplateInterface,answered:1,printstatus'}),
		[r'^Dialog \[What CRunner Needs of Its Parameters\] answered OK$', r'^Status line: Wrote what CRunner needs of its parameters as a comment: 3 members\.$'],
		[]),
	('template-interface-class', dict(MakeTemplateInterfaceCopy(), **{
		#As an abstract class: what CRunner<M> calls of M, in the class and in its function defined outside it (which
		#names the parameter T), each as CDiesel declares it (without its virtual and its body), before the comment
		#over the template.  A function template nothing uses has no declarations to go by: only a comment.
		'WAIT_INDEX': '1', 'OPEN': 'Runner.h', 'CARET': '12:8',
		'DEBUG': 'edit:renamesearch:---s,edit:templateinterface:class:CDiesel,edit:templateinterface:class:CRunnable,edit:caret:36:3,edit:templateinterface:class:CPokeable,'
				 'edit:templateinterface:comment,printdisklines:Runner.h'}),
		[r'^Template Interface: CRunner, 3 members$', r'^  M: void\tStart\(int iSpeed\)$', r'^  M: void\tStop\(void\)$', r'^  M: int\tCount\(void\) const$',
		 r'^Status: Write Template.s Interface: Something has that name already\.$',
		 r'^Status: Wrote what CRunner needs of M as the class CRunnable: 3 members\.$',
		 r'^Template Interface: Poke, 1 member$', r'^  M: Wake\(\?, \?\)$',
		 r'^Status: Write Template.s Interface: A class needs each member.s declaration: no class the template is used with says how one is declared\.$',
		 r'^Status: Wrote what Poke needs of its parameters as a comment: 1 member\.$',
		 r'^5\|class CRunnable$', r'^7\|public:$', r'^8\|\tvirtual void\tStart\(int iSpeed\) =0;$', r'^9\|\tvirtual void\tStop\(void\) =0;$', r'^10\|\tvirtual int\t\tCount\(void\) const =0;$',
		 r'^11\|\};$', r'^12\|$', r'^13\|$', r'^14\|//Runs what it is given\.$', r'^15\|template<class M>$',
		 r'^34\|//M must have:$', r'^35\|//\tWake\(\?, \?\);$', r'^36\|template<class M>$', r'^43 lines$'],
		[]),
	('enum-to-class-no-casts', dict(MakeEnumsCopy(), **{
		#With the dialog's tick off ("Write casts where its values are used as integers") an enum whose values are
		#used as integers is refused, with the places; one whose aren't is converted.  The dialog's tick is the
		#first thing in it: space takes it off.
		'WAIT_INDEX': '1', 'OPEN': 'Modes.h', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'space', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:13:7,edit:enumtoclass:nocasts,edit:caret:25:4,edit:enumtoclass:nocasts,edit:caret:13:7,command:Refactor.EnumToEnumClass,answered:1,printstatus'}),
		[r"^Status: Can't make ELevel an enum class: its values are used as integers, and casts aren't to be written: Use\.cpp line 16 and 4 other places\.$",
		 r'^Status: Made EState an enum class: 3 uses of its enumerators given its name, in 3 files\.$',
		 r'^Focus: CCheckBox$', r'^Dialog \[Convert ELevel to Enum Class\] answered OK$',
		 r"^Status line: Can't make ELevel an enum class: its values are used as integers, and casts aren't to be written: Use\.cpp line 16 and 4 other places\.$"],
		[r'^Dialog \[Problems Detected\]']),
	('enum-to-class-cancel-keeps-tick', dict(MakeEnumsCopy(), **{
		#The dialog's tick taken off and Cancel: the tick is as it was the next time, so casts are written (CleanupPlan3
		#R18: Cancel kept the tick's change, and ELevel was refused).
		'WAIT_INDEX': '1', 'OPEN': 'Modes.h', 'CARET': '13:7', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'space||', 'DIALOG_ANSWER': 'Cancel|OK|OK',
		'DEBUG': 'edit:renamesearch:---s,command:Refactor.EnumToEnumClass,answered:1,printstatus,command:Refactor.EnumToEnumClass,answered:3,printstatus'}),
		[r'^Dialog \[Convert ELevel to Enum Class\] answered Cancel$', r'^Status line: Made ELevel an enum class: 5 uses of its enumerators given its name, in 3 files; casts written at 5 places\.$'],
		[r"casts aren't to be written"]),
	('enum-to-class-casts-shown', dict(MakeEnumsCopy(), **{
		#The command shows where casts are written before it changes anything: Cancel there changes nothing, Continue
		#does it.
		'WAIT_INDEX': '1', 'OPEN': 'Modes.h', 'CARET': '13:7', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK|Cancel|OK|OK',
		'DEBUG': 'edit:renamesearch:---s,command:Refactor.EnumToEnumClass,answered:2,printstatus,command:Refactor.EnumToEnumClass,answered:4,printstatus'}),
		[r'^Dialog \[Problems Detected\] answered Cancel$', r'^Status line: Convert Enum to Enum Class: nothing was changed\.$',
		 r'^Dialog \[Problems Detected\] answered OK$',
		 r'^Status line: Made ELevel an enum class: 5 uses of its enumerators given its name, in 3 files; casts written at 5 places\.$'],
		[]),
	('enum-to-class', dict(MakeEnumsCopy(), **{
		#Convert Enum to Enum Class: EMode's enum becomes enum class and its enumerators get its name wherever they
		#are named without it (not in its own list, nor where it is written already); from an enumerator, CMotor's
		#EState, whose enumerators are named in the class and with the class's name.  EM_Fast = EM_Slow * 2 in EMode's
		#own list needs no cast: there an enumerator has the underlying type [dcl.enum] 5.  ELevel's value is added to, used
		#as an index and as a condition, and given to an int: each gets its cast.  EFlag's are or-ed and and-ed, and
		#|= is written out.  EStep's is stepped with ++: refused.
		'WAIT_INDEX': '1', 'OPEN': 'Modes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:5:7,edit:enumtoclass,edit:caret:25:4,edit:enumtoclass,edit:caret:13:7,edit:enumtoclass,edit:caret:39:7,edit:enumtoclass,edit:caret:20:8,edit:convertableenum,'
				 'edit:open:Use.cpp,edit:caret:41:7,edit:enumtoclass,printdisklines:Modes.h,printdisklines:Modes.cpp,printdisklines:Use.cpp'}),
		[r'^Convert Enum: EMode, 3 enumerators, 1 declaration, 4 uses in 3 files$', r'^Status: Made EMode an enum class: 4 uses of its enumerators given its name, in 3 files\.$',
		 r'^Convert Enum: EState, 2 enumerators, 1 declaration, 3 uses in 2 files$', r'^Status: Made EState an enum class: 3 uses of its enumerators given its name, in 3 files\.$',
		 r'^Convert Enum: ELevel, 2 enumerators, 1 declaration, 5 uses in 2 files, casts at 5 places$',
		 r'^Status: Made ELevel an enum class: 5 uses of its enumerators given its name, in 3 files; casts written at 5 places\.$',
		 r'^Convert Enum: EFlag, 2 enumerators, 1 declaration, 4 uses in 1 file, casts at 3 places$',
		 r'^Status: Made EFlag an enum class: 4 uses of its enumerators given its name, in 2 files; casts written at 3 places\.$',
		 r'^Convert Enum: no enum at the caret$',
		 r"^Convert Enum: EStep can't be: its value is stepped with \+\+ or --, which an enum class's can't be \(Use\.cpp line 57\)$",
		 r"^Status: Can't make EStep an enum class: its value is stepped with \+\+ or --, which an enum class's can't be \(Use\.cpp line 57\)\.$",
		 r'^5\|enum class EMode$', r'^9\|\tEM_Fast = EM_Slow \* 2,$', r'^13\|enum class ELevel$', r'^23\|\tenum class EState$', r'^34\|\tbool\tIsFast\(void\) \{ return meMode == EMode::EM_Fast; \}$',
		 r'^39\|enum class EFlag$', r'^46 lines$',
		 r'^10\|\tmeMode = EMode::EM_Off;$', r'^11\|\tmeState = EState::ES_Idle;$', r'^12\|\tmeLevel = ELevel::EL_Low;$', r'^24\|\tcase EMode::EM_Slow:$', r'^26\|\tcase EMode::EM_Fast:$',
		 r'^29\|\t\treturn \(meState == EState::ES_Running\) \? 3 : 0;$', r'^31 lines$',
		 r'^13\|\tpcMotor->meMode = EMode::EM_Fast;$', r'^14\|\tpcMotor->meState = CMotor::EState::ES_Running;$', r'^15\|\tpcMotor->meLevel = ELevel::EL_High;$',
		 r'^16\|\tiNext = \(int\)pcMotor->meLevel \+ 1;$', r'^17\|\taiCounts\[\(int\)pcMotor->meLevel\] = iNext;$', r'^18\|\tif \(\(int\)pcMotor->meLevel\)$', r'^20\|\t\tiNext = \(int\)ELevel::EL_High;$',
		 r'^22\|\treturn \(pcMotor->meLevel == ELevel::EL_High\) \? iNext : aiCounts\[\(int\)ELevel::EL_Low\];$',
		 r'^34\|\teFlags = EFlag::EF_Read;$', r'^35\|\teFlags = \(EFlag\)\(\(int\)eFlags \| \(int\)EFlag::EF_Write\);$', r'^36\|\teFlags = \(EFlag\)\(\(int\)eFlags \| \(int\)EFlag::EF_Read\);$',
		 r'^37\|\treturn \(\(int\)eFlags & \(int\)EFlag::EF_Write\) \? 1 : 0;$', r'^41\|enum EStep$', r'^57\|\teStep\+\+;$'],
		[]),
	('enum-class-compound-effects', dict(MakeEnumsEffectsCopy(), **{
		#Convert Enum to Enum Class where a |= of it has a left side that does something (aeFlags[i++]): written out it
		#would step i twice, so it is refused (CleanupPlan3 R9: it was written aeFlags[i++] = (EFlag)((int)aeFlags[i++] | ...)).
		'WAIT_INDEX': '1', 'OPEN': 'Modes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:39:7,edit:enumtoclass,printdisklines:Modes.h,printdisklines:Use.cpp'}),
		[r"what its left side does done twice \(Use\.cpp line 71\)", r'^39\|enum EFlag$', r'^71\|\taeFlags\[i\+\+\] \|= EF_Write;$'],
		[r'enum class EFlag', r'i\+\+\] = ']),
	('pointer-parameter', dict(MakePointersCopy(), **{
		#Convert Pointer to Reference on a parameter: its * a & in every declaration and definition of its function
		#and of the function that overrides it, p->x made p.x, (*p).x made p.x, *p made p, p given on made &p, and
		#every call's argument: &c made c, a pointer made *p.  A call of the function itself, and of the function it
		#overrides, with the parameter stays as it is.  And back, a reference made a pointer.
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:30:25,edit:pointertoreference,edit:caret:94:24,edit:pointertoreference,edit:caret:54:32,edit:referencetopointer,printdisklines:Vat.h,printdisklines:Vat.cpp'}),
		[r'^Status: Converted the parameter psLevel of CVat::Fill to a reference: 7 uses and 3 calls changed\.$',
		 r'^Status: Converted the parameter psLevel of CVat::Sum to a reference: 3 uses and 2 calls changed\.$',
		 r'^Status: Converted the parameter sLevel of CVat::Drain to a pointer: 3 uses and 2 calls changed\.$',
		 r'^19\|\tvirtual\tint\t\tFill\(SLevel& psLevel, int iAmount\);$', r'^20\|\t\t\tint\t\tDrain\(const SLevel\* sLevel\);$', r'^21\|\t\t\tint\t\tCheck\(SLevel\* psLevel\);$',
		 r'^23\|\t\t\tint\t\tSum\(SLevel& psLevel, int iTimes\);$', r'^30\|\tint\t\tFill\(SLevel& psLevel, int iAmount\) override;$',
		 r'^30\|int CVat::Fill\(SLevel& psLevel, int iAmount\)$', r'^32\|\tpsLevel\.miDepth \+= iAmount;$', r'^33\|\tpsLevel\.miMark = Depth\(&psLevel\);$', r'^34\|\tmsLevel = psLevel;$',
		 r'^43\|int CDeepVat::Fill\(SLevel& psLevel, int iAmount\)$', r'^46\|\treturn CVat::Fill\(psLevel, 0\);$',
		 r'^54\|int CVat::Drain\(const SLevel\* sLevel\)$', r'^58\|\tpsSame = sLevel;$', r'^59\|\tmiCount = sLevel->miDepth \+ Depth\(&msLevel\);$', r'^60\|\tmsLevel = \*sLevel;$',
		 r'^100\|\treturn psLevel\.miMark \+ Sum\(psLevel, iTimes - 1\);$',
		 r'^119\|\tiTotal = pcVat->Fill\(sLevel, 1\);$', r'^120\|\tiTotal \+= pcDeep->Fill\(\*psMine, 2\);$', r'^121\|\tiTotal \+= pcVat->Drain\(&sLevel\);$', r'^122\|\tiTotal \+= pcVat->Drain\(psMine\);$',
		 r'^127\|\treturn iTotal \+ pcVat->Sum\(\*psLate, 2\);$'],
		[r"^Status: Can't"]),
	('pointer-local', dict(MakePointersCopy(), **{
		#Refused: a pointer a call gives NULL, one that is stepped, a local variable with no value where it is
		#declared, and what is no pointer.  A local pointer made a reference (its initialiser's & goes) and a local
		#reference made a pointer; then a function's parameter, whose calls with those change to match.
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:69:26,edit:pointertoreference,edit:caret:83:26,edit:pointertoreference,edit:caret:118:11,edit:pointertoreference,edit:caret:112:11,edit:referencetopointer,edit:caret:111:11,edit:pointertoreference,edit:caret:114:8,edit:pointertoreference,edit:caret:20:20,edit:pointertoreference,printdisklines:Vat.h,printdisklines:Vat.cpp'}),
		[r"^Status: Can't convert the parameter psLevel of CVat::Check to a reference: it is given NULL \(Vat\.cpp line 123\)\.$",
		 r"^Status: Can't convert the parameter psLevel of CVat::Step to a reference: it is stepped: a reference always refers to one thing \(Vat\.cpp line 85\)\.$",
		 r'^Status: Converted the variable psLocal to a reference: 3 uses changed\.$', r'^Status: Converted the variable sOther to a pointer: 3 uses changed\.$',
		 r"^Status: Can't convert the variable psMine to a reference: it isn't given a value where it is declared: a reference must be\.$",
		 r"^Status: Can't convert the variable iTotal to a reference: it isn't a pointer\.$", r'^Status: Converted the parameter psLevel of Depth to a reference: 1 use and 4 calls changed\.$',
		 r'^34\|int\t\tDepth\(SLevel& psLevel\);$', r'^20\|int Depth\(SLevel& psLevel\)$', r'^22\|\treturn psLevel\.miDepth;$', r'^33\|\t\(\*psLevel\)\.miMark = Depth\(\*psLevel\);$',
		 r'^59\|\tmiCount = sLevel\.miDepth \+ Depth\(msLevel\);$', r'^69\|int CVat::Check\(SLevel\* psLevel\)$', r'^85\|\tpsLevel\+\+;$',
		 r'^112\|\tSLevel\*\tsOther = &pcVat->msLevel;$', r'^118\|\tSLevel&\tpsLocal = pcVat->msLevel;$',
		 r'^124\|\tiTotal \+= psLocal\.miDepth \+ psLocal\.miMark \+ Depth\(psLocal\);$', r'^125\|\tsOther->miDepth = iTotal;$', r'^126\|\tiTotal \+= Depth\(\*sOther\) \+ sOther->miMark;$'],
		[]),
	('pointer-field', dict(MakePointersCopy(), **{
		#A field that is a reference made a pointer: its declaration, what its constructor binds it to, and its uses,
		#alone, through this and through other objects.  A field that is a pointer isn't made a reference.
		'WAIT_INDEX': '1', 'OPEN': 'Probe.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:10:11,edit:pointertoreference,edit:caret:9:11,edit:contextactions,edit:referencetopointer,printdisklines:Probe.h,printdisklines:Probe.cpp'}),
		[r"^Status: Can't convert the field mpsSpare to a reference: a field that is a reference must be bound by every constructor, and can't be set in Init or assigned again\.$",
		 r'^Context actions: Rename\.\.\. \| Convert Reference to Pointer \| Encapsulate Field\.\.\. \| Safe Delete\.\.\.$',
		 r'^Status: Converted the field msLevel to a pointer: 9 uses changed\.$', r'^9\|\tSLevel\*\tmsLevel;$',
		 r'^8\|CProbe::CProbe\(SLevel& sLevel\) : msLevel\(&sLevel\), miCount\(0\)$', r'^20\|\treturn msLevel->miDepth \+ Mark\(msLevel\) \+ mpsSpare->miMark;$',
		 r'^30\|\tmsLevel->miDepth = iDepth;$', r'^31\|\tthis->msLevel->miMark = iDepth;$', r'^44\|\tsCopy = \*pcProbe->msLevel;$',
		 r'^45\|\tpcProbe->msLevel->miMark = cOther\.msLevel->miDepth \+ sCopy\.miMark;$', r'^46\|\treturn Mark\(pcProbe->msLevel\) \+ \(cOther\.msLevel\)->miMark;$'],
		[]),
	('pointer-reference-divided', dict(MakePointersMoreCopy(), **{
		#Reference to Pointer of iRef, which 100/iRef divides by: its use is bracketed, 100/(*iRef), not 100/*iRef, a
		#comment's start (CleanupPlan3 R15).
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:137:8,edit:referencetopointer,printdisklines:Vat.cpp'}),
		[r'^Status: Converted the variable iRef to a pointer', r'^\d+\|\treturn 100/\(\*iRef\);$'],
		[r'100/\*']),
	('pointer-macro-star', dict(MakePointersMacroCopy(), **{
		#Pointer to Reference of psLevel, read as DEREF(psLevel): the * is in the macro's body, not the file, so it
		#can't be taken away and the conversion is refused, saying so (the trial check refused it, with no reason).
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:142:20,edit:pointertoreference,printdisklines:Vat.cpp'}),
		[r"^Status: Can't convert the parameter psLevel of Peek to a reference: a macro names it \(Vat\.cpp line 144\)\.$", r'^142\|int Peek\(SLevel\* psLevel\)$'],
		[r'^Status: Converted', r'^142\|int Peek\(SLevel& ']),
	('pointer-trial-first-unit', dict(MakePointersTwoUnitsCopy('Probe.cpp', 'Vat.cpp'), **{
		#Pointer to Reference of Peek's parameter, where Peek reads it through a macro (so can't be converted) and the
		#other unit only calls Peek, which can: refused, whichever of the two units is checked last (each file's trial
		#errors replaced the list of the file before it, so a refactoring that broke any file but the last went ahead).
		'WAIT_INDEX': '1', 'OPEN': 'Probe.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:71:20,edit:pointertoreference,printdisklines:Vat.h'}),
		[r"^Status: Can't convert the parameter psLevel of Peek to a reference: ", r'^\d+\|int\t\tPeek\(SLevel\* psLevel\);$'],
		[r'^Status: Converted']),
	('pointer-trial-last-unit', dict(MakePointersTwoUnitsCopy('Vat.cpp', 'Probe.cpp'), **{
		#The same with the units the other way about.
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:142:20,edit:pointertoreference,printdisklines:Vat.h'}),
		[r"^Status: Can't convert the parameter psLevel of Peek to a reference: ", r'^\d+\|int\t\tPeek\(SLevel\* psLevel\);$'],
		[r'^Status: Converted']),
	('remove-field', dict(MakeRemoveVariableCopy(), **{
		#Remove field on fields nothing reads, whose writes do nothing else: miVolume, written in the initialiser list
		#(the last entry, which goes with the comma before it) and by +=; miTicks, by a statement and in a for
		#statement's increment, a comma's side; miFlag, an if's whole body, which is left an empty statement.  Each
		#declaration goes with the comment above it.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:35:4,edit:removevariable,edit:caret:19:3,edit:removevariable,edit:caret:10:3,edit:removevariable,printdisklines:Tank.h,printdisklines:Tank.cpp'}),
		[r'^Status: Removed field CTank::miFlag: 1 declaration and 1 write\.$', r'^Status: Removed field CTank::miVolume: 1 declaration and 2 writes\.$',
		 r'^Status: Removed field CTank::miTicks: 1 declaration and 2 writes\.$', r'^17\|\t//How full it is, measured\.$', r'^18\|\tfloat\tmfLevel;$', r'^19\|\tint\t\tmiLast;$',
		 r'^8\|\t: miSize\(iSize\), mfLevel\(Measure\(\)\)$', r'^9\|\{$', r'^10\|\}$', r'^17\|\{$', r'^18\|\tmfLevel = Measure\(\) \* 2\.0f;$',
		 r'^\d+\|\tfor \(i = 0; i < iTimes; i\+\+\)$', r'^\d+\|\tif \(bFlag\)$', r'^\d+\|\t\t;$'],
		[r'^\d+\|.*miVolume', r'^\d+\|.*miTicks', r'^\d+\|.*miFlag\b']),
	('remove-field-extract', dict(MakeRemoveVariableCopy(), **{
		#mfLevel's writes call Measure: the chooser is shown (Escape closes it, changing nothing), then Extract
		#possible side effects keeps each call where its write was, the initialiser list's first in the constructor's
		#body.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:20:3,edit:removevariable,edit:printpopup,edit:key:escape,edit:printpopup,edit:removevariable:extract,printdisklines:Tank.h,printdisklines:Tank.cpp'}),
		[r'^Status: the chooser is shown$', r'^Popup: Remove Unused Variable \| Extract possible side effects \| Delete possible side effects$', r'^Popup: none$',
		 r'^Status: Removed field CTank::mfLevel: 1 declaration and 2 writes, 2 side effects kept\.$', r'^16\|\tint\t\tmiSize;$', r'^17\|\tint\t\tmiVolume;$',
		 r'^8\|\t: miSize\(iSize\), miVolume\(0\)$', r'^10\|\tMeasure\(\);$', r'^11\|\tmiTicks = 0;$', r'^20\|\tmiVolume \+= iAmount;$', r'^21\|\tMeasure\(\);$'],
		[r'^\d+\|.*mfLevel', r'How full']),
	('remove-field-delete', dict(MakeRemoveVariableCopy(), **{
		#Delete possible side effects, chosen in the chooser: the calls go with mfLevel's writes.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:20:3,edit:removevariable,edit:key:down,edit:key:enter,printstatus,edit:saveall,printdisklines:Tank.h,printdisklines:Tank.cpp'}),
		[r'^Status line: Removed field CTank::mfLevel: 1 declaration and 2 writes, 2 side effects deleted\.$', r'^8\|\t: miSize\(iSize\), miVolume\(0\)$',
		 r'^18\|\{$', r'^19\|\tmiVolume \+= iAmount;$', r'^20\|\}$'],
		[r'^\d+\|.*mfLevel', r'How full', r'Measure\(\);']),
	('remove-variable-local', dict(MakeRemoveVariableCopy(), **{
		#Remove variable: iSpare, never used, goes; iCount's value calls Count, which Extract keeps where its
		#declaration was.  miLast's write is replaced by its value, which is used.  Refused: miSize, which is read.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:67:9,edit:removevariable,edit:caret:66:9,edit:removevariable:extract,edit:caret:36:8,edit:removevariable,edit:caret:48:17,edit:removevariable,printdisklines:Tank.cpp'}),
		[r'^Status: Removed variable iSpare: 1 declaration\.$', r'^Status: Removed variable iCount: 1 declaration and 2 writes, 1 side effect kept\.$',
		 r'^Status: Removed field CTank::miLast: 1 declaration and 1 write\.$', r"^Status: Can't remove CTank::miSize: it is read \(Tank\.cpp line 48\)\.$",
		 r'^36\|\tif \(Next\(\) != 0\)$', r'^65\|\{$', r'^66\|\tCount\(miSize\);$', r'^67\|$', r'^68\|\treturn miSize;$'],
		[r'^\d+\|.*\biSpare', r'^\d+\|.*iCount']),
	('remove-variable-context', dict(MakeRemoveVariableCopy(), **{
		#Show Context Actions offers Remove field on a field nothing reads, at a write of it, and Remove variable on a
		#local; not on miSize, which is read.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:19:3,edit:contextactions,edit:caret:67:9,edit:contextactions,edit:caret:48:17,edit:contextactions,'
				 'edit:caret:19:3,command:Refactor.ContextActions,edit:printpopup,edit:key:enter,printstatus'}),
		[r"^Context actions: Remove field 'miVolume' \| Rename\.\.\. \| Encapsulate Field\.\.\.$", r"^Context actions: Remove variable 'iSpare' \| Rename\.\.\.",
		 r'^Context actions: Rename\.\.\. \| Encapsulate Field\.\.\.$', r"^Popup: Remove field 'miVolume' \| Rename\.\.\. \| Encapsulate Field\.\.\.$",
		 r'^Status line: Removed field CTank::miVolume: 1 declaration and 2 writes\.$'],
		[]),
	('remove-field-layout', dict(MakeRemoveVariableCopy(), **{
		#SHeader's size is taken: Problems Detected says where before miFlags is removed.  Cancel changes nothing,
		#Continue removes it; as Fix All makes it, it isn't removed.  SRecord's size is taken of what a pointer to it
		#points at, which counts; SLink's only of a pointer to it, which doesn't.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.cpp', 'DIALOG_ANSWER': 'Cancel|OK',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:110:11,edit:removevariable:fix,edit:caret:100:13,edit:removevariable:fix,'
				 'edit:caret:90:14,edit:removevariable:fix,edit:removevariable,answered:1,printstatus,edit:removevariable,answered:2,printdisklines:Tank.h,printdisklines:Tank.cpp'}),
		[r'^Status: Removed field SLink::miMark: 1 declaration and 1 write\.$',
		 r"^Status: Can't remove SRecord::miCode: Tank\.cpp line 101 takes the size of SRecord \(sizeof\(\*psRecord\)\): without SRecord::miCode its layout changes, which a file or a device may depend on\.$",
		 r"^Status: Can't remove SHeader::miFlags: Tank\.cpp line 91 takes the size of SHeader \(sizeof\(SHeader\)\): without SHeader::miFlags its layout changes, which a file or a device may depend on\.$",
		 r'^Dialog \[Problems Detected\] answered Cancel$', r'^Dialog \[Problems Detected\] answered OK$', r'^Status: Removed field SHeader::miFlags: 1 declaration and 1 write\.$',
		 r'^8\|\tint\t\tmiMagic;$', r'^9\|\};$', r'^\d+\|\tpsHeader->miMagic = 0x65;$', r'^\d+\|\tpsRecord->miCode = 1;$', r'^\d+\|\treturn sizeof\(psLink\);$'],
		[r'^\d+\|.*miFlags', r'psLink->miMark']),
	('remove-variable-finding', dict(MakeRemoveVariableCopy(), **{
		#Analyse's findings for fields and locals nothing reads have Remove field and Remove variable for their fix.
		#Applied from a finding without asking (as Fix All applies it): miVolume is removed, and mfLevel, its calls to
		#Measure kept.  Fix All of UnusedLocal removes both locals, iCount's call kept; Fix All of UnusedField removes
		#what it can (SLink's field never used goes by Safe Delete) and leaves the fields of structs whose size is
		#taken, saying why: SRecord::miKind, never used, by Safe Delete too.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.cpp',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,edit:printfixes,'
				 'edit:fixfinding:CTank::miVolume is,printstatus,fixed,edit:fixfinding:CTank::mfLevel is,printstatus,fixed,'
				 'edit:fixall:UnusedLocal,fixed,printstatus,edit:fixall:UnusedField,fixed,printstatus,edit:printnotfixed,printdisklines:Tank.h,printdisklines:Tank.cpp'}),
		[r'^Fixes: 17$', r'^  Remove variable iCount$', r'^  Remove variable iSpare$', r'^  Remove field SHeader::miMagic$', r'^  Remove field CTank::mfLevel$',
		 r'^  Safe Delete SRecord::miKind$', r'^  Remove field SRecord::miCode$',
		 r'^Fix: Remove field CTank::miVolume$', r'^Status line: Removed field CTank::miVolume: 1 declaration and 2 writes\.$',
		 r'^Fix: Remove field CTank::mfLevel$', r'^Status line: Removed field CTank::mfLevel: 1 declaration and 2 writes, 2 side effects kept\.$',
		 r'^Status line: Fixed 2 findings of UnusedLocal\.$', r"^Status line: Fixed 4 findings of UnusedField; 4 weren't \(they keep their fix\)\.$", r'^Not fixed: 4$',
		 r"^  Remove field SRecord::miCode: Can't remove SRecord::miCode: Tank\.cpp line 98 takes the size of SRecord \(sizeof\(\*psRecord\)\): ",
		 r"^  Remove field SHeader::miFlags: Can't remove SHeader::miFlags: Tank\.cpp line 87 takes the size of SHeader \(sizeof\(SHeader\)\): ",
		 r"^  Remove field SHeader::miMagic: Can't remove SHeader::miMagic: Tank\.cpp line 87 ",
		 r'^8\|\tint\t\tmiMagic;$', r'^9\|\tint\t\tmiFlags;$', r'^\d+\|\tint\t\tmiCode;$', r'^8\|\t: miSize\(iSize\)$', r'^10\|\tMeasure\(\);$', r'^19\|\tMeasure\(\);$',
		 r'^\d+\|\tCount\(miSize\);$'],
		[r'^\d+\|.*(miVolume|mfLevel|miTicks|miFlag\b|iSpare|iCount|mpsNext|miMark)']),
	('remove-variable-refused', dict(MakeRemoveVariableCopy('RemoveVariableKept'), **{
		#Not removed though nothing reads them, as their writes do something: a reference, a volatile field, a union's
		#field, and locals and fields of a class with a destructor, a template's and a base's among them.  A pointer to a class with
		#a destructor is, and a reference nothing writes.  Analyse finds none of those refused.
		'WAIT_INDEX': '1', 'OPEN': 'Port.cpp',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,edit:printfixes,edit:caret:68:12,edit:removevariable,edit:caret:62:3,edit:removevariable,edit:caret:65:9,edit:removevariable,'
				 'edit:caret:66:12,edit:removevariable,edit:caret:67:12,edit:removevariable,edit:open:Port.h,edit:caret:35:20,edit:removevariable,edit:open:Port.cpp,edit:caret:83:8,edit:removevariable,edit:caret:81:8,edit:removevariable,printdisklines:Port.cpp'}),
		[r'^  Remove field SPort::pcGuard$', r'^Status: Removed field SPort::pcGuard: 1 declaration and 1 write\.$',
		 r"^Status: Can't remove iAlias: it is a reference: a write to it is a write to what it is bound to \(Port\.cpp line 57\)\.$",
		 r"^Status: Can't remove UBits::fValue: it is a union's: another field of it may read what is written to it \(Port\.h line 25\)\.$",
		 r"^Status: Can't remove SPort::iControl: it is volatile: a write to it may do something in a device \(Port\.h line 32\)\.$",
		 r"^Status: Can't remove SPort::cGuard: its class has a destructor: what it does as it is made and destroyed would go with it \(Port\.h line 34\)\.$",
		 r"^Status: Can't remove SPort::cKeeper: its class has a destructor: ", r"^Status: Can't remove sHold: its class has a destructor: ", r'^Status: Removed variable iFirst: 1 declaration\.$',
		 r'^62\|\tiAlias = 4;$', r'^65\|\tuBits\.fValue = fValue;$', r'^66\|\tpsPort->iControl = 1;$', r'^67\|\tpsPort->cGuard = cGuard;$'],
		[r'^  (Remove|Safe).*(iAlias|fValue|iControl|::cGuard|cKeeper)', r'^\d+\|.*pcGuard']),
	('remove-field-values', dict(MakeRemoveVariableCopy('RemoveVariableKept'), **{
		#SRow's objects are given their values in order, which would each go to another field without iFirst: Problems
		#Detected says where, Cancel and Fix All leaving it.  SZero's are given zeros, which don't, and only the size of
		#a pointer to SPlain is taken.
		'WAIT_INDEX': '1', 'OPEN': 'Port.cpp', 'DIALOG_ANSWER': 'Cancel|OK',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:81:12,edit:removevariable:fix,edit:caret:70:10,edit:removevariable:fix,edit:caret:69:14,edit:removevariable:fix,'
				 'edit:removevariable,answered:1,printdisklines:Port.h,edit:removevariable,answered:2,printdisklines:Port.cpp'}),
		[r'^Status: Removed field SPlain::iGone: 1 declaration and 1 write\.$', r'^Status: Removed field SZero::iFirst: 1 declaration and 1 write\.$',
		 r"^Status: Can't remove SRow::iFirst: Port\.cpp line 8 gives the fields of SRow their values in order: without SRow::iFirst the values after its own go to other fields\.$",
		 r'^Dialog \[Problems Detected\] answered Cancel$', r'^\d+\|\tint\t\tiFirst;$', r'^Dialog \[Problems Detected\] answered OK$', r'^Status: Removed field SRow::iFirst: 1 declaration and 1 write\.$', r'^\d+\|\tpsPort->pcGuard = 0;$', r'^\d+\|\treturn uBits'],
		[]),
	('remove-field-block', dict(MakeRemoveVariableCopy('RemoveVariableKept'), **{
		#Extract of a write that is an if's or a loop's whole body and makes several calls puts them in a block, as only
		#the first would be the body; one call is left as it is.
		'WAIT_INDEX': '1', 'OPEN': 'Port.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:46:14,edit:removevariable:extract,edit:caret:45:4,edit:removevariable:extract,edit:caret:41:4,edit:removevariable:extract,printdisklines:Port.cpp'}),
		[r'^Status: Removed field CPort::miLine: 1 declaration and 1 write, 2 side effects kept\.$', r'^Status: Removed field CPort::miLoop: 1 declaration and 1 write, 2 side effects kept\.$',
		 r'^Status: Removed field CPort::miFlag: 1 declaration and 2 writes, 3 side effects kept\.$',
		 r'^40\|\tif \(bFlag\)$', r'^41\|\t\{$', r'^42\|\t\tFirst\(\);$', r'^43\|\t\tSecond\(\);$', r'^44\|\t\}$', r'^45\|\telse$', r'^46\|\t\tFirst\(\);$',
		 r'^47\|\tfor \(i = 0; i < 3; i\+\+\)$', r'^48\|\t\{$', r'^49\|\t\tFirst\(\);$', r'^50\|\t\tSecond\(\);$', r'^51\|\t\}$', r'^52\|\tif \(bFlag\) \{ First\(\); Second\(\); \}$', r'^53\|\}$'],
		[]),
	('remove-field-commas', dict(MakeRemoveVariableCopy('RemoveVariable'), **{
		#A write inside an expression is taken out of it (Input/RemoveVariableCommas): a comma's left, middle or
		#parenthesised side, whose value nothing uses, and a for statement's whole increment.  The calls it makes stay in
		#its place with commas between.  A comma's last side whose value is used is replaced by the value.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:replacefile:' + os.path.join(HERE, 'Input', 'RemoveVariableCommas', 'Tank.cpp') + ',command:File.SaveAll,editsdone,'
				 'edit:caret:8:28,edit:removevariable:extract,edit:caret:11:34,edit:removevariable:extract,edit:caret:17:12,edit:removevariable:extract,edit:caret:18:13,edit:removevariable:extract,edit:caret:19:17,edit:removevariable:extract,'
				 'printdisklines:Tank.cpp'}),
		[r'^Status: Removed field CTank::miLast: 1 declaration and 1 write\.$', r'^8\|\tfor \(i = 0; i < iTimes; i\+\+\)$', r'^11\|\tfor \(i = 0; i < iTimes; i\+\+, Next\(\), Size\(\)\)$',
		 r'^14\|\tfor \(i = 0; i < iTimes; Next\(\)\)$', r'^17\|\tNext\(\), Size\(\);$', r'^18\|\t\(Next\(\)\), Size\(\);$', r'^19\|\ti = \(Next\(\), 2\);$'],
		[r'replacefile:']),
	('remove-field-value-used', dict(MakeRemoveVariableCopy('RemoveVariable'), **{
		#A write whose value is used leaves the value in its place (Input/RemoveVariableValues): in an if, an argument
		#and a return, its parentheses gone but where the value needs them or a word is before them.  Refused: ++ and +=,
		#whose value is what the variable had, and one that converts what is assigned.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:replacefile:' + os.path.join(HERE, 'Input', 'RemoveVariableValues', 'Tank.cpp') + ',command:File.SaveAll,editsdone,'
				 'edit:caret:10:8,edit:contextactions,edit:removevariable,edit:caret:24:8,edit:removevariable,edit:caret:26:11,edit:removevariable,edit:caret:28:8,edit:removevariable,edit:caret:44:12,edit:removevariable,'
				 'printdisklines:Tank.cpp'}),
		[r"^Context actions: Remove field 'miLast' \| ", r'^Status: Removed field CTank::miLast: 1 declaration and 3 writes\.$', r"^Status: Can't remove CTank::miTicks: it is read \(Tank\.cpp line 24\)\.$",
		 r"^Status: Can't remove CTank::miFlag: it is read \(Tank\.cpp line 26\)\.$", r'^Status: Removed field CTank::miVolume: 1 declaration and 2 writes\.$',
		 r"^Status: Can't remove CTank::mfLevel: it is written in an expression whose value is used, and its type may change the value \(Tank\.cpp line 44\)\.$",
		 r'^10\|\tif \(Next\(\)\)$', r'^12\|\t\treturn \(miSize \+ 1\) \* 2;$', r'^14\|\treturn\(3\);$', r'^28\|\tif \(Next\(\) != 0\)$', r'^30\|\t\treturn Count\(4\);$', r'^44\|\tfHalf = mfLevel = miSize;$'],
		[r'replacefile:']),
	('remove-variable-moved', dict(MakeRemoveVariableCopy('RemoveVariableKept'), **{
		#A local's fix is applied after an earlier one in its function moved it: iDeadA's takes a line out above iDeadB.
		'WAIT_INDEX': '1', 'OPEN': 'Port.cpp',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,edit:fixfinding:Local iDeadA,printstatus,fixed,edit:fixfinding:Local iDeadB,printstatus,fixed,printdisklines:Port.cpp'}),
		[r'^Status line: Removed variable iDeadA: 1 declaration and 1 write\.$', r'^Status line: Removed variable iDeadB: 1 declaration and 1 write, 1 side effect kept\.$', r'^61\|\tFirst\(\);$'],
		[r'no longer in the code', r'^\d+\|.*iDead']),
	('remove-variable-chosen', dict(MakeRemoveVariableCopy('RemoveVariableKept'), **{
		#Apply Fix of a finding whose writes make calls shows the chooser: Escape leaves the finding its fix, and Extract,
		#chosen, takes it away.
		'WAIT_INDEX': '1', 'OPEN': 'Port.cpp', 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,resultstool:inspections:Expand All,printresults:inspections,resultsselect:inspections:32,resultsmenu:inspections,resultsmenuclick:inspections:Apply Fix,edit:printpopup,edit:key:escape,edit:printfixes,'
				 'resultsselect:inspections:32,resultsmenu:inspections,resultsmenuclick:inspections:Apply Fix,edit:printpopup,edit:key:enter,printstatus,edit:printfixes'}),
		[r'^Popup: Remove Unused Variable \| Extract', r'^Fixes: 17$', r'^  Remove variable iDeadB$', r'^Popup: Remove Unused Variable \| Extract',
		 r'^Status line: Removed variable iDeadB: 1 declaration and 1 write, 1 side effect kept\.$', r'^Fixes: 16$'],
		[]),
	('safe-delete-layout', dict(MakeRemoveVariableCopy('RemoveVariableKept'), **{
		#Safe Delete of a field never used whose class's size is taken: Problems Detected says where, and Cancel leaves
		#it.  Deleting a whole class asks nothing of its fields.
		'WAIT_INDEX': '1', 'OPEN': 'Port.h', 'DIALOG_ANSWER': 'OK|Cancel|OK|OK|OK',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:69:7,command:Refactor.SafeDelete,answered:2,printstatus,edit:saveall,printdisklines:Port.h,edit:caret:69:7,command:Refactor.SafeDelete,answered:4,printstatus,'
				 'edit:saveall,fixed,edit:caret:73:9,command:Refactor.SafeDelete,answered:5,printstatus,edit:saveall,printdisklines:Port.h'}),
		[r'^Dialog \[Safe Delete\] answered OK$', r'^Dialog \[Problems Detected\] answered Cancel$', r'^69\|\tint\t\tiNever;$',
		 r'^Dialog \[Safe Delete\] answered OK$', r'^Dialog \[Problems Detected\] answered OK$', r'^Status line: Deleted SSized::iNever: 1 declaration in 1 file\.$',
		 r'^Dialog \[Safe Delete\] answered OK$', r'^Status line: Deleted SUnused: '],
		[]),
	('convert-member-recursive', dict(MakePointersMoreCopy(), **{
		#Function to Member of Chain, which calls itself: its edits overlap, and that is why it is refused (CleanupPlan3
		#R15: the trial compile of what was left said it doesn't compile).
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:147:6,edit:functiontomember'}),
		[r'its edits would overlap'],
		[r"doesn't compile"]),
	('qualifier-const-member-name', dict(MakeQualifiersNameCopy(), **{
		#Make Member Function const of Show, which calls Text: Text is a member, not CTabText's constructor though its
		#class's name ends with it, and isn't const (CleanupPlan3 R15: it was taken for the constructor and not seen).
		'WAIT_INDEX': '1', 'OPEN': 'Meter.h', 'CARET': '46:7',
		'DEBUG': 'edit:renamesearch:---s,edit:makeconst'}),
		[r"^Conflict: It calls Text, which isn't const"],
		[r'^Status: Made CTabText::Show const']),
	('qualifier-const', dict(MakeQualifiersCopy(), **{
		#Make Member Function const: const after its parameters in its declaration and definition, and in the function
		#that overrides it.  What a body does that a const function can't is a conflict and nothing is changed: a
		#field assigned (an array's element, a struct's member), a call of a member that isn't const (one made const
		#since is no conflict).  What a pointer field points to may be changed.  With a, it is made const whatever
		#the conflicts.  A function that is no member, and one that is const, are refused.
		'WAIT_INDEX': '1', 'OPEN': 'Meter.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:64:14,edit:makeconst,edit:caret:21:14,edit:makeconst,edit:caret:21:14,edit:makeconst,edit:caret:74:14,edit:makeconst,edit:caret:41:14,edit:makeconst,edit:caret:53:14,edit:makeconst,edit:caret:64:14,edit:makeconst,edit:caret:105:18,edit:makeconst:a,edit:caret:116:6,edit:makeconst,edit:open:Meter.h,edit:caret:21:10,edit:makeconst,printdisklines:Meter.h,printdisklines:Meter.cpp'}),
		[r"^Conflict: It calls Level, which isn't const, in Meter\.cpp at line 66\.$", r"^Conflict: It calls Raise, which isn't const, in Meter\.cpp at line 66\.$",
		 r'^Status: Made CMeter::Level const, and 1 function with it\.$', r"^Status: Can't make CMeter::Level const: it is const already\.$", r'^Status: Made CMeter::Next const\.$',
		 r'^Conflict: It assigns miLevel, in Meter\.cpp at line 43\.$', r'^Conflict: It assigns maiMarks, in Meter\.cpp at line 44\.$', r'^Conflict: It assigns msMark, in Meter\.cpp at line 55\.$',
		 r"^Conflict: It calls Raise, which isn't const, in Meter\.cpp at line 66\.$", r'^Conflict: It assigns miLevel, in Meter\.cpp at line 107\.$', r'^Status: Made CMeter::Find const\.$',
		 r"^Status: Can't make Use const: it isn't a member function\.$", r'^Status: Made CMeter::Top const\.$',
		 r'^20\|\tvirtual\tint\t\tLevel\(void\) const;$', r'^21\|\t\t\tint\t\tTop\(void\) const \{ return maiMarks\[3\]; \}$', r'^23\|\t\t\tint\t\tRaise\(int iBy\);$', r'^26\|\t\t\tint\t\tNext\(void\) const;$',
		 r'^29\|\t\t\tCMeter\*\tFind\(void\) const;$', r'^36\|\tint\t\tLevel\(void\) const override;$',
		 r'^21\|int CMeter::Level\(void\) const$', r'^31\|int CFineMeter::Level\(void\) const$', r'^41\|int CMeter::Raise\(int iBy\)$', r'^64\|int CMeter::Both\(void\)$', r'^74\|int CMeter::Next\(void\) const$',
		 r'^105\|CMeter\* CMeter::Find\(void\) const$'],
		[r'^Status: Made CMeter::(Raise|Mark|Both)']),
	('qualifier-const-hidden-error', dict(MakeQualifiersHiddenCopy(), **{
		#Make Member Function const where it takes away an error (Peek's call of Ref on a const CGauge) and brings
		#another (this taken for a CGauge*): the errors are compared, not counted, so it is refused (IncludesPlan.txt
		#H11; counted, one for one, it was made const).
		'WAIT_INDEX': '1', 'OPEN': 'Meter.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:138:15,edit:makeconst,printdisklines:Meter.cpp'}),
		[r"^Status: Can't make CGauge::Ref const: the code doesn't compile with it so\.$", r'^138\|int& CGauge::Ref\(void\)$'],
		[r'^Status: Made CGauge::Ref const']),
	('qualifier-const-in-a-word', dict(MakeQualifiersCopy(), **{
		#A function whose noexcept names gbNonconst isn't const: const is a word of what follows its parameters, not
		#a part of one (CommonLibraries ExistingFacilitiesPlan question 11: it was looked for with strstr).
		'WAIT_INDEX': '1', 'OPEN': 'Meter.h',
		'DEBUG': 'edit:renamesearch:---s,edit:replace:14|int		miLevel;|static constexpr bool gbNonconst = true; int miLevel;,'
		         'edit:replace:21|Top(void)|Top(void) noexcept(gbNonconst),edit:caret:21:10,edit:makeconst,printdisklines:Meter.h'}),
		[r'^Status: Made CMeter::Top const\.$', r'^21\|\t\t\tint\t\tTop\(void\) const noexcept\(gbNonconst\) \{ return maiMarks\[3\]; \}$'],
		[r'it is const already']),
	('qualifier-static', dict(MakeQualifiersCopy(), **{
		#Make Member Function static: refused for a function whose body names a field, a virtual one and one static
		#already.  static goes before it in its class (in the column virtual has), a const after its parameters is
		#taken away, and the calls on an object name the class, but not the call on what a function gives.
		'WAIT_INDEX': '1', 'OPEN': 'Meter.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:95:14,edit:makestatic,edit:caret:21:14,edit:makestatic,edit:caret:105:18,edit:makestatic,edit:caret:85:14,edit:makestatic,edit:caret:85:14,edit:makestatic,edit:open:Meter.h,edit:caret:22:10,edit:makestatic,printdisklines:Meter.h,printdisklines:Meter.cpp'}),
		[r"^Status: Can't make CMeter::Twice static: its body uses its object: it names miLevel \(Meter\.cpp line 97\)\.$",
		 r"^Status: Can't make CMeter::Level static: it is virtual: a virtual function is called on an object\.$",
		 r"^Status: Can't make CMeter::Find static: its body uses its object: it names miLevel \(Meter\.cpp line 107\)\.$",
		 r'^Status: Made CMeter::Scale static: 2 calls name CMeter\.$', r"^Status: Can't make CMeter::Scale static: it is static already\.$", r'^Status: Made CMeter::Zero static: 1 call names CMeter\.$',
		 r'^22\|\tstatic\tint\t\tZero\(void\) \{ return 0; \}$', r'^27\|\tstatic\tint\t\tScale\(int iValue\);$', r'^85\|int CMeter::Scale\(int iValue\)$', r'^97\|\treturn Scale\(iValue\) \+ miLevel;$',
		 r'^122\|\tiTotal = CMeter::Scale\(2\);$', r'^123\|\tiTotal \+= CMeter::Scale\(3\);$', r'^124\|\tiTotal \+= pcMeter->Find\(\)->Scale\(4\);$', r'^125\|\tiTotal \+= CMeter::Zero\(\) \+ cMeter\.Top\(\);$'],
		[]),
	('member-from-function', dict(MakePointersCopy(), **{
		#Convert Function to Member Function: a function whose first parameter points to a struct becomes the
		#struct's.  It is declared there, its own declaration goes, its definition is SLevel::Depth without the
		#parameter, p->x in its body is x, and its calls name their object first: Depth(psLevel) is
		#psLevel->Depth(), Depth(&msLevel) msLevel.Depth().  And one whose first parameter points to a class: what
		#it named through the parameter it names alone.  Its other parameter's class is declared under the class
		#it goes to, so it is declared above it too ("class CDeepVat;"): the declaration wouldn't compile without.
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:20:6,edit:functiontomember,edit:caret:108:6,edit:functiontomember,printdisklines:Vat.h,printdisklines:Vat.cpp'}),
		[r'^Status: Converted Depth to the member function SLevel::Depth: 4 calls changed\.$', r'^Status: Converted Use to the member function CVat::Use: 0 calls changed\.$',
		 r'^8\|\tint\t\tmiMark;$', r'^9\|\tint\t\tDepth\(void\);$', r'^10\|\};$', r'^13\|class CDeepVat;$', r'^16\|class CVat$', r'^28\|\t\t\tint\t\tUse\(CDeepVat\* pcDeep\);$',
		 r'^20\|int SLevel::Depth\(void\)$', r'^22\|\treturn miDepth;$', r'^33\|\t\(\*psLevel\)\.miMark = psLevel->Depth\(\);$', r'^59\|\tmiCount = sLevel\.miDepth \+ msLevel\.Depth\(\);$',
		 r'^108\|int CVat::Use\(CDeepVat\* pcDeep\)$', r'^112\|\tSLevel&\tsOther = msLevel;$', r'^118\|\tSLevel\*\tpsLocal = &msLevel;$', r'^119\|\tiTotal = Fill\(&sLevel, 1\);$',
		 r'^120\|\tiTotal \+= pcDeep->Fill\(psMine, 2\);$', r'^124\|\tiTotal \+= psLocal->miDepth \+ \(\*psLocal\)\.miMark \+ psLocal->Depth\(\);$', r'^126\|\tiTotal \+= sOther\.Depth\(\) \+ sOther\.miMark;$',
		 r'^127\|\treturn iTotal \+ Sum\(psLate, 2\);$'],
		[r'^\d+\|int\t\tDepth\(SLevel\* psLevel\);$']),
	('member-to-function', dict(MakePointersCopy(), **{
		#Convert Member Function to Function: its class's declaration of it goes and it is declared after its class,
		#with a first parameter that points to the class; what its body names of its object is named through the
		#parameter, a call of itself gives the parameter on, and a call on an object gives the object.  Refused: a
		#virtual function, and what is no member function.
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:94:12,edit:membertofunction,edit:caret:8:13,edit:membertofunction,edit:caret:30:12,edit:membertofunction,edit:caret:20:6,edit:membertofunction,printdisklines:Vat.h,printdisklines:Vat.cpp'}),
		[r'^Status: Converted CVat::Sum to the function Sum\(CVat\* pcVat, \.\.\.\): 2 calls changed\.$', r'^Status: Converted CVat::Init to the function Init\(CVat\* pcVat, \.\.\.\): 0 calls changed\.$',
		 r"^Status: Can't convert CVat::Fill to a function: it is virtual, or a template's body calls it on an object\.$",
		 r"^Status: Can't convert Depth to a function: it isn't a member function of a class \(a class template's can't be\)\.$",
		 r'^18\|\tvirtual\tint\t\tFill\(SLevel\* psLevel, int iAmount\);$', r'^\d+\|void\tInit\(CVat\* pcVat\);$', r'^\d+\|int\tSum\(CVat\* pcVat, SLevel\* psLevel, int iTimes\);$', r'^\d+\|class CDeepVat : public CVat$',
		 r'^8\|void Init\(CVat\* pcVat\)$', r'^10\|\tpcVat->msLevel\.miDepth = 0;$', r'^12\|\tpcVat->miCount = 0;$', r'^94\|int Sum\(CVat\* pcVat, SLevel\* psLevel, int iTimes\)$',
		 r'^100\|\treturn psLevel->miMark \+ Sum\(pcVat, psLevel, iTimes - 1\);$', r'^127\|\treturn iTotal \+ Sum\(pcVat, psLate, 2\);$'],
		[r'^\d+\|\t+void\tInit\(void\);$', r'^\d+\|\t+int\t\tSum\(SLevel\* psLevel, int iTimes\);$']),
	('template-parameter', dict(MakeTemplatesCopy(), **{
		#Extract Template Parameter: the type at the caret becomes a parameter of its function, template<class M>
		#over each declaration and definition.  A function a header declares has its definition put there (a
		#member's after its class, with its banner); one of its file alone stays.  The calls stay where the type is
		#in the parameters, and name it where it isn't (Make<CGauge>).  A type of the type's own gets typename.
		#int is a type too.  Refused: a virtual function, a parameter name the function has, what is no type.
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:90:6,edit:templateparameter,edit:caret:77:12,edit:templateparameter,edit:extracttemplate:M,edit:caret:67:19,edit:extracttemplate:M,edit:caret:57:20,edit:templateparameter,edit:caret:47:18,edit:extracttemplate:iTimes,edit:extracttemplate:G,edit:caret:34:13,edit:extracttemplate:M,edit:caret:23:3,edit:templateparameter,edit:extracttemplate:M,edit:caret:8:12,edit:templateparameter,edit:extracttemplate:M,printdisklines:Mix.h,printdisklines:Mix.cpp'}),
		[r'^Extract Template Parameter: no type in a function$', r"^Extract Template Parameter: int in Twice, the calls' arguments say it$", r'^Status: Extracted the template parameter M from int in Twice\.$',
		 r'^Status: Extracted the template parameter M from CGauge in Local\.$',
		 r"^Extract Template Parameter: CGauge can't be: its function is virtual, or a template's body calls it with other classes' functions: a virtual function can't be a template$",
		 r"^Extract Template Parameter: The function has something of the parameter's name already\.$",
		 r'^Status: Extracted the template parameter G from CGauge in CMixer::Sum: its definition is in Mix\.h now\.$', r'^Status: Extracted the template parameter M from CGauge in Marked: its definition is in Mix\.h now\.$',
		 r'^Extract Template Parameter: CGauge in Make, the calls must name it$', r'^Status: Extracted the template parameter M from CGauge in Make: its definition is in Mix\.h now, and 1 call names the type\.$',
		 r'^Status: Extracted the template parameter M from CGauge in Total: its definition is in Mix\.h now\.$',
		 r'^24\|\ttemplate<class G>$', r'^25\|\tint\t\tSum\(G\* pcGauge, int iTimes\);$', r'^26\|\tvirtual\tint\t\tBlend\(CGauge\* pcGauge\);$',
		 r'^\d+\|//////////////////////////////////////////////////////////////////////////$', r'^34\|template<class G>$', r'^35\|int CMixer::Sum\(G\* pcGauge, int iTimes\)$',
		 r'^\d+\|template<class M>$', r'^\d+\|int Total\(M\* pcGauge, int iCount\)$', r'^\d+\|\tM\*\tpcOther;$', r'^\d+\|\}$', r'^\d+\|$', r'^\d+\|$', r'^\d+\|template<class M>$', r'^\d+\|int Make\(int iSeed\)$', r'^\d+\|\tM\tcGauge;$',
		 r'^\d+\|int Marked\(M\* pcGauge\)$', r'^\d+\|\ttypename M::SMark\tsMark;$', r'^\d+\|#endif // __MIX_H__$',
		 r'^8\|int CMixer::Blend\(CGauge\* pcGauge\)$', r'^18\|template<class M>$', r'^19\|static int Local\(M\* pcGauge\)$', r'^29\|template<class M>$', r'^30\|M Twice\(M iValue\)$', r'^32\|\tM\t\tiResult;$',
		 r'^50\|\treturn Total\(&cGauge, 2\) \+ Make<CGauge>\(3\) \+ Marked\(&cGauge\) \+ cMixer\.Sum\(&cGauge, 2\) \+ cMixer\.Blend\(&cGauge\) \+ Local\(&cGauge\) \+ Twice\(4\);$'],
		[r'^\d+\|int\t\tTotal\(CGauge', r'^\d+\|int CMixer::Sum\(CGauge']),
	('template-parameter-dialog', dict(MakeTemplatesCopy(), **{
		#Its dialog asks the parameter's name.
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'edit:caret:8:12,extracttemplateparameter,answered:1,printdisklines:Mix.h'}),
		[r'^Dialog \[Extract Template Parameter from CGauge\] answered Cancel$', r'^\d+\|int\t\tTotal\(CGauge\* pcGauge, int iCount\);$'],
		[r'^Status: Extracted']),
	('template-class', dict(MakeTemplatesCopy(), **{
		#Extract Template Parameter for a type a class's field has: the class becomes a class template of another
		#name, the type its parameter throughout it, its members' definitions (its constructor's and destructor's
		#too) come to its header after it as the template's, and its old name is a class that derives from the
		#template with the type it had and hands its constructor on, so what uses it stays as it is.  A class
		#declared ahead of its definition can be one too: its name is still a class, and its constructors are handed
		#on with their access, their parameters and their default values.  Refused: a parameter name the
		#class has, a template name that is taken.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:27:3,edit:templateparameter,edit:extracttemplate:N:CPipeTemplate,edit:caret:9:3,edit:templateparameter,edit:extracttemplate:miCount:CTankTemplate,edit:extracttemplate:M:CGauge,edit:extracttemplate:M:CTankTemplate,printdisklines:Tank.h,printdisklines:Tank.cpp'}),
		[r'^Extract Template Parameter: CGauge in the class CPipe, to be CPipeTemplate$',
		 r'^Status: Extracted the template parameter N from CGauge in CPipe: CPipe is a class that derives from CPipeTemplate<CGauge>\.$',
		 r'^Extract Template Parameter: CGauge in the class CTank, to be CTankTemplate$', r"^Extract Template Parameter: The class has something of the parameter's name already\.$",
		 r"^Extract Template Parameter: There is something of the template's name already\.$",
		 r'^Status: Extracted the template parameter M from CGauge in CTank: CTank is a class that derives from CTankTemplate<CGauge>, and 4 definitions are in Tank\.h now\.$',
		 r'^6\|template<class M>$', r'^7\|class CTankTemplate$', r'^10\|\tM\*\tmpcGauge;$', r'^11\|\tM\tmcSpare;$', r'^14\|\tCTankTemplate\(void\);$', r'^15\|\t~CTankTemplate\(void\);$',
		 r'^16\|\tvoid\tInit\(M\* pcGauge\);$', r'^18\|\tCTankTemplate\*\tSame\(void\) \{ return this; \}$', r'^19\|\};$',
		 r'^22\|//////////////////////////////////////////////////////////////////////////$', r'^26\|template<class M>$', r'^27\|CTankTemplate<M>::CTankTemplate\(void\)$',
		 r'^\d+\|CTankTemplate<M>::~CTankTemplate\(void\)$', r'^\d+\|void CTankTemplate<M>::Init\(M\* pcGauge\)$', r'^\d+\|int CTankTemplate<M>::Level\(void\)$', r'^\d+\|\tM\*\tpcGauge;$',
		 r'^71\|class CTank : public CTankTemplate<CGauge>$', r'^72\|\{$', r'^73\|public:$', r'^74\|\tCTank\(void\) : CTankTemplate<CGauge>\(\) \{\}$', r'^75\|\};$',
		 r'^78\|class CPipe;$', r'^81\|template<class N>$', r'^82\|class CPipeTemplate$', r'^\d+\|\tN\*\tmpcGauge;$', r'^\d+\|	CPipeTemplate\(N\* pcGauge, int iCount = 2\) \{ mpcGauge = pcGauge \+ iCount; \}$',
		 r'^\d+\|class CPipe : public CPipeTemplate<CGauge>$', r'^\d+\|\{$', r'^\d+\|public:$', r'^\d+\|	CPipe\(void\) : CPipeTemplate<CGauge>\(\) \{\}$', r'^\d+\|protected:$',
		 r'^\d+\|	CPipe\(CGauge\* pcGauge, int iCount = 2\) : CPipeTemplate<CGauge>\(pcGauge, iCount\) \{\}$', r'^\d+\|\};$',
		 r'^1\|#include "Tank\.h"$', r'^8\|int UseTank\(void\)$', r'^10\|\tCTank\tcTank;$', r'^16 lines$'],
		[r'^\d+\|[a-z ]*CTank::']),
	('template-remove-text', dict(MakeTemplatesTextCopy(), **{
		#Remove Template Parameter where its name is in a comment and a string: they are left (CleanupPlan3 R16: they
		#were given the argument too).
		'WAIT_INDEX': '1', 'OPEN': 'Pair.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:45:22,edit:removetemplateparameter,printdisklines:Pair.h'}),
		[r'^Status: Removed the template parameter M from CLone', r'^\d+\|\tmp = p;\t//M is held$', r'^\d+\|\tconst char\*\tszName = "M";$'],
		[r'CGauge is held', r'"CGauge"']),
	('template-remove-comment-in-arguments', dict(MakeTemplatesCommentCopy(), **{
		#Remove Template Parameter where a use's arguments have a comment with a comma in it: the comma isn't one
		#between arguments (CommonLibraries ExistingFacilitiesPlan question 11: comments and literals weren't stepped
		#over).
		'WAIT_INDEX': '1', 'OPEN': 'Pair.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:6:17,edit:removetemplateparameter,printdisklines:Pair.cpp'}),
		[r'^Status: Removed the template parameter A from CPair', r'^10\|\tCPair<int>\t\tcPair;$'],
		[r"^Status: Can't remove"]),
	('template-remove', dict(MakeTemplatesCopy(), **{
		#Remove Template Parameter: a class template's parameter that every use gives one argument.  The only
		#parameter of a template: the class is a template no longer, its member defined outside it is inline, and
		#its uses lose their <...>.  One of two: it goes from each template<...>, from the member's CPair<A, B>:: and
		#from every use, and the argument is written where it was named.  Refused: a parameter given two arguments,
		#and what is no parameter.
		'WAIT_INDEX': '1', 'OPEN': 'Pair.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:45:22,edit:removetemplateparameter,edit:caret:6:26,edit:removetemplateparameter,edit:caret:6:17,edit:removetemplateparameter,edit:caret:7:8,edit:removetemplateparameter,printdisklines:Pair.h,printdisklines:Pair.cpp'}),
		[r'^Status: Removed the template parameter M from CLone: it is CGauge in the one place the template is used\.$',
		 r"^Status: Can't remove the template parameter B: It isn't given one argument everywhere: int and float \(Pair\.cpp line 11\)\.$",
		 r'^Status: Removed the template parameter A from CPair: it is CGauge in all 2 places the template is used\.$',
		 r"^Status: Can't remove the template parameter CPair: The caret isn't on a template's parameter\.$",
		 r'^6\|template<class B>$', r'^7\|class CPair$', r'^10\|\tCGauge\*\t\tmpFirst;$', r'^11\|\tB\t\tmSecond;$', r'^13\|\tvoid\tSet\(CGauge\* pFirst, B second\);$',
		 r'^22\|template<class B>$', r'^23\|void CPair<B>::Set\(CGauge\* pFirst, B second\)$', r'^30\|class CLone$', r'^33\|\tCGauge\*\t\tmp;$', r'^35\|\tvoid\tHold\(CGauge\* p\);$',
		 r'^43\|inline void CLone::Hold\(CGauge\* p\)$',
		 r'^10\|\tCPair<int>\t\tcPair;$', r'^11\|\tCPair<float>\tcOther;$', r'^12\|\tCLone\t\t\tcLone;$'],
		[r'template<class M>', r'class A']),
	('context-actions', dict(MakePointersCopy(), **{
		#Show Context Actions (Alt+Enter): the refactorings for what the caret is on.  A member function's
		#definition; a function that is no class's; a parameter that is a pointer, the type it is declared with, and
		#one that is a reference; a field where it is used (nothing reads miCount: Remove field is first); a number; an
		##include; a comment, where there is nothing.
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp',
		'DEBUG': 'edit:caret:8:12,edit:contextactions,edit:caret:20:6,edit:contextactions,edit:caret:30:24,edit:contextactions,edit:caret:30:17,edit:contextactions,'
				 'edit:caret:54:32,edit:contextactions,edit:caret:12:3,edit:contextactions,edit:caret:10:20,edit:contextactions,edit:caret:1:5,edit:contextactions,'
				 'edit:caret:5:2,edit:contextactions'}),
		[r'^Context\ actions:\ Rename\.\.\.\ \|\ Change\ Signature\.\.\.\ \|\ Inline\.\.\.\ \|\ Move\ Definition\ into\ Class\ \|\ Make\ Member\ Function\ const\ \|\ Make\ Member\ Function\ static\ \|\ Convert\ Member\ Function\ to\ Function\ \|\ Push\ Members\ Down\.\.\.\ \|\ Safe\ Delete\.\.\.$',
		 r'^Context\ actions:\ Rename\.\.\.\ \|\ Change\ Signature\.\.\.\ \|\ Unify\ Parameter\ Names\ \|\ Inline\.\.\.\ \|\ Move\ Definition\ into\ Class\ \|\ Convert\ Function\ to\ Member\ Function\ \|\ Move\.\.\.\ \|\ Move\ to\ Namespace\.\.\.\ \|\ Safe\ Delete\.\.\.$',
		 r'^Context\ actions:\ Rename\.\.\.\ \|\ Convert\ Pointer\ to\ Reference$',
		 r'^Context\ actions:\ Rename\.\.\.\ \|\ Move\.\.\.\ \|\ Copy\ Class\.\.\.\ \|\ Move\ to\ Namespace\.\.\.\ \|\ Extract\ Superclass\.\.\.\ \|\ Extract\ Interface\.\.\.\ \|\ Extract\ Class\.\.\.\ \|\ Extract\ Template\ Parameter\.\.\.$',
		 r'^Context\ actions:\ Rename\.\.\.\ \|\ Convert\ Reference\ to\ Pointer$',
		 r"^Context\ actions:\ Remove\ field\ 'miCount'\ \|\ Rename\.\.\.\ \|\ Encapsulate\ Field\.\.\.$",
		 r'^Context\ actions:\ Introduce\ Variable\.\.\.\ \|\ Introduce\ Field\.\.\.\ \|\ Introduce\ Constant\.\.\.\ \|\ Introduce\ Parameter\.\.\.$',
		 r'^Context\ actions:\ Optimise\ \#includes$',
		 r'^Context\ actions:\ none$'],
		[]),
	('context-actions-selection', dict(MakePointersCopy(), **{
		#What is selected: an expression in a function's body, whole statements, and a type.
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp',
		'DEBUG': 'edit:selecttext:33:22-33:36,edit:contextactions,edit:selecttext:32:2-33:37,edit:contextactions,edit:selecttext:56:2-56:15,edit:contextactions,'
				 'edit:selecttext:33:25-33:30,edit:contextactions'}),
		[r'^Context\ actions:\ Introduce\ Variable\.\.\.\ \|\ Introduce\ Field\.\.\.\ \|\ Introduce\ Constant\.\.\.\ \|\ Introduce\ Parameter\.\.\.\ \|\ Extract\ Method\.\.\.$',
		 r'^Context\ actions:\ Extract\ Method\.\.\.$',
		 r'^Context\ actions:\ Introduce\ Typedef\.\.\.$',
		 r'^Context\ actions:\ none$'],
		[]),
	('context-actions-class', dict(MakePointersCopy(), **{
		#A class with classes that derive from it, and one that derives; a member function declared in its class: one
		#that is virtual, one that overrides and one that is neither.  A struct's field.
		'WAIT_INDEX': '1', 'OPEN': 'Vat.h',
		'DEBUG': 'edit:caret:12:8,edit:contextactions,edit:caret:27:8,edit:contextactions,edit:caret:19:16,edit:contextactions,edit:caret:30:8,edit:contextactions,'
				 'edit:caret:20:14,edit:contextactions,edit:caret:7:8,edit:contextactions,edit:caret:34:8,edit:contextactions'}),
		[r'^Context\ actions:\ Rename\.\.\.\ \|\ Move\.\.\.\ \|\ Copy\ Class\.\.\.\ \|\ Move\ to\ Namespace\.\.\.\ \|\ Push\ Members\ Down\.\.\.\ \|\ Extract\ Superclass\.\.\.\ \|\ Extract\ Interface\.\.\.\ \|\ Extract\ Class\.\.\.\ \|\ Safe\ Delete\.\.\.$',
		 r'^Context\ actions:\ Rename\.\.\.\ \|\ Move\.\.\.\ \|\ Copy\ Class\.\.\.\ \|\ Move\ to\ Namespace\.\.\.\ \|\ Pull\ Members\ Up\.\.\.\ \|\ Extract\ Superclass\.\.\.\ \|\ Extract\ Interface\.\.\.\ \|\ Extract\ Class\.\.\.\ \|\ Safe\ Delete\.\.\.$',
		 r'^Context\ actions:\ Rename\.\.\.\ \|\ Change\ Signature\.\.\.\ \|\ Unify\ Parameter\ Names\ \|\ Inline\.\.\.\ \|\ Move\ Definition\ into\ Class\ \|\ Make\ Member\ Function\ const\ \|\ Push\ Members\ Down\.\.\.\ \|\ Safe\ Delete\.\.\.$',
		 r'^Context\ actions:\ Rename\.\.\.\ \|\ Change\ Signature\.\.\.\ \|\ Unify\ Parameter\ Names\ \|\ Inline\.\.\.\ \|\ Move\ Definition\ into\ Class\ \|\ Make\ Member\ Function\ const\ \|\ Pull\ Members\ Up\.\.\.\ \|\ Safe\ Delete\.\.\.$',
		 r'^Context\ actions:\ Rename\.\.\.\ \|\ Change\ Signature\.\.\.\ \|\ Unify\ Parameter\ Names\ \|\ Inline\.\.\.\ \|\ Move\ Definition\ into\ Class\ \|\ Make\ Member\ Function\ const\ \|\ Make\ Member\ Function\ static\ \|\ Convert\ Member\ Function\ to\ Function\ \|\ Push\ Members\ Down\.\.\.\ \|\ Safe\ Delete\.\.\.$',
		 r'^Context\ actions:\ Rename\.\.\.\ \|\ Encapsulate\ Field\.\.\.\ \|\ Safe\ Delete\.\.\.$',
		 r'^Context\ actions:\ Rename\.\.\.\ \|\ Change\ Signature\.\.\.\ \|\ Unify\ Parameter\ Names\ \|\ Inline\.\.\.\ \|\ Move\ Definition\ into\ Class\ \|\ Convert\ Function\ to\ Member\ Function\ \|\ Move\.\.\.\ \|\ Move\ to\ Namespace\.\.\.\ \|\ Safe\ Delete\.\.\.$'],
		[]),
	('context-actions-macro', dict(MakeMacrosCopy(), **{
		#A macro where it is used and where it is #defined: a symbol of the index, so Rename is offered too, and Safe
		#Delete at its #define.
		'WAIT_INDEX': '1', 'OPEN': 'Use.cpp',
		'DEBUG': 'edit:caret:39:17,edit:contextactions,edit:open:Macros.h,edit:caret:6:10,edit:contextactions'}),
		[r'^Context\ actions:\ Rename\.\.\.\ \|\ Inline\.\.\.\ \|\ Convert\ Macro\.\.\.$',
		 r'^Context\ actions:\ Rename\.\.\.\ \|\ Inline\.\.\.\ \|\ Convert\ Macro\.\.\.\ \|\ Safe\ Delete\.\.\.$'],
		[]),
	('context-actions-popup', dict(MakePointersCopy(), **{
		#The command shows them in a popup under the caret, and the one chosen (Down, Enter) is run: the pointer
		#parameter is made a reference.  Where there is nothing the status line says so.
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:30:24,command:Refactor.ContextActions,edit:printpopup,edit:key:down,edit:key:enter,edit:printpopup,edit:caret:5:2,command:Refactor.ContextActions,printstatus'}),
		[r'^Popup:\ Rename\.\.\.\ \|\ Convert\ Pointer\ to\ Reference$',
		 r'^Status:\ Converted\ the\ parameter\ psLevel\ of\ CVat::Fill\ to\ a\ reference:\ 7\ uses\ and\ 3\ calls\ changed\.$',
		 r'^Popup:\ none$',
		 r'^Status:\ There\ is\ nothing\ to\ refactor\ at\ the\ caret\.$'],
		[]),
	('context-actions-key', dict(MakePointersCopy(), **{
		#Alt+Enter in the editor, pressed as the keyboard's keys: the popup opens.
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp',
		'DEBUG': 'edit:caret:54:32,edit:press:Left Alt,edit:tap:Enter,edit:release:Left Alt,edit:printpopup,edit:key:escape,edit:printpopup,edit:print'}),
		[r'^Popup: Rename\.\.\. \| Convert Reference to Pointer$', r'^Popup: none$'],
		[]),
	('template-fold', dict(MakeTemplatesCopy(), **{
		#Extract Template Parameter on a class and Remove Template Parameter after it: the class is a template no
		#longer, and takes its name back from the class that was its name, which goes.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:9:3,edit:extracttemplate:M:CTankTemplate,edit:caret:6:17,edit:removetemplateparameter,printdisklines:Tank.h,printdisklines:Tank.cpp'}),
		[r'^Status: Removed the template parameter M from CTankTemplate: it is CGauge in all 2 places the template is used\.  It is CTank again, which was the class that was its name\.$',
		 r'^6\|class CTank$', r'^9\|\tCGauge\*\tmpcGauge;$', r'^13\|\tCTank\(void\);$', r'^14\|\t~CTank\(void\);$', r'^17\|\tCTank\*\tSame\(void\) \{ return this; \}$', r'^18\|\};$',
		 r'^25\|inline CTank::CTank\(void\)$', r'^36\|inline CTank::~CTank\(void\)$', r'^46\|inline void CTank::Init\(CGauge\* pcGauge\)$', r'^66\|class CPipe;$', r'^80 lines$',
		 r'^10\|\tCTank\tcTank;$'],
		[r'CTankTemplate\b.*\n(.*\n)*Disk lines Tank\.cpp', r'^\d+\|.*CTankTemplate']),
	('nothing-at-caret', {
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalculatorParser.cpp', 'CARET': '1:1', 'EDIT': 'usages,renamable'},
		[r'^Status: No usages found at the caret\.$', r'^Rename: nothing at the caret$'], []),
	('reformat-code', dict(MakeReformatCopy(), **{
		#Reformat Code (Control+Alt+L) lays the file out in the house style, as one undo: a banner over a function with
		#no comment (two blank lines above it), the brace on its own line, tabs for the indent, the locals' names in a
		#column with the star against its type, and spaces after a keyword, a comma, a for's ';' and beside '='.  The
		#status line says what was changed; a second time there is nothing to change.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '1:1',
		'DEBUG': 'command:Edit.ReformatCode,printstatus,edit:printline:1,edit:printline:2,edit:printline:3,edit:printline:4,edit:printline:5,edit:printline:6,edit:printline:7,edit:printline:8,edit:printline:9,edit:printline:10,edit:printline:11,edit:printline:12,edit:printline:13,edit:printline:14,printtabs,command:Edit.ReformatCode,printstatus,command:Edit.Undo,edit:printline:2,edit:printline:3'}),
		[r'^Status line: Reformatted Shapes\.cpp: 3 lines indented, 1 brace moved, 3 commas spaced, 1 keyword spaced, 1 operator spaced, 2 declarations lined up, 1 star put against its type, 2 banners added, 1 line end trimmed\.$',
		 r'^Line 1: \[#include "Shapes\.h"\]$', r'^Line 2: \[\]$', r'^Line 3: \[\]$', r'^Line 4: \[//////////////////////////////////////////////////////////////////////////\]$', r'^Line 5: \[//\]$', r'^Line 6: \[//\]$', r'^Line 7: \[//////////////////////////////////////////////////////////////////////////\]$',
		 r'^Line 8: \[void CCircle::Draw\(void\)\]$', r'^Line 9: \[\{\]$', r'^Line 10: \[\tint\t\ti;\]$', r'^Line 11: \[\tint\*\tpi;\]$', r'^Line 12: \[\tfor \(i = 0; i<3; i\+\+\)\]$',
		 r'^Line 13: \[\t\{\]$', r'^Line 14: \[\t\tMove\(i, 0\);\]$', r'^Tabs: >Shapes\.cpp\*$', r'^Status line: Shapes\.cpp is in the house style already\.$',
		 r'^Line 2: \[void CCircle::Draw\(void\) \{\]$', r'^Line 3: \[    int i;\]$'], [r'ERROR']),
	('reformat-file', dict(MakeReformatIncludesCopy(), **{
		#Reformat File asks first: with Optimise #includes ticked an #include Shapes.cpp doesn't need goes in the same
		#undo, and Reformat Code does it too from then on.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '1:1', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'space', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'command:Edit.ReformatFile,answered:1,printstatus,edit:printline:1,edit:printline:2,'
				 'command:Edit.Undo,edit:printline:1,edit:printline:2,command:Edit.ReformatCode,printstatus,edit:printline:1,edit:printline:2'}),
		[r'^Dialog \[Reformat File: Shapes\.cpp\] answered OK$', r'^Status line: Reformatted Shapes\.cpp: .*Its #includes were optimised\.$', r'^Line 1: \[#include "Shapes\.h"\]$', r'^Line 2: \[\]$',
		 r'^Line 1: \[#include "Shapes\.h"\]$', r'^Line 2: \[#include "Spare\.h"\]$', r'^Status line: Reformatted Shapes\.cpp: .*Its #includes were optimised\.$', r'^Line 2: \[\]$'],
		[r'ERROR']),
	('reformat-selection', dict(MakeReformatCopy(), **{
		#With lines selected only they are laid out: the lines above keep their brace and their spaces.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '5:3',
		'DEBUG': 'edit:selectto:7:4,command:Edit.ReformatCode,printstatus,edit:printline:2,edit:printline:3,edit:printline:5,edit:printline:6,edit:printline:7,edit:printline:8'}),
		[r'^Status line: Reformatted the selected lines of Shapes\.cpp\.$', r'^Line 2: \[void CCircle::Draw\(void\) \{\]$', r'^Line 3: \[    int i;\]$',
		 r'^Line 5: \[\tfor \(i = 0; i<3; i\+\+\)\]$', r'^Line 6: \[\t\{\]$', r'^Line 7: \[\t\tMove\(i, 0\);\]$'], [r'ERROR']),
	('reformat-explorer', dict(MakeReformatCopy(), **{
		#Solution Explorer's Reformat Code on a project lays out every C and C++ file of it that isn't in the style
		#already: those are opened, not shown, and left changed, and one undo (asked for twice, as it is of changes
		#elsewhere) takes it all back.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '1:1',
		'DEBUG': 'edit:explorerselect:Navigation,command:Explorer.ReformatCode,printstatus,printtabs,edit:open:Shapes.cpp,edit:printline:9,edit:printline:10,edit:undoall,edit:undoall,printtabs'}),
		[r'^Status line: Reformatted 4 of 6 files: .* 2 declarations lined up, 1 star put against its type, 9 banners added, 1 line end trimmed\.  Save All keeps them\.$',
		 r'^Tabs: >Shapes\.h Long\.cpp\* Main\.cpp\* Shape\.cpp\* Shapes\.cpp\*$', r'^Line 9: \[\{\]$', r'^Line 10: \[\tint\t\ti;\]$', r'^Tabs: Shapes\.h >Long\.cpp Main\.cpp Shape\.cpp Shapes\.cpp$'], [r'ERROR']),
	('macro-define-link', dict(MakeMacrosCopy(), **{
		#A macro's name is a symbol of the index's, and its #define is its declaration: with Control held over it the
		#name is a link, the pointer a hand, and the #define's first line is shown with where it is; Quick Definition
		#previews it; Go to Source, Go to Definition and Control+click go to it.  A variable's name is still the
		#index's, and a name that is neither does what it did.
		'WAIT_INDEX': '1', 'OPEN': 'Use.cpp', 'CARET': '21:20',
		'DEBUG': 'edit:printcrumbs,edit:linkhover:21:18,edit:printinfo,edit:linkhover:off,edit:caret:29:10,edit:linkhover:29:10,edit:printinfo,edit:linkhover:off,edit:linkhover:27:3,edit:printinfo,edit:linkhover:off,'
		         'command:View.QuickDefinition,edit:printchooser,edit:key:escape,command:Navigate.GoToSource,edit:print,edit:open:Use.cpp,edit:caret:28:14,command:Navigate.GoToDefinition,edit:print,'
		         'edit:open:Use.cpp,edit:caret:21:3,edit:controlclick:21:20,edit:print,edit:open:Use.cpp,edit:caret:19:2,command:Navigate.GoToSource,command:View.QuickDefinition,printstatus'}),
		[r'^Link: \[MAX_UNITS\] #define MAX_UNITS 8 \| Macros\.h:5$', r'^Pointer: hand',
		 r'^Link: \[BIGGER\] #define BIGGER\(a, b\) \(\(a\) > \(b\) \? \(a\) : \(b\)\) \| Macros\.h:16$', r'^Link: \[fRate\] float fRate \| Use\.cpp:24$',
		 r'^Chooser: Definition of BIGGER$', r'^  >BIGGER \| Macros\.h:16$', r'^Chooser preview: Macros\.h$',
		 r'Macros\.h \(focus\) line 16: \[#define BIGGER\(a, b\)', r'Macros\.h \(focus\) line 7: \[#define TITLE\t\t"Units"\]',
		 r'Macros\.h \(focus\) line 5: \[#define MAX_UNITS\t8', r'^Command \[Navigate\.GoToSource\] not found, not enabled or did nothing\.$',
		 r'^Status line: There is no symbol at the caret to show the definition of\.$'], [r'ERROR']),
	('merge-duplicates-found', dict(MakeMergeCopiesCopy(), **{
		#The copy to keep is the one the others can call and the most can be deleted for.  One whose address is taken, or
		#that would call a virtual function by its name, stays and calls it; one whose parameter is another type, or whose
		#members are another class's of the same names, or that can't see it, is left.  Set's body is no other's.
		'WAIT_INDEX': '1', 'OPEN': 'Tally.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:5:5,edit:mergeable,edit:caret:79:13,edit:mergeable,edit:caret:95:14,edit:mergeable,edit:caret:116:13,edit:mergeable,edit:caret:62:14,edit:mergeable,'
		         'edit:open:Far.cpp,edit:caret:30:12,edit:mergeable'}),
		[r'^  Sum \(Tally\.cpp:5\): kept$', r'^  AddUp \(Far\.cpp:6\): made a call: it is named without being called \(Far\.cpp:24\)$',
		 r'^  Total \(Tally\.cpp:20\): deleted, 2 calls changed$', r'^  SumShorts \(Tally\.cpp:34\): left: asValues is short\*, and int\* in Sum$',
		 r'^  CTally::Peak \(Tally\.cpp:79\): kept$', r'^  CTally::Highest \(Tally\.cpp:69\): deleted, 3 calls changed$', r'^  CWideTally::Reach \(Tally\.cpp:129\): deleted, 1 call changed$',
		 r'^  CGauge::Highest \(Tally\.cpp:139\): left: miLevel is CGauge::miLevel in it and CTally::miLevel in CTally::Peak$',
		 r'^  CTally::Limited \(Tally\.cpp:102\): deleted, 2 calls changed$',
		 r'^  CTally::Width \(Tally\.cpp:116\): made a call: CTally::Spread is virtual, so a call of it could run what overrides it$',
		 r"^Merge Duplicates: no function's body is the same$", r"^Merge Duplicates: can't be: Mixed is Far\.cpp's own\.$"],
		[r'^  CGauge::Highest .*kept$']),
	('merge-duplicates', dict(MakeMergeCopiesCopy(), **{
		#Total goes, with its comment and its declaration, and its callers call Sum, their arguments in Sum's order.  AddUp
		#stays, a call of Sum, and Far.cpp #includes Sum's header.  It is one undo.
		'WAIT_INDEX': '1', 'OPEN': 'Tally.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:5:5,edit:mergecopies,printdisklines:Tally.h,printdisklines:Far.cpp,printdisklines:Main.cpp,printdisklines:Tally.cpp,edit:undo,edit:saveall,printdisklines:Tally.h,printdisklines:Far.cpp'}),
		[r'^Status: Merged 2 functions into Sum: 1 deleted, 2 calls changed, and 1 made a call of it\.  1 copy was left\.$',
		 r'^8\|int\tSum\(int\* aiValues, int iCount\);$', r'^9\|int\tSumShorts\(short\* asValues, int iCount\);$',
		 r'^2\|#include "Tally\.h"$', r'^7\|static int AddUp\(int\* aiList, int iLength\)$', r'^8\|\{$', r'^9\|\treturn Sum\(aiList, iLength\);$', r'^10\|\}$',
		 r'^35\|\tprintf\("%d %d %d\\n", Sum\(aiValues, 4\), Sum\(aiValues, iCount\+\+\), Sum\(&aiValues\[1\], 3\)\);$',
		 r'^16\|\}$', r'^17\|$', r'^18\|$', r'^19\|int SumShorts\(short\* asValues, int iCount\)$',
		 r'^9\|int\tTotal\(int iNumber, int\* aiData\);$', r'^2\|typedef int\t\(\*FAdd\)\(int\* aiValues, int iCount\);$'],
		[r'^Script step']),
	('merge-duplicates-members', dict(MakeMergeCopiesCopy(), **{
		#A member function, and the one of a class derived from its own that is the same: each object calls the one kept.
		#A default argument that is now needed is written.
		'WAIT_INDEX': '1', 'OPEN': 'Tally.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:79:13,edit:mergecopies,edit:renamesearch:---s,edit:caret:85:14,edit:mergecopies:1,printdisklines:Tally.h,printdisklines:Main.cpp'}),
		[r'^Status: Merged 2 functions into CTally::Peak: 2 deleted, 4 calls changed\.  1 copy was left\.$', r'^Status: Merged CTally::Limited into CTally::Clamped: deleted, 2 calls changed\.$',
		 r'^24\|\tvoid\t\t\tSet\(int iLevel, int iHigh\);$', r'^25\|\tint\t\t\t\tPeak\(int iLowest\) const;$', r'^27\|\tint\t\t\t\tClamped\(int iMost, int iLeast\);$', r'^28\|\tvirtual int\t\tSpread\(int iScale\);$',
		 r'^42\|.*cTally\.Peak\(3\), pcTally->Peak\(9\), cTally\.PeakTwice\(\), cWide\.Peak\(2\)\);$', r'^43\|.*cTally\.Peak\(1\), cTally\.Peak\(2\), cTally\.Peak\(8\)\);$',
		 r'^44\|.*cTally\.Clamped\(4, 1\), cTally\.Clamped\(9, 2\), pcTally->Clamped\(3, 1\)\);$'],
		[r'^Script step']),
	('merge-duplicates-stays', dict(MakeMergeCopiesCopy(), **{
		#Width calls the virtual Spread it was a copy of by its scope, so as not to call what overrides it.
		'WAIT_INDEX': '1', 'OPEN': 'Tally.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:116:13,edit:mergecopies,printdisklines:Tally.cpp'}),
		[r'^Status: Merged CTally::Width into CTally::Spread: made a call of it \(CTally::Spread is virtual, so a call of it could run what overrides it\)\.$',
		 r'^116\|int CTally::Width\(int iTimes\)$', r'^117\|\{$', r'^118\|\treturn CTally::Spread\(iTimes\);$', r'^119\|\}$'],
		[r'^Script step']),
	('merge-duplicates-hidden', dict(MakeMergeCallsCopy(False), **{
		#In a function of a class with a Sum of its own, the kept one is ::Sum.  Limited, called in its own arguments, whose
		#order would change, can't be deleted, so it is the one kept.
		'WAIT_INDEX': '1', 'OPEN': 'Tally.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:95:14,edit:mergecopies,edit:renamesearch:---s,edit:caret:5:5,edit:mergecopies,printdisklines:Main.cpp'}),
		[r'^Status: Merged CTally::Clamped into CTally::Limited: deleted, 4 calls changed\.$', r'^Status: Merged 2 functions into Sum: 1 deleted, 3 calls changed, and 1 made a call of it\.',
		 r'^28\|\treturn ::Sum\(aiValues, 2\);$', r'^58\|.*cTally\.Limited\(1, 4\), cTally\.Limited\(cTally\.Limited\(2\), 8\), pcTally->Limited\(1, 3\)\);$'],
		[r'^Script step']),
	('merge-duplicates-compiled', dict(MakeMergeCallsCopy(True), **{
		#Where a call wouldn't compile (Sum is a local variable there), every copy is made a call and none is deleted.
		'WAIT_INDEX': '1', 'OPEN': 'Tally.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:5:5,edit:mergecopies,printdisklines:Main.cpp,printdisklines:Tally.cpp'}),
		[r'^Status: Merged 2 functions into Sum: 2 made a call of it\.  1 copy was left\.$', r'^23\|\treturn Total\(Sum, aiValues\);$', r'^20\|int Total\(int iNumber, int\* aiData\)$', r'^22\|\treturn Sum\(aiData, iNumber\);$'],
		[r'^Script step']),
	('merge-duplicates-dialog', dict(MakeMergeCopiesCopy(), **{
		#Refactor, Merge Duplicates: Keep's next one is chosen, so what becomes of the others is worked out again.  With no
		#other function the same, it says so.
		'WAIT_INDEX': '1', 'OPEN': 'Tally.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'down', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:95:14,command:Refactor.MergeDuplicates,answered:1,printstatus,edit:saveall,printdisklines:Tally.h,edit:caret:62:14,command:Refactor.MergeDuplicates,printstatus'}),
		[r'^Dialog \[Merge Duplicates\] answered OK$', r'^Status line: Merged CTally::Clamped into CTally::Limited: deleted, 4 calls changed\.$', r'^28\|\tint\t\t\t\tLimited\(int iLowest, int iBiggest = 9\);$',
		 r"^Status line: Can't merge the duplicates of CTally::Set: no other function's body is the same\.$"],
		[r'^Script step']),
	('merge-literals-found', dict(MakeMergeCopiesCopy(), **{
		#Copies whose literals differ: the one kept is given a parameter for each that does, one for two that are the same
		#as each other in each copy, and at most two; its - is part of a number.  A copy that would take more of them is
		#left, one of three is no copy, and neither is merged where the compiler needs the value or the types differ.  One
		#with a default value isn't the one kept.
		'WAIT_INDEX': '1', 'OPEN': 'Scales.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:7:5,edit:mergeable,edit:caret:19:5,edit:mergeable,edit:caret:33:5,edit:mergeable,edit:caret:57:14,edit:mergeable,'
		         'edit:caret:69:5,edit:mergeable,edit:caret:81:5,edit:mergeable,edit:caret:103:5,edit:mergeable,edit:caret:115:5,edit:mergeable'}),
		[r'^  Ones \(Scales\.cpp:7\): kept$', r'^  Tens \(Scales\.cpp:13\): deleted, 2 calls changed, given 10$', r'^  a new parameter int iValue in place of 1 and 10$',
		 r'^  ScoreHard \(Scales\.cpp:26\): deleted, 1 call changed, given 25 and -4$', r'^  a new parameter int iValue in place of 10 and 25$', r'^  a new parameter int iValue2 in place of -1 and -4$',
		 r'^  ShareTwice \(Scales\.cpp:39\): deleted, 2 calls changed, given 4 and 3$', r'^  ShareThrice \(Scales\.cpp:45\): deleted, 2 calls changed, given 2 and 5$',
		 r"^  FarShare \(Scales\.cpp:51\): left: with its literals Share would take 3 more parameters$",
		 r'^  AnswerLoud \(Scales\.cpp:63\): made a call, given "YES" and "NO": it is named without being called \(Weigh\.cpp:13\)$', r'^  a new parameter const char\* szValue in place of "yes" and "YES"$',
		 r"^Merge Duplicates: no function's body is the same$", r"^Merge Duplicates: can't be: its literals differ \(3 for 2\) where they can't be a parameter: a case's value has to be a constant\.$",
		 r"^Merge Duplicates: can't be: its literals differ \(6U for 6\) where they can't be a parameter: they are of two types\.$",
		 r'^  Stepped \(Scales\.cpp:115\): deleted, 1 call changed, given 12$', r'^  SteppedFar \(Scales\.cpp:121\): kept$'],
		[r'^Script step']),
	('merge-literals', dict(MakeMergeCopiesCopy(), **{
		#The kept one's declarations and definition have the parameters, its body their names, and every call its values:
		#one with no arguments, on two lines, or in another's arguments.  The one that stays gives its own in its call.
		'WAIT_INDEX': '1', 'OPEN': 'Scales.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:115:5,edit:mergecopies,edit:renamesearch:---s,edit:caret:57:14,edit:mergecopies,edit:renamesearch:---s,edit:caret:33:5,edit:mergecopies,edit:renamesearch:---s,edit:caret:19:5,edit:mergecopies,edit:renamesearch:---s,edit:caret:7:5,edit:mergecopies,edit:renamesearch:---s,'
		         'printdisklines:Scales.h,printdisklines:Scales.cpp,printdisklines:Weigh.cpp'}),
		[r'^Status: Merged Stepped into SteppedFar, with a new parameter iValue: deleted, 1 call changed\.$',
		 r'^Status: Merged AnswerLoud into Answer, with new parameters szValue and szValue2: made a call of it ',
		 r'^Status: Merged 2 functions into Share, with new parameters iValue and iValue2: 2 deleted, 4 calls changed\.  1 copy was left\.$',
		 r'^Status: Merged ScoreHard into Score, with new parameters iValue and iValue2: deleted, 1 call changed\.$', r'^Status: Merged Tens into Ones, with a new parameter iValue: deleted, 2 calls changed\.$',
		 r'^\d+\|int\tOnes\(int iValue\);$', r'^\d+\|\t\t  int iMisses, int iValue, int iValue2\);$', r'^\d+\|int\tSteppedFar\(int iFrom, int iTimes, int iValue\);$',
		 r'^\d+\|\treturn giUnit \* iValue;$', r'^\d+\|\tiHits = iHits \* iValue \+ iMisses \* iValue2;$', r'^\d+\|\treturn iHits / iValue;$', r'^\d+\|\treturn iWhole / iValue \+ iWhole \* iValue2 - 1;$',
		 r'^\d+\|const char\* Answer\(bool bYes, const char\* szValue, const char\* szValue2\)$', r'^\d+\|\treturn Answer\(bYes, "YES", "NO"\);$',
		 r'^\d+\|.*Ones\(1\), Ones\(10\), Ones\(10\) \+ Ones\(1 \)\);$', r'^\d+\|.*Score\(3, 4, 10, -1\), Score\(5,$', r'^\d+\|\t\t6, 25, -4\)\);$',
		 r'^\d+\|.*Share\(9, 2, 3\), Share\(Share\(8, 2, 5\), 4, 3\), Share\(Share\(20, 4, 3\), 2, 3\)\);$', r'^\d+\|.*Answer\(true, "yes", "no"\), ', r'^\d+\|.*SteppedFar\(1, 1, 12\), SteppedFar\(1, 2, 13\)\);$'],
		[r'^Script step', r'ScoreHard\(', r'ShareTwice\(', r'^\d+\|int Stepped\(']),
	('merge-literals-dialog', dict(MakeMergeCopiesCopy(), **{
		#The parameters' names are the dialog's to change.  One the body has, or two that are the same, are refused.
		'WAIT_INDEX': '1', 'OPEN': 'Scales.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'tab,tab,type:iMisses,enter|tab,tab,type:iValue2,enter|tab,tab,type:iScale,enter,down,type:iLoss,enter', 'DIALOG_ANSWER': 'OK|OK|OK',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:19:5,command:Refactor.MergeDuplicates,answered:1,printstatus,command:Refactor.MergeDuplicates,answered:2,printstatus,command:Refactor.MergeDuplicates,answered:3,printstatus,edit:saveall,printdisklines:Scales.cpp'}),
		[r"^Status line: A parameter's name is used already\.$", r'^Status line: Two parameters have the same name\.$', r'^Status line: Merged ScoreHard into Score, with new parameters iScale and iLoss: deleted, 1 call changed\.$',
		 r'^\d+\|int Score\(int iHits, int iMisses, int iScale, int iLoss\)$', r'^\d+\|\tiHits = iHits \* iScale \+ iMisses \* iLoss;$'],
		[r'^Script step']),
]
