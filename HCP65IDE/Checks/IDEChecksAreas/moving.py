#The IDE checks of the refactorings that move code: Move, Move to Namespace, Move Members, Pull Up, Push Down,
#Copy Class.
#IDEChecks.py runs them, and its constants and the fixtures several areas use are theirs (CleanupPlan2 K4).
import os
from IDEChecks import *


def MakeStaticClashCopy():
	#A copy of Input/InlineFiles whose Vat.cpp has a Half of its own that isn't static: Gauge.cpp's is.
	asCopy = MakeInputCopy('InlineFiles')
	with open(os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Vat.cpp'), 'a', newline='') as cFile:
		cFile.write('\n\nint Half(int iValue)\n{\n\treturn iValue / 2;\n}\n')
	return asCopy


def MakeNamespacesMoreCopy():
	#A copy of Input/Namespaces where Shapes.h's Geometry has Count, which takes a CPointList, not a CPoint (Shapes.h:24),
	#and Drawing has CPen, whose friend declaration names Plot (:43), and an extern "C" block with Erase (:48); and
	#Top.cpp, a unit whose first line opens a namespace block, {, and a Geometry block after it with giMove (Top.cpp:8)
	#(CleanupPlan3 R10).
	asCopy = MakeNamespacesCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	szHeader = os.path.join(szFolder, 'Shapes.h')
	with open(szHeader, newline='') as cFile:
		szText = cFile.read()
	szText = szText.replace('\textern int\tgiCount;\n', '\textern int\tgiCount;\n\tclass CPointList;\n\tTLength\tCount(CPointList* pcList);\n')
	szText = szText.replace('\textern "C" void\tClear(void);\n', '\textern "C" void\tClear(void);\n\n\tclass CPen\n\t{\n\t\tfriend void\tPlot(Geometry::CPoint* pcPoint);\n\t};\n\n'
		'\textern "C"\n\t{\n\t\tvoid\tErase(void);\n\t}\n')
	with open(szHeader, 'w', newline='') as cFile:
		cFile.write(szText)
	with open(os.path.join(szFolder, 'Top.cpp'), 'w', newline='') as cFile:
		cFile.write('namespace Shapes {\nint\tgiTop = 1;\n}\n\n\nnamespace Geometry\n{\nint\tgiMove = 2;\n}\n')
	szProject = os.path.join(szFolder, 'Namespaces.vcxproj')
	with open(szProject, 'rb') as cFile:
		abText = cFile.read()
	abText = abText.replace(b'<ClCompile Include="Use.cpp" />', b'<ClCompile Include="Top.cpp" />\r\n    <ClCompile Include="Use.cpp" />')
	with open(szProject, 'wb') as cFile:
		cFile.write(abText)
	return asCopy


def MakeNamespacesFilesCopy():
	#A copy of Input/Namespaces where Drawing.h #includes Constants.h only #ifdef SHAPES_EXTRA and its Geometry block
	#has CBrush (Drawing.h:12), with Width defined in Drawing.cpp's Geometry block; Shapes.h declares CBrush ahead
	#(class CBrush;); and the project has Util/Tools.h, empty, and Util/Tools.cpp, which ends with an #ifdef _WIN32
	#block (CleanupPlan3 R11).
	asCopy = MakeNamespacesCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	def Edit(szName, szOld, szNew):
		szPath = os.path.join(szFolder, szName)
		with open(szPath, newline='') as cFile:
			szText = cFile.read()
		assert szOld in szText
		with open(szPath, 'w', newline='') as cFile:
			cFile.write(szText.replace(szOld, szNew, 1))
	Edit('Drawing.h', '#define __DRAWING_H__\n', '#define __DRAWING_H__\n#ifdef SHAPES_EXTRA\n#include "Constants.h"\n#endif\n')
	Edit('Drawing.h', '\tint\tHalf(int i);\n', '\tint\tHalf(int i);\n\n\tclass CBrush\n\t{\n\tpublic:\n\t\tint\tmiWidth;\n\n\t\tint\tWidth(void);\n\t};\n')
	Edit('Drawing.cpp', '\t\treturn i / 2;\n\t}\n', '\t\treturn i / 2;\n\t}\n\n\n\t//////////////////////////////////////////////////////////////////////////\n\t//\n\t//\n'
		'\t//////////////////////////////////////////////////////////////////////////\n\tint CBrush::Width(void)\n\t{\n\t\treturn miWidth;\n\t}\n')
	Edit('Shapes.h', '\tTLength\tArea(CPoint* pcPoint);\n', '\tTLength\tArea(CPoint* pcPoint);\n\tclass CBrush;\n')
	os.makedirs(os.path.join(szFolder, 'Util'))
	open(os.path.join(szFolder, 'Util', 'Tools.h'), 'w').close()
	with open(os.path.join(szFolder, 'Util', 'Tools.cpp'), 'w', newline='') as cFile:
		cFile.write('#ifdef _WIN32\nint\tgiWindows = 1;\n#endif\n')
	szProject = os.path.join(szFolder, 'Namespaces.vcxproj')
	with open(szProject, 'rb') as cFile:
		abText = cFile.read()
	abText = abText.replace(b'<ClCompile Include="Use.cpp" />', b'<ClCompile Include="Use.cpp" />\r\n    <ClCompile Include="Util\\Tools.cpp" />')
	abText = abText.replace(b'<ClInclude Include="Shapes.h" />', b'<ClInclude Include="Shapes.h" />\r\n    <ClInclude Include="Util\\Tools.h" />')
	with open(szProject, 'wb') as cFile:
		cFile.write(abText)
	return asCopy


def MakeInlineFoldersCopy():
	#MakeInlineFilesCopy's with two source files in its Calls folder, which name its headers from the folder above it
	#(InlineFiles/Panel.h): Called.cpp calls Shifted and Lengthed.cpp uses CLengths, both through another header than the
	#one that has it.  Each has an #include in an #ifdef after its others, and a string with a line that looks like one.
	asCopy = MakeInlineFilesCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	os.makedirs(os.path.join(szFolder, 'Calls'))
	for szName, szHeader, szCode in (('Called.cpp', 'Panel.h', 'int Called(void)\n{\n\treturn Shifted(3);\n}\n'), ('Lengthed.cpp', 'LengthThrough.h', 'int Lengthed(CLengths* pcLengths)\n{\n\treturn pcLengths != 0;\n}\n')):
		with open(os.path.join(szFolder, 'Calls', szName), 'w', newline='') as cFile:
			cFile.write('#include "InlineFiles/%s"\n#ifdef _WIN32\n#include <windows.h>\n#endif\n\n\nconst char*\tgsz%s = "\\\n#include <Twice.h>\\n\\\nint x;\\n";\n\n\n%s' % (szHeader, szName[:-4], szCode))
	szProject = asCopy['SOLUTION']
	with open(szProject, 'rb') as cFile:
		abText = cFile.read()
	for abOld, abNew in ((b'    <ClCompile Include="Has.cpp" />\r\n', b'    <ClCompile Include="Has.cpp" />\r\n    <ClCompile Include="Calls\\Called.cpp" />\r\n    <ClCompile Include="Calls\\Lengthed.cpp" />\r\n'),
			(b'  <ItemGroup>\r\n', b'  <ItemDefinitionGroup Condition="\'$(Configuration)|$(Platform)\'==\'Debug|Win32\'">\r\n    <ClCompile>\r\n      <AdditionalIncludeDirectories>..</AdditionalIncludeDirectories>\r\n'
				b'    </ClCompile>\r\n  </ItemDefinitionGroup>\r\n  <ItemGroup>\r\n')):
		assert abOld in abText
		abText = abText.replace(abOld, abNew, 1)
	with open(szProject, 'wb') as cFile:
		cFile.write(abText)
	return asCopy


def MakeGCCMathCopy():
	#MakeGCCOptionsCopy's library with a function that uses sin, whose <math.h> is in a header its file has, and with
	#another header and source file.  Both have <stdlib.h>, which GCC's own #ifdef keeps from bringing <math.h>.
	asCopy = MakeGCCOptionsCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	for szName, szText in (('Library.cpp', '#include "Numbers.h"\n#include "Library.h"\n\n\ndouble Turned(double fAngle)\n{\n\treturn sin(fAngle);\n}\n'),
			('Numbers.h', '#ifndef __NUMBERS_H__\n#define __NUMBERS_H__\n#include <stdlib.h>\n#include <math.h>\n\n\n#endif\n'), ('Library.h', '#ifndef __LIBRARY_H__\n#define __LIBRARY_H__\n\n\ndouble\tTurned(double fAngle);\n\n\n#endif\n'),
			('Other.h', '#ifndef __OTHER_H__\n#define __OTHER_H__\n\n\nint\tOther(void);\n\n\n#endif\n'), ('Other.cpp', '#include <stdlib.h>\n#include "Other.h"\n\n\nint Other(void)\n{\n\treturn 1;\n}\n')):
		with open(os.path.join(szFolder, szName), 'w', newline='') as cFile:
			cFile.write(szText)
	with open(os.path.join(szFolder, 'Library.vcxproj'), 'rb') as cFile:
		abText = cFile.read()
	abOld = b'    <ClCompile Include="Library.cpp" />\r\n'
	assert abOld in abText
	with open(os.path.join(szFolder, 'Library.vcxproj'), 'wb') as cFile:
		cFile.write(abText.replace(abOld, abOld + b'    <ClCompile Include="Other.cpp" />\r\n    <ClInclude Include="Library.h" />\r\n    <ClInclude Include="Numbers.h" />\r\n    <ClInclude Include="Other.h" />\r\n'))
	return asCopy


def MakeMoveMembersListCopy():
	#MakeMoveMembersCopy's with a CMakeLists.txt that lists the program's sources on one line, as add_executable often does.
	asCopy = MakeMoveMembersCopy()
	open(os.path.join(os.path.dirname(asCopy['SOLUTION']), 'CMakeLists.txt'), 'w', newline='').write(
		'cmake_minimum_required(VERSION 3.10)\nproject(MoveMembers)\nadd_executable(MoveMembers Main.cpp Drum.cpp)\n')
	return asCopy


def MakeMoveMembersRackCopy():
	#A copy of Input/MoveMembers where CRack declares CRack* Next(void) (Rack.h:21), which names the class below its
	#base (CleanupPlan3 R12).
	asCopy = MakeMoveMembersCopy()
	szPath = os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Rack.h')
	with open(szPath, newline='') as cFile:
		szText = cFile.read()
	szText = szText.replace('\tint\t\tDepth(void) { return miDepth; }\n', '\tint\t\tDepth(void) { return miDepth; }\n\tCRack*\tNext(void);\n', 1)
	with open(szPath, 'w', newline='') as cFile:
		cFile.write(szText)
	return asCopy


CHECKS = [
	('pull-up-assembly', dict(MakeMoveAssemblyCopy(), **{
		#Pull Members Up where hand written assembly names the members by the compiler's labels: a field's layout
		#constant, a function's label (twice) and an overload's that is told by its parameters get the class they
		#went to.  The overload whose label fits another overload too (Drain(int)'s Fi could be Drain(int32)'s, as
		#BaseLib's int32 is int on the 65C64) is left, and said; what stayed in the class keeps its labels.
		'WAIT_INDEX': '1', 'OPEN': 'Tun.h', 'CARET': '14:7',
		'DEBUG': 'edit:renamesearch:---s,edit:pullup:CVat|miLevel;Fill();Drain(int);Drain(char),printdisklines:TunW65C816.asm,printdisklines:Tun.h,edit:undoall,edit:undoall,edit:saveall,printdisklines:TunW65C816.asm'}),
		[r"^Status: Pulled 4 members up from CTun to CVat; 4 labels in assembly changed; 1 label that may be an overload's left\.$",
		 r'^6\|\t\tlda CVat_miLevel,x$', r'^7\|\t\tjsr _CVat__Fill$', r'^8\|\t\tjsr _CTun__Stir$', r'^9\|\t\tjsr _CTun__Drain__Fi$', r'^10\|\t\tjsr _CTun__Drain__Fl$',
		 r'^11\|\t\tjsr _CVat__Drain__Fc$', r'^12\|\t\tjsr _CVat__Init$', r'^13\|\t\tjsr _CVat__Fill$', r'^14 lines$',
		 r'^12\|\tvoid\tFill\(void\);$', r'^6\|\t\tlda CTun_miLevel,x$', r'^11\|\t\tjsr _CTun__Drain__Fc$'],
		[]),
	('move-members-pull-up', dict(MakeMoveMembersCopy(), **{
		#Pull Members Up: what is found for the class the caret is in (its members, their access, where each is
		#defined, and its base classes), and the member at the caret moved: its declaration to the end of the base
		#class's public part, lined up with the declarations there, and its definition to the base class's source
		#file under the base class's name.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'CARET': '20:8',
		'DEBUG': 'edit:renamesearch:---s,edit:pullable,edit:pullup:CVessel|Spare(),printdisklines:Vessel.h,printdisklines:Drum.h,printdisklines:Vessel.cpp,printdisklines:Drum.cpp'}),
		[r'^Pull Members Up: CDrum to CVessel$', r'^  private field miSecret$', r'^  protected field miLevel$',
		 r"^  protected field miRate, can't be moved: it is declared with miStep in one declaration$", r'^  public function Init\(int\), defined in Drum\.cpp$',
		 r'^  public function GetLevel\(\)$', r'^  public function Spare\(\), defined in Drum\.cpp, chosen$',
		 r'^Status: Pulled Spare\(\) up from CDrum to CVessel\.$', r'^Move members: moved$',
		 r'^14\|\tvoid\t\t\tSeal\(void\);$', r'^15\|\tint\t\t\t\tSpare\(void\);$', r'^16\|\};$',
		 r'^19\|\tvoid\tFill\(int iAmount\);$', r'^20\|\tvoid\tRoll\(void\);$',
		 r'^31\|\}$', r'^32\|$', r'^33\|$', r'^34\|/{74}$', r'^38\|int CVessel::Spare\(void\)$', r'^40\|\treturn miVolume - 1;$', r'^41 lines$',
		 r'^19\|void CDrum::Fill\(int iAmount\)$', r'^22\|\}$', r'^23\|$', r'^24\|$', r'^25\|/{74}$', r'^29\|void CDrum::Roll\(void\)$', r'^72 lines$'],
		[r'^Conflict', r'CDrum::Spare']),
	('move-members-pull-up-field', dict(MakeMoveMembersCopy(), **{
		#A field pulled up goes after the base class's last field of its access, not after the functions at the end
		#of the part.
		'WAIT_INDEX': '1', 'OPEN': 'Rack.h', 'CARET': '18:8',
		'DEBUG': 'edit:renamesearch:---s,edit:pullup:CRackBase|miDepth,printdisklines:Rack.h'}),
		[r'^Status: Pulled miDepth up from CRack to CRackBase\.$', r'^8\|\tint\t\tmiSlots;$', r'^9\|\tint\t\tmiDepth;$', r'^10\|$', r'^11\|\tvoid\tInit\(void\) \{ miSlots = 0; \}$',
		 r'^16\|class CRack : public CRackBase$', r'^18\|public:$', r'^19\|\tint\t\tDepth\(void\) \{ return miDepth; \}$', r'^23 lines$'],
		[]),
	('move-members-pull-up-several', dict(MakeMoveMembersCopy(), **{
		#Several at once: a field to the base class's protected part, a function defined in the class with the comment
		#over it, and a static function with its definition.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'CARET': '20:8',
		'DEBUG': 'edit:renamesearch:---s,edit:pullup:CVessel|miLevel;GetLevel();Count(),printdisklines:Vessel.h,printdisklines:Drum.h,printdisklines:Vessel.cpp'}),
		[r'^Status: Pulled 3 members up from CDrum to CVessel\.$',
		 r'^8\|\tint\t\tmiVolume;$', r'^9\|\tint\t\tmiLevel;$', r'^10\|$', r'^11\|public:$', r'^15\|\tvoid\t\t\tSeal\(void\);$', r'^16\|\t//How full it is\.$',
		 r'^17\|\tint\t\t\t\tGetLevel\(void\) \{ return miLevel; \}$', r'^18\|\tstatic int\t\tCount\(void\);$', r'^19\|\};$',
		 r'^11\|protected:$', r'^12\|\tint\t\tmiRate, miStep;$', r'^15\|\tvoid\tInit\(int iVolume\);$', r'^16\|\tvoid\tFill\(int iAmount\);$', r'^19\|\tvoid\tHide\(void\);$',
		 r'^38\|int CVessel::Count\(void\)$'],
		[r'^Conflict']),
	('move-members-pull-up-conflicts', dict(MakeMoveMembersCopy(), **{
		#What stands in the way: a member that uses one the base class won't have; a private one the class's others
		#use; one declared with another; one the base class has already.  Nothing is moved.  Then a function pulled up
		#abstract: the base class gets it pure virtual and the class keeps its own.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'CARET': '20:8',
		'DEBUG': 'edit:renamesearch:---s,edit:pullup:CVessel|Fill(int),edit:pullup:CVessel|miSecret,edit:pullup:CVessel|miRate,edit:pullup:CVessel|Init(int),edit:pullup:CVessel|Nope,'
		         'edit:pullup:CVessel|miLevel|Count(),edit:pullup:CVessel|Fill(int);miLevel,edit:undoall,edit:undoall,edit:pullup:CVessel||Roll(),printdisklines:Vessel.h,printdisklines:Drum.h'}),
		[r"^Conflict: Fill\(int\) uses CDrum::miLevel, which CVessel doesn't have\.$", r'^Move members: not moved$',
		 r'^Conflict: miSecret will be private in CVessel: CDrum::Hide uses it\.$', r"^Conflict: miRate can't be moved: it is declared with miStep in one declaration\.$",
		 r'^Conflict: CVessel already has Init\(int\)\.$', r'^Move members: there is no Nope$',
		 r"^Conflict: Count\(\) can't be abstract: only a function that isn't static or a template can be\.$",
		 r'^Status: Pulled 2 members up from CDrum to CVessel\.$', r'^Status: Pulled Roll\(\) up from CDrum to CVessel\.$',
		 r'^14\|\tvoid\t\t\tSeal\(void\);$', r'^15\|\tvirtual void\tRoll\(void\) =0;$', r'^16\|\};$', r'^12\|\tint\t\tmiLevel;$', r'^21\|\tvoid\tRoll\(void\) override;$', r'^35 lines$'],
		[]),
	('move-members-push-down', dict(MakeMoveMembersCopy(), **{
		#Push Members Down: the classes that derive from the class each get the member and a copy of its definition
		#under their own name, in the file their functions are defined in.  A use through the class itself stands in
		#the way (pcVessel->Seal(), not cDrum.Seal(): the object's type is asked of the compiler); Continue pushes
		#it down all the same.
		'WAIT_INDEX': '1', 'OPEN': 'Vessel.h', 'CARET': '14:10',
		'DEBUG': 'edit:renamesearch:---s,edit:pushable,edit:pushdown:*|Seal(),edit:pushdownanyway:*|Seal(),'
		         'printdisklines:Vessel.h,printdisklines:Drum.h,printdisklines:Vessel.cpp,printdisklines:Drum.cpp'}),
		[r'^Push Members Down: CVessel to CDrum, CKeg$', r'^  public function Seal\(\), defined in Vessel\.cpp, chosen$',
		 r"^Conflict: main uses Seal\(\) \(Main\.cpp line 20\), which CVessel won't have\.$", r'^Move members: not moved$',
		 r'^Status: Pushed Seal\(\) down from CVessel to CDrum, CKeg\.$',
		 r'^13\|\tvirtual void\tVent\(void\);$', r'^14\|\};$',
		 r'^23\|\tvoid\tHide\(void\);$', r'^24\|\tvoid\tSeal\(void\);$', r'^25\|\};$', r'^32\|\tvoid\tVent\(void\) override;$', r'^33\|\tvoid\tSeal\(void\);$', r'^34\|\};$',
		 r'^18\|void CVessel::Vent\(void\)$', r'^21 lines$',
		 r'^79\|void CKeg::Vent\(void\)$', r'^82\|\}$', r'^83\|$', r'^84\|$', r'^85\|/{74}$', r'^89\|void CDrum::Seal\(void\)$', r'^91\|\tmiVolume\+\+;$', r'^92\|\}$', r'^93\|$', r'^94\|$', r'^95\|/{74}$',
		 r'^99\|void CKeg::Seal\(void\)$', r'^102 lines$'],
		[r'Main\.cpp line 18', r'CVessel::Seal']),
	('move-members-push-down-override', dict(MakeMoveMembersCopy(), **{
		#Push Members Down of the virtual Vent with its body: CDrum gets a copy, and CKeg's own Vent overrides nothing
		#now, so it isn't marked override (CleanupPlan3 R12: it kept override, which doesn't compile).
		'WAIT_INDEX': '1', 'OPEN': 'Vessel.h', 'CARET': '13:16',
		'DEBUG': 'edit:renamesearch:---s,edit:pushdownanyway:*|Vent(),printdisklines:Drum.h'}),
		[r'^Status: Pushed Vent\(\) down from CVessel to CDrum, CKeg\.$', r'^\d+\|\tvirtual void\tVent\(void\);$', r'^\d+\|class CKeg : public CVessel$', r'^\d+\|\tvoid\tVent\(void\);$'],
		[r'Vent\(void\) override']),
	('move-members-pull-up-declares-ahead', dict(MakeMoveMembersRackCopy(), **{
		#Pull Members Up of Next, which names CRack, below the base it goes to: CRack is declared ahead of CRackBase
		#(CleanupPlan3 R12: it wasn't, and the base named a class not yet declared).
		'WAIT_INDEX': '1', 'OPEN': 'Rack.h', 'CARET': '21:10',
		'DEBUG': 'edit:renamesearch:---s,edit:pullup:CRackBase|Next(),printdisklines:Rack.h'}),
		[r'^Status: Pulled Next\(\) up from CRack to CRackBase\.$', r'^\d+\|class CRack;$', r'^\d+\|class CRackBase$', r'^\d+\|\tCRack\*\tNext\(void\);$', r'^\d+\|class CRack : public CRackBase$'],
		[]),
	('move-members-one-line-class', dict(MakeMoveMembersOneLineCopy(), **{
		#Push Members Down into a class on one line: the line is broken after its {, the member's part and the member
		#before its } (CleanupPlan3 R14: they went before the whole line, and the class was written again).
		'WAIT_INDEX': '1', 'OPEN': 'Vessel.h', 'CARET': '8:8',
		'DEBUG': 'edit:renamesearch:---s,edit:pushdownanyway:CTiny|miVolume,printdisklines:Drum.h'}),
		[r'^\d+\|class CTiny : public CVessel \{$', r'^\d+\|protected:$', r'^\d+\|\tint\t+miVolume;$', r'^\d+\|\};$'],
		[r'CVessel \{protected', r'^\d+\|class CTiny.*\n.*class CTiny']),
	('move-members-push-down-abstract', dict(MakeMoveMembersCopy(), **{
		#Kept abstract: the class keeps the function pure virtual, so nothing that uses it is in the way; a class that
		#overrides it already keeps its own.  A field that the class's own functions use can't go.
		'WAIT_INDEX': '1', 'OPEN': 'Vessel.h', 'CARET': '14:10',
		'DEBUG': 'edit:renamesearch:---s,edit:pushdown:*||Vent(),edit:pushdown:CDrum|miVolume,printdisklines:Vessel.h,printdisklines:Drum.h,printdisklines:Vessel.cpp,printdisklines:Drum.cpp'}),
		[r'^Status: Pushed Vent\(\) down from CVessel to CDrum, CKeg\.$',
		 r"^Conflict: CKeg::Tap uses miVolume \(Drum\.cpp line 71\), which CVessel won't have\.$", r"^Conflict: CVessel::Init uses miVolume \(Vessel\.cpp line 10\), which CVessel won't have\.$", r'^Move members: not moved$',
		 r'^8\|\tint\t\tmiVolume;$', r'^13\|\tvirtual void\tVent\(void\) =0;$', r'^14\|\tvoid\t\t\tSeal\(void\);$',
		 r'^23\|\tvoid\tHide\(void\);$', r'^24\|\tvirtual void\tVent\(void\) override;$', r'^25\|\};$', r'^31\|\tvoid\tTap\(void\);$', r'^32\|\tvoid\tVent\(void\) override;$', r'^33\|\};$',
		 r'^18\|void CVessel::Seal\(void\)$', r'^21 lines$', r'^79\|void CKeg::Vent\(void\)$', r'^89\|void CDrum::Vent\(void\)$', r'^91\|\tmiVolume = 0;$', r'^92 lines$'],
		[r'CVessel::Vent', r'CDrum::Spare uses']),
	('move-members-template', dict(MakeMoveMembersCopy(), **{
		#A class template's member defined outside it goes to the class template it derives from with its body in the
		#class: it needs no template<...> and no class's name there.
		'WAIT_INDEX': '1', 'OPEN': 'Crate.h', 'CARET': '19:8',
		'DEBUG': 'edit:renamesearch:---s,edit:pullable,edit:pullup:CBox|Size(),printdisklines:Crate.h'}),
		[r'^Pull Members Up: CCrate to CBox \(template\)$', r'^  public function Size\(\), defined in Crate\.h, chosen$', r'^Status: Pulled Size\(\) up from CCrate to CBox\.$',
		 r'^11\|\tM\*\t\tGet\(void\) \{ return &mcItem; \}$', r'^12\|\tint\t\tSize\(void\) \{ return sizeof\(M\); \}$', r'^13\|\};$', r'^17\|class CCrate : public CBox<M>$', r'^23 lines$'],
		[r'CCrate<M>::Size']),
	('move-members-refused', dict(MakeMoveMembersCopy(), **{
		#A class with nowhere for its members to go, and no class at the caret.
		'WAIT_INDEX': '1', 'OPEN': 'Vessel.h', 'CARET': '14:10',
		'DEBUG': 'edit:renamesearch:---s,edit:pullable,edit:open:Drum.h,edit:caret:20:8,edit:pushable,edit:caret:3:3,edit:pullable'}),
		[r"^Pull Members Up: CVessel can't be: it has no base class in the solution$", r"^Push Members Down: CDrum can't be: no class in the solution derives from it$", r'^Pull Members Up: no class$'],
		[]),
	('move-members-dialog', dict(MakeMoveMembersCopy(), **{
		#The dialogs: the member at the caret is the one ticked, and Refactor moves it; what stands in the way is shown
		#in Problems Detected, where Cancel moves nothing.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'CARET': '20:8', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK|OK|Cancel',
		'DEBUG': 'pullmembersup,answered:1,printstatus,edit:open:Drum.h,edit:caret:19:8,pullmembersup,answered:3,printstatus'}),
		[r'^Dialog \[Pull Members Up from CDrum\] answered OK$', r'^Status: Pulled Spare\(\) up from CDrum to CVessel\.$',
		 r'^Dialog \[Pull Members Up from CDrum\] answered OK$', r'^Dialog \[Problems Detected\] answered Cancel$'],
		[r'Pulled Fill']),
	('move-members-push-down-dialog', dict(MakeMoveMembersCopy(), **{
		#Push Members Down's dialog, as Pull Members Up's: the member at the caret is the one ticked, and Refactor moves it.
		'WAIT_INDEX': '1', 'OPEN': 'Vessel.h', 'CARET': '13:16', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK|OK',
		'DEBUG': 'pushmembersdown,answered:1,printstatus'}),
		[r'^Dialog \[Push Members Down from CVessel\] answered OK$', r'^Status: Pushed Vent\(\) down from CVessel to CDrum, CKeg\.$'],
		[]),
	('move-namespace-class', dict(MakeNamespacesCopy(), **{
		#Move to Namespace (Refactorings.txt 21): CPoint from Geometry to a new namespace Shapes, alone (Area, which takes
		#it, not ticked to go with it).  Problems Detected says Geometry's Area takes it (argument dependent lookup).  Its declaration and its members' definitions in
		#Geometry's blocks go into Shapes blocks where they are (Geometry's closed before and opened after); what they
		#name of Geometry is qualified; every use names Shapes::CPoint.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:10:9,edit:movetonamespacealone:Shapes,printdisklines:Shapes.h,printdisklines:Shapes.cpp,printdisklines:Main.cpp,printdisklines:ShapesW65C816.asm'}),
		[r'^Move to Namespace: Geometry::CPoint from \[Geometry\], 3 declarations: Shapes\.h\[1\] Shapes\.cpp\[1\] Shapes\.cpp\[1\], taken by: Geometry::Area\(Geometry::CPoint\*\)$', r'^Dialog \[Problems Detected\] answered OK$',
		 r'^Move to Namespace status: Moved Geometry::CPoint to Shapes: 8 uses; 4 labels in assembly changed\.$',
		 r'^7\|\ttypedef int\tTLength;$', r'^8\|\}$', r'^11\|namespace Shapes$', r'^12\|\{$', r'^13\|\tclass CPoint$', r'^16\|\t\tGeometry::TLength\tmiX;$',
		 r'^19\|\t\tvoid\tInit\(Geometry::TLength iX, Geometry::TLength iY\);$', r'^21\|\t\};$', r'^22\|\}$', r'^25\|namespace Geometry$', r'^27\|\tTLength\tArea\(Shapes::CPoint\* pcPoint\);$',
		 r'^\d+\|\tvoid\tPlot\(Shapes::CPoint\* pcPoint\);$',
		 r'^6\|\tint\tgiCount = 1;$', r'^7\|\}$', r'^10\|namespace Shapes$', r'^16\|\tvoid CPoint::Init\(Geometry::TLength iX, Geometry::TLength iY\)$', r'^19\|\t\tmiY = Geometry::Detail::Twice\(iY\);$',
		 r'^27\|\tGeometry::TLength CPoint::Sum\(void\)$', r'^31\|\}$', r'^38\|Geometry::TLength Geometry::Area\(Shapes::CPoint\* pcPoint\)$', r'^58\|void Drawing::Plot\(Shapes::CPoint\* pcPoint\)$',
		 r'^14\|\tShapes::CPoint\t\t\t\tcPoint;$', r'^15\|\tShapes::CPoint\tcOther;$',
		 r'^5\|_Shapes__CPoint__Sum:$', r'^7\|_Geometry__Area__FPC14Shapes__CPoint:$', r'^8\|\t\tjsr _Shapes__CPoint__Sum$', r'^13\|_Drawing__Plot__FPC14Shapes__CPoint:$'],
		[r'^\d+\|.*Geometry::CPoint']),
	('move-namespace-takers-whole-name', dict(MakeNamespacesMoreCopy(), **{
		#Move to Namespace of CPoint: Count takes a CPointList, whose name only starts with CPoint's, so it isn't a
		#function that takes it (CleanupPlan3 R10: it was, and went with it).
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:10:9,edit:movablenamespace'}),
		[r'Area'],
		[r'Count']),
	('move-namespace-extern-c', dict(MakeNamespacesMoreCopy(), **{
		#Move to Namespace of Erase, in an extern "C" block: refused, as the whole block would be moved (CleanupPlan3
		#R10).
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:48:9,edit:movetonamespace:Shapes,printdisklines:Shapes.h'}),
		[r'a declaration of it is in an extern "C" block', r'^46\|\textern "C"$', r'^48\|\t\tvoid\tErase\(void\);$'],
		[r'^Status: Moved', r'namespace Shapes']),
	('move-namespace-first-line-block', dict(MakeNamespacesMoreCopy(), **{
		#Move to Namespace of giMove to Shapes in a file whose first line opens Shapes's block (namespace Shapes {): the
		#block before is read without going before the file's start (CleanupPlan3 R10).
		'WAIT_INDEX': '1', 'OPEN': 'Top.cpp',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:8:6,edit:movetonamespace:Shapes,printdisklines:Top.cpp'}),
		[r'^Move to Namespace status: Moved', r'^1\|namespace Shapes \{$', r'giMove = 2;'],
		[]),
	('move-namespace-class-with', dict(MakeNamespacesCopy(), **{
		#Move to Namespace of a class offers its old namespace's functions that take it, ticked, to go with it
		#(question 63): Area goes to Shapes with CPoint, into the same block, its definition Shapes::Area and its call
		#Shapes::Area, and both their labels change; nothing that takes CPoint stays, so there is no warning.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:10:9,edit:movetonamespace:Shapes,printdisklines:Shapes.h,printdisklines:Shapes.cpp,printdisklines:Main.cpp,printdisklines:ShapesW65C816.asm'}),
		[r'^Move to Namespace: Geometry::CPoint from \[Geometry\], 3 declarations: Shapes\.h\[1\] Shapes\.cpp\[1\] Shapes\.cpp\[1\], taken by: Geometry::Area\(Geometry::CPoint\*\)$',
		 r'^Move to Namespace status: Moved Geometry::CPoint and Geometry::Area to Shapes: 9 uses; 5 labels in assembly changed\.$',
		 r'^8\|\}$', r'^11\|namespace Shapes$', r'^13\|\tclass CPoint$', r'^21\|\t\};$', r'^24\|\tGeometry::TLength\tArea\(CPoint\* pcPoint\);$', r'^25\|\}$', r'^28\|namespace Geometry$', r'^30\|\textern int\tgiCount;$',
		 r'^38\|Geometry::TLength Shapes::Area\(Shapes::CPoint\* pcPoint\)$', r'^40\|\treturn pcPoint->Sum\(\) \* Geometry::giCount;$',
		 r'^21\|\ti = Shapes::Area\(&cOther\) \+ Geometry::Detail::Twice\(giCount\);$',
		 r'^7\|_Shapes__Area__FPC14Shapes__CPoint:$', r'^13\|_Drawing__Plot__FPC14Shapes__CPoint:$'],
		[r'Problems Detected', r'^\d+\|.*Geometry::Area']),
	('move-namespace-class-with-dialog', dict(MakeNamespacesCopy(), **{
		#The dialog lists Area under "Functions that take it", ticked; space unticks it, and it stays (Problems Detected
		#says so).
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '10:9', 'DIALOG_KEYS': 'type:Shapes,tab,tab,space|', 'DIALOG_ANSWER': 'OK|OK',
		'DEBUG': 'edit:renamesearch:---s,command:Refactor.MoveToNamespace,answered:2,printstatus'}),
		[r'^Dialog \[Move Geometry::CPoint to Namespace\] answered OK$', r'^Dialog \[Problems Detected\] answered OK$', r'^Status: Moved Geometry::CPoint to Shapes: 8 uses; 4 labels in assembly changed\.$'],
		[]),
	('move-namespace-function', dict(MakeNamespacesCopy(), **{
		#Area from Geometry to Shapes: its declaration in a Shapes block where it was, its definition outside the
		#namespaces renamed Shapes::Area with what it names of Geometry qualified, and Main.cpp's call (found through
		#its using-directive of Geometry) Shapes::Area.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:21:10,edit:movetonamespace:Shapes,printdisklines:Shapes.h,printdisklines:Shapes.cpp,printdisklines:Main.cpp,printdisklines:ShapesW65C816.asm'}),
		[r'^Move to Namespace: Geometry::Area\(Geometry::CPoint\*\) from \[Geometry\], 2 declarations: Shapes\.h\[1\] Shapes\.cpp\(qualified\)\[0\]$',
		 r'^Move to Namespace status: Moved Geometry::Area to Shapes: 1 use; 1 label in assembly changed\.$', r'^18\|\t\};$', r'^19\|\}$', r'^22\|namespace Shapes$', r'^24\|\tGeometry::TLength\tArea\(Geometry::CPoint\* pcPoint\);$',
		 r'^25\|\}$', r'^28\|namespace Geometry$', r'^30\|\textern int\tgiCount;$', r'^35\|Geometry::TLength Shapes::Area\(Geometry::CPoint\* pcPoint\)$', r'^37\|\treturn pcPoint->Sum\(\) \* Geometry::giCount;$',
		 r'^21\|\ti = Shapes::Area\(&cOther\) \+ Geometry::Detail::Twice\(giCount\);$', r'^7\|_Shapes__Area__FPC16Geometry__CPoint:$', r'^13\|_Drawing__Plot__FPC16Geometry__CPoint:$'],
		[r'Problems Detected']),
	('move-namespace-global', dict(MakeNamespacesCopy(), **{
		#Geometry::Detail::Twice to the global namespace: Detail's block, which it was alone in, goes, and it follows
		#Geometry's block; its definition is Twice, and its uses lose Detail:: and Geometry::Detail::.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:26:7,edit:movetonamespace:,printdisklines:Shapes.h,printdisklines:Shapes.cpp,printdisklines:Main.cpp,printdisklines:ShapesW65C816.asm'}),
		[r'^Move to Namespace status: Moved Geometry::Detail::Twice to the global namespace: 2 uses; 2 labels in assembly changed\.$', r'^22\|\textern int\tgiCount;$', r'^23\|\}$', r'^26\|int\tTwice\(int i\);$', r'^29\|namespace Drawing$',
		 r'^16\|\t\tmiY = Twice\(iY\);$', r'^45\|int Twice\(int i\)$', r'^21\|\ti = Area\(&cOther\) \+ Twice\(giCount\);$', r'^11\|_Twice__Fi:$', r'^14\|\t\tjsr _Twice__Fi$'],
		[r'^\d+\|.*namespace Detail', r'^\d+\|.*Detail::']),
	('move-namespace-nested', dict(MakeNamespacesCopy(), **{
		#giCount from Geometry to Geometry::Detail: it goes into the Detail block next to it, and Main.cpp (with its
		#using-directive of Geometry) names it Detail::giCount.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:22:13,edit:movetonamespace:Geometry::Detail,printdisklines:Shapes.h,printdisklines:Shapes.cpp,printdisklines:Main.cpp,printdisklines:ShapesW65C816.asm'}),
		[r'^Move to Namespace status: Moved Geometry::giCount to Geometry::Detail: 2 uses; 1 label in assembly changed\.$', r'^21\|\tTLength\tArea\(CPoint\* pcPoint\);$', r'^22\|$', r'^23\|\tnamespace Detail$', r'^25\|\t\textern int\tgiCount;$',
		 r'^26\|$', r'^27\|\t\tint\tTwice\(int i\);$', r'^\d+\|\treturn pcPoint->Sum\(\) \* Detail::giCount;$', r'^21\|\ti = Area\(&cOther\) \+ Geometry::Detail::Twice\(Detail::giCount\);$', r'^9\|\t\tlda _Geometry__Detail__giCount$'],
		[r'^\d+\|\tnamespace Detail\n.*\n.*\n\tnamespace Detail']),
	('move-namespace-usings', dict(MakeNamespacesCopy(), **{
		#With "Add using-declarations": Main.cpp gets using Shapes::Area; with its other using lines and its call is
		#left as it is written.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:21:10,edit:movetonamespaceusings:Shapes,printdisklines:Shapes.h,printdisklines:Shapes.cpp,printdisklines:Main.cpp,printdisklines:ShapesW65C816.asm'}),
		[r'^Move to Namespace status: Moved Geometry::Area to Shapes: 1 use, with using-declarations; 1 label in assembly changed\.$', r'^4\|using namespace Geometry;$', r'^5\|using Drawing::Plot;$', r'^6\|using Shapes::Area;$',
		 r'^\d+\|\ti = Area\(&cOther\) \+ Geometry::Detail::Twice\(giCount\);$'],
		[r'Shapes::Area\(&cOther']),
	('move-namespace-c-linkage', dict(MakeNamespacesCopy(), **{
		#A function declared inside extern "C" is labelled by its name alone: moving it changes no label.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:37:18,edit:movetonamespace:Shapes,printdisklines:Shapes.h,printdisklines:ShapesW65C816.asm'}),
		[r'^Move to Namespace status: Moved Drawing::Clear to Shapes: 0 uses\.$', r'^\d+\|namespace Shapes$', r'^\d+\|\textern "C" void\tClear\(void\);$', r'^16\|_Clear:$'],
		[r'_Shapes__Clear']),
	('move-namespace-conflict', dict(MakeNamespacesCopy(), **{
		#Geometry::TLength to Drawing, which has a TLength: Problems Detected, and Cancel moves nothing.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:7:15,edit:movetonamespace:Drawing,printdisklines:Shapes.h'}),
		[r'^Dialog \[Problems Detected\] answered Cancel$', r'^Move to Namespace status: Move to Namespace: nothing was moved\.$', r'^7\|\ttypedef int\tTLength;$'],
		[r'Moved']),
	('move-namespace-dialog', dict(MakeNamespacesCopy(), **{
		#Refactor, Move to Namespace...: its dialog has the namespace it is in, selected, to type over.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '21:10', 'DIALOG_KEYS': 'type:Shapes', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:renamesearch:---s,command:Refactor.MoveToNamespace,answered:1,printstatus,edit:saveall,printdisklines:Main.cpp'}),
		[r'^Dialog \[Move Geometry::Area to Namespace\] answered OK$', r'^Status: Moved Geometry::Area to Shapes: 1 use; 1 label in assembly changed\.$', r'^21\|\ti = Shapes::Area\(&cOther\)'],
		[]),
	('move-namespace-completion', dict(MakeNamespacesCopy(), **{
		#The dialog's field completes over the solution's namespaces as it is typed in; down and enter take one.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '21:10', 'DIALOG_KEYS': 'type:Det,down,enter', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:renamesearch:---s,command:Refactor.MoveToNamespace,answered:1,printstatus'}),
		[r'^Field \[Det\] completes: Geometry::Detail$', r'^Field \[Det\] completes: \*Geometry::Detail$', r'^Field \[Geometry::Detail\]$',
		 r'^Status: Moved Geometry::Area to Geometry::Detail: 1 use; 1 label in assembly changed\.$'],
		[]),
	('move-class-namespace', dict(MakeNamespacesFilesCopy(), **{
		#Move Class of Geometry::CBrush: in the new files it is in Geometry's blocks, as it and its definition were
		#(CleanupPlan3 R11: it was written with no namespace, a global CBrush); the #include Drawing.h makes only #ifdef
		#SHAPES_EXTRA isn't the new header's.
		'WAIT_INDEX': '1', 'OPEN': 'Drawing.h', 'CARET': '12:9',
		'DEBUG': 'edit:renamesearch:---s,edit:moveclass:Brush,printdisklines:Brush.h,printdisklines:Brush.cpp'}),
		[r'^Status: Moved Geometry::CBrush to Brush\.h and Brush\.cpp', r'^Disk lines Brush\.h:$', r'^\d+\|namespace Geometry$', r'^\d+\|\{$', r'^\d+\|\tclass CBrush$',
		 r'^Disk lines Brush\.cpp:$', r'^\d+\|namespace Geometry$', r'^\d+\|\tint CBrush::Width\(void\)$'],
		[r'Constants\.h']),
	('move-class-declared-ahead', dict(MakeNamespacesFilesCopy(), **{
		#Move Class of Geometry::CBrush: Shapes.h only declares it ahead, and isn't given the new header's #include
		#(CleanupPlan3 R11: it was, which can make a cycle).
		'WAIT_INDEX': '1', 'OPEN': 'Drawing.h', 'CARET': '12:9',
		'DEBUG': 'edit:renamesearch:---s,edit:moveclass:Brush,printdisklines:Shapes.h'}),
		[r'^Status: Moved Geometry::CBrush', r'^\d+\|\tclass CBrush;$'],
		[r'#include "Brush\.h"']),
	('move-function-other-folder', dict(MakeNamespacesFilesCopy(), **{
		#Move to File of Area to Util/Tools.h, which is empty: its #include of Shapes.h before the prototype, and by
		#the path from Util; Tools.cpp's ends with an #ifdef block, and the definition goes after it; Main.cpp's
		##include of it is by its path, not Shapes.h's #include's (CleanupPlan3 R11: the #include went after the
		#prototype, the definition inside #ifdef _WIN32, and Main.cpp got #include "Tools.h").
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '21:10',
		'DEBUG': 'edit:renamesearch:---s,edit:movablefunction,edit:movefunction:Tools.h,printdisklines:Util/Tools.h,printdisklines:Util/Tools.cpp,printdisklines:Main.cpp'}),
		[r'^Move to File: moved$', r'^Disk lines Util/Tools\.h:$', r'^1\|#include "\.\./Shapes\.h"$', r'^\d+\|\tTLength\tArea\(CPoint\* pcPoint\);$',
		 r'^Disk lines Util/Tools\.cpp:$', r'^\d+\|#include "Tools\.h"$', r'^\d+\|#endif$', r'^\d+\|Geometry::TLength Geometry::Area\(CPoint\* pcPoint\)$',
		 r'^Disk lines Main\.cpp:$', r'^\d+\|#include "Util/Tools\.h"$'],
		[]),
	('move-function-namespace', dict(MakeNamespacesCopy(), **{
		#Move to File of a function in a namespace (Refactorings.txt 21 g): Area's prototype goes into Drawing.h's
		#Geometry block, after what is in it; its definition, written with its namespace, goes to the end of
		#Drawing.cpp as it is, which reaches Shapes.h through Drawing.h and isn't given it.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '21:10',
		'DEBUG': 'edit:renamesearch:---s,edit:movablefunction,edit:movefunction:Drawing.h,printdisklines:Shapes.h,printdisklines:Shapes.cpp,printdisklines:Drawing.h,printdisklines:Drawing.cpp'}),
		[r'^Move to File: Geometry::Area\(Geometry::CPoint\*\), declared in Shapes\.h, defined in Shapes\.cpp, 1 file names it$', r'^Move to File: moved$',
		 r'^Disk lines Shapes\.h:$', r'^18\|\t\};$', r'^19\|$', r'^20\|$', r'^21\|\textern int\tgiCount;$',
		 r'^Disk lines Drawing\.h:$', r'^6\|namespace Geometry$', r'^8\|\tint\tHalf\(int i\);$', r'^9\|$', r'^10\|\tTLength\tArea\(CPoint\* pcPoint\);$', r'^11\|\}$', r'^14\|#endif',
		 r'^Disk lines Drawing\.cpp:$', r'^14\|\}$', r'^21\|Geometry::TLength Geometry::Area\(CPoint\* pcPoint\)$', r'^24 lines$'],
		[]),
	('move-function-namespace-nested', dict(MakeNamespacesCopy(), **{
		#Geometry::Detail::Twice to Drawing.h, which has a Geometry block and no Detail block: a Detail block in the
		#Geometry one; the Detail block it leaves empty in Shapes.h goes, with the blank line before it.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '26:7',
		'DEBUG': 'edit:renamesearch:---s,edit:movablefunction,edit:movefunction:Drawing.h,printdisklines:Shapes.h,printdisklines:Shapes.cpp,printdisklines:Drawing.h,printdisklines:Drawing.cpp'}),
		[r'^Move to File: moved$', r'^Disk lines Shapes\.h:$', r'^22\|\textern int\tgiCount;$', r'^23\|\}$', r'^24\|$', r'^25\|$', r'^26\|namespace Drawing$',
		 r'^Disk lines Drawing\.h:$', r'^7\|\tint\tHalf\(int i\);$', r'^8\|$', r'^9\|\tnamespace Detail$', r'^10\|\t\{$', r'^11\|\t\tint\tTwice\(int i\);$', r'^12\|\t\}$', r'^13\|\}$',
		 r'^16\|#endif', r'^Disk lines Drawing\.cpp:$', r'^21\|int Geometry::Detail::Twice\(int i\)$'],
		[r'^\d+\|namespace Geometry\n\d+\|\{\n\d+\|\tnamespace Detail']),
	('move-function-namespace-variable', dict(MakeNamespacesCopy(), **{
		#giCount: its extern into Drawing.h's Geometry block, and its definition (a variable's is where it is declared
		#without extern) from the start of Shapes.cpp's Geometry block, with the blank lines after it, into the end of
		#Drawing.cpp's, a tab in.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '22:13',
		'DEBUG': 'edit:renamesearch:---s,edit:movablefunction,edit:movefunction:Drawing.h,printdisklines:Shapes.h,printdisklines:Shapes.cpp,printdisklines:Drawing.h,printdisklines:Drawing.cpp'}),
		[r'^Move to File: Geometry::giCount, declared in Shapes\.h, defined in Shapes\.cpp, 2 files name it$', r'^Status: Moved Geometry::giCount to Drawing\.h and Drawing\.cpp: 5 files changed\.$',
		 r'^Disk lines Shapes\.h:$', r'^21\|\tTLength\tArea\(CPoint\* pcPoint\);$', r'^22\|$', r'^23\|\tnamespace Detail$',
		 r'^Disk lines Shapes\.cpp:$', r'^5\|namespace Geometry$', r'^6\|\{$', r'^7\|\t///',
		 r'^Disk lines Drawing\.h:$', r'^8\|$', r'^9\|\textern int\tgiCount;$', r'^10\|\}$',
		 r'^Disk lines Drawing\.cpp:$', r'^13\|\t\}$', r'^14\|$', r'^15\|$', r'^16\|\tint\tgiCount = 1;$', r'^17\|\}$'],
		[]),
	('move-function-variable-template', dict(MakeNamespacesCopy(), **{
		#Move to File of a variable template (Refactorings.txt 21): gmPi goes to Drawing.h whole, with its
		#template<class M>, and its explicit specialisation gmPi<int> after it (a declaration of it to the index, in a
		#template<> declaration); Use.cpp, which names it, #includes Drawing.h.
		'WAIT_INDEX': '1', 'OPEN': 'Constants.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:6:3,edit:movablefunction,edit:movefunction:Drawing.h,printdisklines:Constants.h,printdisklines:Drawing.h,printdisklines:Use.cpp'}),
		[r'^Move to File: gmPi, defined in Constants\.h, specialised in Constants\.h, 1 file names it$', r'^Status: Moved gmPi to Drawing\.h: 3 files changed\.$',
		 r'^Disk lines Constants\.h:$', r'^5\|namespace Geometry$', r'^12 lines$',
		 r'^Disk lines Drawing\.h:$', r'^8\|\}$', r'^9\|$', r'^10\|$', r'^11\|template<class M>$', r'^12\|M\tgmPi = M\(3\.14159265\);$', r'^13\|$', r'^14\|$', r'^15\|template<>$', r'^16\|int\tgmPi<int> = 3;$', r'^19\|#endif',
		 r'^Disk lines Use\.cpp:$', r'^1\|#include "Constants\.h"$', r'^2\|#include "Drawing\.h"$'],
		[]),
	('move-function-variable-template-namespace', dict(MakeNamespacesCopy(), **{
		#Geometry::gmTau into Drawing.h's Geometry block, with its template<class M>; gmPi's specialisation, which isn't
		#gmTau's, stays.
		'WAIT_INDEX': '1', 'OPEN': 'Constants.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:16:4,edit:movablefunction,edit:movefunction:Drawing.h,printdisklines:Constants.h,printdisklines:Drawing.h,printdisklines:Use.cpp'}),
		[r'^Move to File: Geometry::gmTau, defined in Constants\.h, 1 file names it$',
		 r'^Disk lines Constants\.h:$', r'^9\|template<>$', r'^10\|int\tgmPi<int> = 3;$', r'^13\|#endif',
		 r'^Disk lines Drawing\.h:$', r'^7\|\tint\tHalf\(int i\);$', r'^8\|$', r'^9\|\ttemplate<class M>$', r'^10\|\tM\tgmTau = M\(6\.2831853\);$', r'^11\|\}$'],
		[r'^\d+\|namespace Geometry\n(?s:.*)namespace Geometry\n(?s:.*)Disk lines Use']),
	('move-namespace-namespace', dict(MakeNamespacesCopy(), **{
		#Move to Namespace of a namespace (Refactorings.txt 21 a): Geometry::Detail to the global namespace.  Its block,
		#alone at the end of Geometry's, follows it; Geometry::Detail::Twice is Detail::Twice where it was written so,
		#and Detail::Twice in Geometry is still that; its labels lose Geometry.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:24:13,edit:movetonamespace:,printdisklines:Shapes.h,printdisklines:Shapes.cpp,printdisklines:Main.cpp,printdisklines:ShapesW65C816.asm'}),
		[r'^Move to Namespace: Geometry::Detail from \[Geometry\], 1 declarations: Shapes\.h\[1\]$',
		 r'^Move to Namespace status: Moved Geometry::Detail to the global namespace: 3 uses; 2 labels in assembly changed\.$',
		 r'^22\|\textern int\tgiCount;$', r'^23\|\}$', r'^26\|namespace Detail$', r'^27\|\{$', r'^28\|\tint\tTwice\(int i\);$', r'^29\|\}$', r'^32\|namespace Drawing$',
		 r'^16\|\t\tmiY = Detail::Twice\(iY\);$', r'^45\|int Detail::Twice\(int i\)$',
		 r'^21\|\ti = Area\(&cOther\) \+ Detail::Twice\(giCount\);$', r'^11\|_Detail__Twice__Fi:$', r'^14\|\t\tjsr _Detail__Twice__Fi$'],
		[r'Geometry::Detail::Twice\(', r'Geometry__Detail']),
	('move-namespace-namespace-into', dict(MakeNamespacesCopy(), **{
		#Geometry::Detail into Drawing: into the Drawing block next to it, at its start; every use Drawing::Detail.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:24:13,edit:movetonamespace:Drawing,printdisklines:Shapes.h,printdisklines:Shapes.cpp,printdisklines:Main.cpp,printdisklines:ShapesW65C816.asm'}),
		[r'^Move to Namespace status: Moved Geometry::Detail to Drawing: 3 uses; 2 labels in assembly changed\.$',
		 r'^23\|\}$', r'^26\|namespace Drawing$', r'^27\|\{$', r'^28\|\tnamespace Detail$', r'^29\|\t\{$', r'^30\|\t\tint\tTwice\(int i\);$', r'^31\|\t\}$', r'^32\|$', r'^33\|\ttypedef long\tTLength;$',
		 r'^16\|\t\tmiY = Drawing::Detail::Twice\(iY\);$', r'^45\|int Drawing::Detail::Twice\(int i\)$',
		 r'^21\|\ti = Area\(&cOther\) \+ Drawing::Detail::Twice\(giCount\);$', r'^11\|_Drawing__Detail__Twice__Fi:$'],
		[]),
	('move-namespace-namespace-top', dict(MakeNamespacesCopy(), **{
		#Drawing, a namespace of the file's, into Geometry: into the end of the Geometry block before it, a blank line
		#from Detail, and its qualified definition and using-declaration name Geometry::Drawing.  Geometry can't go
		#into its own Detail.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:31:11,edit:movetonamespace:Geometry,edit:caret:5:11,edit:movetonamespace:Geometry::Detail,printdisklines:Shapes.h,printdisklines:Shapes.cpp,printdisklines:Main.cpp,printdisklines:ShapesW65C816.asm'}),
		[r'^Move to Namespace status: Moved Drawing to Geometry: 2 uses; 1 label in assembly changed\.$',
		 r"^Move to Namespace status: Move to Namespace: a namespace can't go into itself\.$",
		 r'^27\|\t\}$', r'^28\|$', r'^29\|\tnamespace Drawing$', r'^30\|\t\{$', r'^31\|\t\ttypedef long\tTLength;$', r'^36\|\t\}$', r'^37\|\}$', r'^38\|$', r'^39\|$', r'^40\|#endif',
		 r'^55\|void Geometry::Drawing::Plot\(Geometry::CPoint\* pcPoint\)$', r'^5\|using Geometry::Drawing::Plot;$', r'^13\|_Geometry__Drawing__Plot__FPC16Geometry__CPoint:$'],
		[]),
	('move-namespace-refused', dict(MakeNamespacesCopy(), **{
		#A member of a class isn't at namespace scope: there is nothing to move.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:16:9,edit:movablenamespace'}),
		[r'^Move to Namespace: nothing$'], [r'declarations']),
	('move-class', dict(MakeMoveMembersCopy(), **{
		#Move Class to Its Own Files: CKeg shares Drum.h with CDrum and Drum.cpp with its functions.  It gets Keg.h (the
		#C++ Header template's: the Include Guard template's guard, Drum.h's #includes, the class) and Keg.cpp (the C++
		#Source template's: an #include of Keg.h, Drum.cpp's includes, its functions with the comments over them); the
		#project's licence is None, so neither has a File Header.  They go out of Drum.h and Drum.cpp, which don't end with
		#blank lines for it; Main.cpp, which names CKeg, #includes Keg.h beside its #include of Drum.h; and the project
		#has the new files beside the old.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'CARET': '27:8',
		'DEBUG': 'edit:renamesearch:---s,edit:movableclass,edit:moveclass:,printdisklines:Keg.h,printdisklines:Keg.cpp,printdisklines:Drum.h,printdisklines:Drum.cpp,'
		         'printdisklines:Main.cpp,printdisklines:MoveMembers.vcxproj'}),
		[r'^Move Class: CKeg from Drum\.h, 2 outside \(Drum\.cpp\), to Keg$', r'^Status: Moved CKeg to Keg\.h and Keg\.cpp: 2 definitions outside it, 1 #include added\.$', r'^Move Class: moved$',
		 r'^1\|#ifndef __KEG_H__$', r'^2\|#define __KEG_H__$', r'^3\|#include "Vessel\.h"$', r'^4\|$', r'^5\|$', r'^6\|class CKeg : public CVessel$', r'^10\|\tvoid\tVent\(void\) override;$', r'^11\|\};$',
		 r'^12\|$', r'^13\|$', r'^14\|#endif // __KEG_H__$', r'^14 lines$',
		 r'^1\|#include "Keg\.h"$', r'^2\|#include "Drum\.h"$', r'^3\|$', r'^4\|$', r'^5\|/{74}$', r'^9\|void CKeg::Tap\(void\)$', r'^12\|\}$', r'^13\|$', r'^14\|$', r'^15\|/{74}$',
		 r'^19\|void CKeg::Vent\(void\)$', r'^22\|\}$', r'^22 lines$',
		 r'^23\|\tvoid\tHide\(void\);$', r'^24\|\};$', r'^25\|$', r'^26\|$', r'^27\|#endif // __DRUM_H__$', r'^27 lines$',
		 r'^59\|void CDrum::Hide\(void\)$', r'^62\|\}$', r'^62 lines$',
		 r'^1\|#include "Drum\.h"$', r'^2\|#include "Keg\.h"$', r'^3\|#include "Crate\.h"$',
		 r'^\d+\|    <ClCompile Include="Drum\.cpp" />$', r'^\d+\|    <ClCompile Include="Keg\.cpp" />$', r'^\d+\|    <ClInclude Include="Drum\.h" />$', r'^\d+\|    <ClInclude Include="Keg\.h" />$'],
		[]),
	('move-class-list-line', dict(MakeMoveMembersListCopy(), **{
		#A CMakeLists.txt line that lists more than the file beside the new one is given the new file on it, not another
		#add_executable; undone, the new file's name goes from it and the line stays (CleanupPlan3 P6: the line was
		#copied whole, and undo took out every line naming the file).
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'CARET': '27:8',
		'DEBUG': 'edit:renamesearch:---s,edit:movableclass,edit:moveclass:,printdisklines:CMakeLists.txt,edit:undoall,edit:undoall,printdisklines:CMakeLists.txt'}),
		[r'^Move Class: moved$', r'^3\|add_executable\(MoveMembers Main\.cpp Drum\.cpp Keg\.cpp\)$', r'^3 lines$',
		 r'^3\|add_executable\(MoveMembers Main\.cpp Drum\.cpp\)$', r'^3 lines$'], [r'^4\|']),
	('move-class-licence', dict(MakeMoveMembersCopy('LGPL 3'), **{
		#Move Class with the project's licence LGPL 3 (its .hcp65project): Keg.h and Keg.cpp start with the File Header
		#template's licence comment, naming the project, the year and the author, and then are as move-class's.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'CARET': '27:8',
		'DEBUG': 'edit:renamesearch:---s,edit:movableclass,edit:moveclass:,printdisklines:Keg.h,printdisklines:Keg.cpp'}),
		[r'^Status: Moved CKeg to Keg\.h and Keg\.cpp: 2 definitions outside it, 1 #include added\.$',
		 r'^1\|/\*\* -+ COPYRIGHT NOTICE, DISCLAIMER, and LICENSE -+ \*\*$', r'^3\|Copyright \(c\) \d{4} \S.*$', r'^5\|This file is part of The Codaphela Project: Codaphela MoveMembers$',
		 r'^8\|it under the terms of the GNU Lesser General Public License as published by$', r'^20\|\*\* -+ \*\*/$', r'^21\|#ifndef __KEG_H__$', r'^22\|#define __KEG_H__$',
		 r'^23\|#include "Vessel\.h"$', r'^26\|class CKeg : public CVessel$', r'^34\|#endif // __KEG_H__$', r'^34 lines$',
		 r'^20\|\*\* -+ \*\*/$', r'^21\|#include "Keg\.h"$', r'^22\|#include "Drum\.h"$', r'^29\|void CKeg::Tap\(void\)$', r'^42 lines$'], []),
	('move-class-template', dict(MakeMoveMembersCopy(), **{
		#A class template: its member defined outside it in the header goes to the new header with it, there is no
		#source file, and the new header #includes the old one, where the class it derives from stays.  A name that is
		#taken, or isn't a file's, is refused.
		'WAIT_INDEX': '1', 'OPEN': 'Crate.h', 'CARET': '16:8',
		'DEBUG': 'edit:renamesearch:---s,edit:movableclass,edit:moveclass:Crate,edit:moveclass:Big Crate,edit:moveclass:BigCrate,printdisklines:BigCrate.h,printdisklines:Crate.h,printdisklines:Main.cpp'}),
		[r'^Move Class: CCrate from Crate\.h, 1 outside, to Crate$', r'^Move Class: Crate\.h is there already$', r"^Move Class: the files' name is letters, digits, _ and -, without an extension$",
		 r'^Status: Moved CCrate to BigCrate\.h: 1 definition outside it, 1 #include added\.$',
		 r'^1\|#ifndef __BIG_CRATE_H__$', r'^2\|#define __BIG_CRATE_H__$', r'^3\|#include "Crate\.h"$', r'^4\|$', r'^5\|$', r'^6\|template<class M>$', r'^7\|class CCrate : public CBox<M>$', r'^11\|\};$',
		 r'^12\|$', r'^13\|$', r'^14\|template<class M>$', r'^15\|int CCrate<M>::Size\(void\)$', r'^18\|\}$', r'^21\|#endif // __BIG_CRATE_H__$',
		 r'^12\|\};$', r'^13\|$', r'^14\|$', r'^15\|#endif // __CRATE_H__$', r'^15 lines$',
		 r'^2\|#include "Crate\.h"$', r'^3\|#include "BigCrate\.h"$'],
		[]),
	('move-class-refused', dict(MakeMoveMembersCopy(), **{
		#A class that is all its header declares is renamed, not moved; one that needs what stays in its header, which
		#needs it, can't have a header of its own; and no class at the caret.
		'WAIT_INDEX': '1', 'OPEN': 'Vessel.h', 'CARET': '5:8',
		'DEBUG': 'edit:renamesearch:---s,edit:movableclass,edit:caret:3:1,edit:movableclass,edit:open:Pair.h,edit:caret:17:8,edit:movableclass,edit:moveclass:'}),
		[r"^Move Class: CVessel can't be moved: it is the only thing Vessel\.h declares: Rename File renames its files$", r'^Move Class: no class$',
		 r"^Move Class: CRight can't be moved: it and what stays in Pair\.h each name the other: their headers would each have to #include the other$"],
		[r'^Move Class: moved', r'^Status: Moved']),
	('pull-up-includes', dict(MakeInputCopy('MoveIncludes'), **{
		#CAmphora's Carry names CKiln, whose header Urn.cpp has, and strlen, whose it hasn't: Urn.cpp gets <string.h>.
		#One undo takes it back with the function.
		'WAIT_INDEX': '1', 'OPEN': 'Amphora.h', 'CARET': '12:8',
		'DEBUG': 'edit:renamesearch:---s,edit:pullup:CUrn|Carry(char const*),printdisklines:Urn.cpp,printdisklines:Urn.h,edit:undoall,edit:undoall,edit:saveall,printdisklines:Urn.cpp'}),
		[r'^Status: Pulled Carry\(char const\*\) up from CAmphora to CUrn\.$', r'^1\|#include <stdlib\.h>$', r'^2\|#include <string\.h>$', r'^3\|#include "Kiln\.h"$', r'^4\|#include "Urn\.h"$', r'^43\|int CUrn::Carry\(const char\* szLabel\)$',
		 r'^Disk lines Urn\.h:$', r'^1\|#ifndef __URN_H__$', r'^3\|$', r'^13\|\tint\t\tCarry\(const char\* szLabel\);$',
		 r'^Disk lines Urn\.cpp:$', r'^1\|#include <stdlib\.h>$', r'^2\|#include "Kiln\.h"$', r'^35 lines$'],
		[]),
	('pull-up-includes-header', dict(MakeInputCopy('MoveIncludes'), **{
		#A field whose type, and a function whose macro, only Cork.h has: Urn.h #includes it, once.
		'WAIT_INDEX': '1', 'OPEN': 'Amphora.h', 'CARET': '10:8',
		'DEBUG': 'edit:renamesearch:---s,edit:pullup:CUrn|mcCork;Wide(),printdisklines:Urn.h,printdisklines:Urn.cpp'}),
		[r'^Status: Pulled 2 members up from CAmphora to CUrn\.$', r'^2\|#define __URN_H__$', r'^3\|#include "Cork\.h"$', r'^4\|$', r'^10\|\tCCork\tmcCork;$', r'^15\|\tint\t\tWide\(void\) \{ return CORK_WIDE; \}$',
		 r'^Disk lines Urn\.cpp:$', r'^1\|#include <stdlib\.h>$', r'^2\|#include "Kiln\.h"$', r'^3\|#include "Urn\.h"$'],
		[r'Conflict']),
	('pull-up-includes-conflicts', dict(MakeInputCopy('MoveIncludes'), **{
		#What no #include can give: Waxed, static in Amphora.cpp, and CAmphora itself, whose header #includes Urn.h.
		'WAIT_INDEX': '1', 'OPEN': 'Amphora.h', 'CARET': '13:8',
		'DEBUG': 'edit:renamesearch:---s,edit:pullup:CUrn|Sealed(),edit:pullup:CUrn|Twin()'}),
		[r"^Conflict: Sealed\(\) names Waxed, which is Amphora\.cpp's own: Urn\.cpp hasn't it\.$", r'^Move members: not moved$',
		 r"^Conflict: Twin\(\) names CAmphora, whose header, Amphora\.h, #includes Urn\.h, so that can't #include it\.$", r'^Move members: not moved$'],
		[r'^Move members: moved']),
	('push-down-includes', dict(MakeInputCopy('MoveIncludes'), **{
		#Pushed down, the file the member goes to gets what it lacks: <stdlib.h>, for abs.
		'WAIT_INDEX': '1', 'OPEN': 'Urn.h', 'CARET': '12:8',
		'DEBUG': 'edit:renamesearch:---s,edit:pushdown:*|Cool(int),printdisklines:Amphora.cpp,printdisklines:Amphora.h'}),
		[r'^Status: Pushed Cool\(int\) down from CUrn to CAmphora\.$', r'^1\|#include <string\.h>$', r'^2\|#include <stdlib\.h>$', r'^3\|#include "Kiln\.h"$', r'^63\|int CAmphora::Cool\(int iBy\)$', r'^16\|\tint\t\tCool\(int iBy\);$'],
		[r'Conflict']),
	('pull-up-types', dict(MakeInputCopy('MoveTypes'), **{
		#A class's enum, typedef, a field of the enum and a function that takes it, pulled up together: the types go
		#first in the base class, and each use written with the old class's name gets the base class's.
		'WAIT_INDEX': '1', 'OPEN': 'Jug.h', 'CARET': '10:8',
		'DEBUG': 'edit:renamesearch:---s,edit:pullable,edit:pullup:CFlask|EHeld;TGrip;meHeld;Held(CJug::EHeld),printdisklines:Flask.h,printdisklines:Flask.cpp,printdisklines:Jug.cpp'}),
		[r'^  public type EHeld, chosen$', r'^  public type TGrip$', r'^  public field meHeld$', r'^Status: Pulled 4 members up from CJug to CFlask\.$',
		 r'^7\|public:$', r'^8\|\t//How it is held\.$', r'^9\|\tenum EHeld$', r'^\d+\|\ttypedef int\tTGrip;$', r'^\d+\|protected:$', r'^\d+\|\tEHeld\tmeHeld;$', r'^\d+\|\tEHeld\tHeld\(EHeld eOther\);$',
		 r'^\d+\|CFlask::EHeld CFlask::Held\(CFlask::EHeld eOther\)$', r'^\d+\|\tmeHeld = \(eOther == CFlask::EH_Neck\) \? EH_Handle : eOther;$'],
		[r'CJug::EHeld CJug::Held', r'Conflict']),
	('pull-up-type-elsewhere', dict(MakeInputCopy('MoveTypes'), **{
		#The enum alone: what stays in CJug still has it, so uses written with CJug's name are left as they are.
		'WAIT_INDEX': '1', 'OPEN': 'Jug.h', 'CARET': '10:8',
		'DEBUG': 'edit:renamesearch:---s,edit:pullup:CFlask|EHeld,printdisklines:Jug.cpp,printdisklines:Jug.h'}),
		[r'^Status: Pulled EHeld up from CJug to CFlask\.$', r'^8\|CJug::EHeld CJug::Held\(CJug::EHeld eOther\)$'],
		[r'^\d+\|\tenum EHeld$', r'Conflict']),
	('push-down-types', dict(MakeInputCopy('MoveTypes'), **{
		#An enum pushed down to the one class that derives: a use in Flask.cpp gets CJug's name, and the file its
		#header.  A nested class with a function defined outside it says why it can't move.
		'WAIT_INDEX': '1', 'OPEN': 'Flask.h', 'CARET': '12:8',
		'DEBUG': 'edit:renamesearch:---s,edit:pushable,edit:pushdown:*|EMade,printdisklines:Flask.cpp,printdisklines:Jug.h,printdisklines:Flask.h'}),
		[r'^  public type EMade, chosen$', r'^  public type SStain$', r"^  public type CLid, can't be moved: CFlask::CLid::Turn is defined outside it$", r'^Status: Pushed EMade down from CFlask to CJug\.$',
		 r'^2\|#include "Jug\.h"$', r'^31\|\treturn \(iMade == CJug::EM_Clay\) \? 2 : 1;$', r'^9\|\t//What a flask is made of\.$', r'^10\|\tenum EMade$'],
		[r'CFlask::EM_Clay']),
	('push-down-struct', dict(MakeInputCopy('MoveTypes'), **{
		#A nested struct, named in a function of no class.
		'WAIT_INDEX': '1', 'OPEN': 'Flask.h', 'CARET': '18:9',
		'DEBUG': 'edit:renamesearch:---s,edit:pushdown:*|SStain,printdisklines:Jug.cpp,printdisklines:Jug.h,printdisklines:Flask.h'}),
		[r'^Status: Pushed SStain down from CFlask to CJug\.$', r'^21\|\tCJug::SStain\tsStain;$', r'^9\|\tstruct SStain$'],
		[r'CFlask::SStain']),
	('pull-up-alias-template', dict(MakeInputCopy('MoveTypes'), **{
		#A class's alias template is a type of it as its typedefs are: pulled up with its template<class T> and its
		#comment, with a field of it.
		'WAIT_INDEX': '1', 'OPEN': 'Jug.h', 'CARET': '10:8',
		'DEBUG': 'edit:renamesearch:---s,edit:pullable,edit:pullup:CFlask|TSpare;mpiSpare,printdisklines:Flask.h,printdisklines:Jug.h,printdisklines:Jug.cpp'}),
		[r'^  public type TSpare$', r'^Status: Pulled 2 members up from CJug to CFlask\.$', r'^\d+\|\t//Where a spare of anything is\.$', r'^\d+\|\ttemplate<class T>$', r'^\d+\|\tusing TSpare = T\*;$',
		 r'^\d+\|\tTSpare<int>\s+mpiSpare;$', r'^Disk lines Jug\.h:$', r'^21\|\tTGrip\tGrip\(void\) \{ return miNeck; \}$', r'^23\|\};$', r'^45\|\tCJug::TSpare<int>\tpiSpare;$'],
		[r'Conflict']),
	('pull-up-alias-template-left', dict(MakeInputCopy('MoveTypes'), **{
		#A field pulled up without the alias template it is of: said, as the base class won't have it.
		'WAIT_INDEX': '1', 'OPEN': 'Jug.h', 'CARET': '10:8',
		'DEBUG': 'edit:renamesearch:---s,edit:pullup:CFlask|mpiSpare'}),
		[r'^Conflict: mpiSpare uses CJug::TSpare, which CFlask doesn\'t have\.$', r'^Move members: not moved$'],
		[r'^Status: Pulled']),
	('push-down-alias-template', dict(MakeInputCopy('MoveTypes'), **{
		#One pushed down: a use of it written with the base class's name gets the class's that has it now.
		'WAIT_INDEX': '1', 'OPEN': 'Flask.h', 'CARET': '12:8',
		'DEBUG': 'edit:renamesearch:---s,edit:pushable,edit:pushdown:*|TShelf,printdisklines:Jug.h,printdisklines:Flask.h,printdisklines:Jug.cpp'}),
		[r'^  public type TShelf$', r'^Status: Pushed TShelf down from CFlask to CJug\.$', r'^\d+\|\ttemplate<class T>$', r'^\d+\|\tusing TShelf = T\*;$', r'^46\|\tCJug::TShelf<int>\tpiShelf;$'],
		[r'CFlask::TShelf', r'Conflict']),
	('move-class-beside-alias-template', dict(MakeInputCopy('MoveTypes'), **{
		#A header with a class and an alias template: the class isn't the only thing it declares, so it can go.
		'WAIT_INDEX': '1', 'OPEN': 'Cork.h', 'CARET': '5:8',
		'DEBUG': 'edit:renamesearch:---s,edit:moveclass:Bung,printdisklines:Bung.h,printdisklines:Cork.h'}),
		[r'^Status: Moved CCork to Bung\.h', r'^\d+\|class CCork$', r'^\d+\|using TCorked = T\*;$'],
		[r'the only thing']),
	('move-class-undo', dict(MakeMoveMembersCopy(), **{
		#One undo puts the class back and takes the new files away, off the disk and out of the project: what builds
		#is what built before.  Redo makes them again, with what they had, and moves the class again.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'CARET': '27:8',
		'DEBUG': 'edit:renamesearch:---s,edit:moveclass:,printprojectfiles,edit:undoall,edit:undoall,edit:saveall,printprojectfiles,printdisklines:Keg.h,printdisklines:Keg.cpp,printdisklines:Drum.h,printdisklines:Drum.cpp,printdisklines:Main.cpp,'
				 'edit:redoall,edit:redoall,printprojectfiles,printdisklines:Keg.h,printdisklines:Keg.cpp,printdisklines:Drum.h,printtabs'}),
		[r'^Status: Moved CKeg to Keg\.h and Keg\.cpp', r'^Project files: Main\.cpp Rack\.cpp Vessel\.cpp Drum\.cpp Keg\.cpp Pair\.cpp Vessel\.h Drum\.h Keg\.h Crate\.h Pair\.h Rack\.h$',
		 r'^Project files: Main\.cpp Rack\.cpp Vessel\.cpp Drum\.cpp Pair\.cpp Vessel\.h Drum\.h Crate\.h Pair\.h Rack\.h$',
		 r'^Disk lines Keg\.h:$', r'^\(none\)$', r'^Disk lines Keg\.cpp:$', r'^\(none\)$',
		 r'^27\|class CKeg : public CVessel$', r'^35 lines$', r'^79\|void CKeg::Vent\(void\)$', r'^82 lines$', r'^1\|#include "Drum\.h"$', r'^2\|#include "Crate\.h"$',
		 r'^Project files: Main\.cpp Rack\.cpp Vessel\.cpp Drum\.cpp Keg\.cpp Pair\.cpp Vessel\.h Drum\.h Keg\.h Crate\.h Pair\.h Rack\.h$',
		 r'^Disk lines Keg\.h:$', r'^6\|class CKeg : public CVessel$', r'^14 lines$', r'^Disk lines Keg\.cpp:$', r'^1\|#include "Keg\.h"$', r'^22 lines$', r'^27 lines$'],
		[]),
	('move-class-dialog', dict(MakeMoveMembersCopy(), **{
		#The dialog: the files' name, suggested from the class's.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'CARET': '27:8', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'moveclass,answered:1,printstatus'}),
		[r'^Dialog \[Move CKeg to Its Own Files\] answered OK$', r'^Status: Moved CKeg to Keg\.h and Keg\.cpp: 2 definitions outside it, 1 #include added\.$'],
		[]),
	('move-function-completion', dict(MakeDefinitionsCopy(), **{
		#Move to File's dialog: the field completes over the solution's headers as it is typed in, down and enter take
		#one; the button beside it opens the chooser of the solution's files on that header, where two downs choose
		#the next header, which goes in the field; and the function moves there.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.h', 'CARET': '5:8', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:Ta,down,enter,tab,space|down,down', 'DIALOG_ANSWER': 'OK|OK',
		'DEBUG': 'edit:renamesearch:---s,moveclass,answered:2,printstatus,edit:saveall,printdisklines:Valve.h'}),
		[r'^Focus: CCompletionField$', r'^Field \[Ta\] completes: Tank\.h$', r'^Field \[Ta\] completes: \*Tank\.h$', r'^Field \[Tank\.h\]$', r'^Focus: CButton$',
		 r'^Tree \[Valve\.cpp\]$', r'^Tree \[Valve\.h\]$', r'^Dialog \[Choose the Header\] answered OK$', r'^Field \[Valve\.h\]$',
		 r'^Dialog \[Move ReadGauge to File\] answered OK$', r'^Status line: Moved ReadGauge to Valve\.h and Valve\.cpp: 5 files changed\.$',
		 r'^\d+\|int\t+ReadGauge\(int iGauge, int iScale = 1\);$'],
		[]),
	('move-function', dict(MakeDefinitionsCopy(), **{
		#Move to File (F6 on a function that is in no class): ReadGauge's prototype goes to Tank.h, after the function
		#Tank.h declares, with its default value; its definition goes to the end of Tank.cpp with the comment over it;
		#Tank.cpp #includes Gauge.h, which declares the ClampGauge its body calls; they go out of Gauge.h and
		#Gauge.cpp.  Main.cpp, which calls it, #includes Tank.h already.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.h', 'CARET': '5:8',
		'DEBUG': 'edit:renamesearch:---s,edit:movablefunction,edit:movefunction:Tank.h,printdisklines:Gauge.h,printdisklines:Gauge.cpp,printdisklines:Tank.h,printdisklines:Tank.cpp,printdisklines:Main.cpp'}),
		[r'^Move to File: ReadGauge\(int, int\), declared in Gauge\.h, defined in Gauge\.cpp, 1 file names it$', r'^Status: Moved ReadGauge to Tank\.h and Tank\.cpp: 4 files changed\.$', r'^Move to File: moved$',
		 r'^5\|int\t\tResetGauge\(int iGauge\);$', r'^6\|$', r'^29 lines$',
		 r'^1\|#include "Gauge\.h"$', r'^8\|int ResetGauge\(int iGauge\)$', r'^11 lines$',
		 r'^49\|int\t\tMeasureTank\(CTank\* pcTank\);$', r'^50\|int\t\tReadGauge\(int iGauge, int iScale = 1\);$', r'^51\|$', r'^52\|$', r'^53\|#endif // __TANK_H__$',
		 r'^1\|#include "Tank\.h"$', r'^2\|#include "Gauge\.h"$', r'^3\|$', r'^66\|\}$', r'^67\|$', r'^68\|$', r'^69\|/{74}$', r'^73\|int ReadGauge\(int iIndex, int iScale\)$',
		 r'^75\|\treturn ClampGauge\(iIndex \* iScale, 100\);$', r'^76 lines$',
		 r'^1\|#include "Tank\.h"$', r'^2\|#include "Gauge\.h"$', r'^3\|$', r'^18 lines$'],
		[]),
	('move-function-inline', dict(MakeDefinitionsCopy(), **{
		#A function a header defines goes to the header it is sent to, before its #endif; the file that calls it
		#(Gauge.cpp) #includes that header beside... Gauge.cpp has no #include of a header it was declared in but its
		#own, so after it.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.h', 'CARET': '13:14',
		'DEBUG': 'edit:renamesearch:---s,edit:movablefunction,edit:movefunction:Valve.h,printdisklines:Gauge.h,printdisklines:Gauge.cpp,printdisklines:Valve.h'}),
		[r'^Move to File: ClampGauge\(int, int\), defined in Gauge\.h, 1 file names it$', r'^Status: Moved ClampGauge to Valve\.h: 3 files changed\.$',
		 r'^6\|int\t\tResetGauge\(int iGauge\);$', r'^7\|$', r'^8\|$', r'^9\|/{74}$', r'^13\|template<class M>$', r'^20 lines$',
		 r'^1\|#include "Gauge\.h"$', r'^2\|#include "Valve\.h"$', r'^3\|$', r'^22 lines$',
		 r'^15\|\};$', r'^16\|$', r'^17\|$', r'^18\|/{74}$', r'^22\|inline int ClampGauge\(int iValue, int iMax = 100\)$', r'^25\|\}$', r'^26\|$', r'^27\|$', r'^28\|#endif // __VALVE_H__$'],
		[]),
	('move-function-includes', dict(MakeInlineFilesCopy(), **{
		#Move to File of LengthOf and then Shifted to LengthTo.h: LengthTo.cpp gets the <> #includes LengthOf's body needs
		#(not stdio.h, which string.h makes needless), and the headers of the macro Shifted's body names and of the one that
		#macro's body names; its <limits.h> isn't Limits.h.  LengthReaches.cpp, which calls LengthOf, reaches LengthTo.h
		#through LengthThrough.h, and isn't given it.
		'WAIT_INDEX': '1', 'OPEN': 'Length.cpp', 'CARET': '11:6',
		'DEBUG': 'edit:renamesearch:---s,edit:movefunction:LengthTo.h,edit:open:Gauge.cpp,edit:caret:69:6,edit:movefunction:LengthTo.h,printdisklines:LengthTo.cpp,printdisklines:LengthReaches.cpp'}),
		[r'^Status: Moved LengthOf to LengthTo\.h and LengthTo\.cpp: \d+ files changed\.$', r'^Status: Moved Shifted to LengthTo\.h and LengthTo\.cpp: \d+ files changed\.$'] +
		WrittenLines(1, '#include <limits.h>\n#include <string.h>\n#include "LengthTo.h"\n#include "Limits.h"\n#include "Units.h"\n') +
		[r'^Disk lines LengthReaches\.cpp:$', r'^1\|#include "LengthThrough\.h"$', r'^2\|$'],
		[r'stdio']),
	('move-class-macro', dict(MakeInlineFilesCopy(), **{
		#Move Class of CLengths, which names nothing of Length.h's but a macro: the new header #includes Length.h.
		'WAIT_INDEX': '1', 'OPEN': 'Length.h', 'CARET': '9:8',
		'DEBUG': 'edit:renamesearch:---s,edit:moveclass:Lengths,printdisklines:Lengths.h'}),
		[r'^Status: Moved CLengths to Lengths\.h', r'^\d+\|#include "Length\.h"$', r'^\d+\|class CLengths$'],
		[]),
	('move-function-includes-folder', dict(MakeInlineFoldersCopy(), **{
		#A file in another folder that had the function through another header is given the new one by the name its project
		#finds it by, after its last #include outside an #if, and not in a string whose text has one.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.cpp', 'CARET': '69:6',
		'DEBUG': 'edit:renamesearch:---s,edit:movefunction:LengthTo.h,printdisklines:Calls/Called.cpp'}),
		[r'^Status: Moved Shifted to LengthTo\.h and LengthTo\.cpp: \d+ files changed\.$'] +
		WrittenLines(1, '#include "InlineFiles/Panel.h"\n#include "InlineFiles/LengthTo.h"\n#ifdef _WIN32\n#include <windows.h>\n#endif\n') +
		[r'^\d+\|#include <Twice\.h>\\n\\$', r'^\d+\|int x;\\n";$'],
		[]),
	('move-class-includes-folder', dict(MakeInlineFoldersCopy(), **{
		#The same of Move Class to Its Own Files.
		'WAIT_INDEX': '1', 'OPEN': 'Length.h', 'CARET': '9:8',
		'DEBUG': 'edit:renamesearch:---s,edit:moveclass:Lengths,printdisklines:Calls/Lengthed.cpp'}),
		[r'^Status: Moved CLengths to Lengths\.h'] +
		WrittenLines(1, '#include "InlineFiles/LengthThrough.h"\n#include "InlineFiles/Lengths.h"\n#ifdef _WIN32\n#include <windows.h>\n#endif\n') +
		[r'^\d+\|#include <Twice\.h>\\n\\$', r'^\d+\|int x;\\n";$'],
		[]),
	('move-function-includes-gcc', dict(MakeGCCMathCopy(), **{
		#In a GCC configuration, read with Linux's headers and not MinGW's, a <> #include finds the file its project was
		#indexed with: Other.cpp gets the math.h
		#that sin is declared in, though its stdlib.h has an #include of it in an #ifdef.
		'CONFIGURATION': 'Debug|GCC-x64', 'WAIT_INDEX': '1', 'OPEN': 'Library.cpp', 'CARET': '5:9',
		'DEBUG': 'edit:renamesearch:---s,edit:movefunction:Other.h,printdisklines:Other.cpp'}),
		[r'^Move to File: moved$', r'^\d+\|#include <math\.h>$', r'^\d+\|double Turned\(double fAngle\)$'],
		[]),
	('move-function-conflicts', dict(MakeInlineFilesCopy(), **{
		#Move to File lists what the function names that its new file can't have, and moves nothing: Gauge.cpp's own
		##define and static function, a type whose header #includes the one it goes to, and a header that names the
		#function and that the one it goes to #includes.  anyway: is Continue.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.cpp', 'CARET': '89:6',
		'DEBUG': 'edit:renamesearch:---s,edit:movefunction:LengthTo.h,edit:caret:79:6,edit:movefunction:LengthTo.h,edit:open:LengthReaches.cpp,edit:caret:21:6,edit:movefunction:LengthTo.h,'
				 'edit:open:Length.h,edit:caret:17:14,edit:movefunction:LengthOver.h,edit:open:Gauge.cpp,edit:caret:89:6,edit:movefunction:anyway:LengthTo.h'}),
		[r"^Conflict: Capped names CAP, which is Gauge\.cpp's own: LengthTo\.cpp hasn't it\.$", r"^Conflict: Trimmed names Half, which is Gauge\.cpp's own: LengthTo\.cpp hasn't it\.$",
		 r"^Conflict: SpanEnd names SSpan, whose header, LengthThrough\.h, #includes LengthTo\.h, so that can't #include it\.$",
		 r"^Conflict: LengthThrough\.h names LengthRoom, and LengthOver\.h #includes LengthThrough\.h, so that can't #include it\.$",
		 r'^Conflict: Capped names CAP', r'^Status: Moved Capped to LengthTo\.h and LengthTo\.cpp', r'^Move to File: moved$'],
		[r'Moved Trimmed', r'Moved SpanEnd', r'Moved LengthRoom']),
	('move-function-conflicts-dialog', dict(MakeInlineFilesCopy(), **{
		#The dialog's own way: Problems Detected after it, and Cancel there moves nothing.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.cpp', 'CARET': '89:6', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:LengthTo.h', 'DIALOG_ANSWER': 'OK|Cancel',
		'DEBUG': 'moveclass,answered:2,printstatus'}),
		[r'^Dialog \[Move Capped to File\] answered OK$', r'^Dialog \[Problems Detected\] answered Cancel$'],
		[r'Moved Capped']),
	('move-function-refused', dict(MakeDefinitionsCopy(), **{
		#Where it can't go, and what isn't a function outside a class.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.h', 'CARET': '6:8',
		'DEBUG': 'edit:renamesearch:---s,edit:movefunction:No pe.h,edit:movefunction:Gauge.h,edit:movefunction:Tank.cpp,edit:caret:3:1,edit:movablefunction,edit:open:Tank.h,edit:caret:14:8,edit:movablefunction'}),
		[r'^Move to File: there is no No pe\.h in the solution, and a new one is named with letters, digits, _ and -$', r'^Move to File: it is in Gauge\.h already$', r'^Move to File: it goes to a header: a \.h file$',
		 r'^Move to File: no function$', r"^Move to File: CTank::Fill\(int, int\) can't be moved: it is in CTank$"],
		[r'^Move to File: moved']),
	('move-function-undo', dict(MakeDefinitionsCopy(), **{
		#One undo across the four files.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.h', 'CARET': '5:8',
		'DEBUG': 'edit:renamesearch:---s,edit:movefunction:Tank.h,edit:undoall,edit:undoall,edit:saveall,printdisklines:Gauge.h,printdisklines:Gauge.cpp,printdisklines:Tank.h,printdisklines:Tank.cpp'}),
		[r'^Status: Moved ReadGauge to Tank\.h and Tank\.cpp', r'^5\|int\t\tReadGauge\(int iGauge, int iScale = 1\);$', r'^30 lines$', r'^8\|int ReadGauge\(int iIndex, int iScale\)$', r'^21 lines$',
		 r'^49\|int\t\tMeasureTank\(CTank\* pcTank\);$', r'^50\|$', r'^52 lines$', r'^1\|#include "Tank\.h"$', r'^2\|$', r'^65 lines$'],
		[]),
	('move-function-new-file', dict(MakeDefinitionsCopy(), **{
		#A header that isn't there is made with its source file, in the project; what names the function #includes it.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.h', 'CARET': '5:8',
		'DEBUG': 'edit:renamesearch:---s,edit:movefunction:Fresh.h,printprojectfiles,printdisklines:Fresh.h,printdisklines:Fresh.cpp,printdisklines:Main.cpp,printdisklines:Gauge.cpp'}),
		[r'^Status: Moved ReadGauge to Fresh\.h and Fresh\.cpp: 5 files changed\.$', r'^Project files: .*Fresh\.cpp .*Fresh\.h',
		 r'^Disk lines Fresh\.h:$', r'^1\|#ifndef __FRESH_H__$', r'^2\|#define __FRESH_H__$', r'^3\|$', r'^4\|$', r'^5\|int\t\tReadGauge\(int iGauge, int iScale = 1\);$', r'^6\|$', r'^7\|#endif // __FRESH_H__$',
		 r'^Disk lines Fresh\.cpp:$', r'^1\|#include "Fresh\.h"$', r'^2\|#include "Gauge\.h"$', r'^9\|int ReadGauge\(int iIndex, int iScale\)$', r'^12\|\}$', r'^Disk lines Main\.cpp:$', r'^\d+\|#include "Fresh\.h"$'],
		[r'Conflict', r'ERROR']),
	('move-function-new-file-undo', dict(MakeDefinitionsCopy(), **{
		#One undo takes it all back, the new files and the project's items too; redo makes them again.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.h', 'CARET': '5:8',
		'DEBUG': 'edit:renamesearch:---s,edit:movefunction:Fresh.h,edit:undoall,edit:undoall,edit:saveall,printprojectfiles,printdisklines:Fresh.h,printdisklines:Fresh.cpp,printdisklines:Gauge.h,printdisklines:Gauge.cpp,'
				 'edit:redoall,edit:redoall,edit:saveall,printprojectfiles,printdisklines:Fresh.h'}),
		[r'^Status: Moved ReadGauge to Fresh\.h and Fresh\.cpp', r'^Project files: (?!.*Fresh)', r'^Disk lines Fresh\.h:$', r'^\(none\)$', r'^Disk lines Fresh\.cpp:$', r'^\(none\)$',
		 r'^5\|int\t\tReadGauge\(int iGauge, int iScale = 1\);$', r'^8\|int ReadGauge\(int iIndex, int iScale\)$', r'^21 lines$',
		 r'^Project files: .*Fresh\.cpp', r'^5\|int\t\tReadGauge\(int iGauge, int iScale = 1\);$'],
		[r'ERROR']),
	('move-function-static', dict(MakeInputCopy('InlineFiles'), **{
		#A static function stops being static, and the header it goes to declares it; its file #includes that.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.cpp', 'CARET': '21:12',
		'DEBUG': 'edit:renamesearch:---s,edit:movablefunction,edit:movefunction:Fresh.h,printdisklines:Fresh.h,printdisklines:Fresh.cpp,printdisklines:Gauge.cpp'}),
		[r'^Move to File: Half\(int\), defined in Gauge\.cpp, static, 1 file names it$', r'^Status: Moved Half to Fresh\.h and Fresh\.cpp: 3 files changed\.$',
		 r'^5\|int Half\(int iValue\);$', r'^8\|int Half\(int iValue\)$', r'^\d+\|#include "Fresh\.h"$'],
		[r'^\d+\|.*static int Half', r'Conflict', r'ERROR']),
	('move-function-static-clash', dict(MakeStaticClashCopy(), **{
		#Another file's Half, which isn't static, would be the same function to the linker.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.cpp', 'CARET': '21:12',
		'DEBUG': 'edit:renamesearch:---s,edit:movefunction:Fresh.h,edit:saveall,printprojectfiles'}),
		[r"^Conflict: Vat\.cpp has a Half too, and this one won't be static\.$", r'^Project files: (?!.*Fresh)'],
		[r'^Move to File: moved']),
	('move-function-new-file-dialog', dict(MakeDefinitionsCopy(), **{
		#A new header's name typed in the dialog.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.h', 'CARET': '5:8', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:Fresh.h', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'moveclass,answered:1,printstatus,printprojectfiles'}),
		[r'^Dialog \[Move ReadGauge to File\] answered OK$', r'^Status: Moved ReadGauge to Fresh\.h and Fresh\.cpp', r'^Project files: .*Fresh\.cpp'],
		[]),
	('move-function-dialog', dict(MakeDefinitionsCopy(), **{
		#The dialog asks for the header; the same F6 that moves a class.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.h', 'CARET': '5:8', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'moveclass,answered:1,printstatus'}),
		[r'^Dialog \[Move ReadGauge to File\] answered Cancel$'],
		[r'Moved ReadGauge']),
	('copy-class', dict(MakeDefinitionsCopy(), **{
		#Copy Class: CTank as CBarrel, in Barrel.h and Barrel.cpp made as Move Class makes them, with the class's name
		#changed where the copied text names it (the class, its constructor in the class and outside it, the name
		#before each member's definition), and Tank.h and Tank.cpp as they were.  A name that is the class's own, or
		#taken, or no name, is refused.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h', 'CARET': '5:8',
		'DEBUG': 'edit:renamesearch:---s,edit:copyclass:CTank,edit:copyclass:CStore,edit:copyclass:9x,edit:copyclass:CBarrel,printdisklines:Barrel.h,printdisklines:Barrel.cpp,printdisklines:Tank.h,printdisklines:Tank.cpp'}),
		[r'^Copy Class: the copy has another name$', r'^Copy Class: there is a CStore already$', r"^Copy Class: the copy's name is letters, digits and _$",
		 r'^Status: Copied CTank as CBarrel to Barrel\.h and Barrel\.cpp: 4 definitions outside it\.$', r'^Copy Class: copied$',
		 r'^1\|#ifndef __BARREL_H__$', r'^5\|class CBarrel$', r'^12\|\t\t\tCBarrel\(int iSize\);$', r'^13\|\tvoid\tInit\(int iSize\);$', r'^27\|\};$', r'^30\|#endif // __BARREL_H__$', r'^30 lines$',
		 r'^1\|#include "Barrel\.h"$', r'^2\|#include "Tank\.h"$', r'^9\|CBarrel::CBarrel\(int iCapacity\) : miLevel\(0\), miSize\(iCapacity\)$', r'^18\|void CBarrel::Init\(int iSize\)$',
		 r'^27\|// Whether it holds all it can\.$', r'^30\|bool CBarrel::IsFull\(void\) const$', r'^40\|void CBarrel::Empty\(void\)$', r'^46 lines$',
		 r'^5\|class CTank$', r'^12\|\t\t\tCTank\(int iSize\);$', r'^52 lines$', r'^8\|CTank::CTank\(int iCapacity\) : miLevel\(0\), miSize\(iCapacity\)$', r'^65 lines$'],
		[]),
	('copy-class-comments', dict(MakeDefinitionsCopy(), **{
		#Copy Class renames the class in the copy's comments too (question 27): a comment naming CTank names CBarrel in
		#Barrel.h, a word that only starts with it (CTankLike) is left, and Tank.h keeps its own comment.  Alt+Insert's
		#menu has Copy Class after the Files templates.
		'WAIT_INDEX': '1', 'OPEN': 'Tank.h', 'CARET': '5:8',
		'DEBUG': 'edit:replace:13|void\tInit(int iSize);|void\tInit(int iSize);  //A new CTank is empty: see CTankLike.,edit:renamesearch:---s,edit:copyclass:CBarrel,'
				 'printdisklines:Barrel.h,edit:saveall,printdisklines:Tank.h,printmenus'}),
		[r'^Status: Copied CTank as CBarrel to Barrel\.h and Barrel\.cpp', r'^5\|class CBarrel$', r'^13\|\tvoid\tInit\(int iSize\);  //A new CBarrel is empty: see CTankLike\.$',
		 r'^13\|\tvoid\tInit\(int iSize\);  //A new CTank is empty: see CTankLike\.$', r'^Menu New: C\+\+ Class\.\.\., C\+\+ Header\.\.\., C\+\+ Source\.\.\., Copy Class\.\.\.'],
		[r'CBarrelLike']),
	('copy-class-template', dict(MakeMoveMembersCopy(), **{
		#A class template, with the member its header defines outside it; the copy's header #includes the one it was
		#copied from, where the class it derives from is.
		'WAIT_INDEX': '1', 'OPEN': 'Crate.h', 'CARET': '16:8',
		'DEBUG': 'edit:renamesearch:---s,edit:copyclass:CChest,printdisklines:Chest.h,printdisklines:Crate.h'}),
		[r'^Status: Copied CCrate as CChest to Chest\.h: 1 definition outside it\.$',
		 r'^1\|#ifndef __CHEST_H__$', r'^3\|#include "Crate\.h"$', r'^6\|template<class M>$', r'^7\|class CChest : public CBox<M>$', r'^14\|template<class M>$', r'^15\|int CChest<M>::Size\(void\)$', r'^21 lines$',
		 r'^16\|class CCrate : public CBox<M>$', r'^24\|int CCrate<M>::Size\(void\)$', r'^30 lines$'],
		[]),
	('copy-class-dialog', dict(MakeMoveMembersCopy(), **{
		#The dialog starts with the class's own name, which the copy can't have: OK is refused, and it says why.
		'WAIT_INDEX': '1', 'OPEN': 'Vessel.h', 'CARET': '5:8', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'copyclass,answered:1,printstatus'}),
		[r'^Dialog \[Copy CVessel\] answered Cancel$'],
		[r'Copied']),
]
