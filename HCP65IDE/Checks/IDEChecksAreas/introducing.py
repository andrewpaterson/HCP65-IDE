#The IDE checks of Introduce, Extract and Inline: the refactorings that give code a name, or put it back for the name.
#IDEChecks.py runs them, and its constants and the fixtures several areas use are theirs (CleanupPlan2 K4).
import atexit, os, re, shutil, tempfile
from IDEChecks import *


def MakeTemplateAssemblyCopy():
	#A copy of Input/TemplateAssembly: CTank, which has a CGauge, and W65C816 assembly that calls CTank's functions.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'TemplateAssembly')
	shutil.copytree(os.path.join(HERE, 'Input', 'TemplateAssembly'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'TemplateAssembly.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeIntroduceVariableMoreCopy():
	#A copy of Input/IntroduceVariable where Calc.cpp has Decl, whose first declaration's value is iA * iB + 1
	#(Calc.cpp:165); Pick, returning iA * 7 under a case label (:182); Cast, static_cast<int>(f * 2.0f) (:194); Ratio,
	#100 / ((3 + 4) * 2) (:204); and Long, (1 + 2) over two lines (:214-215); and Bom.cpp, a unit with a byte order mark
	#and no #include (CleanupPlan3 R8).
	asCopy = MakeIntroduceVariableCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	szBanner = '\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n//////////////////////////////////////////////////////////////////////////\n'
	with open(os.path.join(szFolder, 'Calc.cpp'), 'a', newline='') as cFile:
		cFile.write(szBanner + 'int Decl(int iA, int iB)\n{\n\tint\tiSum = iA * iB + 1;\n\tint\tiOther;\n\n\tiOther = iSum;\n\treturn iOther;\n}\n' +
			szBanner + 'int Pick(int iKind, int iA)\n{\n\tswitch (iKind)\n\t{\n\tcase 1:\n\t\treturn iA * 7;\n\t}\n\treturn 0;\n}\n' +
			szBanner + 'int Cast(float f)\n{\n\treturn static_cast<int>(f * 2.0f);\n}\n' +
			szBanner + 'int Ratio(int iA)\n{\n\treturn 100 / ((3 + 4) * 2) + iA;\n}\n' +
			szBanner + 'int Long(int iA)\n{\n\treturn iA + (1 +\n\t\t2);\n}\n')
	with open(os.path.join(szFolder, 'Bom.cpp'), 'wb') as cFile:
		cFile.write(b'\xef\xbb\xbfint Bom(int iA)\n{\n\treturn iA * 7 + 1;\n}\n')
	szProject = os.path.join(szFolder, 'IntroduceVariable.vcxproj')
	with open(szProject, 'rb') as cFile:
		abText = cFile.read()
	abText = abText.replace(b'<ClCompile Include="Calc.cpp" />', b'<ClCompile Include="Bom.cpp" />\r\n    <ClCompile Include="Calc.cpp" />')
	with open(szProject, 'wb') as cFile:
		cFile.write(abText)
	return asCopy


def MakeIntroduceVariableOneLineCopy():
	#A copy of Input/IntroduceVariable where CCalc::Init is on one line (Calc.cpp:8), five lines fewer before the rest
	#(CleanupPlan3 R14).
	asCopy = MakeIntroduceVariableCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	def Edit(szName, szOld, szNew):
		szPath = os.path.join(szFolder, szName)
		with open(szPath, newline='') as cFile:
			szText = cFile.read()
		assert szOld in szText
		with open(szPath, 'w', newline='') as cFile:
			cFile.write(szText.replace(szOld, szNew, 1))
	Edit('Calc.cpp', 'void CCalc::Init(void)\n{\n\tmuiCount = 0;\n\tmiScale = 1;\n\tmszName = 0;\n}', 'void CCalc::Init(void) { muiCount = 0; miScale = 1; mszName = 0; }')
	return asCopy


def MakeIntroduceVariableCopy():
	#A copy of Input/IntroduceVariable (CCalc, whose Total has expressions written more than once, and CStack<M>), to
	#introduce variables in.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'IntroduceVariable')
	shutil.copytree(os.path.join(HERE, 'Input', 'IntroduceVariable'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'IntroduceVariable.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeInlineVariableMoreCopy():
	#A copy of Input/InlineVariable with FlowIf, whose iX is given its value only by an if's statement (Flow.cpp:94);
	#FlowUnary, whose iNeg and iV have unary values used under - and / (:108, :109); and FlowLoop, whose iOnce is a
	#call used once, in a loop (:123) (CleanupPlan3 R5).
	asCopy = MakeInlineVariableCopy()
	szBanner = '\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n//////////////////////////////////////////////////////////////////////////\n'
	with open(os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Flow.cpp'), 'a', newline='') as cFile:
		cFile.write(szBanner + 'int FlowIf(bool bReady)\n{\n\tint\tiX;\n\n\tif (bReady)\n\t\tiX = 5;\n\treturn Scale(iX);\n}\n' +
			szBanner + 'int FlowUnary(int iA, int* piB)\n{\n\tint\tiNeg = -iA;\n\tint\tiV = *piB;\n\tint\tiB;\n\n\tiB = -iNeg;\n\treturn iB/iV;\n}\n' +
			szBanner + 'int FlowLoop(int iA)\n{\n\tint\tiOnce = Scale(iA);\n\tint\ti;\n\tint\tiSum;\n\n\tiSum = 0;\n\tfor (i = 0; i < iA; i++)\n\t{\n\t\tiSum += iOnce;\n\t}\n\treturn iSum;\n}\n')
	return asCopy


def MakeInlineVariableCopy():
	#A copy of Input/InlineVariable (Flow.cpp: functions whose variables have one value, a value that is a call, a
	#value whose variable is changed, and variables that can't be inlined), to inline variables in.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'InlineVariable')
	shutil.copytree(os.path.join(HERE, 'Input', 'InlineVariable'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'InlineVariable.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeIntroduceTypedefMoreCopy():
	#A copy of Input/IntroduceTypedef where Types.cpp has Length, with const char* sz, char* szEnd and int* piA, iB
	#(Types.cpp:33-36); Low, returning unsigned char (:49); and Half in namespace NTypes and Twice outside it, both of
	#short (:59-71) (CleanupPlan3 R7).
	asCopy = MakeIntroduceTypedefCopy()
	szBanner = '\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n//////////////////////////////////////////////////////////////////////////\n'
	with open(os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Types.cpp'), 'a', newline='') as cFile:
		cFile.write(szBanner + 'int Length(const char* sz)\n{\n\tchar*\tszEnd;\n\tint*\tpiA, iB;\n\n\tszEnd = (char*)sz;\n\tpiA = &iB;\n\tiB = 0;\n\treturn (int)(szEnd - sz) + *piA;\n}\n' +
			szBanner + 'unsigned char Low(int iA)\n{\n\treturn (unsigned char)iA;\n}\n' +
			szBanner + 'namespace NTypes\n{\nshort Half(short sA)\n{\n\treturn sA / 2;\n}\n}\n\n\nshort Twice(short sA)\n{\n\treturn sA * 2;\n}\n')
	return asCopy


def MakeIntroduceTypedefOneLineCopy():
	#A copy of Input/IntroduceTypedef where Types.h has Head, a function template on one line whose body writes M*
	#(Types.h:50) (CleanupPlan3 R14).
	asCopy = MakeIntroduceTypedefCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	def Edit(szName, szOld, szNew):
		szPath = os.path.join(szFolder, szName)
		with open(szPath, newline='') as cFile:
			szText = cFile.read()
		assert szOld in szText
		with open(szPath, 'w', newline='') as cFile:
			cFile.write(szText.replace(szOld, szNew, 1))
	Edit('Types.h', '\n\n\n#endif', '\n\n\ntemplate<class M>\nM Head(M* p) { M* pHead = p; return *pHead; }\n\n\n#endif')
	return asCopy


def MakeIntroduceTypedefCopy():
	#A copy of Input/IntroduceTypedef (CList, a class template whose members' types name its parameter; CItems, which
	#writes CList<SItem> and unsigned long long several times), to introduce typedefs in.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'IntroduceTypedef')
	shutil.copytree(os.path.join(HERE, 'Input', 'IntroduceTypedef'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'IntroduceTypedef.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeInlineReturnsCopy():
	#A copy of Input/InlineReturns: functions that return before their ends (in ifs, loops, switches, by a macro) and a
	#use of each kind of each, and a main that prints what they all give, so that what is inlined can be built and
	#compared by hand.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'InlineReturns')
	shutil.copytree(os.path.join(HERE, 'Input', 'InlineReturns'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'InlineReturns.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeInlineFunctionCopy():
	#A copy of Input/InlineFunction (CPump, with functions that return an expression, have statements, and can't be
	#inlined each for its own reason; CSlot, a class template; Twice and Report, functions of no class), to inline
	#functions in.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'InlineFunction')
	shutil.copytree(os.path.join(HERE, 'Input', 'InlineFunction'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'InlineFunction.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeInlineFunctionMoreCopy():
	#A copy of Input/InlineFunction with Triple (statements and a variable of its own) called as the first statement of
	#UseTriple, which declares nothing (Pump.cpp:177); Twice called in a call of itself (UseNested, :187); and
	#operatorTwice and virtualScale, whose names only start with or hold a keyword, called in UseNamed (:217)
	#(CleanupPlan3 R4).
	asCopy = MakeInlineFunctionCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	szHeader = os.path.join(szFolder, 'Pump.h')
	with open(szHeader, newline='') as cFile:
		szText = cFile.read()
	szText = szText.replace('void\tReport(CPump* pcPump, int iWhat);\n', 'void\tReport(CPump* pcPump, int iWhat);\nint\t\tTriple(int iValue);\nint\t\toperatorTwice(int iA);\nint\t\tvirtualScale(int iA);\n')
	with open(szHeader, 'w', newline='') as cFile:
		cFile.write(szText)
	szBanner = '\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n//////////////////////////////////////////////////////////////////////////\n'
	with open(os.path.join(szFolder, 'Pump.cpp'), 'a', newline='') as cFile:
		cFile.write(szBanner + 'int Triple(int iValue)\n{\n\tint\tiResult;\n\n\tiResult = iValue * 3;\n\treturn iResult;\n}\n' +
			szBanner + 'int UseTriple(void)\n{\n\treturn Triple(4);\n}\n' +
			szBanner + 'int UseNested(int iA)\n{\n\treturn Twice(Twice(iA) + 1);\n}\n' +
			szBanner + 'int operatorTwice(int iA)\n{\n\treturn iA + iA;\n}\n' +
			szBanner + 'int virtualScale(int iA)\n{\n\treturn iA * 4;\n}\n' +
			szBanner + 'int UseNamed(int iA)\n{\n\treturn operatorTwice(iA) + virtualScale(iA);\n}\n')
	return asCopy


#The kernel Extract Superclass between a class and its base is checked on: CShape (Shape.h), CSquare, which derives from
#it, and CRoundedSquare, from CSquare (Shapes.h); Kernel.cpp uses them, so the kernel builds only if they compile.
EXTRACT_SHAPES = {
	'Shape.h': '#ifndef __SHAPE_H__\n#define __SHAPE_H__\n\n\nclass CShape\n{\nprotected:\n\tint\t\tmiX;\n\tint\t\tmiY;\n\npublic:\n'
	           '\tvoid\t\t\tInit(int iX, int iY);\n\tvirtual int\t\tArea(void) = 0;\n};\n\n\n#endif // __SHAPE_H__\n',
	'Shape.cpp': '#include "Shape.h"\n\n\nvoid CShape::Init(int iX, int iY)\n{\n\tmiX = iX;\n\tmiY = iY;\n}\n',
	'Shapes.h': '#ifndef __SHAPES_H__\n#define __SHAPES_H__\n#include "Shape.h"\n\n\nclass CSquare : public CShape\n{\nprotected:\n\tint\t\tmiSide;\n\npublic:\n'
	            '\tvoid\tInit(int iSide);\n\tint\t\tArea(void) override;\n\tint\t\tCorner(void);\n};\n\n\n'
	            'class CRoundedSquare : public CSquare\n{\npublic:\n\tint\t\tArea(void) override;\n};\n\n\n#endif // __SHAPES_H__\n',
	'Shapes.cpp': '#include "Shapes.h"\n\n\nvoid CSquare::Init(int iSide)\n{\n\tCShape::Init(0, 0);\n\tmiSide = iSide;\n}\n\n\n'
	              'int CSquare::Area(void)\n{\n\treturn miSide * miSide;\n}\n\n\nint CSquare::Corner(void)\n{\n\treturn miX + miSide;\n}\n\n\n'
	              'int CRoundedSquare::Area(void)\n{\n\treturn CSquare::Area() - 1;\n}\n'}
EXTRACT_KERNEL = ('#include "Shapes.h"\n\n\nint main(void)\n{\n\tCRoundedSquare\tcSquare;\n\tCShape*\t\t\tpcShape;\n\n'
                  '\tcSquare.Init(3);\n\tpcShape = &cSquare;\n\treturn pcShape->Area() + cSquare.Corner();\n}\n')


#The kernel Extract Superclass takes a class's bases on: SWidget, a struct, derives from Parts::CNamed (its public not
#written), CCounted (protected) and CSized (private, virtual), all in Bases.h.
EXTRACT_BASES = {
	'Bases.h': '#ifndef __BASES_H__\n#define __BASES_H__\n\n\nnamespace Parts\n{\n\tclass CNamed\n\t{\n\tprotected:\n\t\tint\t\tmiName;\n\n\tpublic:\n'
	           '\t\tint\t\tName(void) { return miName; }\n\t};\n}\n\n\nclass CCounted\n{\nprotected:\n\tint\t\tmiCount;\n};\n\n\n'
	           'class CSized\n{\nprotected:\n\tint\t\tmiSize;\n};\n\n\n#endif // __BASES_H__\n',
	'Widget.h': '#ifndef __WIDGET_H__\n#define __WIDGET_H__\n#include "Bases.h"\n\n\nstruct SWidget : Parts::CNamed, protected CCounted, private virtual CSized\n{\n'
	            '\tint\t\tmiOwn;\n\n\tvoid\tInit(void);\n\tint\t\tTotal(void);\n};\n\n\n#endif // __WIDGET_H__\n',
	'Widget.cpp': '#include "Widget.h"\n\n\nvoid SWidget::Init(void)\n{\n\tmiName = 1;\n\tmiCount = 2;\n\tmiSize = 3;\n\tmiOwn = 4;\n}\n\n\n'
	              'int SWidget::Total(void)\n{\n\treturn miName + miCount + miSize + miOwn;\n}\n'}
EXTRACT_BASES_KERNEL = ('#include "Widget.h"\n\n\nint main(void)\n{\n\tSWidget\tsWidget;\n\n'
                        '\tsWidget.Init();\n\treturn sWidget.Total() + sWidget.Name();\n}\n')


CHECKS = [
	('introduce-variable-all', dict(MakeIntroduceVariableCopy(), **{
		#Introduce Variable (Refactorings.txt, 5) for an expression written twice in a function: declared with the
		#function's declarations, its name in their column, assigned before the first statement that uses it, and both
		#occurrences replaced.  The caret is left on the assignment.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:66:29-66:40,edit:introduce:iDouble,edit:print,printdisklines:Calc.cpp'}),
		[r'^Introduce Variable: \[miScale \* 2\] is \[int\], named \[iScale\], 2 occurrences$', r'^Status: Introduced int iDouble = miScale \* 2: 2 occurrences replaced\.$',
		 r'Calc\.cpp \(focus\) line 67: \[\tiDouble = miScale \* 2;\]$',
		 r'^62\|\tint\t\tiResult;$', r'^63\|\tCCalc\*\tpcOther;$', r'^64\|\tint\t\tiDouble;$', r'^65\|$', r'^66\|\tpcOther = this;$', r'^67\|\tiDouble = miScale \* 2;$',
		 r'^68\|\tiResult = Scaled\(iExtra\) \+ iDouble;$', r'^71\|\t\tiResult \+= iDouble;$', r'^158 lines$'],
		[r"can't"]),
	('introduce-variable-one', dict(MakeIntroduceVariableCopy(), **{
		#The selected occurrence alone: the other is left as it is written.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:69:14-69:25,edit:introduceone:iDouble,printdisklines:Calc.cpp'}),
		[r'^Status: Introduced int iDouble = miScale \* 2: 1 occurrence replaced\.$',
		 r'^64\|\tint\t\tiDouble;$', r'^67\|\tiResult = Scaled\(iExtra\) \+ miScale \* 2;$', r'^70\|\t\tiDouble = miScale \* 2;$', r'^71\|\t\tiResult \+= iDouble;$'],
		[r"can't"]),
	('introduce-variable-declared-type', dict(MakeIntroduceVariableCopy(), **{
		#A call's type is what its function's declaration says it returns (uint32, not unsigned int), and its name is
		#from the function's.  The call on another object (pcOther->GetCount()) is another expression.  Used in an if's
		#condition and after it, it is assigned before the if.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:67:6-67:16,edit:introduce:uiCount,printdisklines:Calc.cpp'}),
		[r'^Introduce Variable: \[GetCount\(\)\] is \[uint32\], named \[uiCount\], 2 occurrences$', r'^Status: Introduced uint32 uiCount = GetCount\(\): 2 occurrences replaced\.$',
		 r'^64\|\tuint32\tuiCount;$', r'^67\|\tiResult = Scaled\(iExtra\) \+ miScale \* 2;$', r'^68\|\tuiCount = GetCount\(\);$', r'^69\|\tif \(uiCount > 4\)$',
		 r'^72\|\t\tiResult \+= pcOther->GetCount\(\);$', r'^76\|\treturn iResult \+ uiCount;$'],
		[r"can't"]),
	('introduce-variable-statement', dict(MakeIntroduceVariableCopy(), **{
		#A statement that is only the expression becomes the assignment.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:72:2-72:11,edit:introduce:szName,printdisklines:Calc.cpp'}),
		[r'^Introduce Variable: \[GetName\(\)\] is \[char\*\], named \[szName\], 1 occurrence$', r'^Status: Introduced char\* szName = GetName\(\): the statement is its assignment\.$',
		 r'^64\|\tchar\*\tszName;$', r'^73\|\tszName = GetName\(\);$', r'^74\|\tInit\(\);$', r'^157 lines$'],
		[r"can't"]),
	('introduce-variable-no-declarations', dict(MakeIntroduceVariableCopy(), **{
		#A function with no declarations gets them: the variable's, and a blank line.  Its type is the compiler's where
		#no declaration says it (uint32 + int).
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:84:13-84:27,edit:introduce:uiNext,printdisklines:Calc.cpp'}),
		[r'^Introduce Variable: \[GetCount\(\) \+ 1\] is \[unsigned int\], named \[uiCount\], 1 occurrence$',
		 r'^82\|void CCalc::Reset\(void\)$', r'^83\|\{$', r'^84\|\tunsigned int\tuiNext;$', r'^85\|$', r'^86\|\tuiNext = GetCount\(\) \+ 1;$', r'^87\|\tmuiCount = uiNext;$', r'^88\|\}$'],
		[r"can't"]),
	('introduce-variable-realign', dict(MakeIntroduceVariableCopy(), **{
		#A type longer than the declarations' column allows moves their names over to the new one's.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:98:17-98:27,edit:introduce:uiBig,printdisklines:Calc.cpp'}),
		[r'^Introduce Variable: \[BigValue\(\)\] is \[unsigned long long\], named \[uiBigValue\], 1 occurrence$',
		 r'^94\|\tint\t\t\t\t\tiResult;$', r'^95\|\tchar\*\t\t\t\tsz;$', r'^96\|\tunsigned long long\tuiBig;$', r'^97\|$', r'^98\|\tsz = GetName\(\);$', r'^99\|\tuiBig = BigValue\(\);$',
		 r'^100\|\tiResult = \(int\)uiBig \+ \(sz \? 1 : 0\);$'],
		[r"can't"]),
	('introduce-variable-template', dict(MakeIntroduceVariableCopy(), **{
		#In a template (Refactorings.txt, T3): the type is in the template's own words, M* for Top() whatever CStack is
		#instantiated with; what only the template's argument decides (Top()->miScale) is refused.  The header is parsed
		#in the unit that includes it.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.h',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:47:26-47:40,edit:introducible,edit:selecttext:47:26-47:31,edit:introduce:pTop,printdisklines:Calc.h'}),
		[r"^Introduce Variable: can't: its type depends on the template's arguments$",
		 r'^Introduce Variable: \[Top\(\)\] is \[M\*\], named \[pTop\], 1 occurrence$', r'^Status: Introduced M\* pTop = Top\(\): 1 occurrence replaced\.$',
		 r'^45\|\tint\tiResult;$', r'^46\|\tM\*\tpTop;$', r'^47\|$', r'^48\|\tpTop = Top\(\);$', r'^49\|\tiResult = miDepth \* 2 \+ pTop->miScale;$'],
		[r'CCalc\*']),
	('introduce-variable-refused', dict(MakeIntroduceVariableCopy(), **{
		#What can't be: an expression with no value; a selection that isn't one expression; no selection.  A name the
		#function uses is refused.  A variable's own name is an expression, and the places it is assigned aren't
		#occurrences of its value.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:introducible,edit:selecttext:73:2-73:8,edit:introducible,edit:selecttext:74:9-74:18,edit:introducible,edit:selecttext:74:9-74:16,edit:introducible,'
		         'edit:selecttext:66:29-66:40,edit:introduce:iExtra,edit:introduce:2bad,printdisklines:Calc.cpp'}),
		[r'^Introduce Variable: nothing is selected$', r"^Introduce Variable: can't: it has no value \(its type is void\)$", r"^Introduce Variable: can't: the selection isn't an expression$",
		 r'^Introduce Variable: \[iResult\] is \[int\], named \[iResult2\], 1 occurrence$',
		 r'^Status: Introduce Variable: The function uses that name already\.$', r"^Status: Introduce Variable: It isn't a name\.$", r'^156 lines$'],
		[r'^Status: Introduced']),
	('introduce-variable-undo', dict(MakeIntroduceVariableCopy(), **{
		#One undo takes all of it back: the declaration, the assignment and the occurrences.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:selecttext:66:29-66:40,edit:introduce:iDouble,edit:undo,edit:renamesearch:---s,edit:selecttext:72:2-72:11,edit:introduce:szName,printdisklines:Calc.cpp'}),
		[r'^Status: Introduced int iDouble', r'^62\|\tint\t\tiResult;$', r'^63\|\tCCalc\*\tpcOther;$', r'^64\|\tchar\*\tszName;$', r'^65\|$',
		 r'^67\|\tiResult = Scaled\(iExtra\) \+ miScale \* 2;$', r'^157 lines$'],
		[r'\|.*iDouble']),
	('introduce-variable-dialog', dict(MakeIntroduceVariableCopy(), **{
		#The dialog: the suggested name typed over, every occurrence replaced as its box says to start with.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:iTwice', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:selecttext:66:29-66:40,introducevariable,answered:1,printstatus'}),
		[r'^Dialog \[Introduce Variable\] answered OK$', r'^Status: Introduced int iTwice = miScale \* 2: 2 occurrences replaced\.$'],
		[r"can't"]),
	('introduce-variable-call', dict(MakeNamespacesCopy(), **{
		#The caret on a member function's name in its call: the call is offered, not the function it calls, which has
		#no type to declare a variable with.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '37:19', 'DEBUG': 'edit:introducecandidates'}),
		[r'^Expressions: pcPoint->Sum\(\) \| pcPoint->Sum\(\) \* giCount$'],
		[r'Sum \|']),
	('introduce-variable-choose', dict(MakeIntroduceVariableCopy(), **{
		#With nothing selected the expressions the caret is in are offered, the innermost first, in a popup under it;
		#the one chosen is selected and introduced.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp', 'CARET': '66:31', 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'edit:introducecandidates,introducevariable,edit:printpopup,edit:introducechoose:1,edit:printselection,edit:introducible'}),
		[r'^Expressions: miScale \| miScale \* 2 \| Scaled\(iExtra\) \+ miScale \* 2 \| iResult = Scaled\(iExtra\) \+ miScale \* 2$',
		 r'^Popup: Expressions \| miScale \| miScale \* 2 \| Scaled\(iExtra\) \+ miScale \* 2 \| iResult = Scaled\(iExtra\) \+ miScale \* 2$',
		 r'^Selection: \[miScale \* 2\] on line 66', r'^Introduce Variable: \[miScale \* 2\] is \[int\], named \[iScale\], 2 occurrences$'],
		[r"can't"]),
	('introduce-variable-warnings', dict(MakeIntroduceVariableCopy(), **{
		#What replacing every occurrence could change is found, and shown before all are replaced: something the
		#expression names is changed between its occurrences; the expression is a call.  Cancel in Problems Detected
		#introduces nothing; Continue replaces them all.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK|Cancel|OK|OK',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:122:11-122:20,edit:introducible,edit:selecttext:125:18-125:30,edit:introducible,edit:selecttext:122:11-122:20,introducevariable,answered:2,printstatus,'
				 'edit:selecttext:122:11-122:20,introducevariable,answered:4,printstatus'}),
		[r'^Introduce Variable: \[iBase \* 2\] is \[int\], named \[iBase2\], 2 occurrences$',
		 r'^  Replacing all: iBase, which the expression names, is changed at line 123, between its first occurrence and its last: they may not all be the same value\.$',
		 r'^Introduce Variable: \[Next\(&iStep\)\] is \[int\], named \[iNext\], 2 occurrences$',
		 r'^  Replacing all: The expression does something each time it is worked out \(a call, a \+\+ or an assignment\): one variable for every occurrence does it once\.$',
		 r'^Dialog \[Problems Detected\] answered Cancel$', r'^Status line: $', r'^Dialog \[Problems Detected\] answered OK$',
		 r'^Status: Introduced int iBase2 = iBase \* 2: 2 occurrences replaced\.$'],
		[]),
	('introduce-parameter-renamed', dict(MakeRecursiveSignatureCopy(), **{
		#Introduce Parameter where the definition names its parameter otherwise than the declaration: the expression
		#is the new parameter, and the parameter isn't renamed inside it (CleanupPlan3 R2: they overlapped, and were
		#written iScalediValue).
		'WAIT_INDEX': '1', 'OPEN': 'Paint.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:128:9-128:14,edit:introduceparameter:iScaled,printdisklines:Paint.h,printdisklines:Paint.cpp'}),
		[r'^Status: Introduced the parameter int iScaled', r'^128\|\treturn iScaled;$', r'^138\|\treturn Scale\(2, '],
		[r'iScaled[A-Za-z]', r'[A-Za-z]iScaled', r'overlap']),
	('extract-superclass-assembly', dict(MakeMoveAssemblyCopy(), **{
		#Extract Superclass where hand written assembly names the members that go: their labels get the new class.
		#CTun's base, CVat, is declared in Tun.h too, so CKettle goes there, between them (a header of its own
		#couldn't include CVat's), and Fill and Stir go to the end of Tun.cpp; Fill uses CVat's miSize.
		'WAIT_INDEX': '1', 'OPEN': 'Tun.h', 'CARET': '14:7',
		'DEBUG': 'edit:renamesearch:---s,edit:extractsuperclass:CKettle|miLevel;Fill();Stir(),printdisklines:TunW65C816.asm,printdisklines:Tun.h,printdisklines:Tun.cpp'}),
		[r'^Status: Extracted the superclass CKettle from CTun: 3 members, in Tun\.h and Tun\.cpp; 4 labels in assembly changed\.$',
		 r'^6\|\t\tlda CKettle_miLevel,x$', r'^7\|\t\tjsr _CKettle__Fill$', r'^8\|\t\tjsr _CKettle__Stir$', r'^9\|\t\tjsr _CTun__Drain__Fi$', r'^12\|\t\tjsr _CVat__Init$', r'^13\|\t\tjsr _CKettle__Fill$',
		 r'^5\|class CVat$', r'^14\|class CKettle : public CVat$', r'^17\|\tint\t\tmiLevel;$', r'^18\|\tvoid\tFill\(void\);$', r'^19\|\tvoid\tStir\(void\);$', r'^20\|\};$',
		 r'^23\|class CTun : public CKettle$', r'^33 lines$', r'^18\|void CTun::Drain\(int iBy\)$', r'^48\|void CKettle::Fill\(void\)$', r'^50\|\tmiLevel = miSize;$', r'^58\|void CKettle::Stir\(void\)$', r'^60 lines$'],
		[r'Kettle\.h', r'CTun::Fill', r'CTun::Stir']),
	('extract-template-assembly', dict(MakeTemplateAssemblyCopy(), **{
		#Extract Template Parameter from a class whose functions hand written assembly calls: they are the functions
		#of the template's instance afterwards, and their labels have its argument in them.
		#Remove Template Parameter takes the argument out of the labels again, and they follow the class back to the
		#name it had.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h', 'CARET': '9:3',
		'DEBUG': 'edit:renamesearch:---s,edit:extracttemplate:M:CTankTemplate,printdisklines:TankW65C816.asm,edit:caret:6:17,edit:removetemplateparameter,printdisklines:TankW65C816.asm,printdisklines:Tank.h'}),
		[r'^Status: Extracted the template parameter M from CGauge in CTank: .*; 2 labels in assembly changed\.$',
		 r'^6\|\t\tjsr _CTankTemplate__T_C6CGauge__Init__FPC6CGauge$', r'^7\|\t\tjsr _CTankTemplate__T_C6CGauge__Level$', r'^8\|\t\tjsr _CGauge__Read$',
		 r'^Status: Removed the template parameter M from CTankTemplate: .*  2 labels in assembly changed\.  It is CTank again, which was the class that was its name\.$',
		 r'^6\|\t\tjsr _CTank__Init__FPC6CGauge$', r'^7\|\t\tjsr _CTank__Level$', r'^8\|\t\tjsr _CGauge__Read$', r'^6\|class CTank$'],
		[]),
	('extract-class-one-line-init', dict(MakeMoveMembersOneLineCopy(), **{
		#Extract Class where Init is on one line: its call of the new field's Init goes on a line of its own inside it
		#(CleanupPlan3 R14: it went before the line, outside the function).
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'CARET': '12:8',
		'DEBUG': 'edit:renamesearch:---s,edit:extractclass:CGauge|mcGauge|miLevel,printdisklines:Drum.cpp'}),
		[r'^\d+\|void CDrum::Init\(int iVolume\) \{ CVessel::Init\(iVolume\);$', r'^\d+\|\tmcGauge\.Init\(\);$', r'^\d+\|\tmcGauge\.miLevel = 0; \}$'],
		[r'^\d+\|mcGauge\.Init']),
	('inline-variable', dict(MakeInlineVariableCopy(), **{
		#Inline Variable: iSum is declared at the top of its function and given its value by one statement; both go,
		#and its value is written where it was used, in parentheses where the expression would take it apart
		#(iSum * 2).  Then iResult, from a use of it: its value is a call, used once.
		'WAIT_INDEX': '1', 'OPEN': 'Flow.cpp', 'CARET': '10:6',
		'DEBUG': 'edit:renamesearch:---s,edit:inlinable,edit:inlinevariable,edit:caret:13:10,edit:inlinevariable,printdisklines:Flow.cpp'}),
		[r'^Inline Variable: iSum = \[iA \+ iB\], 2 uses, 1 in parentheses, assigned by a statement$', r'^Status: Inlined iSum: 2 uses\.$',
		 r'^Inline Variable: iResult = \[\(iA \+ iB\) \* 2 \+ Scale\(iA \+ iB\)\], 1 uses, 0 in parentheses, assigned by a statement$', r'^Status: Inlined iResult: 1 use\.$',
		 r'^8\|int FlowSum\(int iA, int iB\)$', r'^9\|\{$', r'^10\|\treturn \(iA \+ iB\) \* 2 \+ Scale\(iA \+ iB\);$', r'^11\|\}$', r'^12\|$', r'^13\|$', r'^14\|/{74}$'],
		[r'^Conflict']),
	('inline-constant', dict(MakeInlineVariableCopy(), **{
		#Inline for a constant of a file or a class: its value takes the place of every use, in whatever file, in
		#parentheses where it needs them, and its declaration goes; from a use, that use alone can be, the constant
		#staying.  One whose value names a variable that isn't const isn't a constant.
		'WAIT_INDEX': '1', 'OPEN': 'Limits.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:8:12,edit:inlinableconstant,edit:open:Limits.cpp,edit:caret:13:46,edit:inlineconstant:this,'
				 'edit:open:Limits.h,edit:caret:6:12,edit:inlineconstant,edit:caret:5:12,edit:inlineconstant,printdisklines:Limits.h,printdisklines:Limits.cpp'}),
		[r"^Inline Constant: giLive can't be: its value names giCount, which isn't a constant \(Limits\.h line 8\)$",
		 r'^Inline Constant: miDepth = \[4\], 2 uses in 2 files, 1 declaration, the caret on a use$', r'^Status: Inlined miDepth = 4: 1 use; the constant stays\.$',
		 r'^Inline Constant: giSpare = \[giMostUnits \* 2 \+ 1\], 1 use in 1 file, 1 declaration$', r'^Status: Inlined giSpare = giMostUnits \* 2 \+ 1: 1 use, and the constant is taken out\.$',
		 r'^Inline Constant: giMostUnits = \[8\], 3 uses in 1 file, 1 declaration$', r'^Status: Inlined giMostUnits = 8: 3 uses, and the constant is taken out\.$',
		 r'^5\|int\t\t\tgiCount = 0;$', r'^6\|const int\tgiLive = giCount \+ 1;$', r'^12\|\tstatic const int\tmiDepth = 4;$', r'^18 lines$',
		 r'^10\|\tint\taiUnits\[8\];$', r'^12\|\taiUnits\[0\] = 8 \* iScale;$', r'^13\|\treturn aiUnits\[0\] \+ \(8 \* 2 \+ 1\) \* 3 \+ 4 \+ giLive;$'],
		[]),
	('inline-variable-conflicts', dict(MakeInlineVariableCopy(), **{
		#What stands in the way: a value that is a call and would be made twice; a variable the value reads that is
		#changed before the use.  Nothing is inlined until it is asked for all the same.  A call used once is inlined
		#without a word.
		'WAIT_INDEX': '1', 'OPEN': 'Flow.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:25:6,edit:inlinevariable,edit:caret:39:6,edit:inlinevariable,edit:caret:26:6,edit:inlinevariable,edit:caret:25:6,edit:inlinevariable:anyway,printdisklines:Flow.cpp'}),
		[r'^Inline Variable: iScaled = \[Scale\(iA\)\], 2 uses, 0 in parentheses, given by its declaration$', r'^Conflict: Its value does something \(a call, an assignment\), which would be done 2 times\.$',
		 r'^Inline Variable: iFirst = \[iA \* 2\], 1 uses, 0 in parentheses, assigned by a statement$', r'^Conflict: iA, which its value reads, is changed at line 45, before iFirst is last used\.$',
		 r'^Inline Variable: iOnce = \[Scale\(iA \+ 1\)\], 1 uses, 0 in parentheses, given by its declaration$', r'^Status: Inlined iOnce: 1 use\.$', r'^Status: Inlined iScaled: 2 uses\.$',
		 r'^23\|int FlowCall\(int iA\)$', r'^24\|\{$', r'^25\|\treturn Scale\(iA\) \+ Scale\(iA\) \+ Scale\(iA \+ 1\);$', r'^26\|\}$'],
		[r'Inlined iFirst']),
	('inline-variable-if-statement', dict(MakeInlineVariableMoreCopy(), **{
		#Inline Variable where the one assignment is an if's statement: it doesn't always run, so it can't be (CleanupPlan3
		#R5: it was inlined as if it always ran, and deleting it gave the if the next statement, return Scale(5)).
		'WAIT_INDEX': '1', 'OPEN': 'Flow.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:94:6,edit:inlinevariable,printdisklines:Flow.cpp'}),
		[r"it is given its value in a statement that doesn't always run", r'^96\|\tif \(bReady\)$', r'^97\|\t\tiX = 5;$', r'^98\|\treturn Scale\(iX\);$'],
		[r'^Status: Inlined iX', r'Scale\(5\)']),
	('inline-variable-unary', dict(MakeInlineVariableMoreCopy(), **{
		#Inline Variable of unary values under another operator: bracketed, or - -iA would be --iA and /*p a comment
		#(CleanupPlan3 R5).
		'WAIT_INDEX': '1', 'OPEN': 'Flow.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:109:6,edit:inlinevariable,edit:caret:108:6,edit:inlinevariable,printdisklines:Flow.cpp'}),
		[r'^Status: Inlined iV: 1 use\.$', r'^Status: Inlined iNeg: 1 use\.$', r'^108\|\tint\tiB;$', r'^110\|\tiB = -\(-iA\);$', r'^111\|\treturn iB/\(\*piB\);$'],
		[r'--iA', r'/\*piB']),
	('inline-variable-loop', dict(MakeInlineVariableMoreCopy(), **{
		#Inline Variable of a call used once, in a loop: it would be made each time the loop runs (CleanupPlan3 R5: uses
		#were counted, not how often they run).
		'WAIT_INDEX': '1', 'OPEN': 'Flow.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:123:6,edit:inlinevariable,printdisklines:Flow.cpp'}),
		[r'^Conflict: Its value does something \(a call, an assignment\), which would be done each time the loop at line 128 runs\.$', r'^123\|\tint\tiOnce = Scale\(iA\);$'],
		[r'^Status: Inlined iOnce']),
	('inline-variable-refused', dict(MakeInlineVariableCopy(), **{
		#What can't be inlined, and why (the compiler says how each is changed).
		'WAIT_INDEX': '1', 'OPEN': 'Flow.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:38:6,edit:inlinevariable,edit:caret:57:7,edit:inlinevariable,edit:caret:58:7,edit:inlinevariable,edit:caret:59:7,edit:inlinevariable,'
		         'edit:caret:60:7,edit:inlinevariable,edit:caret:61:7,edit:inlinevariable,edit:caret:8:6,edit:inlinevariable,edit:caret:8:18,edit:inlinevariable,printdisklines:Flow.cpp'}),
		[r"^Inline Variable: iCount can't be inlined: it is changed \(assigned in an expression, \+\+, \+=\) at line 43$", r"^Inline Variable: iX can't be inlined: it is declared with others in one declaration$",
		 r"^Inline Variable: iTaken can't be inlined: its address is taken at line 67$", r"^Inline Variable: iTwice can't be inlined: it is assigned more than once: again at line 69$",
		 r"^Inline Variable: iLate can't be inlined: it is given its value in a block that this use is outside: the use at line 74$", r"^Inline Variable: iNever can't be inlined: it is never given a value$",
		 r'^Inline Variable: no variable$', r'^85 lines$'],
		[r'^Status: Inlined']),
	('inline-variable-dialog', dict(MakeInlineVariableCopy(), **{
		#Ctrl+Alt+N's command: Problems Detected if anything is in the way (Cancel inlines nothing), and the status
		#line says why a variable can't be inlined.
		'WAIT_INDEX': '1', 'OPEN': 'Flow.cpp', 'CARET': '25:6', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'inlinevariable,answered:1,printstatus,edit:caret:38:6,inlinevariable,printstatus,edit:caret:26:6,inlinevariable,printstatus,edit:undo,printdisklines:Flow.cpp'}),
		[r'^Dialog \[Problems Detected\] answered Cancel$', r"^Status: Can't inline iCount: it is changed \(assigned in an expression, \+\+, \+=\) at line 43\.$", r'^Status: Inlined iOnce: 1 use\.$'],
		[r'Inlined iScaled']),
	('introduce-kinds', dict(MakeIntroduceVariableCopy(), **{
		#What the selection can be introduced as, and the name suggested for each: a field's with m before the
		#variable's, a constant's in capitals.  A call with the function's parameter can't be a constant, and a
		#member (Scaled is one) can't be passed by a call; a number can be anything.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:selecttext:66:12-66:26,edit:introduciblekinds,edit:selecttext:66:29-66:40,edit:introduciblekinds,edit:selecttext:67:19-67:20,edit:introduciblekinds'}),
		[r'^Introduce Field: miScaled$', r"^Introduce Constant: SCALED, can't be: the expression isn't a constant: it names a variable or does something$",
		 r"^Introduce Parameter: iScaled, can't be: the expression uses its class's members, which a call of the function names another way$",
		 r'^Introduce Field: miScale$', r"^Introduce Parameter: iScale, can't be: the expression uses its class's members, which a call of the function names another way$",
		 r'^Introduce Field: miValue$', r'^Introduce Constant: VALUE$', r'^Introduce Parameter: iValue$'],
		[]),
	('introduce-field', dict(MakeIntroduceVariableCopy(), **{
		#Introduce Field: the expression becomes a field of the function's class, declared after the class's last
		#field and lined up with it, in the header; it is assigned before the first statement that uses it, and both
		#occurrences are replaced.  A name the class has is refused.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:66:29-66:40,edit:introducefield:,edit:introducefield:muiCount,edit:introducefield:miDouble,printdisklines:Calc.h,printdisklines:Calc.cpp'}),
		[r'^Status: Introduce Variable: The function uses that name already\.$', r'^Status: Introduce Variable: The class has that name already\.$',
		 r'^Status: Introduced the field int miDouble = miScale \* 2: 2 occurrences replaced\.$',
		 r'^13\|\tchar\*\tmszName;$', r'^14\|\tint\t\tmiDouble;$', r'^15\|$', r'^16\|\tvoid\t\t\t\tInit\(void\);$',
		 r'^62\|\tint\t\tiResult;$', r'^63\|\tCCalc\*\tpcOther;$', r'^64\|$', r'^65\|\tpcOther = this;$', r'^66\|\tmiDouble = miScale \* 2;$', r'^67\|\tiResult = Scaled\(iExtra\) \+ miDouble;$',
		 r'^70\|\t\tiResult \+= miDouble;$'],
		[]),
	('introduce-field-init', dict(MakeIntroduceVariableCopy(), **{
		#Introduce Field with "Assign it in Init" (question 31): the field is declared as introduce-field's is, its
		#assignment goes at the end of CCalc::Init, and the occurrences are replaced with no assignment before them.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:66:29-66:40,edit:introducefieldinit:miDouble,printdisklines:Calc.h,printdisklines:Calc.cpp'}),
		[r'^Status: Introduced the field int miDouble = miScale \* 2: 2 occurrences replaced\.$', r'^14\|\tint\t\tmiDouble;$',
		 r'^8\|void CCalc::Init\(void\)$', r'^12\|\tmszName = 0;$', r'^13\|\tmiDouble = miScale \* 2;$', r'^14\|\}$',
		 r'^66\|\tpcOther = this;$', r'^67\|\tiResult = Scaled\(iExtra\) \+ miDouble;$', r'^70\|\t\tiResult \+= miDouble;$'],
		[r'^\d+\|\tmiDouble = miScale \* 2;\n.*iResult = Scaled']),
	('introduce-field-init-dialog', dict(MakeIntroduceVariableCopy(), **{
		#Introduce Field's dialog offers "Assign it in Init" for an expression that names nothing of the function's own,
		#in a class that has an Init: ticked, the field is assigned there.  The keys: the name, then the two ticks
		#(Replace all, then Assign it in Init).
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp', 'DIALOG_KEYS': 'type:miDouble,tab,tab,space', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:66:29-66:40,command:Refactor.IntroduceField,answered:1,printstatus,edit:saveall,printdisklines:Calc.cpp'}),
		[r'^Dialog \[Introduce Field\] answered OK$', r'^Status: Introduced the field int miDouble = miScale \* 2: 2 occurrences replaced\.$',
		 r'^13\|\tmiDouble = miScale \* 2;$', r'^14\|\}$', r'^67\|\tiResult = Scaled\(iExtra\) \+ miDouble;$'],
		[]),
	('introduce-constant', dict(MakeIntroduceVariableCopy(), **{
		#Introduce Constant: a number becomes a #define after the file's #include, two blank lines from it, and each
		#place it is written in the function its name; a second goes under the first.  An expression of more than one
		#thing is in parentheses.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:66:39-66:40,edit:introduceconstant:DOUBLE,edit:selecttext:70:19-70:20,edit:introduceconstant:,'
		         'edit:selecttext:109:29-109:38,edit:introduceconstant:CHOICE,printdisklines:Calc.cpp'}),
		[r'^Status: Introduced the constant DOUBLE = 2: 2 occurrences replaced\.$', r'^Status: Introduced the constant VALUE = 4: 1 occurrence replaced\.$',
		 r'^1\|#include "Calc\.h"$', r'^2\|$', r'^3\|$', r'^4\|#define DOUBLE\t2$', r'^5\|#define VALUE\t4$', r'^6\|',
		 r'\tiResult = Scaled\(iExtra\) \+ miScale \* DOUBLE;$', r'\tif \(GetCount\(\) > VALUE\)$', r'\t\tiResult \+= miScale \* DOUBLE;$'],
		[]),
	('introduce-variable-in-declaration', dict(MakeIntroduceVariableMoreCopy(), **{
		#Introduce Variable of an expression in the value of a declaration at the body's start: declared with its value
		#before that declaration (CleanupPlan3 R8: it was declared after it, and assigned before it).
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:165:13-165:20,edit:introduce:iProduct,printdisklines:Calc.cpp'}),
		[r'^165\|\tint\tiProduct = iA \* iB;$', r'^166\|\tint\tiSum = iProduct \+ 1;$', r'^167\|\tint\tiOther;$', r'^168\|$', r'^169\|\tiOther = iSum;$'],
		[r'^\d+\|\tiProduct = ', r'overlap']),
	('introduce-variable-case', dict(MakeIntroduceVariableMoreCopy(), **{
		#Introduce Variable under a case label: assigned after the label, where it runs (CleanupPlan3 R8: it was assigned
		#before the label, where it never ran).
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:182:10-182:16,edit:introduce:iSeven,printdisklines:Calc.cpp'}),
		[r'^\d+\|\tcase 1:$', r'^\d+\|\t\tiSeven = iA \* 7;$', r'^\d+\|\t\treturn iSeven;$'],
		[r'^\d+\|\tiSeven = iA \* 7;$']),
	('introduce-variable-cast', dict(MakeIntroduceVariableMoreCopy(), **{
		#Introduce Variable in a cast's brackets: they stay, a template's > not being an operator (CleanupPlan3 R8: they
		#were taken, giving static_cast<int>fDouble).
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:194:26-194:34,edit:introduce:fDouble,printdisklines:Calc.cpp'}),
		[r'^\d+\|\treturn static_cast<int>\(fDouble\);$'],
		[r'>fDouble']),
	('introduce-constant-brackets', dict(MakeIntroduceVariableMoreCopy(), **{
		#Introduce Constant of (3 + 4) * 2: more than one thing though it starts with a bracket, so its #define is
		#bracketed; and an expression over two lines (Long's, three lines down after SEVENS's #define) is one line in
		#its #define (CleanupPlan3 R8).
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:204:16-204:27,edit:introduceconstant:SEVENS,edit:selecttext:217:14-218:5,edit:introduceconstant:THREE,printdisklines:Calc.cpp'}),
		[r'^\d+\|#define SEVENS\t\(\(3 \+ 4\) \* 2\)$', r'^\d+\|#define THREE\t\(1 \+ 2\)$', r'^\d+\|\treturn 100 / SEVENS \+ iA;$', r'^\d+\|\treturn iA \+ THREE;$'],
		[r'#define SEVENS\t\(3']),
	('introduce-constant-define-taken', dict(MakeIntroduceVariableMoreCopy(), **{
		#Introduce Constant with the name of a #define: refused, the index knowing no macros (CleanupPlan3 R8: a second
		##define of __CALC_H__ was written).
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:204:16-204:27,edit:introduceconstant:__CALC_H__,printdisklines:Calc.cpp'}),
		[r'A #define has that name already\.'],
		[r'^Status: Introduced the constant', r'^\d+\|#define __CALC_H__']),
	('introduce-constant-byte-order-mark', dict(MakeIntroduceVariableMoreCopy(), **{
		#Introduce Constant in a file with a byte order mark and no #include: the #define goes after the mark (printed
		#as one character or three) (CleanupPlan3 R8: it went before it).
		'WAIT_INDEX': '1', 'OPEN': 'Bom.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:3:14-3:15,edit:introduceconstant:SEVEN,printdisklines:Bom.cpp'}),
		[r'^Status: Introduced the constant SEVEN = 7', r'^1\|.{1,3}#define SEVEN\t7$'],
		[r'^1\|#define', r'^\d+\|.+int Bom']),
	('introduce-field-one-line-init', dict(MakeIntroduceVariableOneLineCopy(), **{
		#Introduce Field assigned in an Init on one line: the assignment goes on a line of its own before its }, and a
		#local in a one-line body is refused (CleanupPlan3 R14: the assignment went before the line, and a local's
		#declaration and assignment outside the function).
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:8:50-8:51,edit:introduce:iOne,edit:selecttext:61:29-61:40,edit:introducefieldinit:miDouble,printdisklines:Calc.cpp'}),
		[r"the function's body is on its \{ line", r'^8\|void CCalc::Init\(void\) \{ muiCount = 0; miScale = 1; mszName = 0;$', r'^9\|\tmiDouble = ', r'^10\|\}$'],
		[r'^\d+\|miDouble =']),
	('introduce-constant-file', dict(MakeIntroduceVariableCopy(), **{
		#Introduce Constant for every occurrence in the file, when that is asked for: the number is in more functions
		#than the one it is selected in.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:122:19-122:20,edit:introduceconstantfile:TWICE,printstatus,printdisklines:Calc.cpp'}),
		[r'^Introduce Constant: 2 in the function, 4 in the file$', r'^Status: Introduced the constant TWICE = 2: 4 occurrences replaced\.$',
		 r'^4\|#define TWICE\t2$', r'^69\|\tiResult = Scaled\(iExtra\) \+ miScale \* TWICE;$', r'^72\|\t\tiResult \+= miScale \* TWICE;$',
		 r'^125\|\tiTotal = iBase \* TWICE;$', r'^127\|\tiTotal \+= iBase \* TWICE;$'],
		[]),
	('introduce-parameter', dict(MakeIntroduceVariableCopy(), **{
		#Introduce Parameter: the number becomes a parameter of its function, added last where the class declares it
		#and where it is defined (Change Signature), every call passes the number, and in the function it is the
		#parameter's name; all one undo.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:67:19-67:20,edit:introduceparameter:iLimit,printdisklines:Calc.h,printdisklines:Calc.cpp,printdisklines:Main.cpp,'
		         'edit:undoall,edit:undoall,edit:saveall,printdisklines:Calc.h'}),
		[r'^Status: Introduced the parameter int iLimit = 4: 1 occurrence replaced\.$',
		 r'^20\|\tint\t\t\t\t\tTotal\(int iExtra, int iLimit\);$', r'^60\|int CCalc::Total\(int iExtra, int iLimit\)$', r'^67\|\tif \(GetCount\(\) > iLimit\)$',
		 r'^12\|\treturn cCalc\.Total\(2, 4\) \+ cStack\.Depth\(\);$', r'^20\|\tint\t\t\t\t\tTotal\(int iExtra\);$'],
		[r'^Conflict']),
	('introduce-parameter-replace', dict(MakeIntroduceVariableCopy(), **{
		#Introduce Parameter of an expression of the function's parameters (question 32): each call passes the
		#expression with its arguments in their places (bracketed if they are more than a name: (pcCalc + 1)), and
		#pcCalc, which the expression was all the uses of, goes; the brackets round the expression go with it.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:135:10-135:29,edit:introduceparameter:iScale,printdisklines:Calc.cpp'}),
		[r'^Status: Introduced the parameter int iScale = pcCalc->miScale \+ 7: 1 occurrence replaced, and pcCalc removed\.$',
		 r'^133\|int Area\(int iWidth, int iScale\)$', r'^135\|\treturn iScale \* iWidth;$',
		 r'^155\|\treturn Area\(3, pcCalc->miScale \+ 7\) \+ Area\(i, \(pcCalc \+ 1\)->miScale \+ 7\) \+ Wide\(Next\(&i\)\);$'],
		[r'Problems Detected']),
	('introduce-parameter-keep', dict(MakeIntroduceVariableCopy(), **{
		#With "Remove the parameters only it uses" not ticked, pcCalc stays and the calls pass both.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:135:10-135:29,edit:introduceparameterkeep:iScale,printdisklines:Calc.cpp'}),
		[r'^Status: Introduced the parameter int iScale = pcCalc->miScale \+ 7: 1 occurrence replaced\.$',
		 r'^133\|int Area\(CCalc\* pcCalc, int iWidth, int iScale\)$',
		 r'^155\|\treturn Area\(pcCalc, 3, pcCalc->miScale \+ 7\) \+ Area\(pcCalc \+ 1, i, \(pcCalc \+ 1\)->miScale \+ 7\) \+ Wide\(Next\(&i\)\);$'],
		[]),
	('introduce-parameter-refused', dict(MakeIntroduceVariableCopy(), **{
		#Refused: a call's argument that does something would be worked out twice (iWidth is in the expression twice);
		#and the function changes iBase, so no call can give what iBase * 2 is where it is.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:145:9-145:24,edit:introduceparameter:iSquare,edit:selecttext:122:11-122:20,edit:introduceparameter:iDouble,printdisklines:Calc.cpp'}),
		[r"^Status: Can't introduce it: a call's argument for iWidth \(Next\(&i\)\) does something, and would be worked out more than once\.$",
		 r"^Status: Can't introduce it: the function changes iBase, so a call can't give what the expression is there\.$",
		 r'^118\|int Drift\(int iBase, int iStep\)$', r'^143\|int Wide\(int iWidth\)$'],
		[]),
	('introduce-constant-dialog', dict(MakeIntroduceVariableCopy(), **{
		#The dialog for a kind (Ctrl+Alt+C's): its title and the name it suggests; and the status line says why a
		#selection can't be one.
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:selecttext:67:19-67:20,introduceconstant,answered:1,printstatus,edit:selecttext:69:29-69:36,introduceconstant,printstatus'}),
		[r'^Dialog \[Introduce Constant\] answered OK$', r'^Status: Introduced the constant VALUE = 4: 1 occurrence replaced\.$',
		 r"^Status: Can't introduce it: the expression isn't a constant: it names a variable or does something\.$"],
		[]),
	('introduce-parameter-dialog', dict(MakeIntroduceVariableCopy(), **{
		#Introduce Parameter's and Introduce Field's dialogs, as Introduce Constant's: the parameter takes the name
		#suggested, the field one typed (the one suggested is taken).
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': '|type:miTwice', 'DIALOG_ANSWER': 'OK|OK',
		'DEBUG': 'edit:selecttext:67:19-67:20,introduceparameter,answered:1,printstatus,edit:selecttext:69:14-69:25,introducefield,answered:2,printstatus'}),
		[r'^Dialog \[Introduce Parameter\] answered OK$', r'^Status: Introduced the parameter int iValue = 4: 1 occurrence replaced\.$',
		 r'^Dialog \[Introduce Field\] answered OK$', r'^Status: Introduced the field int miTwice = miScale \* 2: 2 occurrences replaced\.$'],
		[]),
	('introduce-typedef', dict(MakeIntroduceTypedefCopy(), **{
		#Introduce Typedef: CList<SItem> is written three times in the header.  The typedef goes two blank lines
		#before the class that first writes it (and the comment over that), written as typedefs are here, and each
		#place becomes its name, what was lined up after it staying in its column.
		'WAIT_INDEX': '1', 'OPEN': 'Types.h',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:41:2-41:14,edit:typedef:SItem,edit:typedef:CItemList,printdisklines:Types.h'}),
		[r'^Introduce Typedef: \[CList<SItem>\], 3 places, in the file$', r'^Status: Introduce Typedef: The file uses that name already\.$',
		 r'^Status: Introduced typedef CList<SItem> CItemList: 3 places replaced\.$',
		 r'^34\|\};$', r'^35\|$', r'^36\|$', r'^37\|typedef CList<SItem>\tCItemList;$', r'^38\|$', r'^39\|$', r'^40\|//The items of a thing\.$', r'^41\|class CItems$',
		 r'^44\|\tCItemList\t\t\tmcItems;$', r'^45\|\tunsigned long long\tmulTotal;$', r'^47\|\tCItemList\*\t\t\tGetItems\(void\);$', r'^48\|\tunsigned long long\tTotal\(CItemList\* pcOther\);$'],
		[]),
	('introduce-typedef-keywords', dict(MakeIntroduceTypedefCopy(), **{
		#A type of keywords, in a source file: what a function returns, a variable's type and a cast; the typedef goes
		#before the function that first writes it, over its comment.  The selected place alone can be replaced.
		'WAIT_INDEX': '1', 'OPEN': 'Types.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:20:2-20:20,edit:typedef:uint64,printdisklines:Types.cpp,edit:undo,edit:selecttext:20:2-20:20,edit:typedefone:ulong,printdisklines:Types.cpp'}),
		[r'^Introduce Typedef: \[unsigned long long\], 3 places, in the file$', r'^Status: Introduced typedef unsigned long long uint64: 3 places replaced\.$',
		 r'^11\|\}$', r'^12\|$', r'^13\|$', r'^14\|typedef unsigned long long\tuint64;$', r'^15\|$', r'^16\|$', r'^17\|/{74}$', r'^21\|uint64 CItems::Total\(CList<SItem>\* pcOther\)$',
		 r'^23\|\tuint64\t\t\t\tulResult;$', r'^24\|\tCList<SItem>\*\t\tpcItems;$', r'^27\|\tulResult = \(uint64\)pcItems->miCount;$',
		 r'^Status: Introduced typedef unsigned long long ulong: 1 place replaced\.$', r'^14\|typedef unsigned long long\tulong;$',
		 r'^21\|unsigned long long CItems::Total\(CList<SItem>\* pcOther\)$', r'^23\|\tulong\t\t\t\tulResult;$', r'^27\|\tulResult = \(unsigned long long\)pcItems->miCount;$'],
		[]),
	('introduce-typedef-template', dict(MakeIntroduceTypedefCopy(), **{
		#A type that names a template's parameter is named where the parameter is.  In the class template: a member
		#typedef at the top of the class (question 34), and the places in the class.  In a function of the template
		#outside the class: the function's own, at the start of its body.
		'WAIT_INDEX': '1', 'OPEN': 'Types.h',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:24:2-24:4,edit:typedef:PLast,edit:selecttext:9:2-9:4,edit:typedef:PItem,printdisklines:Types.h'}),
		[r'^Introduce Typedef: \[M\*\], 1 place, in its function$', r'^Status: Introduced typedef M\* PLast: 1 place replaced\.$',
		 r'^Introduce Typedef: \[M\*\], 3 places, in its class$', r'^Status: Introduced typedef M\* PItem: 3 places replaced\.$',
		 r'^8\|public:$', r'^9\|\ttypedef M\*\tPItem;$', r'^10\|\tPItem\tmpFirst;$', r'^11\|\tint\t\tmiCount;$', r'^13\|\tPItem\tGet\(int iIndex\) \{ return mpFirst; \}$', r'^14\|\tPItem\tLast\(void\);$',
		 r'^23\|M\* CList<M>::Last\(void\)$', r'^24\|\{$', r'^25\|\ttypedef M\*\tPLast;$', r'^26\|\tPLast\tpLast;$'],
		[]),
	('introduce-typedef-const-pointer', dict(MakeIntroduceTypedefMoreCopy(), **{
		#Introduce Typedef of char*: after const it is a pointer to const, which a name for char* can't be, so that place
		#stays (CleanupPlan3 R7: it became const PChar sz, a const pointer).
		'WAIT_INDEX': '1', 'OPEN': 'Types.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:35:2-35:7,edit:typedef:PChar,printdisklines:Types.cpp'}),
		[r'^Status: Introduced typedef char\* PChar: 2 places replaced\.$', r'^\d+\|int Length\(const char\* sz\)$', r'^\d+\|\tPChar\tszEnd;$', r'^\d+\|\tszEnd = \(PChar\)sz;$'],
		[r'const PChar']),
	('introduce-typedef-several-declarators', dict(MakeIntroduceTypedefMoreCopy(), **{
		#Introduce Typedef of int* in int* piA, iB: a name for int* there would make iB a pointer too (CleanupPlan3 R7).
		'WAIT_INDEX': '1', 'OPEN': 'Types.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:36:2-36:6,edit:typedef:PInt,printdisklines:Types.cpp'}),
		[r"a pointer type of a declaration of several names", r'^36\|\tint\*\tpiA, iB;$'],
		[r'PInt']),
	('introduce-typedef-longer-type', dict(MakeIntroduceTypedefMoreCopy(), **{
		#Introduce Typedef of unsigned, selected in unsigned char: it is a part of a longer type (CleanupPlan3 R7: another
		#place was replaced, giving UByte char).
		'WAIT_INDEX': '1', 'OPEN': 'Types.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:49:1-49:9,edit:typedef:UByte,printdisklines:Types.cpp'}),
		[r"it is a part of a longer type", r'^49\|unsigned char Low\(int iA\)$', r'^51\|\treturn \(unsigned char\)iA;$'],
		[r'UByte']),
	('introduce-typedef-namespaces', dict(MakeIntroduceTypedefMoreCopy(), **{
		#Introduce Typedef of short, first written in a namespace and then outside it: the typedef goes before the
		#namespace, where every place sees it (CleanupPlan3 R7: it went in the namespace).
		'WAIT_INDEX': '1', 'OPEN': 'Types.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:61:1-61:6,edit:typedef:Short16,printdisklines:Types.cpp'}),
		[r'^Status: Introduced typedef short Short16: 4 places replaced\.$', r'^\d+\|typedef short\tShort16;$', r'^\d+\|namespace NTypes$', r'^\d+\|Short16 Half\(Short16 sA\)$',
		 r'^\d+\|Short16 Twice\(Short16 sA\)$'],
		[]),
	('introduce-typedef-template-uses', dict(MakeIntroduceTypedefCopy(), **{
		#A class template's typedef of a type its leading typedefs write: before them, as they are written with it now
		#(CleanupPlan3 R7: it went after them, after the typedef that uses it).
		'WAIT_INDEX': '1', 'OPEN': 'Types.h',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:9:2-9:4,edit:typedef:PItem,edit:selecttext:9:10-9:11,edit:typedef:TItem,printdisklines:Types.h'}),
		[r'^Status: Introduced typedef M TItem: ', r'^8\|public:$', r'^9\|\ttypedef M\tTItem;$', r'^10\|\ttypedef TItem\*\tPItem;$'],
		[]),
	('introduce-typedef-one-line-body', dict(MakeIntroduceTypedefOneLineCopy(), **{
		#Introduce Typedef in a function template on one line: the line is broken after its {, the typedef on a line of
		#its own at the body's start (CleanupPlan3 R14: it went after the function).
		'WAIT_INDEX': '1', 'OPEN': 'Types.h',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:50:16-50:18,edit:typedefone:PItem,printdisklines:Types.h'}),
		[r'^Status: Introduced typedef M\* PItem', r'^\d+\|M Head\(M\* p\) \{$', r'^\d+\|\ttypedef M\*\tPItem;$', r'^\d+\|\tPItem pHead = p; return \*pHead; \}$'],
		[]),
	('introduce-typedef-template-top', dict(MakeIntroduceTypedefCopy(), **{
		#A class template's typedef goes at the top of the class, after the access that starts it, even where the
		#member that first uses it is further down (Last), and a second goes after the first.
		'WAIT_INDEX': '1', 'OPEN': 'Types.h',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:13:2-13:4,edit:typedefone:PLast,edit:selecttext:10:2-10:4,edit:typedefone:PItem,printdisklines:Types.h'}),
		[r'^Status: Introduced typedef M\* PLast: 1 place replaced\.$', r'^Status: Introduced typedef M\* PItem: 1 place replaced\.$',
		 r'^7\|\{$', r'^8\|public:$', r'^9\|\ttypedef M\*\tPLast;$', r'^10\|\ttypedef M\*\tPItem;$', r'^11\|\tPItem\t+mpFirst;$', r'^15\|\tPLast\t+Last\(void\);$'],
		[]),
	('introduce-typedef-files', dict(MakeIntroduceTypedefCopy(), **{
		#A typedef written in a header can name the type in the files that #include the header too (the dialog's
		#tick): Types.cpp, and Report.h and Report.cpp which reach it.  What a macro writes is left.  One undo.
		'WAIT_INDEX': '1', 'OPEN': 'Types.h',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:41:2-41:14,edit:typedeffiles:CItemList,printdisklines:Types.h,printdisklines:Types.cpp,printdisklines:Report.h,printdisklines:Report.cpp,'
				 'edit:undoall,edit:saveall,printdisklines:Report.cpp,printdisklines:Types.h'}),
		[r'^Introduce Typedef: \[CList<SItem>\], 3 places, in the file$', r'^Introduce Typedef: 8 places in 3 files that #include it$',
		 r'^  Report\.cpp: 3 places$', r'^  Types\.cpp: 3 places$', r'^  Report\.h: 2 places$',
		 r'^Status: Introduced typedef CList<SItem> CItemList: 11 places replaced, in 4 files\.$',
		 r'^37\|typedef CList<SItem>\tCItemList;$', r'^44\|\tCItemList\t\t\tmcItems;$', r'^48\|\tunsigned long long\tTotal\(CItemList\* pcOther\);$', r'^52 lines$',
		 r'^8\|CItemList\* CItems::GetItems\(void\)$', r'^21\|\tCItemList\*\t\t\tpcItems;$', r'^26 lines$',
		 r'^6\|#define REPORT_LIST\tCList<SItem>$', r'^9\|int\t\tCountItems\(CItemList\* pcList\);$', r'^10\|int\t\tCountBoth\(CItemList\* pcFirst, REPORT_LIST\* pcSecond\);$', r'^13 lines$',
		 r'^8\|int CountItems\(CItemList\* pcList\)$', r'^20\|\tCItemList\*\t\tpcList;$', r'^24 lines$',
		 r'^8\|int CountItems\(CList<SItem>\* pcList\)$', r'^20\|\tCList<SItem>\*\tpcList;$', r'^24 lines$', r'^41\|\tCList<SItem>\t\tmcItems;$', r'^49 lines$'],
		[]),
	('introduce-typedef-files-dialog', dict(MakeIntroduceTypedefCopy(), **{
		#The dialog: the tick is there for a header, and off: OKed as it is, only the header changes.  Ticked (two
		#tabs from the name, and space), the files are listed first, as Problems Detected's list; Cancel there
		#changes nothing, Continue does it.
		'WAIT_INDEX': '1', 'OPEN': 'Types.h', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:CItemList,tab,tab,space', 'DIALOG_ANSWER': 'OK|Cancel|OK|OK',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:41:2-41:14,introducetypedef,answered:2,printstatus,printdisklines:Report.h,'
				 'edit:selecttext:41:2-41:14,introducetypedef,answered:4,printstatus,edit:saveall,printdisklines:Report.h'}),
		[r'^Focus: CTextField$', r'^Focus: CCheckBox$', r'^Focus: CCheckBox$', r'^Dialog \[Introduce Typedef\] answered OK$', r'^Dialog \[Problems Detected\] answered Cancel$',
		 r'^Status line: Introduce Typedef: nothing was changed\.$', r'^9\|int\t\tCountItems\(CList<SItem>\* pcList\);$',
		 r'^Dialog \[Introduce Typedef\] answered OK$', r'^Dialog \[Problems Detected\] answered OK$',
		 r'^Status line: Introduced typedef CList<SItem> CItemList: 11 places replaced, in 4 files\.$', r'^9\|int\t\tCountItems\(CItemList\* pcList\);$'],
		[]),
	('introduce-typedef-refused', dict(MakeIntroduceTypedefCopy(), **{
		#What isn't a type: a field's name, an expression.  The dialog (Ctrl+Alt+K's) can't be OKed without a name.
		'WAIT_INDEX': '1', 'OPEN': 'Types.h', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'edit:selecttext:10:7-10:14,edit:typedefable,edit:selecttext:12:31-12:38,edit:typedefable,edit:selecttext:10:2-10:5,edit:typedefable,edit:selecttext:41:2-41:14,introducetypedef,answered:1,printstatus'}),
		[r"^Introduce Typedef: can't be: the selection isn't a type$", r"^Introduce Typedef: can't be: the selection isn't a type$", r'^Introduce Typedef: \[int\], 3 places, in the file$',
		 r'^Dialog \[Introduce Typedef\] answered Cancel$'],
		[r'^Status: Introduced']),
	('extract-method', dict(MakeExtractMethodCopy(), **{
		#Extract Method: what each variable is to the new function is worked out from how the selection uses it.  Two
		#statements that give iSum its value from the function's parameters: they are parameters, iSum is returned and
		#declared again in the new function, which is const as the one it came from is.  It is declared in a
		#protected part made at the class's end, and defined after the function it came from.
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:24:1-25:23,edit:extract:Blend,edit:extract:Scaled,printdisklines:Mix.h,printdisklines:Mix.cpp'}),
		[r'^Extract Method: statements, \[int CMix::X\(int iA, int iB\) const\], called \[X\(iA, iB\)\]$', r'^  iA: a parameter$', r'^  iB: a parameter$', r'^  iSum: returned$',
		 r'^Status: Extract Method: The file uses that name already\.$', r'^Status: Extracted int CMix::Scaled\(int iA, int iB\) const\.$',
		 r'^25\|\tint\t\tTwice\(int iA\) \{ return iA \* 2 \+ miBase; \}$', r'^26\|$', r'^27\|protected:$', r'^28\|\tint\t\tScaled\(int iA, int iB\) const;$', r'^29\|\};$',
		 r'^19\|int CMix::Blend\(int iA, int iB\) const$', r'^21\|\tint\tiSum;$', r'^22\|\tint\tiResult;$', r'^23\|$', r'^24\|\tiSum = Scaled\(iA, iB\);$', r'^25\|\tiResult = iSum \* 2;$', r'^27\|\}$',
		 r'^28\|$', r'^29\|$', r'^30\|/{74}$', r'^34\|int CMix::Scaled\(int iA, int iB\) const$', r'^35\|\{$', r'^36\|\tint\tiSum;$', r'^37\|$', r'^38\|\tiSum = iA \+ iB;$',
		 r'^39\|\tiSum = iSum \* miBase;$', r'^40\|\treturn iSum;$', r'^41\|\}$', r'^42\|$', r'^43\|$', r'^44\|/{74}$', r'^48\|int CMix::Sum\(int iLimit\)$'],
		[]),
	('extract-method-flow', dict(MakeExtractMethodCopy(), **{
		#The other ways variables go: a loop's own counter moves into the new function with its declaration; two
		#variables used afterwards are reference parameters; an object is given by reference, never copied; and a
		#selection that ends by returning from the function becomes "return Name(...)".
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:89:1-90:26,edit:extract:Swapped,edit:selecttext:73:1-77:15,edit:extract:Capped,edit:selecttext:58:1-59:17,edit:extract:Around,edit:selecttext:40:1-44:3,edit:extract:Totalled,printdisklines:Mix.h,printdisklines:Mix.cpp'}),
		[r'^Extract Method: statements, \[void CMix::X\(SPoint\* psPoint, SPoint& sOther\)\], called \[X\(psPoint, sOther\)\]$', r'^  sOther: a reference parameter$',
		 r'^Extract Method: statements that return, \[int CMix::X\(int iHalf\)\], called \[X\(iHalf\)\]$',
		 r'^Extract Method: statements, \[void CMix::X\(int iA, int& iLow, int& iHigh\)\], called \[X\(iA, iLow, iHigh\)\]$', r'^  iLow: a reference parameter$',
		 r'^Extract Method: statements, \[int CMix::X\(int iLimit\)\], called \[X\(iLimit\)\]$', r'^  i: moved in$', r'^  iTotal: returned$',
		 r'^27\|protected:$', r'^28\|\tvoid\tSwapped\(SPoint\* psPoint, SPoint& sOther\);$', r'^29\|\tint\t\tCapped\(int iHalf\);$', r'^30\|\tvoid\tAround\(int iA, int& iLow, int& iHigh\);$',
		 r'^31\|\tint\t\tTotalled\(int iLimit\);$',
		 r'^\d+\|int CMix::Sum\(int iLimit\)$', r'^\d+\|\{$', r'^\d+\|\tint\tiTotal;$', r'^\d+\|$', r'^\d+\|\tiTotal = Totalled\(iLimit\);$', r'^\d+\|\treturn iTotal;$',
		 r'^\d+\|int CMix::Totalled\(int iLimit\)$', r'^\d+\|\{$', r'^\d+\|\tint\ti;$', r'^\d+\|\tint\tiTotal;$', r'^\d+\|$', r'^\d+\|\tiTotal = 0;$', r'^\d+\|\tfor \(i = 0; i < iLimit; i\+\+\)$',
		 r'^\d+\|\t\tiTotal \+= i \* miBase;$', r'^\d+\|\treturn iTotal;$',
		 r'^\d+\|\tAround\(iA, iLow, iHigh\);$', r'^\d+\|\tmiCount = iLow \* iHigh;$', r'^\d+\|void CMix::Around\(int iA, int& iLow, int& iHigh\)$', r'^\d+\|\tiLow = iA - 1;$',
		 r'^\d+\|\tiHalf = iA / 2;$', r'^\d+\|\treturn Capped\(iHalf\);$', r'^\d+\|int CMix::Capped\(int iHalf\)$', r'^\d+\|\tif \(iHalf > miBase\)$', r'^\d+\|\t\treturn miBase;$', r'^\d+\|\treturn iHalf;$',
		 r'^\d+\|\tSPoint\tsOther;$', r'^\d+\|\tSwapped\(psPoint, sOther\);$', r'^\d+\|\tpsPoint->iX = sOther\.iY;$', r'^\d+\|void CMix::Swapped\(SPoint\* psPoint, SPoint& sOther\)$',
		 r'^\d+\|\tsOther\.iX = psPoint->iX \+ miBase;$'],
		[]),
	('extract-method-pointers', dict(MakeExtractMethodCopy(), **{
		#With the dialog's "by pointer" asked for, what the new function would be given by reference it is given by
		#pointer, named p and its name: the statements' uses are a pointer's and the call gives addresses.  An object
		#is a pointer too.
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:89:1-90:26,edit:extractpointers:Swapped,edit:selecttext:58:1-59:17,edit:extractpointers:Around,printdisklines:Mix.h,printdisklines:Mix.cpp'}),
		[r'^Status: Extracted void CMix::Swapped\(SPoint\* psPoint, SPoint\* psOther\)\.$', r'^Status: Extracted void CMix::Around\(int iA, int\* piLow, int\* piHigh\)\.$',
		 r'^28\|\tvoid\tSwapped\(SPoint\* psPoint, SPoint\* psOther\);$', r'^29\|\tvoid\tAround\(int iA, int\* piLow, int\* piHigh\);$',
		 r'^58\|\tAround\(iA, &iLow, &iHigh\);$', r'^59\|\tmiCount = iLow \* iHigh;$', r'^67\|void CMix::Around\(int iA, int\* piLow, int\* piHigh\)$', r'^69\|\t\*piLow = iA - 1;$',
		 r'^70\|\t\*piHigh = iA \+ 1;$', r'^99\|\tSwapped\(psPoint, &sOther\);$', r'^100\|\tpsPoint->iX = sOther\.iY;$', r'^109\|void CMix::Swapped\(SPoint\* psPoint, SPoint\* psOther\)$',
		 r'^111\|\tpsOther->iX = psPoint->iX \+ miBase;$', r'^112\|\tpsOther->iY = psPoint->iY;$'],
		[]),
	('extract-method-declarators', dict(MakeExtractMethodMoreCopy(), **{
		#Extract Method of statements that set iX and iY, declared together (int iX, iY;): each is given as an int
		#(CleanupPlan3 R13: iY's type was int iX,).
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:173:1-174:15,edit:extract:Set,printdisklines:Mix.cpp'}),
		[r'^Status: Extracted void Set\(int iA, int& iX, int& iY\)\.$'],
		[r'iX,&']),
	('extract-method-after-code', dict(MakeExtractMethodMoreCopy(), **{
		#Extract Method of a statement after another on its line: refused, as that one would be written again with the
		#call (CleanupPlan3 R13).
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:185:15-185:27,edit:extract:Tripled,printdisklines:Mix.cpp'}),
		[r'the statements start after other code on their line', r'^185\|\tiA = iA \+ 1; iA = iA \* 3;$'],
		[r'^Status: Extracted', r'Tripled']),
	('extract-method-pointers-text', dict(MakeExtractMethodMoreCopy(), **{
		#Extract Method by pointer: a name in a comment or a string isn't a use, and is left (CleanupPlan3 R13: it was
		#renamed there too).
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:198:1-199:20,edit:extractpointers:Stepped,printdisklines:Mix.cpp'}),
		[r'^Status: Extracted ', r'//iCount steps$', r'= "iCount";$'],
		[r'//\*?piCount', r'"\*?piCount"']),
	('introduce-keyword-name', dict(MakeIntroduceVariableCopy(), **{
		#Introduce Variable and Introduce Typedef named with a keyword: refused (CleanupPlan3 R17).
		'WAIT_INDEX': '1', 'OPEN': 'Calc.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:66:29-66:40,edit:introduce:class,printdisklines:Calc.cpp'}),
		[r"^Status: Introduce Variable: It isn't a name\.$", r'^66\|'],
		[r'^Status: Introduced', r'\bclass = ']),
	('extract-method-results', dict(MakeExtractMethodResultsCopy(), **{
		#Two variables declared in the selection and used after it: their declarations go before the call, without the
		#value one had there, and they are passed by pointer.
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:171:1-174:23,edit:extractable,edit:extractpointers:Around,printdisklines:Mix.cpp,printdisklines:Mix.h'}),
		[r'^Extract Method: statements, \[void CMix::X\(int iBase, int iTop, int& iWide, int& iHigh\)\], called \[X\(iBase, iTop, iWide, iHigh\)\]$',
		 r'^  iWide: a reference parameter, declared before the call$', r'^  iHigh: a reference parameter, declared before the call$',
		 r'^Status: Extracted void CMix::Around\(int iBase, int iTop, int\* piWide, int\* piHigh\)\.$',
		 r'^171\|\tint\tiWide;$', r'^172\|\tint\tiHigh;$', r'^173\|$', r'^174\|\tAround\(iBase, iTop, &iWide, &iHigh\);$', r'^175\|\tmiCount = iWide \* iHigh;$',
		 r'^\d+\|\t\*piWide = iBase \* 2;$', r'^\d+\|\t\*piHigh = iTop \+ iBase;$'],
		[r'^\d+\|\tint\t\*?piWide']),
	('extract-method-results-refused', dict(MakeExtractMethodResultsCopy(), **{
		#A const one has to have its value where it is declared, so it is refused; without it in the selection the int
		#declared there with a value goes before the call.
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:204:1-208:16,edit:extractable,edit:selecttext:206:1-208:16,edit:extractpointers:Made,printdisklines:Mix.cpp'}),
		[r"^Extract Method: can't be: iFixed is declared in the selection and used after it, it isn't the one thing the new function could return, and it can't be declared before the call: it is const$",
		 r'^Status: Extracted void Made\(SPoint& sPoint, int\* piMore\)\.$', r'^\d+\|\t\*piMore = 4;$', r'^\d+\|\tint\t\t\tiMore;$', r'^\d+\|\tMade\(sPoint, &iMore\);$'],
		[]),
	('extract-method-suggested', dict(MakeExtractMethodResultsCopy(), **{
		#The name suggested: from what it returns, a bool's another way, or from the one call it makes; none otherwise.
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:24:1-25:23,edit:extractable,edit:selecttext:189:1-189:23,edit:extractable,edit:selecttext:210:1-210:23,edit:extractable,edit:selecttext:58:1-59:17,edit:extractable'}),
		[r'^  iSum: returned$', r'^  suggested: GetSum$', r'^  bFull: returned$', r'^  suggested: IsFull$', r'^  suggested: MoveMix$', r'^Extract Method: statements, \[void CMix::X\(int iA, int& iLow, int& iHigh\)\]'],
		[r'^  suggested: (?!GetSum|IsFull|MoveMix)']),
	('extract-method-suggested-dialog', dict(MakeExtractMethodResultsCopy(), **{
		#OK takes the name as suggested; what is typed replaces it.
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': '|type:Moved', 'DIALOG_ANSWER': 'OK|OK',
		'DEBUG': 'edit:selecttext:189:1-189:23,extractmethod,answered:1,printstatus,editsdone,edit:selecttext:223:1-223:23,extractmethod,answered:2,printstatus'}),
		[r'^Status: Extracted bool IsFull\(int iLow, int iMost\)\.$', r'^Status: Extracted void Moved\('],
		[]),
	('extract-method-static', dict(MakeExtractMethodCopy(), **{
		#Static, where the selection uses nothing of its object: declared static in the class, and not const.  Where
		#it uses a field it can't be, and is as it would be without.
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:58:1-59:17,edit:extractstatic:Around,edit:selecttext:24:1-25:23,edit:extractstatic:Scaled,printdisklines:Mix.h,printdisklines:Mix.cpp'}),
		[r'^  it can be static$', r'^Status: Extracted void CMix::Around\(int iA, int& iLow, int& iHigh\)\.$',
		 r'^Extract Method: statements, \[int CMix::X\(int iA, int iB\) const\], called \[X\(iA, iB\)\]$', r'^Status: Extracted int CMix::Scaled\(int iA, int iB\) const\.$',
		 r'^28\|\tstatic void\tAround\(int iA, int& iLow, int& iHigh\);$', r'^29\|\tint\t\t\tScaled\(int iA, int iB\) const;$',
		 r'^34\|int CMix::Scaled\(int iA, int iB\) const$', r'^71\|\tAround\(iA, iLow, iHigh\);$', r'^80\|void CMix::Around\(int iA, int& iLow, int& iHigh\)$'],
		[r'^  it can be static\n(.*\n)*  it can be static']),
	('extract-method-duplicates', dict(MakeExtractMethodCopy(), **{
		#The other places in the file the selection is written, its variables' names apart, are found and made calls
		#of the new function too, with their own names: Second's two statements are First's with other names; Third's
		#subtract, and aren't.
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:129:1-130:18,edit:extractduplicates:Tripled,printdisklines:Mix.cpp'}),
		[r'^Duplicates: line 144 in Second$', r'^Status: Extracted int Tripled\(int iA, int iB\)\.  1 other place it was written is a call of it too\.$',
		 r'^125\|int Tripled\(int iA, int iB\)$', r'^129\|\tiSum = iA \+ iB;$', r'^130\|\tiSum = iSum \* 3;$', r'^131\|\treturn iSum;$',
		 r'^143\|\tiSum = Tripled\(iA, iB\);$', r'^157\|\tiAll = Tripled\(iX, iY\);$', r'^158\|\tiMore = iAll \+ 1;$', r'^171\|\tiAll = iX - iY;$', r'^172\|\tiAll = iAll \* 3;$',
		 r'^174 lines$'],
		[]),
	('extract-method-dialog', dict(MakeExtractMethodCopy(), **{
		#The dialog: the name typed.  Where the selection is written again, Duplicates Detected lists the places,
		#ticked, and OK makes them calls too.
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:Made', 'DIALOG_ANSWER': 'OK|OK',
		'DEBUG': 'edit:selecttext:129:1-130:18,extractmethod,answered:2,printstatus'}),
		[r'^Dialog \[Extract Method\] answered OK$', r'^Dialog \[Duplicates Detected\] answered OK$',
		 r'^Status: Extracted int Made\(int iA, int iB\)\.  1 other place it was written is a call of it too\.$'],
		[]),
	('extract-method-literals', dict(MakeExtractMethodLiteralsCopy(), **{
		#The places whose literals differ are found too, and what is another at each, but only the one written the same is
		#made a call unless they are asked for.  A place overlapping another isn't found, and a literal alone isn't like
		#every other.
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:244:1-245:16,edit:extractliterals:Fill,edit:selecttext:174:19-174:21,edit:extractduplicates:Ten,edit:undo,'
		         'edit:selecttext:173:1-174:22,edit:extractliterals:Most,edit:extractduplicates:Whole,printdisklines:Mix.cpp'}),
		[r'^Duplicates: line 246 in Row, with 2 for 0 and 3 for 1, line 248 in Row, with 4 for 0 and 5 for 1$', r'^Status: Extracted void Fill\(int iFrom, int \w+, int \w+\)\.  2 other places it was written are calls of it too\.$',
		 r'^Duplicates: line \d+ in Same, line \d+ in Double, line \d+ in Seven$',
		 r'^Duplicates: line 187 in Same, line 201 in Tenth, with 20 for 10, line 215 in Double, with 4 for 2, line 229 in Seven, with 7 for 1$', r'^Status: too many parameters$',
		 r'^Status: Extracted int Whole\(int iValue\)\.  1 other place it was written is a call of it too\.$'],
		[r'ERROR', r'Script step']),
	('extract-method-literals-dialog', dict(MakeExtractMethodLiteralsCopy(), **{
		#Duplicates Detected: the places whose literals differ aren't ticked, and ticking one gives the function a
		#parameter, whose name can be changed and is kept when another is ticked.  All three would take one too many, which OK says.
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:Whole|tab,down,space,tab,type:iOver,enter,backtab,down,space,tab,type:iTimes,enter|type:Again|tab,down,space,down,space,down,space', 'DIALOG_ANSWER': 'OK|OK|OK|OK',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:173:1-174:22,extractmethod,answered:2,printstatus,edit:printline:187,edit:undo,edit:selecttext:173:1-174:22,extractmethod,answered:4,printstatus,edit:redo,edit:saveall,printdisklines:Mix.cpp'}),
		[r'^Dialog \[Duplicates Detected\] answered OK$', r'^Status: Extracted int Whole\(int iValue, int iTimes, int iOver\)\.  3 other places it was written are calls of it too\.$',
		 r'^Dialog \[Duplicates Detected\] answered OK$', r'^Status: Extract Method: The places ticked would take more than two parameters\.$'],
		[r'ERROR', r'Script step']),
	('extract-method-template', dict(MakeExtractMethodCopy(), **{
		#In templates (T4).  From a function template the new function is a template of the same parameters, defined
		#before it, and the call names them.  A class template's member defined outside the class gets one defined the
		#same way, under the class's template<...>, and declared in the class.  And an expression in a function defined
		#in its class becomes a function defined there, on one line as that one is.
		'WAIT_INDEX': '1', 'OPEN': 'Mix.h',
		'DEBUG': 'edit:renamesearch:---s,edit:selecttext:64:1-68:3,edit:extract:Chosen,edit:selecttext:49:1-50:23,edit:extract:Weighed,edit:selecttext:25:30-25:45,edit:extract:Doubled,printdisklines:Mix.h'}),
		[r'^Extract Method: statements, \[M X\(M a, M b\)\], called \[X<M>\(a, b\)\]$', r'^  cResult: returned$',
		 r'^Extract Method: statements, \[int CPile<M>::X\(int iScale\)\], called \[X\(iScale\)\]$', r'^Extract Method: an expression, \[int X\(int iA\)\], called \[X\(iA\)\]$',
		 r'^25\|\tint\t\tTwice\(int iA\) \{ return Doubled\(iA\); \}$', r'^26\|\tint\t\tDoubled\(int iA\) \{ return iA \* 2 \+ miBase; \}$', r'^27\|\};$',
		 r'^37\|\tint\t\tWeigh\(int iScale\);$', r'^38\|$', r'^39\|protected:$', r'^40\|\tint\t\tWeighed\(int iScale\);$', r'^41\|\};$',
		 r'^\d+\|template<class M>$', r'^\d+\|int CPile<M>::Weigh\(int iScale\)$', r'^\d+\|\tiWeight = Weighed\(iScale\);$', r'^\d+\|\treturn iWeight;$',
		 r'^\d+\|template<class M>$', r'^\d+\|int CPile<M>::Weighed\(int iScale\)$', r'^\d+\|\tint\tiWeight;$', r'^\d+\|\tiWeight = miDepth \* iScale;$', r'^\d+\|\tiWeight \+= sizeof\(M\);$', r'^\d+\|\treturn iWeight;$',
		 r'^\d+\|template<class M>$', r'^\d+\|M Chosen\(M a, M b\)$', r'^\d+\|\tM\tcResult;$', r'^\d+\|\tcResult = a;$', r'^\d+\|\treturn cResult;$',
		 r'^\d+\|template<class M>$', r'^\d+\|M Larger\(M a, M b\)$', r'^\d+\|\tcResult = Chosen<M>\(a, b\);$', r'^\d+\|\treturn cResult;$'],
		[]),
	('extract-method-refused', dict(MakeExtractMethodCopy(), **{
		#What can't be a function: statements that return part of the way through; ones a break leaves; a part of a
		#statement that isn't an expression.  The dialog (Ctrl+Alt+M's) shows the function it would be.
		'WAIT_INDEX': '1', 'OPEN': 'Mix.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'edit:selecttext:73:1-76:3,edit:extractable,edit:selecttext:110:1-114:4,edit:extractable,edit:selecttext:110:3-110:20,edit:extractable,edit:selecttext:24:1-25:23,extractmethod,answered:1,printstatus'}),
		[r"^Extract Method: can't be: it returns from the function part of the way through: a selection that returns must end with a return \(or a throw\)$",
		 r"^Extract Method: can't be: it leaves by a break, a continue or a goto that a function of it couldn't make \(or has a label\)$",
		 r"^Extract Method: can't be: the selection isn't an expression, or whole statements of one block$", r'^Dialog \[Extract Method\] answered Cancel$'],
		[r'^Status: Extracted']),
	('inline-function', dict(MakeInlineFunctionCopy(), **{
		#Inline Function, for functions that return an expression: every call becomes the expression, each parameter
		#the call's argument (in parentheses where it is more than one thing and an operand), the whole in parentheses
		#where what it is written into would take it apart, and a member named alone gets the call's object before it.
		#The functions are taken out, their declarations too.
		'WAIT_INDEX': '1', 'OPEN': 'Pump.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:37:7,edit:inlinefunction:all,edit:open:Pump.h,edit:caret:27:9,edit:inlinefunction:all,printdisklines:Pump.h,printdisklines:Pump.cpp'}),
		[r'^Inline Function: Twice, an expression, 2 calls$', r'^  Pump\.cpp line 127: in an expression$', r'^  Pump\.cpp line 132: returned$', r'^Status: Inlined Twice: 2 calls; the function is taken out\.$',
		 r'^Inline Function: CPump::Scaled, an expression, 2 calls$', r'^  Pump\.cpp line 41: in an expression$', r'^  Pump\.cpp line 118: in an expression, on pcPump->, outside the class$',
		 r'^Status: Inlined CPump::Scaled: 2 calls; the function is taken out\.$',
		 r'^26\|\tint\t\t\tGetRate\(void\) \{ return miRate; \}$', r'^27\|\tvoid\t\tStep\(int iBy\);$', r'^36\|void\tReport\(CPump\* pcPump, int iWhat\);$', r'^39 lines$',
		 r'^41\|\treturn miCount \+ \(miLimit \* \(i \+ 1\)\);$', r'^117\|\tiTotal = \(\(pcPump->GetRate\(\) \+ 1\) \* 2\) \* 2;$', r'^118\|\tiTotal \+= pcPump->miLimit \* \(iTotal - 1\);$',
		 r'^122\|\treturn iTotal \* 2;$', r'^145 lines$'],
		[r'^Conflict', r'Twice\(', r'Scaled\(']),
	('inline-function-statements', dict(MakeInlineFunctionCopy(), **{
		#Functions with statements go where their call is a statement.  Report's statements are written at its call,
		#its parameter (called on) the argument in parentheses; Step's too, in a loop of another member (its own
		#variable's declaration joins that function's, lined up with them) and, since the conflict is continued past,
		#on an object outside the class.  A class template's member inlined outside the template has the template's
		#parameter replaced by the instance's argument, as the object's declaration writes it.
		'WAIT_INDEX': '1', 'OPEN': 'Pump.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:38:7,edit:inlinefunction:all,edit:open:Pump.h,edit:caret:12:8,edit:inlinefunction:keep,edit:open:Pump.h,edit:caret:28:9,edit:inlinefunction:keep,'
		         'edit:inlinefunction:keep:anyway,printdisklines:Pump.h,printdisklines:Pump.cpp'}),
		[r'^Inline Function: Report, statements, 1 call$', r'^Status: Inlined Report: 1 call; the function is taken out\.$',
		 r'^Inline Function: CSlot::Bytes, an expression, 1 call$', r'^  Pump\.cpp line 121: assigned, on cSlot\., outside the class$', r'^Status: Inlined CSlot::Bytes: 1 call\.$',
		 r'^Inline Function: CPump::Step, statements, 2 calls$', r"^Conflict: The body names miCount, which isn't public: the call at Pump\.cpp line 115 is outside the class\.$",
		 r'^Status: Inlined CPump::Step: 2 calls\.$',
		 r'^12\|\tint\t\tBytes\(void\) \{ return miUsed \* sizeof\(M\); \}$', r'^28\|\tvoid\t\tStep\(int iBy\);$', r'^37\|int\t\tTwice\(int iValue\);$', r'^40 lines$',
		 r'^35\|\tint\ti;$', r'^36\|\tint\tiNext;$', r'^37\|$', r'^38\|\tfor \(i = 0; i < iTimes; i\+\+\)$', r'^40\|\t\tiNext = miCount \+ \(i \+ 1\);$', r'^41\|\t\tmiCount = iNext;$', r'^42\|\t\}$',
		 r'^114\|\tint\t\t\tiTotal;$', r'^115\|\tint\t\t\tiNext;$', r'^116\|$', r'^117\|\tcOther\.Init\(3\);$', r'^118\|\tiNext = cOther\.miCount \+ 2;$', r'^119\|\tcOther\.miCount = iNext;$',
		 r'^122\|\tcOther\.Kind\(\);$', r'^123\|\tcOther\.miLimit = iTotal;$', r'^125\|\tiTotal = cSlot\.miUsed \* sizeof\(long\);$', r'^149 lines$'],
		[r'Report\(']),
	('inline-function-first-statement', dict(MakeInlineFunctionMoreCopy(), **{
		#Inline Function at a call that is the first statement of a function that declares nothing: the function's own
		#variable is declared at the start, before the statements (CleanupPlan3 R4: it was written after them).
		'WAIT_INDEX': '1', 'OPEN': 'Pump.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:177:9,edit:inlinefunction:this,printdisklines:Pump.cpp'}),
		[r'^Status: Inlined Triple: 1 call', r'^175\|int UseTriple\(void\)$', r'^176\|\{$', r'^177\|\tint\tiResult;$', r'^178\|$', r'^179\|\tiResult = 4 \* 3;$'],
		[r'iResult;\tint', r'overlap']),
	('inline-function-nested', dict(MakeInlineFunctionMoreCopy(), **{
		#Inline Function of a function that is one expression, called in the arguments of a call of itself: the inner
		#call's expression is written in the outer's (CleanupPlan3 R4: both calls were replaced, overlapping).
		'WAIT_INDEX': '1', 'OPEN': 'Pump.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:187:9,edit:inlinefunction:keep,printdisklines:Pump.cpp'}),
		[r'^Status: Inlined Twice: 4 calls', r'^187\|\treturn \(\(iA \* 2\) \+ 1\) \* 2;$'],
		[r'overlap', r'^187\|.*Twice']),
	('inline-function-keyword-names', dict(MakeInlineFunctionMoreCopy(), **{
		#Inline Function of functions whose names start with operator or hold virtual: neither is an operator or virtual
		#(CleanupPlan3 R4: both were refused).
		'WAIT_INDEX': '1', 'OPEN': 'Pump.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:217:9,edit:inlinefunction:this,edit:caret:217:22,edit:inlinefunction:this,printdisklines:Pump.cpp'}),
		[r'^Status: Inlined operatorTwice: 1 call', r'^Status: Inlined virtualScale: 1 call', r'^217\|\treturn \(iA \+ iA\) \+ \(?iA \* 4\)?;$'],
		[r'an operator', r'it is virtual']),
	('inline-function-refused', dict(MakeInlineFunctionCopy(), **{
		#What can't be inlined: a virtual function, a recursive one.  A member that isn't public named where the call is outside the class is a conflict: nothing is
		#inlined.  And one call alone, at the caret: the function stays.
		'WAIT_INDEX': '1', 'OPEN': 'Pump.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:30:15,edit:inlinablefunction,edit:caret:31:9,edit:inlinablefunction,edit:caret:26:9,edit:inlinefunction:all,'
		         'edit:open:Pump.cpp,edit:caret:132:10,edit:inlinefunction:this,printdisklines:Pump.h,printdisklines:Pump.cpp'}),
		[r"^Inline Function: CPump::Kind can't be inlined: it is virtual$",
		 r"^Inline Function: CPump::Loop can't be inlined: it is recursive: it calls itself$",
		 r"^Conflict: The body names miRate, which isn't public: the call at Pump\.cpp line 127 is outside the class\.$",
		 r'^  Pump\.cpp line 132: returned, at the caret$', r'^Status: Inlined Twice: 1 call\.$',
		 r'^26\|\tint\t\t\tGetRate\(void\) \{ return miRate; \}$', r'^37\|int\t\tTwice\(int iValue\);$',
		 r'^127\|\tiTotal = Twice\(pcPump->GetRate\(\) \+ 1\) \* 2;$', r'^132\|\treturn iTotal \* 2;$', r'^155 lines$'],
		[r'Inlined CPump::GetRate']),
	('inline-function-returns-kept', dict(MakeInlineReturnsCopy(), **{
		#A function that returns before its end, where its call is the last thing its function does: returned, its returns are
		#as they are written, an #if and a macro that makes one too (whose other call, assigned, stays a call); a statement,
		#they become "return;", and "continue;" where the call ends a loop.
		'WAIT_INDEX': '1', 'OPEN': 'Returns.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:open:Returns.cpp,edit:caret:334:9,edit:inlinefunction:this,edit:open:Returns.cpp,edit:caret:275:15,edit:inlinefunction:keep,edit:open:Returns.cpp,edit:caret:264:11,edit:inlinefunction:keep:anyway,edit:open:Returns.cpp,edit:caret:292:9,edit:inlinefunction:keep,printdisklines:Returns.cpp'}),
		[r'^Inline Function: Clamp, returns before its end, 2 calls$',
		 r'^  Returns\.cpp line 334: returned, its returns kept, at the caret$',
		 r'^  Returns\.cpp line 580: taken out of an expression, its returns one exit$',
		 r'^Status: Inlined Clamp: 1 call\.$',
		 r'^Inline Function: Conditional, returns before its end, 1 call$',
		 r'^  Returns\.cpp line 542: returned, its returns kept$',
		 r'^Status: Inlined Conditional: 1 call\.$',
		 r'^Inline Function: Guarded, returns before its end, 2 calls$',
		 r'^  Returns\.cpp line 521: assigned, its returns not written$',
		 r'^  Returns\.cpp line 532: returned, its returns kept$',
		 r'^Conflict: The call at Returns\.cpp line 521 stays a call: Guarded returns before its end, and a macro makes one of its returns \(ReturnOnZero\)\.$',
		 r'^Status: Inlined Guarded: 1 call, 1 left as they were\.$',
		 r'^Inline Function: Note, returns before its end, 2 calls$',
		 r'^  Returns\.cpp line 563: a statement, its returns leaving$',
		 r'^  Returns\.cpp line 578: a statement, its returns leaving$',
		 r'^Status: Inlined Note: 2 calls\.$'] +
		WrittenLines(332, 'int UseReturned(int iValue)\n{\n\tif (iValue > 9)\n\t{\n\t\treturn 9;\n\t}\n\treturn iValue;\n}') +
		WrittenLines(530, 'int UseGuardedReturned(int iValue)\n{\n\tReturnOnZero(iValue);\n\treturn 100 / iValue;\n}') +
		WrittenLines(541, 'int UseConditional(int iValue)\n{\n#ifdef RETURNS_NEVER\n\treturn 7;\n#endif\n\tif (iValue == 2)\n\t{\n\t\treturn 20;\n\t}\n\treturn iValue;\n}') +
		WrittenLines(558, 'void UseNote(int iValue)\n{\n\tgiNotes++;\n\tif (iValue != 5)\n\t{\n\t\tif (iValue < 0)\n\t\t{\n\t\t\treturn;\n\t\t}\n\t\tgiNotes += iValue;\n\t}\n}'),
		[r'overlap']),
	('inline-function-returns-ifs', dict(MakeInlineReturnsCopy(), **{
		#Its returns in ifs: each sets what the call's value goes in, and what follows the if goes in its other branch.  Where
		#that would write it twice, a flag says it has returned.  With nothing to give, an if that only returned is turned round.
		'WAIT_INDEX': '1', 'OPEN': 'Returns.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:open:Returns.cpp,edit:caret:111:9,edit:inlinefunction:keep,edit:open:Returns.cpp,edit:caret:140:10,edit:inlinefunction:keep,edit:open:Returns.cpp,edit:caret:83:17,edit:inlinefunction:keep,edit:open:Returns.cpp,edit:caret:97:9,edit:inlinefunction:keep:anyway,printdisklines:Returns.cpp'}),
		[r'^Inline Function: Grade, returns before its end, 3 calls$',
		 r'^  Returns\.cpp line 383: assigned, its returns one exit$',
		 r'^  Returns\.cpp line 384: taken out of an expression, its returns one exit$',
		 r'^  Returns\.cpp line 385: taken out of an expression, its returns one exit$',
		 r'^Status: Inlined Grade: 3 calls\.$',
		 r'^Inline Function: Nested, returns before its end, 2 calls$',
		 r'^  Returns\.cpp line 470: assigned, its returns one exit and a flag$',
		 r'^  Returns\.cpp line 471: a statement, its returns one exit and a flag$',
		 r'^Status: Inlined Nested: 2 calls\.$',
		 r'^Inline Function: CList::Limit, returns before its end, 1 call$',
		 r'^  Returns\.cpp line 671: a statement, on pcList->, outside the class, its returns one exit$',
		 r'^Status: Inlined CList::Limit: 1 call\.$',
		 r'^Inline Function: Clamp, returns before its end, 2 calls$',
		 r'^  Returns\.cpp line 334: returned, its returns kept$',
		 r'^  Returns\.cpp line 685: taken out of an expression, its returns one exit$',
		 r'^Conflict: Argument 2 of the call at Returns\.cpp line 685 does something, and would be written 2 times\.$',
		 r'^Status: Inlined Clamp: 2 calls\.$'] +
		WrittenLines(383, 'int UseGrade(int iValue)\n{\n\tint\taiGrades[2];\n\tint\tiGrade;\n\tint\tiGrade2;\n\tint\tiGrade3;\n\n\tif (iValue < 0)\n\t{\n\t\tiGrade = -1;\n\t}\n\telse\n\t{\n\t\t//Small ones.\n\t\tif (iValue < 10)\n\t\t{\n\t\t\tiGrade = 1;\n\t\t}\n\t\telse if (iValue < 20)\n\t\t{\n\t\t\tgiNotes++;\n\t\t\tgiNotes += 2;\n\t\t\tiGrade = 2;\n\t\t}\n\t\telse\n\t\t{\n\t\t\tiGrade = 3;\n\t\t}\n\t}\n\taiGrades[0] = iGrade;\n\tif ((iValue + 5) < 0)\n\t{\n\t\tiGrade2 = -1;\n\t}\n\telse\n\t{\n\t\t//Small ones.\n\t\tif ((iValue + 5) < 10)\n\t\t{\n\t\t\tiGrade2 = 1;\n\t\t}\n\t\telse if ((iValue + 5) < 20)\n\t\t{\n\t\t\tgiNotes++;\n\t\t\tgiNotes += 2;\n\t\t\tiGrade2 = 2;\n\t\t}\n\t\telse\n\t\t{\n\t\t\tiGrade2 = 3;\n\t\t}\n\t}\n\taiGrades[1] = iGrade2 * 10;\n\tif ((iValue * 2) < 0)\n\t{\n\t\tiGrade3 = -1;\n\t}\n\telse\n\t{\n\t\t//Small ones.\n\t\tif ((iValue * 2) < 10)\n\t\t{\n\t\t\tiGrade3 = 1;\n\t\t}\n\t\telse if ((iValue * 2) < 20)\n\t\t{\n\t\t\tgiNotes++;\n\t\t\tgiNotes += 2;\n\t\t\tiGrade3 = 2;\n\t\t}\n\t\telse\n\t\t{\n\t\t\tiGrade3 = 3;\n\t\t}\n\t}\n\tif (iGrade3 > 1)\n\t{\n\t\treturn aiGrades[0] + aiGrades[1];\n\t}\n\treturn aiGrades[0] - aiGrades[1];\n}') +
		WrittenLines(470, 'int UseNested(int iValue)\n{\n\tint\tiNested;\n\tbool\tbFinished;\n\n\tbFinished = false;\n\tif (iValue > 5)\n\t{\n\t\tif (iValue > 50)\n\t\t{\n\t\t\tiNested = iValue / 2;\n\t\t\tbFinished = true;\n\t\t}\n\t\telse\n\t\t{\n\t\t\tgiNotes++;\n\t\t}\n\t}\n\tif (!bFinished)\n\t{\n\t\tgiNotes += 10;\n\t\tiNested = iValue;\n\t}\n\tbFinished = false;\n\tif ((iValue + 1) > 5)\n\t{\n\t\tif ((iValue + 1) > 50)\n\t\t{\n\t\t\tbFinished = true;\n\t\t}\n\t\telse\n\t\t{\n\t\t\tgiNotes++;\n\t\t}\n\t}\n\tif (!bFinished)\n\t{\n\t\tgiNotes += 10;\n\t}\n\tgiNotes++;\n\treturn iNested;\n}') +
		WrittenLines(687, 'int UseNext(void)\n{\n\tint\tiClamp;\n\n\tif (5 > Next())\n\t{\n\t\tiClamp = Next();\n\t}\n\telse\n\t{\n\t\tiClamp = 5;\n\t}\n\treturn iClamp + 1;\n}'),
		[r'overlap']),
	('inline-function-returns-loops', dict(MakeInlineReturnsCopy(), **{
		#Its returns in loops and switches: a break, and after an inner loop or a switch another if it returned.  What it gives
		#says so where the last return's value is one no other gives (false, NULL, a -1), or else a flag.  A variable of the
		#calling function that the body reads (iValue) isn't set until the end.
		'WAIT_INDEX': '1', 'OPEN': 'Returns.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:open:Returns.cpp,edit:caret:28:15,edit:inlinefunction:keep,edit:open:Returns.cpp,edit:caret:48:23,edit:inlinefunction:keep,edit:open:Returns.cpp,edit:caret:68:20,edit:inlinefunction:keep,edit:open:Returns.cpp,edit:caret:159:11,edit:inlinefunction:keep,edit:open:Returns.cpp,edit:caret:182:14,edit:inlinefunction:keep,edit:open:Returns.cpp,edit:caret:214:8,edit:inlinefunction:keep,printdisklines:Returns.cpp'}),
		[r'^Inline Function: CList::Find, returns before its end, 2 calls$',
		 r'^  Returns\.cpp line 346: assigned, on pcList->, outside the class, its returns one exit$',
		 r'^  Returns\.cpp line 357: assigned, on pcList->, outside the class, its returns one exit$',
		 r'^Status: Inlined CList::Find: 2 calls\.$',
		 r'^Inline Function: CList::FindPointer, returns before its end, 1 call$',
		 r'^  Returns\.cpp line 393: assigned, on pcList->, outside the class, its returns one exit$',
		 r'^Status: Inlined CList::FindPointer: 1 call\.$',
		 r'^Inline Function: CList::Contains, returns before its end, 2 calls$',
		 r'^  Returns\.cpp line 538: taken out of an expression, on pcList->, outside the class, its returns one exit$',
		 r'^  Returns\.cpp line 640: taken out of an expression, its returns one exit$',
		 r'^Status: Inlined CList::Contains: 2 calls\.$',
		 r'^Inline Function: IsPair, returns before its end, 1 call$',
		 r'^  Returns\.cpp line 453: assigned, its returns one exit$',
		 r'^Status: Inlined IsPair: 1 call\.$',
		 r'^Inline Function: CountUntil, returns before its end, 1 call$',
		 r'^  Returns\.cpp line 487: taken out of an expression, its returns one exit and a flag$',
		 r'^Status: Inlined CountUntil: 1 call\.$',
		 r'^Inline Function: Kind, returns before its end, 2 calls$',
		 r'^  Returns\.cpp line 533: taken out of an expression, its returns one exit$',
		 r'^  Returns\.cpp line 533: taken out of an expression, its returns one exit$',
		 r'^Status: Inlined Kind: 2 calls\.$'] +
		WrittenLines(342, 'int UseAssigned(CList* pcList, int iValue)\n{\n\tint\tiAt;\n\tint\ti;\n\n\tiAt = NOT_FOUND;\n\t//Look at each.\n\tfor (i = 0; i < pcList->miCount; i++)\n\t{\n\t\tif (pcList->maiValues[i] == iValue)\n\t\t{\n\t\t\tiAt = i;\n\t\t\tbreak;  //The first.\n\t\t}\n\t}\n\treturn iAt * 2;\n}') +
		WrittenLines(365, 'int UseItself(CList* pcList, int iValue)\n{\n\tint\ti;\n\tint\tiFind;\n\n\tiFind = NOT_FOUND;\n\t//Look at each.\n\tfor (i = 0; i < pcList->miCount; i++)\n\t{\n\t\tif (pcList->maiValues[i] == iValue)\n\t\t{\n\t\t\tiFind = i;\n\t\t\tbreak;  //The first.\n\t\t}\n\t}\n\tiValue = iFind;\n\treturn iValue;\n}') +
		WrittenLines(389, 'int UsePointer(CList* pcList, int iValue)\n{\n\tint*\tpiFound;\n\tint\t\ti;\n\n\tpiFound = NULL;\n\tfor (i = 0; i < pcList->miCount; i++)\n\t{\n\t\tif (pcList->maiValues[i] == iValue)\n\t\t{\n\t\t\tpiFound = &pcList->maiValues[i];\n\t\t\tbreak;\n\t\t}\n\t}\n\tif (!piFound)\n\t{\n\t\tgiNotes++;\n\t\tpiFound = 0;\n\t}\n\treturn piFound ? *piFound : -5;\n}') +
		WrittenLines(449, 'int UsePair(CList* pcList, int iSum)\n{\n\tbool\tbPair;\n\tint\t\ti;\n\tint\t\tj;\n\n\tbPair = false;\n\tfor (i = 0; i < pcList->miCount; i++)\n\t{\n\t\tfor (j = i + 1; j < pcList->miCount; j++)\n\t\t{\n\t\t\tif (pcList->maiValues[i] + pcList->maiValues[j] == iSum)\n\t\t\t{\n\t\t\t\tbPair = true;\n\t\t\t\tbreak;\n\t\t\t}\n\t\t}\n\t\tif (bPair)\n\t\t{\n\t\t\tbreak;\n\t\t}\n\t}\n\treturn bPair ? 1 : 0;\n}') +
		WrittenLines(479, 'int UseCount(CList* pcList)\n{\n\tint\tiTotal;\n\tint\tiRound;\n\tint\tiCount;\n\tint\ti;\n\tint\tiCountUntil;\n\tbool\tbFinished;\n\n\tiTotal = 0;\n\tfor (iRound = 0; iRound < 12; iRound++)\n\t{\n\t\tbFinished = false;\n\t\tiCount = 0;\n\t\tfor (i = 0; i < pcList->miCount; i++)\n\t\t{\n\t\t\tswitch (pcList->maiValues[i] % 4)\n\t\t\t{\n\t\t\tcase 0:\n\t\t\t\tiCount++;\n\t\t\t\tbreak;\n\t\t\tcase 1:\n\t\t\t\tif (pcList->maiValues[i] > iRound)\n\t\t\t\t{\n\t\t\t\t\tiCountUntil = iCount;\n\t\t\t\t\tbFinished = true;\n\t\t\t\t\tbreak;\n\t\t\t\t}\n\t\t\t\tbreak;\n\t\t\tdefault:\n\t\t\t\tiCount += 2;\n\t\t\t}\n\t\t\tif (bFinished)\n\t\t\t{\n\t\t\t\tbreak;\n\t\t\t}\n\t\t}\n\t\tif (!bFinished)\n\t\t{\n\t\t\tgiNotes++;\n\t\t\tiCountUntil = iCount + 100;\n\t\t}\n\t\tiTotal += iCountUntil * iRound;\n\t}\n\treturn iTotal;\n}') +
		WrittenLines(531, 'int UseKind(int iValue)\n{\n\tint\tiKind;\n\tint\tiKind2;\n\n\tswitch (iValue)\n\t{\n\tcase 0:\tiKind = 10; break;\n\tcase 1:\tiKind = 11; break;\n\tdefault:\n\t\tgiNotes++;\n\t\tiKind = 12;\n\t\tbreak;\n\t}\n\tswitch (iValue + 1)\n\t{\n\tcase 0:\tiKind2 = 10; break;\n\tcase 1:\tiKind2 = 11; break;\n\tdefault:\n\t\tgiNotes++;\n\t\tiKind2 = 12;\n\t\tbreak;\n\t}\n\treturn iKind + iKind2;\n}') +
		WrittenLines(608, 'int UseContains(CList* pcList, int iValue)\n{\n\tbool\tbContains;\n\n\tbContains = false;\n\tfor (int i = 0; i < pcList->miCount; i++)\n\t{\n\t\tif (pcList->maiValues[i] == iValue)\n\t\t{\n\t\t\tbContains = true;\n\t\t\tbreak;\n\t\t}\n\t}\n\tif (!bContains)\n\t{\n\t\treturn 0;\n\t}\n\treturn iValue;\n}'),
		[r'overlap']),
	('inline-function-returns-branch', dict(MakeInlineReturnsCopy(), **{
		#A call that is an if's condition, whose branch only leaves: the function's returns are the branch.  Returned with a !,
		#they are turned round.
		'WAIT_INDEX': '1', 'OPEN': 'Returns.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:open:Returns.cpp,edit:caret:231:13,edit:inlinefunction:keep,edit:open:Returns.cpp,edit:caret:249:12,edit:inlinefunction:keep,printdisklines:Returns.cpp'}),
		[r'^Inline Function: IsUsable, returns before its end, 1 call$',
		 r'^  Returns\.cpp line 455: taken out of an expression, its returns the branch$',
		 r'^Status: Inlined IsUsable: 1 call\.$',
		 r'^Inline Function: IsReady, returns before its end, 2 calls$',
		 r'^  Returns\.cpp line 477: taken out of an expression, its returns negated$',
		 r'^  Returns\.cpp line 493: taken out of an expression, its returns the branch$',
		 r'^Status: Inlined IsReady: 2 calls\.$'] +
		WrittenLines(453, 'int UseUsable(int iValue)\n{\n\tif (iValue < 0)\n\t{\n\t\treturn -1;\n\t}\n\tif (iValue == 7)\n\t{\n\t\treturn -1;\n\t}\n\tif (iValue >= 100)\n\t{\n\t\treturn -1;\n\t}\n\treturn iValue * 2;\n}') +
		WrittenLines(475, 'bool UseNotReady(int iValue)\n{\n\tif (iValue == 3)\n\t{\n\t\treturn true;\n\t}\n\tgiNotes++;\n\treturn false;\n}') +
		WrittenLines(490, 'int UseReady(void)\n{\n\tint\tiReady;\n\tint\ti;\n\n\tiReady = 0;\n\tfor (i = 0; i < 6; i++)\n\t{\n\t\tif (i == 3)\n\t\t{\n\t\t\tbreak;\n\t\t}\n\t\tgiNotes++;\n\t\tiReady++;\n\t}\n\treturn iReady;\n}'),
		[r'overlap']),
	('inline-function-returns-conflicts', dict(MakeInlineReturnsCopy(), **{
		#What is in the way: a return a macro makes, where returns can't stay; an argument that does something, and might not be
		#run now, or be run twice.  Nothing is inlined.
		'WAIT_INDEX': '1', 'OPEN': 'Returns.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:open:Returns.cpp,edit:caret:264:11,edit:inlinefunction:keep,edit:open:Returns.cpp,edit:caret:317:8,edit:inlinefunction:keep,edit:open:Returns.cpp,edit:caret:97:9,edit:inlinefunction:keep,printdisklines:Returns.cpp'}),
		[r'^Inline Function: Guarded, returns before its end, 2 calls$',
		 r'^  Returns\.cpp line 517: assigned, its returns not written$',
		 r'^  Returns\.cpp line 528: returned, its returns kept$',
		 r'^Conflict: The call at Returns\.cpp line 517 stays a call: Guarded returns before its end, and a macro makes one of its returns \(ReturnOnZero\)\.$',
		 r'^Inline Function: Late, returns before its end, 1 call$',
		 r'^  Returns\.cpp line 592: assigned, its returns one exit$',
		 r"^Conflict: Argument 2 of the call at Returns\.cpp line 592 does something, and wouldn't be run if the function returned before it uses it\.$",
		 r'^Inline Function: Clamp, returns before its end, 2 calls$',
		 r'^  Returns\.cpp line 334: returned, its returns kept$',
		 r'^  Returns\.cpp line 580: taken out of an expression, its returns one exit$',
		 r'^Conflict: Argument 2 of the call at Returns\.cpp line 580 does something, and would be written 2 times\.$'] +
		WrittenLines(513, 'int UseGuarded(int iValue)\n{\n\tint\tiGuarded;\n\n\tiGuarded = Guarded(iValue);\n\treturn iGuarded;\n}'),
		[r'^Status: Inlined']),
	('inline-function-returns-braces', dict(MakeInlineReturnsCopy(), **{
		#What the body names of its class's base gets the call's object too.  A body that declares something after its first
		#statements is written in braces, whether it returns early or not; one whose variable has the name of an argument is
		#renamed there.  An argument that is a cast goes in parentheses before a ->.
		'WAIT_INDEX': '1', 'OPEN': 'Returns.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:open:Returns.cpp,edit:caret:693:8,edit:inlinefunction:keep,edit:open:Returns.cpp,edit:caret:601:26,edit:inlinefunction:keep,edit:open:Returns.cpp,edit:caret:634:10,edit:inlinefunction:keep,edit:open:Returns.cpp,edit:caret:615:11,edit:inlinefunction:keep,printdisklines:Returns.cpp'}),
		[r'^Inline Function: Size, returns before its end, 1 call$',
		 r'^  Returns\.cpp line 709: returned, its returns kept$',
		 r'^Status: Inlined Size: 1 call\.$',
		 r'^Inline Function: CNamedList::CountNamed, returns before its end, 1 call$',
		 r'^  Returns\.cpp line 650: assigned, on pcNamed->, outside the class, its returns one exit$',
		 r'^Status: Inlined CNamedList::CountNamed: 1 call\.$',
		 r'^Inline Function: Halved, statements, 1 call$',
		 r'^  Returns\.cpp line 691: taken out of an expression, its returns one exit$',
		 r'^Status: Inlined Halved: 1 call\.$',
		 r'^Inline Function: Doubled, returns before its end, 3 calls$',
		 r'^  Returns\.cpp line 668: taken out of an expression, its returns one exit$',
		 r'^  Returns\.cpp line 668: taken out of an expression, its returns one exit$',
		 r'^  Returns\.cpp line 679: returned, its returns kept$',
		 r'^Status: Inlined Doubled: 3 calls\.$'] +
		WrittenLines(646, 'int UseNamed(CNamedList* pcNamed, int iValue)\n{\n\tint\tiNamed;\n\n\tif (!pcNamed->Contains(iValue))\n\t{\n\t\tiNamed = -pcNamed->miName;\n\t}\n\telse\n\t{\n\t\tiNamed = pcNamed->miCount + pcNamed->miName;\n\t}\n\treturn iNamed;\n}') +
		WrittenLines(706, 'int UseHidden(int iTwice)\n{\n\tint\tiNotes;\n\n\tgiNotes++;\n\t{\n\t\tiNotes = giNotes;\n\t\tint\tiTwice2 = iTwice * 2;\n\t\tif (iTwice == 4)\n\t\t{\n\t\t\treturn 0;\n\t\t}\n\t\tgiNotes = iNotes + 1;\n\t\treturn iTwice2;\n\t}\n}') +
		WrittenLines(728, 'int UseHalved(int iValue)\n{\n\tint\tiHalf;\n\tint\tiHalved;\n\n\t{\n\t\tgiNotes++;\n\t\tint\tiHalf = iValue / 2;\n\t\tiHalved = iHalf + 1;\n\t}\n\tiHalf = iHalved + 3;\n\treturn iHalf;\n}') +
		WrittenLines(761, 'int UseSize(void* pvList)\n{\n\tif (!((CList*)pvList))\n\t{\n\t\treturn 0;\n\t}\n\treturn ((CList*)pvList)->miCount;\n}'),
		[r'overlap']),
	('inline-function-includes', dict(MakeInlineFilesCopy(), **{
		#A body in another file: that file is given an #include of the header of each thing the body names, of a type, a
		#function and a macro, and of what a macro's body names (LIMIT_SHIFTED's UNIT_SHIFT).  One that has the header,
		#or reaches it through another, isn't.  A header is given its own.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:69:5,edit:inlinefunction:keep,printdisklines:Lacks.cpp,edit:open:Gauge.cpp,edit:caret:123:5,edit:inlinefunction:keep,edit:open:Gauge.cpp,edit:caret:41:5,edit:inlinefunction:keep,'
				 'printdisklines:Has.cpp,printdisklines:Reaches.cpp,printdisklines:Panel.h'}),
		[r'^Status: Inlined Shifted: 1 call\.$'] +
		WrittenLines(1, '#include <stdio.h>\n#include "Panel.h"\n#include "Limits.h"\n#include "Units.h"\n\n') +
		[r'^46\|\tiResult = LIMIT_SHIFTED\(iValue\);$', r'^Status: Inlined Fitted: 1 call\.$', r'^Status: Inlined Scaled: 3 calls\.$'] +
		WrittenLines(1, '#include "Gauge.h"\n#include "Units.h"\n\n') +
		WrittenLines(9, 'int HasScaled(int iValue)\n{\n\tint\tiResult;\n\tSUnit\tsUnit;\n\n\tsUnit.iScale = UnitScale(iValue);\n\tsUnit.iOffset = 1;\n\tiResult = sUnit.iScale + sUnit.iOffset;\n\treturn iResult;\n}') +
		WrittenLines(1, '#include "Through.h"\n#include "Gauge.h"\n\n') +
		WrittenLines(3, '#include "Gauge.h"\n#include "Units.h"\n\n') +
		[r'^13\|\tint\t\tFit\(void\) \{ return UnitScale\(miWidth\) - 1; \}$'],
		[r'^Conflict', r'overlap']),
	('inline-function-includes-conflicts', dict(MakeInlineFilesCopy(), **{
		#What no #include can give the other file: a static function, a #define and a type of the function's own source
		#file (one that the other file has a different type of the same name of, too; not each of its members), and what
		#a header that #includes the other file has.  Nothing is inlined, unless it is asked for anyway.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:79:5,edit:inlinefunction:keep,edit:caret:99:5,edit:inlinefunction:keep,edit:caret:113:5,edit:inlinefunction:keep,edit:caret:89:5,edit:inlinefunction:keep,printdisklines:Lacks.cpp,edit:inlinefunction:keep:anyway'}),
		[r"^Conflict: The body names Half, which is Gauge\.cpp's own: the call at Lacks\.cpp line 57 is in another file\.$",
		 r"^Conflict: The body names SPair, which is Gauge\.cpp's own: the call at Lacks\.cpp line 83 is in another file\.$",
		 r"^Conflict: The body names SPair, which is Gauge\.cpp's own: the call at Reaches\.cpp line 32 is in another file\.$",
		 r"^Conflict: The body names FRAME_BORDER, whose header, Frame\.h, #includes Panel\.h: the call at Panel\.h line 11 can't have it\.$",
		 r"^Conflict: The body names CAP, which is Gauge\.cpp's own: the call at Lacks\.cpp line 70 is in another file\.$",
		 r'^2\|#include "Panel\.h"$', r'^3\|$', r'^57\|\tiResult = Trimmed\(iValue\);$', r'^70\|\tiResult = Capped\(iValue\);$', r'^83\|\tiResult = Paired\(iValue\);$',
		 r'^Status: Inlined Capped: 1 call\.$'],
		[r'SPair::', r'^Status: Inlined (Trimmed|Paired|Framed)']),
	('inline-function-access', dict(MakeInlineFilesCopy(), **{
		#A member the body names that the calling function can't: a private one of its class, though it is in a class
		#derived from it, and one of another object.  A protected one can be named in the derived class, but not of an
		#object of the base's; and one of a base inherited as protected can't be from outside.
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:20:12,edit:inlinefunction:keep,edit:caret:40:12,edit:inlinefunction:keep,edit:caret:30:12,edit:inlinefunction:keep,edit:caret:30:12,edit:inlinefunction:keep:anyway,printdisklines:Vat.cpp,edit:caret:143:16,edit:inlinefunction:keep'}),
		[r"^Conflict: The body names miRaw, which is private: the call at Vat\.cpp line 52 is outside the class\.$",
		 r"^Conflict: The body names miRaw, which is private: the call at Vat\.cpp line 62 is outside the class\.$",
		 r"^Conflict: The body names miSeen, which isn't public: the call at Vat\.cpp line 62 is outside the class\.$",
		 r"^Conflict: The body names miSeen, which isn't public: the call at Vat\.cpp line 135 is outside the class\.$",
		 r'^Status: Inlined CVat::Seen: 4 calls\.$', r'^52\|\treturn Raw\(\) \+ \(miSeen \+ 1\);$',
		 r"^Conflict: The body names iWide, which isn't public: the call at Vat\.cpp line 155 is outside the class\.$"],
		[r'^Conflict: The body names miSeen, .* line 52 ', r'^Status: Inlined CWideVat']),
	('inline-function-own-file', dict(MakeInlineFilesCopy(), **{
		#In its own file: a body that names a static function declared after the call; one that takes any number of
		#arguments, refused; and one with a static variable, which each copy of the body would have its own of, unless
		#there is one call and the function goes.  A const one that nothing writes is the same in each.
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:90:5,edit:inlinefunction:keep,edit:caret:100:5,edit:inlinefunction:keep,edit:caret:119:5,edit:inlinefunction:keep,edit:caret:119:5,edit:inlinefunction:all'}),
		[r'^Conflict: The body names VatHidden, which is declared after the call at Vat\.cpp line 72\.$',
		 r"^Inline Function: VatSum can't be inlined: it takes any number of arguments \(\.\.\.\)$",
		 r'^Conflict: Its variable iNext is static, and keeps its value from one call to the next: each copy of the body would have its own\.$',
		 r'^Status: Inlined VatNext: 1 call; the function is taken out\.$'],
		[r'^Conflict: Its variable iBy', r'^Status: Inlined Vat(Late|Sum)']),
	('inline-function-hidden-member', dict(MakeInlineFilesCopy(), **{
		#A member the body names that a class derived from its own has another of: Fill(2) in a CDeepKeg is its Fill(),
		#for a call in it or on an object of it.  One that overrides it is what the body called.
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:184:12,edit:inlinefunction:keep,edit:caret:194:12,edit:inlinefunction:keep,printdisklines:Vat.cpp'}),
		[r'^Conflict: The body names CKeg::Fill, and CDeepKeg has one of its own, which the call at Vat\.cpp line 226 would use\.$',
		 r'^Conflict: The body names CKeg::Fill, and CDeepKeg has one of its own, which the call at Vat\.cpp line 236 would use\.$',
		 r'^Status: Inlined CKeg::KindOf: 1 call\.$', r'^226\|\treturn Filled\(\) \+ Kind\(3\);$'],
		[r'^Conflict: The body names CKeg::Kind', r'^Status: Inlined CKeg::Filled']),
	('inline-function-captured', dict(MakeInlineFilesCopy(), **{
		#A name the body uses that is something else where the call is, and compiles there: a variable of the function
		#hides a member and a global, and a member of its class hides a function.
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:257:11,edit:inlinefunction:keep,edit:caret:290:5,edit:inlinefunction:keep,edit:caret:310:5,edit:inlinefunction:keep'}),
		[r'^Conflict: The body names CJar::miLeft, and the function at Vat\.cpp line 272 has a variable of that name\.$',
		 r'^Conflict: The body names Pour, and CJar has one of its own, which the call at Vat\.cpp line 302 would use\.$',
		 r'^Conflict: The body names giJarStep, and the function at Vat\.cpp line 322 has a variable of that name\.$'],
		[r'^Status: Inlined']),
	('inline-function-own-address', dict(MakeInlineFilesCopy(), **{
		#An object's address used through -> is the object, by "."; what a class's own operator & gives stays as it is written.
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp', 'CARET': '340:5',
		'DEBUG': 'edit:renamesearch:---s,edit:inlinefunction:keep,printdisklines:Vat.cpp'}),
		[r'^Status: Inlined VatOpen: 2 calls\.$', r'^352\|\treturn \(&cHolder\)->Raw\(\) \+ cVat\.Raw\(\);$'],
		[r'^Conflict: ']),
	('inline-function-renamed', dict(MakeInlineFilesCopy(), **{
		#A variable of the body's whose name the calling function uses gets a number, everywhere the body names it: past a
		#name the body has (i2), in a macro's argument, and in a block where the call's argument has the name.  One that a
		#macro names stays a conflict.  A type and an enumerator of the class get its name outside it.
		'WAIT_INDEX': '1', 'OPEN': 'Vat.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:409:13,edit:inlinefunction:keep,edit:caret:360:13,edit:inlinefunction:keep,edit:caret:395:13,edit:inlinefunction:keep,edit:caret:423:13,edit:inlinefunction:keep,edit:caret:378:23,edit:inlinefunction:keep,printdisklines:Vat.cpp'}),
		[r"^Conflict: Its variable i has a name the function at Vat\.cpp line 489 uses, and can't be renamed\.$",
		 r'^\d+\|\tint\ti3;$',
		 r'^\d+\|\tfor \(i3 = 0; i3 < 4; i3\+\+\)$',
		 r'^\d+\|\t\ti2 \+= pcRack->maiHeld\[i3\];$',
		 r'^\d+\|\treturn iHeld \+ i;$',
		 r'^\d+\|\tCRack::EShelf\teShelf;$',
		 r'^\d+\|\teShelf = CRack::SHELF_Low;$',
		 r'^\d+\|\tSTEP_ON\(i2\);$',
		 r'^\d+\|\t\tint\tiHalf2;$',
		 r'^\d+\|\t\tiHalf2 = iHalf / 2;$',
		 r'^\d+\|\t\tiAfter = iHalf2;$'],
		[r'^Conflict: Its variable i has .* line 446 ', r'^Status: Inlined CRack::Made']),
	('inline-function-includes-system', dict(MakeInlineFilesCopy(), **{
		#What the body names of the compiler's (strlen, size_t, INT_MAX): the <> #includes of its own file that bring it, but
		#not stdio.h, which string.h makes needless.  A file that has one, itself or through a header, isn't given it.
		'WAIT_INDEX': '1', 'OPEN': 'Length.cpp', 'CARET': '11:6',
		'DEBUG': 'edit:renamesearch:---s,edit:inlinefunction:keep,printdisklines:LengthBare.cpp,printdisklines:LengthHas.cpp,printdisklines:LengthReaches.cpp'}),
		[r'^Status: Inlined LengthOf: 3 calls\.$'] +
		WrittenLines(1, '#include <limits.h>\n#include <string.h>\n#include "Length.h"\n\n') +
		WrittenLines(1, '#include <string.h>\n#include <limits.h>\n#include "Length.h"\n\n') +
		WrittenLines(1, '#include <limits.h>\n#include "LengthThrough.h"\n\n'),
		[r'stdio', r'^Conflict']),
	('inline-function-this', dict(MakeInlineFilesCopy(), **{
		#A body that gives this to a function: the object's address, the pointer, what a class's own & gives if its -> is that
		#too (as a Ptr's), and what its -> gives if its & is something else.  this-> is the object's own . or ->.
		'WAIT_INDEX': '1', 'OPEN': 'Self.cpp', 'CARET': '8:12',
		'DEBUG': 'edit:renamesearch:---s,edit:inlinefunction:keep,printdisklines:Self.cpp'}),
		[r'^Status: Inlined CSelf::Weigh: 4 calls\.$'] +
		WrittenLines(88, '\tiWeight = WeighSelf(&cSelf, 1) + cSelf.miWeight;\n\tiWeight += WeighSelf(pcSelf, 2) + pcSelf->miWeight;\n'
		             '\tiWeight += WeighSelf(&pSelf, 3) + pSelf->miWeight;\n\tiWeight += WeighSelf(cKeeper.operator->(), 4) + cKeeper->miWeight;'),
		[r'^Conflict']),
	('inline-function-static-outside', dict(MakeInlineFilesCopy(), **{
		#A static function's body outside its class: the static member it names has the class's name, so that a parameter
		#there of the same name doesn't hide it.
		'WAIT_INDEX': '1', 'OPEN': 'Self.cpp', 'CARET': '110:12',
		'DEBUG': 'edit:renamesearch:---s,edit:inlinefunction:keep,printdisklines:Self.cpp'}),
		[r'^Status: Inlined CSelf::Doubled: 1 call\.$', r'^122\|\treturn CSelf::Grams\(Grams\) \* 2;$'],
		[r'^Conflict']),
	('inline-function-own-type', dict(MakeInlineFilesCopy(), **{
		#The variables declared for what a function returns and for a parameter it changes, of a type of its class: the
		#type has the class's name outside the class, and not in it.
		'WAIT_INDEX': '1', 'OPEN': 'Self.h', 'CARET': '64:9',
		'DEBUG': 'edit:renamesearch:---s,edit:inlinefunction:keep,edit:open:Self.h,edit:caret:70:8,edit:inlinefunction:keep,printdisklines:Self.cpp'}),
		[r'^Status: Inlined CTin::Grade: 2 calls\.$', r'^Status: Inlined CTin::Raised: 1 call\.$'] +
		WrittenLines(132, '\tEGrade\teGrade;\n\n\tmiHeld++;\n\teGrade = (miHeld > 3) ? GRADE_High : GRADE_Low;\n\treturn eGrade + 1;') +
		WrittenLines(146, '\tCTin::EGrade\teGrade;\n\n\tpcTin->miHeld++;\n\teGrade = (pcTin->miHeld > 3) ? CTin::GRADE_High : CTin::GRADE_Low;\n\treturn eGrade + 1;') +
		WrittenLines(160, '\tCTin::EGrade\teGrade;\n\tint\tiRaised;\n\n\teGrade = CTin::GRADE_Low;'),
		[r'^Conflict']),
	('inline-function-own-type-template', dict(MakeInlineFilesCopy(), **{
		#A class template's: its parameter is what the instance has, and a type of it the instance's.
		'WAIT_INDEX': '1', 'OPEN': 'Self.h', 'CARET': '103:6',
		'DEBUG': 'edit:renamesearch:---s,edit:inlinefunction:keep,edit:open:Self.h,edit:caret:109:7,edit:inlinefunction:keep,printdisklines:Self.cpp'}),
		[r'^Status: Inlined CCrate::Take: 1 call\.$', r'^Status: Inlined CCrate::Lid: 1 call\.$'] +
		WrittenLines(172, '\tlong\tiTake;\n\n\tpcCrate->miUsed++;') + WrittenLines(186, '\tCCrate<long>::SLid\tsLid;\n\n\tpcCrate->miUsed++;'),
		[r'^Conflict']),
	('inline-function-own-type-private', dict(MakeInlineFilesCopy(), **{
		#One that is private can't be named where the call is.
		'WAIT_INDEX': '1', 'OPEN': 'Self.h', 'CARET': '79:8',
		'DEBUG': 'edit:renamesearch:---s,edit:inlinefunction:keep'}),
		[r'^Conflict: The type of a variable it needs names ESeal, which is private: the call at Self\.cpp line 162 is outside the class\.$'], []),
	('inline-function-own-type-unknown', dict(MakeInlineFilesCopy(), **{
		#A static function's of a class template, called on no object: which instance's type it is isn't known.
		'WAIT_INDEX': '1', 'OPEN': 'Self.h', 'CARET': '115:14',
		'DEBUG': 'edit:renamesearch:---s,edit:inlinefunction:keep'}),
		[r"^Conflict: It names its class template's parameters, and what they are at the call at Self\.cpp line 192 isn't known\.$"], []),
	('inline-function-includes-undo', dict(MakeInlineFilesCopy(), **{
		#One undo (its first press only shows the edit, which is in another file) takes back the body and the #includes in all of them.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.cpp', 'CARET': '41:5',
		'DEBUG': 'edit:renamesearch:---s,edit:inlinefunction:all,printdisklines:Lacks.cpp,edit:undoall,edit:undoall,edit:saveall,printdisklines:Lacks.cpp,printdisklines:Has.cpp,printdisklines:Gauge.h'}),
		[r'^Status: Inlined Scaled: 3 calls; the function is taken out\.$', r'^3\|#include "Units\.h"$', r'^4\|$',
		 r'^2\|#include "Panel\.h"$', r'^3\|$', r'^18\|\tiResult = Scaled\(iValue\);$', r'^13\|\tiResult = Scaled\(iValue\);$', r'^4\|$', r'^5\|int Scaled\(int iValue\);$'],
		[]),
	('inline-function-temporaries', dict(MakeInlineFunctionCopy(), **{
		#A function that changes its parameter is inlined with a variable for it (numbered where the function it
		#goes into has the name), and a call inside a bigger expression is taken out of it: the statements before
		#the statement, what it returned in a variable.  A loop's condition and an arm of ?: keep their calls, so
		#the function stays.
		'WAIT_INDEX': '1', 'OPEN': 'Pump.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:33:9,edit:inlinablefunction,edit:inlinefunction:all:anyway,printdisklines:Pump.h,printdisklines:Pump.cpp'}),
		[r'^Inline Function: CPump::Bump, statements, 6 calls$', r'^  its parameter iA is changed: it gets a variable$',
		 r'^  Pump\.cpp line 144: assigned, on pcPump->, outside the class$', r'^  Pump\.cpp line 145: taken out of an expression, on pcPump->, outside the class$',
		 r'^  Pump\.cpp line 146: taken out of an expression, on pcPump->, outside the class$', r'^  Pump\.cpp line 146: taken out of an expression, on pcPump->, outside the class$',
		 r'^  Pump\.cpp line 150: in an expression, on pcPump->, outside the class$', r'^  Pump\.cpp line 154: in an expression, on pcPump->, outside the class$',
		 r"^Conflict: The call at Pump\.cpp line 150 is part of an expression it can't be taken out of, and Bump has statements: it stays a call\.$",
		 r'^Status: Inlined CPump::Bump: 4 calls, 2 left as they were\.$',
		 r'^33\|\tint\t\t\tBump\(int iA\);$',
		 r'^142\|\tint\tiTotal;$', r'^143\|\tint\tiA2;$', r'^144\|\tint\tiBump;$', r'^145\|\tint\tiBump2;$', r'^146\|\tint\tiBump3;$', r'^147\|$',
		 r'^148\|\tiA2 = 3;$', r'^149\|\tiA2 = iA2 \+ 1;$', r'^150\|\tiTotal = iA2;$', r'^151\|\tiA2 = iA;$', r'^152\|\tiA2 = iA2 \+ 1;$', r'^153\|\tiBump = iA2;$',
		 r'^154\|\tiTotal = iTotal \+ iBump \* 2;$', r'^157\|\tiBump2 = iA2;$', r'^158\|\tiA2 = 4;$', r'^160\|\tiBump3 = iA2;$', r'^161\|\tif \(iBump2 > iBump3\)$',
		 r'^165\|\twhile \(pcPump->Bump\(1\) < iTotal\)$', r'^169\|\treturn \(iTotal > 0\) \? pcPump->Bump\(iTotal\) : 0;$', r'^170 lines$'],
		[]),
	('inline-function-dialog', dict(MakeInlineFunctionCopy(), **{
		#Ctrl+Alt+N on a function: the dialog asks which calls, then Problems Detected if anything is in the way;
		#on something that is neither a variable nor a function the status line says so.
		'WAIT_INDEX': '1', 'OPEN': 'Pump.h', 'CARET': '26:9', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK|Cancel',
		'DEBUG': 'inlinevariable,answered:2,printstatus,edit:caret:30:15,inlinevariable,printstatus,edit:caret:16:8,inlinevariable,printstatus'}),
		[r'^Dialog \[Inline CPump::GetRate\] answered OK$', r'^Dialog \[Problems Detected\] answered Cancel$', r"^Status: Can't inline CPump::Kind: it is virtual\.$",
		 r'^Status: There is no variable or function at the caret to inline\.$'],
		[r'^Status: Inlined']),
	('extract-superclass', dict(MakeMoveMembersCopy(), **{
		#Extract Superclass: a field and two functions of CDrum become CBarrel, in Barrel.h (a guard, Drum.h's
		#includes, each under its access, with its comment) and Barrel.cpp (the function defined outside, renamed);
		#Roll is only declared there, pure virtual, and stays CDrum's.  CBarrel goes between CDrum and its base:
		#it derives from CVessel, and CDrum from CBarrel alone, whose Init still calls CVessel's.  Drum.h includes
		#Barrel.h; the files are in the project.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'CARET': '20:8',
		'DEBUG': 'edit:renamesearch:---s,edit:extractsuperclass:CKeg|Fill(int),edit:extractsuperclass:CBarrel|Fill(int),edit:extractsuperclass:CBarrel|miLevel;GetLevel();Fill(int)|Roll(),'
		         'printdisklines:Barrel.h,printdisklines:Barrel.cpp,printdisklines:Drum.h,printdisklines:Drum.cpp,printdisklines:MoveMembers.vcxproj'}),
		[r'^Extract Class: there is a CKeg already$', r"^Conflict: Fill\(int\) uses CDrum::miLevel, which CBarrel doesn't have\.$", r'^Extract Class: not extracted$',
		 r'^Status: Extracted the superclass CBarrel from CDrum: 4 members, in Barrel\.h and Barrel\.cpp\.$',
		 r'^1\|#ifndef __BARREL_H__$', r'^3\|#include "Vessel\.h"$', r'^4\|$', r'^5\|$', r'^6\|class CBarrel : public CVessel$', r'^7\|\{$', r'^8\|protected:$', r'^9\|\tint\t\tmiLevel;$', r'^10\|$', r'^11\|public:$',
		 r'^12\|\t//How full it is\.$', r'^13\|\tint\t\tGetLevel\(void\) \{ return miLevel; \}$', r'^14\|\tvoid\tFill\(int iAmount\);$', r'^15\|\tvirtual void\tRoll\(void\) =0;$', r'^16\|\};$', r'^19\|#endif // __BARREL_H__$',
		 r'^1\|#include "Barrel\.h"$', r'^2\|#include "Drum\.h"$', r'^9\|void CBarrel::Fill\(int iAmount\)$', r'^11\|\tmiLevel \+= iAmount;$', r'^12 lines$',
		 r'^4\|#include "Barrel\.h"$', r'^7\|class CDrum : public CBarrel$', r'^13\|\tint\t\tmiRate, miStep;$', r'^16\|\tvoid\tInit\(int iVolume\);$', r'^17\|\tint\t\tSpare\(void\);$',
		 r'^18\|\tvoid\tRoll\(void\) override;$', r'^32 lines$', r'^10\|\tCVessel::Init\(iVolume\);$', r'^19\|int CDrum::Spare\(void\)$', r'^29\|void CDrum::Roll\(void\)$', r'^72 lines$',
		 r'^\d+\|    <ClCompile Include="Barrel\.cpp" />$', r'^\d+\|    <ClInclude Include="Barrel\.h" />$'],
		[r'CDrum::Fill']),
	('extract-superclass-between', dict(MakeUsagesKernel(EXTRACT_KERNEL, EXTRACT_SHAPES), **{
		#Extract Superclass from a class with a base puts the new class between them, as IntelliJ's does: CPolygon
		#takes CSquare's base, CShape, and CSquare derives from CPolygon alone.  Area, which overrides CShape's,
		#moves and still overrides it; Corner uses CShape's miX, which CPolygon has, so nothing stands in the way;
		#CSquare's Init still calls CShape's; CRoundedSquare doesn't change.  The kernel builds, and Type Hierarchy
		#shows CPolygon between them.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '6:8',
		'DEBUG': 'edit:renamesearch:---s,edit:extractsuperclass:CPolygon|miSide;Area();Corner(),printdisklines:Polygon.h,printdisklines:Polygon.cpp,printdisklines:Shapes.h,'
		         'printdisklines:Shapes.cpp,waitindex,edit:caret:7:8,command:Navigate.TypeHierarchy,edit:printhierarchy,command:Build.Build,built,printbuild'}),
		[r'^Status: Extracted the superclass CPolygon from CSquare: 3 members, in Polygon\.h and Polygon\.cpp\.$',
		 r'^\d+\|#include "Shape\.h"$', r'^\d+\|class CPolygon : public CShape$', r'^\d+\|\tint\t\tmiSide;$', r'^\d+\|\tint\t\tArea\(void\) override;$', r'^\d+\|\tint\t\tCorner\(void\);$',
		 r'^\d+\|int CPolygon::Area\(void\)$', r'^\d+\|int CPolygon::Corner\(void\)$', r'^\d+\|\treturn miX \+ miSide;$',
		 r'^4\|#include "Polygon\.h"$', r'^7\|class CSquare : public CPolygon$', r'^12\|\tvoid\tInit\(int iSide\);$', r'^16\|class CRoundedSquare : public CSquare$', r'^23 lines$',
		 r'^6\|\tCShape::Init\(0, 0\);$', r'^13\|\treturn CSquare::Area\(\) - 1;$', r'^14 lines$',
		 r'^Hierarchy: Type: CSquare', r'^  CShape  Shape\.h$', r'^    CPolygon  Polygon\.h$', r'^ >    CSquare  Shapes\.h$', r'^        CRoundedSquare  Shapes\.h$',
		 r'^Polygon\.cpp \(\d+/\d+\)$', r'build succeeded\.$'],
		[r'^Conflict', r'^\d+\|int CSquare::(Area|Corner)', r'error']),
	('extract-superclass-bases', dict(MakeUsagesKernel(EXTRACT_BASES_KERNEL, EXTRACT_BASES), **{
		#The new class takes all the class's bases, each with the access the class had: a struct's public, not
		#written, written out; a protected one protected; a private one protected, so SWidget still reaches it; a
		#virtual one virtual; a qualified name as it is.  SWidget derives from CPart alone, public.  The kernel builds.
		'WAIT_INDEX': '1', 'OPEN': 'Widget.h', 'CARET': '6:9',
		'DEBUG': 'edit:renamesearch:---s,edit:extractsuperclass:CPart|miOwn;Total(),printdisklines:Part.h,printdisklines:Widget.h,command:Build.Build,built,printbuild'}),
		[r'^Status: Extracted the superclass CPart from SWidget: 2 members, in Part\.h and Part\.cpp\.$',
		 r'^\d+\|#include "Bases\.h"$', r'^\d+\|class CPart : public Parts::CNamed, protected CCounted, protected virtual CSized$', r'^\d+\|public:$',
		 r'^\d+\|\tint\t\tmiOwn;$', r'^\d+\|\tint\t\tTotal\(void\);$',
		 r'^4\|#include "Part\.h"$', r'^7\|struct SWidget : public CPart$', r'^\d+\|\tvoid\tInit\(void\);$',
		 r'build succeeded\.$'],
		[r'^Conflict', r'error']),
	('extract-interface', dict(MakeMoveMembersCopy(), **{
		#Extract Interface: the functions chosen are declared pure virtual in the new class, CDrum keeps its own and
		#derives from it.  A field can't go in one.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'CARET': '20:8',
		'DEBUG': 'edit:renamesearch:---s,edit:extractinterface:CFillable|Fill(int);miLevel,edit:extractinterface:CFillable|Fill(int);Roll(),printdisklines:Fillable.h,printdisklines:Drum.h,printdisklines:Drum.cpp'}),
		[r"^Extract Class: an interface has only functions, and miLevel isn't one$", r'^Status: Extracted the interface CFillable from CDrum: 2 members, in Fillable\.h\.$',
		 r'^6\|class CFillable$', r'^8\|public:$', r'^9\|\tvirtual void\tFill\(int iAmount\) =0;$', r'^10\|\tvirtual void\tRoll\(void\) =0;$', r'^11\|\};$', r'^14 lines$',
		 r'^4\|#include "Fillable\.h"$', r'^7\|class CDrum : public CVessel, public CFillable$', r'^13\|\tint\t\tmiLevel;$', r'^20\|\tvoid\tFill\(int iAmount\) override;$', r'^22\|\tvoid\tRoll\(void\) override;$', r'^36 lines$',
		 r'^19\|void CDrum::Fill\(int iAmount\)$', r'^82 lines$'],
		[r'^Conflict']),
	('extract-interface-comment-after-bases', dict(MakeMoveMembersCopy(), **{
		#A comment after the class's bases: the interface goes after the last base, before the comment (CommonLibraries
		#ExistingFacilitiesPlan question 11: the bases' end was found by stepping back from the brace over blanks only).
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'CARET': '20:8',
		'DEBUG': 'edit:renamesearch:---s,edit:replace:6|class CDrum : public CVessel|class CDrum : public CVessel // a drum: it rolls,edit:extractinterface:CFillable|Fill(int);Roll(),printdisklines:Drum.h'}),
		[r'^Extract Class: extracted$', r'^7\|class CDrum : public CVessel, public CFillable // a drum: it rolls$'],
		[r'rolls, public']),
	('extract-interface-comment-colon', dict(MakeMoveMembersCopy(), **{
		#A class with no bases and a colon in a comment after its name: the colon isn't the start of its bases
		#(CommonLibraries ExistingFacilitiesPlan question 11: the bases were found by scanning the text for ':').
		'WAIT_INDEX': '1', 'OPEN': 'Vessel.h', 'CARET': '14:10',
		'DEBUG': 'edit:renamesearch:---s,edit:replace:5|class CVessel|class CVessel // see: Drum.h,edit:extractinterface:CSealed|Seal(),printdisklines:Vessel.h'}),
		[r'^Extract Class: extracted$', r'^\d+\|class CVessel : public CSealed // see: Drum\.h$'],
		[r'Drum\.h, public']),
	('extract-class', dict(MakeMoveMembersCopy(), **{
		#Extract Class: the members become CGauge, all public, and CDrum has a field of it where the first of them
		#was; what CDrum still does with them goes through the field (mcGauge.miLevel, mcGauge.Fill(1)).  CGauge has
		#an Init of its own, empty, and CDrum's Init calls it after its base class's.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'CARET': '20:8',
		'DEBUG': 'edit:renamesearch:---s,edit:extractclass:CGauge|miSecret|miLevel,edit:extractclass:CGauge|mcGauge|miLevel;GetLevel();Fill(int),'
		         'printdisklines:Gauge.h,printdisklines:Gauge.cpp,printdisklines:Drum.h,printdisklines:Drum.cpp'}),
		[r'^Extract Class: the class has a miSecret already$', r'^Status: Extracted the class CGauge from CDrum: 3 members, in Gauge\.h and Gauge\.cpp\.$',
		 r'^6\|class CGauge$', r'^8\|public:$', r'^9\|\tint\t\tmiLevel;$', r'^10\|$', r'^11\|\tvoid\tInit\(void\);$', r'^12\|\t//How full it is\.$', r'^13\|\tint\t\tGetLevel\(void\) \{ return miLevel; \}$',
		 r'^14\|\tvoid\tFill\(int iAmount\);$', r'^15\|\};$',
		 r'^9\|void CGauge::Init\(void\)$', r'^10\|\{$', r'^11\|\}$', r'^18\|void CGauge::Fill\(int iAmount\)$', r'^20\|\tmiLevel \+= iAmount;$',
		 r'^4\|#include "Gauge\.h"$', r'^7\|class CDrum : public CVessel$', r'^12\|protected:$', r'^13\|\tCGauge\tmcGauge;$', r'^14\|\tint\t\tmiRate, miStep;$', r'^17\|\tvoid\tInit\(int iVolume\);$', r'^18\|\tint\t\tSpare\(void\);$',
		 r'^10\|\tCVessel::Init\(iVolume\);$', r'^11\|\tmcGauge\.Init\(\);$', r'^12\|\tmcGauge\.miLevel = 0;$', r'^32\|\tmcGauge\.Fill\(1\);$', r'^73 lines$'],
		[r'^Conflict']),
	('extract-superclass-dialog', dict(MakeMoveMembersCopy(), **{
		#The dialog: the new class's name typed, and the members in a table, the one at the caret ticked; Refactor
		#extracts it.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'CARET': '20:8', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:CBarrel', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'extractsuperclass,answered:1,printstatus'}),
		[r'^Dialog \[Extract Superclass from CDrum\] answered OK$', r'^Status: Extracted the superclass CBarrel from CDrum: 1 member, in Barrel\.h and Barrel\.cpp\.$'],
		[]),
	('extract-interface-dialog', dict(MakeMoveMembersCopy(), **{
		#Extract Interface's dialog, as Extract Superclass's: the new interface's name typed, and Refactor extracts it.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'CARET': '20:8', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:IBarrel', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'extractinterface,answered:1,printstatus'}),
		[r'^Dialog \[Extract Interface from CDrum\] answered OK$', r'^Status: Extracted the interface IBarrel from CDrum: 1 member, in IBarrel\.h\.$'],
		[]),
	('extract-class-dialog', dict(MakeMoveMembersCopy(), **{
		#Extract Class's dialog, as Extract Superclass's: the new class's name and its field's typed, and Refactor extracts
		#it.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'CARET': '20:8', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:CBarrel,tab,type:mcBarrel', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'extractclass,answered:1,printstatus'}),
		[r'^Dialog \[Extract Class from CDrum\] answered OK$', r'^Status: Extracted the class CBarrel from CDrum: 1 member, in Barrel\.h and Barrel\.cpp\.$'],
		[]),
	('extract-superclass-template', dict(MakeMoveMembersCopy(), **{
		#From a class template, where what moves names the template's parameter: the new class is a template of the
		#same parameters, the class derives from it with them, and the function defined outside the class goes with
		#its body in the new class.  CCrate's base, CBox<M>, is declared in Crate.h too, so CSized goes there,
		#between them, and no Sized.h is made.  The dialog (Cancel) is Extract Superclass's.
		'WAIT_INDEX': '1', 'OPEN': 'Crate.h', 'CARET': '19:8', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'edit:renamesearch:---s,extractsuperclass,answered:1,edit:extractsuperclass:CSized|Size(),printdisklines:Sized.h,printdisklines:Crate.h'}),
		[r'^Dialog \[Extract Superclass from CCrate\] answered Cancel$', r'^Status: Extracted the superclass CSized from CCrate: 1 member, in Crate\.h\.$',
		 r'^Disk lines Sized\.h:$', r'^\(none\)$',
		 r'^6\|class CBox$', r'^15\|template<class M>$', r'^16\|class CSized : public CBox<M>$', r'^18\|public:$', r'^19\|\tint\t\tSize\(void\) \{ return sizeof\(M\); \}$', r'^20\|\};$',
		 r'^23\|template<class M>$', r'^24\|class CCrate : public CSized<M>$', r'^30 lines$'],
		[r'CCrate<M>::Size', r'#include "Sized\.h"']),
]
