#The IDE checks of navigation: going to symbols, files and places, the history, hierarchies, bookmarks, the switcher.
#IDEChecks.py runs them, and its constants and the fixtures several areas use are theirs (CleanupPlan2 K4).
import atexit, shutil, tempfile
from IDEChecks import *


def MakeLabelsCopy():
	#A copy of Input/Labels (an offsetof of SPoint::iTop, Find's labels found and missing, Scan's found), to rename in.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'Labels')
	shutil.copytree(os.path.join(HERE, 'Input', 'Labels'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'Labels.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakePathsCopy():
	#A copy of Input/Docs in a folder of its own, in no git repository, and Outside.h beside the copy, in neither it nor
	#a repository: how the IDE shows a path in a solution and outside one (NextIDEWork.txt item 18).
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'Docs')
	shutil.copytree(os.path.join(HERE, 'Input', 'Docs'), szFolder)
	open(os.path.join(szRoot, 'Outside.h'), 'w').write('int giOutside;\n')
	return {'SOLUTION': os.path.join(szFolder, 'Docs.sln'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


PATHS_COPY = MakePathsCopy()
PATHS_OUTSIDE = os.path.join(os.path.dirname(os.path.dirname(PATHS_COPY['SOLUTION'])), 'Outside.h')


#The TODO tool window's checks' kernel: TODO and FIXME items in line and block comments, one over two lines; a word
#that only starts with TODO and a TODO in a string, which aren't items.
TODO_KERNEL = ('// TODO: first thing\n'
               'int F(void) { return 1; }  /* fixme later */\n'
               '/* A block\n'
               '   todo spans lines */\n'
               'int G(void) { return 2; }  // not a TODOS item\n'
               'const char* sz = "TODO in a string";\n'
               'int main(void) { return F() + G(); }\n')


CHECKS = [
	('steps-ambiguous', dict(MakeBrokenKernel(), **{
		#Find Usages floated beside the Build tab, both seen with something to step to: from the editor neither steps.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '2:6', 'BUILD': '1', 'DOCK': 'float:FindUsages', 'EDIT': 'usages',
		'DEBUG': 'built,edit:focus:editor,command:Navigate.NextOccurrence,printstatus,edit:print'}),
		[r'^Usages of F  1 usage$', r'^Status line: Find Usages and Build can both step: click in the one to step through\.$',
		 r'Kernel\.cpp \(focus\) line 2: '], [r'Kernel\.cpp \(focus\) line 5: ']),
	('nav-back-forward', {
		#A jump (enter in Find Usages) puts where it left on Back; Back goes there and puts where it was on Forward; Forward
		#goes back again.  (The tabs the user's layout opens can be on Back before them.)
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usagegroups:,usages',
		'DEBUG': 'edit:focus:usages,edit:key:enter,edit:printhistory,command:Navigate.Back,edit:printhistory,edit:print,'
		         'command:Navigate.Forward,edit:printhistory,edit:print'},
		[r'^History: back \[(.*, )?CalcParentheses\.h:42\] forward \[\]$', r'^History: back \[.*\] forward \[Calculator\.cpp:391\]$',
		 r'CalcParentheses\.h \(focus\) line 42: ', r'^History: back \[(.*, )?CalcParentheses\.h:42\] forward \[\]$',
		 r'Calculator\.cpp \(focus\) line 391: '], [r'not enabled']),
	('nav-steps', {
		#Each Next Occurrence step is a place: Back goes back through them one at a time.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usagegroups:,usages',
		'DEBUG': 'edit:focus:editor,command:Navigate.NextOccurrence,command:Navigate.NextOccurrence,edit:printhistory,'
		         'command:Navigate.Back,edit:print,command:Navigate.Back,edit:print'},
		[r'^History: back \[(.*, )?CalcParentheses\.h:42, Calculator\.cpp:415\] forward \[\]$', r'Calculator\.cpp \(focus\) line 415: ',
		 r'CalcParentheses\.h \(focus\) line 42: '], [r'not enabled']),
	('nav-closed-file', {
		#Back to a place whose file has been closed opens it again, its caret there.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usagegroups:,usages',
		'DEBUG': 'edit:focus:usages,edit:key:enter,closeall,command:Navigate.Back,edit:print'},
		[r'CalcParentheses\.h \(focus\) line 42: '], [r'not enabled', r'Calculator\.cpp.* line \d+: \[']),
	('nav-deleted-file', dict(MakeNavigationCopy(), **{
		#Back passes places whose file was deleted since, and the one between them where the caret is already, to the one
		#before; where the caret was goes on Forward once, and Forward goes back there.  (Back used to stop at each, doing
		#nothing but putting the caret's place on Forward.)
		'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'edit:open:Shape.cpp,edit:open:Main.cpp,edit:printhistory,edit:open:Shape.cpp,closetab,diskdelete:Shape.cpp,'
		         'edit:open:Main.cpp,edit:printhistory,command:Navigate.Back,edit:printhistory,edit:print,command:Navigate.Forward,'
		         'edit:printhistory,edit:print'}),
		[r'^History: back \[Shapes\.cpp:12, Shape\.cpp:1, Main\.cpp:1, Shape\.cpp:1\] forward \[\]$', r'^History: back \[\] forward \[Main\.cpp:1\]$',
		 r'Shapes\.cpp \(focus\) line 12: ', r'^History: back \[Shapes\.cpp:12\] forward \[\]$', r'Main\.cpp \(focus\) line 1: '],
		[r'^Status: Can\'t go', r'not enabled']),
	('nav-deleted-only', dict(MakeNavigationCopy(), **{
		#With no place left whose file can be opened, Back leaves the caret where it is, puts nothing on Forward and says so.
		'OPEN': 'Shape.cpp', 'CARET': '3:1',
		'DEBUG': 'edit:open:Main.cpp,edit:open:Shape.cpp,closetab,diskdelete:Shape.cpp,edit:focus:editor,edit:printhistory,command:Navigate.Back,'
		         'edit:printhistory,edit:print'}),
		[r'^History: back \[Shape\.cpp:3, Main\.cpp:1, Shape\.cpp:3\] forward \[\]$', r"^Status: Can't go back: Shape\.cpp can't be opened\.$",
		 r'^History: back \[\] forward \[\]$', r'Main\.cpp \(focus\) line 1: '], [r'not enabled']),
	('nav-jump-clears-forward', {
		#A new jump after Back clears Forward, as a browser's does.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usagegroups:,usages',
		'DEBUG': 'edit:focus:usages,edit:key:enter,command:Navigate.Back,edit:printhistory,edit:focus:usages,edit:select:3,edit:key:enter,'
		         'edit:printhistory,command:Navigate.Forward'},
		[r'^History: back \[.*\] forward \[Calculator\.cpp:391\]$', r'^History: back \[(.*, )?CalcParentheses\.h:42\] forward \[\]$',
		 r'^Command \[Navigate\.Forward\] not found, not enabled or did nothing\.$'], []),
	('nav-edit-follows', {
		#A place in an open file moves with its line: two lines put in above it move it down two.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usagegroups:,usages',
		'DEBUG': 'edit:focus:usages,edit:key:enter,edit:focus:usages,edit:select:4,edit:key:enter,edit:printhistory,'
		         'edit:focus:editor,edit:caret:1:1,edit:key:enter,edit:key:enter,edit:printhistory,command:Navigate.Back,edit:print'},
		[r'^History: back \[(.*, )?CalcParentheses\.h:42, Calculator\.cpp:391\] forward \[\]$',
		 r'^History: back \[(.*, )?CalcParentheses\.h:42, Calculator\.cpp:393\] forward \[\]$',
		 r'Calculator\.cpp \* \(focus\) line 393: \[\s*if \(\(\*ppcExpression\)->IsParentheses\(\)\)\]'], [r'not enabled']),
	('nav-far-move', {
		#The caret moved far from where it stayed (Control+End) is a place to come back to.
		'OPEN': 'Calculator.cpp', 'CARET': '10:1',
		'DEBUG': 'edit:focus:editor,edit:key:documentend,waitdelay:navigation,edit:printhistory,command:Navigate.Back,edit:print'},
		[r'^History: back \[(.*, )?Calculator\.cpp:10\] forward \[\]$', r'Calculator\.cpp \(focus\) line 10: '], [r'not enabled']),
	('gotosource-usages-popup', {
		#Control+B on a symbol's own declaration shows a chooser of its usages, as IntelliJ's, the first selected; Enter
		#goes to it and the chooser closes.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14',
		'DEBUG': 'gotosource,edit:printpopup,edit:key:enter,edit:printpopup,edit:print'},
		[r'^Popup: Usages of IsParentheses and 1 override  3 usages \| Calculator\.cpp:391  if \(\(\*ppcExpression\)->IsParentheses\(\)\) \| '
		 r'Calculator\.cpp:415  if \(pcExpression->IsParentheses\(\)\) \| Calculator\.cpp:445  if \(pcExpression->IsParentheses\(\)\)$',
		 r'^Popup: none$', r'Calculator\.cpp \(focus\) line 391: '], []),
	('gotosource-popup-scrolls', {
		#CCodabase's many usages: the chooser's rows are no taller than the theme's most rows, and scroll.
		'WAIT_INDEX': '1', 'OPEN': 'Codabase.h', 'CARET': '%d:8' % FindClassLine('Codabase.h', 'CCodabase'),
		'DEBUG': 'gotosource,edit:printpopup'},
		[r'^Popup: Usages of CCodabase  \d\d+ usages \| ', r'^Popup height: \d+ scrolling, the rows \d+$'], [r'all shown']),
	('gotosource-on-usage', {
		#Control+B on a usage still goes to the definition (CCalcExpression's, as pcExpression is one), with no popup.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'Calculator.cpp', 'CARET': '415:22',
		'DEBUG': 'gotosource,edit:printpopup,edit:print'},
		[r'^Popup: none$', r'CalcExpression\.cpp \(focus\) line 60: '], []),
	('gotosource-after-name', dict(MakeUsagesKernel(), **{
		#Control+B with the caret just after a name, as after it is typed, goes to its definition, as Find Usages and
		#Rename find the name there.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '3:23',
		'DEBUG': 'command:Navigate.GoToSource,edit:print'}),
		[r'Kernel\.cpp \(focus\) line 1: '], [r'not enabled', r'No definition found']),
	('gotosource-after-step', dict(MakeUsagesKernel(), **{
		#A step through the usages leaves the name selected with the caret after it: Control+B goes to its definition.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '1:5', 'EDIT': 'usagegroups:,usages',
		'DEBUG': 'edit:focus:editor,command:Navigate.NextOccurrence,edit:printselection,command:Navigate.GoToSource,edit:print'}),
		[r'^Selection: \[F\] on line 3, caret line 3$', r'Kernel\.cpp \(focus\) line 1: '], [r'not enabled', r'No definition found']),
	('gotosource-popup-press-outside', dict(MakeUsagesKernel(), **{
		#A press outside Control+B's popup closes it, in the editor too, which is its owner.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '1:5',
		'DEBUG': 'gotosource,edit:printpopup,edit:presseditor,edit:printpopup,edit:print'}),
		[r'^Popup: Usages of F  4 usages \| ', r'^Pressed: the editor$', r'^Popup: none$', r'Kernel\.cpp.* line 1: '], []),
	('gotosource-popup-more', dict(MakeUsagesKernel(USAGES_KERNEL, {'Aaa.cpp': ManyUsages('A', 150)}), **{
		#Control+B's chooser lists every usage, up to a thousand; its Open in Find Window button closes it and lists
		#them all in Find Usages.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '1:5',
		'DEBUG': 'gotosource,edit:printpopup,edit:chooserbutton,edit:printpopup,edit:printusages'}),
		[r'^Popup: Usages of F  154 usages \| Aaa\.cpp:2  int A0\(void\).* \| Aaa\.cpp:151  int A149\(void\) \{ return F\(\); \}',
		 r'^Popup height: \d+ scrolling, the rows \d+$', r'^Popup: none$', r'^Usages of F  154 usages$'], [r'and 54 more']),
	('go-to-file', {
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'GOTO': '1:bl/csym'},
		[r'^Go to \[bl/csym\]: 2 results', r'^  CalculatorSymbols\.h ', r'^  CalculatorSymbols\.cpp ',
		 r'^Opened .*[/\\]CalculatorSymbols\.h$'], []),
	('go-to-keys-change-tab', {
		#With the dialog open its own keys change its tab, searching for what is typed in it.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'DIALOG_ANSWER': 'Cancel', 'DIALOG_KEYS': 'Control+Shift+N,Control+Alt+Shift+N,Control+N',
		'DEBUG': 'goto:0:calcpars,answered:1'},
		[r'^Keys Control\+Shift\+N: taken$', r'^Go to tab 1 \[calcpars\]: 2 results$', r'^  CalculatorParser\.h ',
		 r'^Keys Control\+Alt\+Shift\+N: taken$', r'^Go to tab 2 \[calcpars\]: 2 results$', r'^  CCalculatorParser ',
		 r'^Keys Control\+N: taken$', r'^Go to tab 0 \[calcpars\]: 1 results$', r'^Focus: CTextField$'], [r'not taken']),
	('discard-restores-places', dict(MakeNavigationCopy(), **{
		#A file's kept places follow its edits: two lines put in above them move Find Usages' results from line 12 to
		#14 and a bookmark from 23 to 25.  Closed without saving, the edits are gone and the places go back to where
		#they are in the file on the disk (NextIDEWork.txt 9a).
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:14', 'DIALOG_ANSWER': "Don't Save",
		'DEBUG': 'edit:usages,edit:printusages,edit:focus:editor,edit:caret:23:1,command:Bookmarks.Toggle,edit:caret:1:1,edit:key:enter,edit:key:enter,edit:caret:9:1,edit:type:x,placesshown,edit:printusages,edit:printbookmarks,'
		         'closetab,answered:1,printtabs,placesshown,edit:printusages,edit:printbookmarks'}),
		[r'^          12: return 3 \* miRadius \* miRadius;$', r'^          14: return 3 \* miRadius \* miRadius;$', r'^  Shapes\.cpp:25$',
		 r"^Dialog \[Save Changes\] answered Don't Save$", r'^Tabs:$', r'^          12: return 3 \* miRadius \* miRadius;$', r'^  Shapes\.cpp:23$'], [r'ERROR']),
	('hierarchy-after-edits', {
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14',
		'EDIT': 'renamable,replace:33| : public CCalcExpression|,renamable'},
		[r'^Rename: IsParentheses \[CCalcParentheses::IsParentheses\(\) const\] at 7 places, 1 overrides$',
		 r'^Rename: IsParentheses \[CCalcParentheses::IsParentheses\(\) const\] at 2 places, 0 overrides$'], []),
	('nav-implementations-chooser', {
		#Go to Implementation (Control+Alt+B) on a virtual function with several overrides: a chooser under the caret lists
		#them, the nearest classes' first, each with where it is and a preview of its code, the first selected; down and
		#enter go to the second, its name selected.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '14:17',
		'DEBUG': 'command:Navigate.GoToImplementation,edit:printchooser,edit:key:down,edit:printchooser,edit:key:enter,edit:printchooser,edit:printselection,edit:print'},
		[r'^Chooser: Implementations of CShape::Draw  3$', r'^  >CCircle::Draw \| Shapes\.cpp:4$', r'^   CSquare::Draw \| Shapes\.cpp:16$',
		 r'^   CRoundedSquare::Draw \| Shapes\.cpp:27$', r'^Chooser filter: \[\]$', r'^Chooser preview: Shapes\.cpp$',
		 r'^Chooser preview header: HCP65-IDE[/\\]HCP65IDE[/\\]Checks[/\\]Input[/\\]Navigation[/\\]Shapes\.cpp$',
		 r'^  >CSquare::Draw \| Shapes\.cpp:16$', r'^Chooser: none$', r'^Selection: \[Draw\] on line 16',
		 r'Shapes\.cpp \(focus\) line 16: \[void CSquare::Draw\(void\)\]'], []),
	('nav-implementations-filter', {
		#Typing in the chooser filters its rows as Go to matches; escape closes it and the editor has the keys again, the
		#caret where it was.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '14:17',
		'DEBUG': 'command:Navigate.GoToImplementation,edit:key:type:squ,edit:printchooser,edit:key:escape,edit:printchooser,edit:print'},
		[r'^Chooser: Implementations of CShape::Draw  3$', r'^  >CSquare::Draw \| Shapes\.cpp:16$', r'^   CRoundedSquare::Draw \| Shapes\.cpp:27$',
		 r'^Chooser filter: \[squ\]$', r'^Chooser: none$', r'Shape\.h \(focus\) line 14: '], [r'CCircle::Draw \|']),
	('nav-implementation-one', {
		#With one override it is gone to without a chooser.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '23:8',
		'DEBUG': 'command:Navigate.GoToImplementation,edit:printchooser,edit:print'},
		[r'^Chooser: none$', r'Shapes\.cpp \(focus\) line 27: \[void CRoundedSquare::Draw\(void\)\]'], []),
	('nav-implementation-definition', {
		#From the declaration of a function nothing overrides, its definition.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '16:10',
		'DEBUG': 'command:Navigate.GoToImplementation,edit:print'},
		[r'Shape\.cpp \(focus\) line 16: \[void CShape::Move\(int iX, int iY\)\]'], []),
	('nav-implementations-class', {
		#From a class, the classes derived from it, however far down, the nearest first.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '6:8',
		'DEBUG': 'command:Navigate.GoToImplementation,edit:printchooser,edit:key:escape'},
		[r'^Chooser: Implementations of CShape  3$', r'^  >CCircle \| Shapes\.h:6$', r'^   CSquare \| Shapes\.h:17$', r'^   CRoundedSquare \| Shapes\.h:28$'], []),
	('nav-implementations-none', {
		#A class nothing derives from, and a function defined where the caret is: the status line says there are none.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '28:8',
		'DEBUG': 'command:Navigate.GoToImplementation,printstatus,edit:open:Shapes.cpp,edit:caret:27:22,command:Navigate.GoToImplementation,printstatus'},
		[r'^Status: No implementations of CRoundedSquare\.$', r'^Status: No implementations of CRoundedSquare::Draw\.$'], []),
	('nav-super-methods', {
		#Go to Super Method (Control+U) from inside a function's body, where no symbol is named: what the function overrides
		#in its class's base classes, the nearest class's first.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '28:1',
		'DEBUG': 'command:Navigate.GoToSuperMethod,edit:printchooser,edit:key:enter,edit:print'},
		[r'^Chooser: Super methods of CRoundedSquare::Draw  2$', r'^  >CSquare::Draw \| Shapes\.cpp:16$', r'^   CShape::Draw \| Shape\.cpp:11$',
		 r'Shapes\.cpp \(focus\) line 16: \[void CSquare::Draw\(void\)\]'], []),
	('nav-super-method-one', {
		#One super method is gone to: a pure virtual function's declaration, as it has no definition.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '10:14',
		'DEBUG': 'command:Navigate.GoToSuperMethod,edit:print'},
		[r'Shape\.h \(focus\) line 15: \[\tvirtual int\t\tArea\(void\) = 0;\]'], []),
	('nav-super-class', {
		#From a class, its base class; from a function that overrides nothing, the status line says so.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '28:8',
		'DEBUG': 'command:Navigate.GoToSuperMethod,edit:print,edit:open:Shape.h,edit:caret:14:17,command:Navigate.GoToSuperMethod,printstatus'},
		[r'Shapes\.h \(focus\) line 17: \[class CSquare : public CShape\]', r'^Status: No super methods of CShape::Draw\.$'], []),
	('nav-related-symbol', {
		#Go to Related Symbol (Control+Alt+Home): everything the caret has a way to, under headings: the file's header,
		#the function's other declaration, what it overrides and what overrides it.  Down and Enter go to the second.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '16:15',
		'DEBUG': 'command:Navigate.GoToRelatedSymbol,edit:printchooser,edit:key:down,edit:key:enter,edit:print'},
		[r'^Chooser: CSquare::Draw$', r'^   \[Header\]$', r'^  >Shapes\.h \| $', r'^   \[Declarations and definition\]$', r'^   CSquare::Draw \| Shapes\.h:23$',
		 r'^   \[Super methods\]$', r'^   CShape::Draw \| Shape\.cpp:11$', r'^   \[Implementations\]$', r'^   CRoundedSquare::Draw \| Shapes\.cpp:27$',
		 r'Shapes\.h \(focus\) line 23: \[\tvoid\tDraw\(void\) override;\]'], []),
	('nav-related-none', {
		#Where nothing is related (a file with no other half, no symbol at the caret) the status line says so.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '1:1',
		'DEBUG': 'command:Navigate.GoToRelatedSymbol,edit:printchooser,printstatus'},
		[r'^Status: Nothing is related to what is at the caret\.$', r'^Chooser: none$'], []),
	('nav-show-usages', {
		#Show Usages (Control+Alt+F7) on a use of a name, not only its declaration: the chooser of its usages, each row
		#its line with where it is, the preview showing its file; typing filters by the lines' text and Enter goes to the
		#one left, its name selected.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '12:12',
		'DEBUG': 'command:Navigate.ShowUsages,edit:printchooser,edit:key:type:circ,edit:printchooser,edit:key:enter,edit:printselection,edit:print'},
		[r'^Chooser: Usages of Draw and 3 overrides  4 usages$', r'^  >pcShape->Draw\(\); \| Main\.cpp:12$', r'^   pcCircle->Draw\(\); \| Main\.cpp:13$',
		 r'^   Draw\(\); \| Shape\.cpp:20$', r'^   CSquare::Draw\(\); \| Shapes\.cpp:29$', r'^Chooser preview: Main\.cpp$',
		 r'^  >pcCircle->Draw\(\); \| Main\.cpp:13$', r'^Chooser filter: \[circ\]$', r'^Selection: \[Draw\] on line 13',
		 r'Main\.cpp \(focus\) line 13: '], []),
	('nav-control-click', {
		#Control+click on a name goes where Go to Source would from it: from a use of CShape's Draw to its definition;
		#from that, its own definition, the chooser of its usages; and off any name, nowhere, which the status line says.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '1:1',
		'DEBUG': 'edit:controlclick:12:12,edit:print,edit:controlclick:11:15,edit:printchooser,edit:key:escape,edit:controlclick:12:1,printstatus,edit:printselection'},
		[r'Shape\.cpp \(focus\) line 11: \[void CShape::Draw\(void\)\]', r'^Chooser: Usages of Draw and 3 overrides  4 usages$',
		 r'^Status: No definition found at the caret\.$', r'^Selection: none'], []),
	('nav-control-click-include', {
		#Control+click on an #include's file opens it.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '2:1',
		'DEBUG': 'edit:controlclick:1:13,edit:print'},
		[r'Shapes\.h \(focus\) line 1: '], []),
	('nav-outline', {
		#A file's outline: what it declares, in order, each class's members under it, a function's parameters and
		#qualifiers after its name, a definition marked, with its name's line and all of its range.  A line typed is in
		#it at once: the file is parsed there and then when the outline is asked for.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '16:1',
		'DEBUG': 'edit:printoutline,edit:type:int Extra(CShape* pcShape);,edit:printoutline'},
		[r'^Outline: 10 entries$', r'^class\* CCircle 6 \[6:1-14:2\]$', r'^  field miRadius 9 \[9:2-9:16\]$', r'^  function Draw\(void\) override 12 \[12:2-12:27\]$',
		 r'^class\* CSquare 17 \[17:1-25:2\]$', r'^class\* CRoundedSquare 28 \[28:1-32:2\]$', r'^  function Draw\(void\) override 31 ',
		 r'^Outline: 11 entries$', r'^function Extra\(CShape\* pcShape\) 16 \[16:1-16:28\]$', r'^class\* CSquare 17 '], []),
	('nav-outline-definitions', {
		#Functions defined outside their classes are named as they are written, and marked as definitions with their
		#bodies' ranges; nothing declared in a body is in the outline.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '1:1',
		'DEBUG': 'edit:printoutline,edit:open:Shapes.cpp,edit:printoutline'},
		[r'^Outline: 3 entries$', r'^function\* TotalArea\(CShape\* pcFirst, CShape\* pcSecond\) 4 \[4:1-7:2\]$', r'^function\* main\(void\) 17 \[17:1-26:2\]$',
		 r'^Outline: 5 entries$', r'^function\* CCircle::Draw\(void\) 4 \[4:1-7:2\]$', r'^function\* CRoundedSquare::Draw\(void\) 27 \[27:1-30:2\]$'],
		[r'cCircle;', r'cSquare;', r'^variable ']),
	('nav-file-structure', {
		#File Structure (Control+F12): a chooser of the file's outline, each entry indented under the one it is in, with
		#its line; the entry the caret is in is selected.  Typing filters by name; Down and Enter go to the second left.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '20:5',
		'DEBUG': 'command:Navigate.FileStructure,edit:printchooser,edit:key:type:dra,edit:printchooser,edit:key:down,edit:key:enter,edit:printchooser,edit:print'},
		[r'^Chooser: Structure of Shapes\.h$', r'^   CCircle \| 6$', r'^       Draw\(void\) override \| 12$', r'^   CSquare \| 17$', r'^  >    miSide \| 20$',
		 r'^   CRoundedSquare \| 28$', r'^Chooser filter: \[\]$', r'^  >    Draw\(void\) override \| 12$', r'^       Draw\(void\) override \| 23$',
		 r'^       Draw\(void\) override \| 31$', r'^Chooser filter: \[dra\]$', r'^Chooser: none$', r'Shapes\.h \(focus\) line 23: '], [r'miSide \| 20\n.*\[dra\]']),
	('nav-outline-macros', dict(MakeMacroSymbolsCopy(), **{
		#A file's #defines are in its outline, each at the top, by its name, a function-like one's parameters after it, with
		#all of its lines; the include guard isn't, nor a #define in inactive code.
		'WAIT_INDEX': '1', 'OPEN': 'Limits.h', 'CARET': '15:10', 'DEBUG': 'edit:printoutline'}),
		[r'^Outline: 6 entries$', r'^macro\* MAX_ITEMS 5 \[5:1-5:46\]$', r'^macro\* HALF_ITEMS 6 \[6:1-6:35\]$', r'^macro\* USE_CHECKS 7 \[7:1-7:19\]$',
		 r'^macro\* LIST_SIZE 9 \[9:1-9:28\]$', r'^macro\* UNUSED_PAIR\(a, b\) 15 \[15:1-16:13\]$', r'^function Count\(void\) 19 \[19:1-19:17\]$'],
		[r'__LIMITS_H__', r'LIST_SIZE 11']),
	('nav-structure-macros', dict(MakeMacroSymbolsCopy(), **{
		#The Structure window lists the #defines, the one the caret is on selected; its menu's Hide Macros leaves them out,
		#written with the settings.  File Structure lists them too, and typing filters to one.
		'WAIT_INDEX': '1', 'OPEN': 'Limits.h', 'CARET': '15:10', 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'edit:printstructure,edit:structure:macros,edit:printstructure,printsettings,'
		         'command:Navigate.FileStructure,edit:printchooser,edit:key:type:pair,edit:printchooser,edit:key:enter,edit:print'}),
		[r'^Structure: 6 rows$', r'^  MAX_ITEMS$', r'^  LIST_SIZE$', r'^> UNUSED_PAIR\(a, b\)$', r'^  Count\(void\)$',
		 r'^Structure: 1 row, no macros$', r'^  Count\(void\)$', r'<Structure SortByName="false" ShowFields="true" ShowMacros="false"/>',
		 r'^Chooser: Structure of Limits\.h$', r'^   MAX_ITEMS \| 5$', r'^  >UNUSED_PAIR\(a, b\) \| 15$', r'^   Count\(void\) \| 19$',
		 r'^Chooser filter: \[\]$', r'^  >UNUSED_PAIR\(a, b\) \| 15$', r'^Chooser filter: \[pair\]$', r'Limits\.h \(focus\) line 15: \[#define UNUSED_PAIR'],
		[r'__LIMITS_H__', r'ERROR']),
	('nav-structure-macros-read', dict(MakeMacroSymbolsCopy(), **{
		#Hide Macros as it was written.
		'WAIT_INDEX': '1', 'OPEN': 'Limits.h', 'CARET': '15:10',
		'SETTINGS': MakeSettingsFile('<?xml version="1.0" encoding="UTF-8"?>\n<Settings>\n  <Structure ShowMacros="false"/>\n</Settings>\n'),
		'DEBUG': 'edit:printstructure'}),
		[r'^Structure: 1 row, no macros$', r'^  Count\(void\)$'], [r'MAX_ITEMS']),
	('nav-next-method', {
		#Next Method (Alt+Down) and Previous Method (Alt+Up) put the caret on the next function's name after the caret, or
		#the last before it; with none that way the status line says so.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'command:Navigate.NextMethod,edit:print,command:Navigate.NextMethod,edit:print,command:Navigate.PreviousMethod,command:Navigate.PreviousMethod,'
		         'command:Navigate.PreviousMethod,edit:print,command:Navigate.PreviousMethod,printstatus'},
		[r'Shapes\.cpp \(focus\) line 16: \[void CSquare::Draw\(void\)\]', r'Shapes\.cpp \(focus\) line 21: \[int CSquare::Area\(void\)\]',
		 r'Shapes\.cpp \(focus\) line 4: \[void CCircle::Draw\(void\)\]', r'^Status: There is no method before the caret\.$'], []),
	('nav-braces', {
		#Move Caret to Matching Brace (Control+Shift+M): from before a function's opening brace to its closing one and
		#back.  Move Caret to Code Block Start and End (Control+[ and Control+]): from inside the body to before its
		#opening brace, and to after its closing one; with Shift the text between is selected.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '5:1',
		'DEBUG': 'edit:keys:Control+Shift+M,edit:print,edit:keys:Control+Shift+M,edit:print,edit:caret:6:3,edit:keys:Control+[,edit:print,'
		         'edit:caret:6:3,edit:keys:Control+],edit:print,edit:caret:6:3,edit:keys:Control+Shift+],edit:printselection'},
		[r'Shapes\.cpp.* line 7: \[\}\]', r'Shapes\.cpp.* line 5: \[\{\]', r'Shapes\.cpp.* line 5: \[\{\]', r'Shapes\.cpp.* line 7: \[\}\]',
		 r'^Selection: \[ove\(0, 0\);$', r'^\}\] on line 7, caret line 7$'], []),
	('nav-go-to-line', {
		#Go to Line (Control+G): a prompt over the editor with the caret's line and column in it.  What isn't a line is
		#said to be wrong and the prompt stays; a line and a column put the caret there and close it; a line past the
		#last is the last (the empty one after the last line feed), and Escape leaves the caret alone.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '4:6',
		'DEBUG': 'command:Navigate.GoToLine,edit:printprompt,edit:key:type:x,edit:key:enter,edit:printprompt,edit:key:backspace,edit:key:type:16:6,edit:key:enter,'
		         'edit:printprompt,edit:print,command:Navigate.GoToLine,edit:printprompt,edit:key:type:999,edit:key:enter,edit:print,'
		         'command:Navigate.GoToLine,edit:key:type:2,edit:key:escape,edit:printprompt,edit:print'},
		[r'^Prompt: Line\[:column\]: \[4:6\] $', r'^Prompt: Line\[:column\]: \[x\] Type a line, or a line and a column: 120 or 120:8\.$', r'^Prompt: none$',
		 r'Shapes\.cpp \(focus\) line 16: \[void CSquare::Draw\(void\)\]', r'^Prompt: Line\[:column\]: \[16:6\] $', r'Shapes\.cpp \(focus\) line 31: \[\]',
		 r'^Prompt: none$', r'Shapes\.cpp \(focus\) line 31: \[\]'], []),
	('nav-breadcrumbs', {
		#Breadcrumbs: under the code, what the caret is in, outermost first (a namespace, a class in it, a function
		#defined in the class), following the caret: only the namespace after the class's closing brace, a function
		#outside both, nothing between them.  A press on a crumb puts the caret on its name, and opens a chooser of what
		#is beside it when anything is: the class has nothing beside it, the function has the class's other members.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Long.cpp', 'CARET': '20:5',
		'DEBUG': 'edit:printcrumbs,edit:caret:100:5,edit:printcrumbs,edit:caret:124:3,edit:printcrumbs,edit:caret:127:1,edit:printcrumbs,'
		         'edit:caret:130:2,edit:printcrumbs,edit:caret:20:5,edit:crumbclick:1,edit:print,edit:printcrumbs,edit:printchooser,'
		         'edit:caret:20:5,edit:crumbclick:2,edit:printchooser,edit:key:down,edit:key:enter,edit:print,edit:printcrumbs'},
		[r'^Breadcrumbs: Deep > CLadder > Climb$', r'^Breadcrumbs: Deep > CLadder > Descend$', r'^Breadcrumbs: Deep$', r'^Breadcrumbs: \(none\)$',
		 r'^Breadcrumbs: Outside$', r'Long\.cpp \(focus\) line 4: \[class CLadder\]', r'^Breadcrumbs: Deep > CLadder$', r'^Chooser: none$',
		 r'^Chooser: In CLadder$', r'^   miRungs \| 7$', r'^  >Climb\(int iSteps\) \| 9$', r'^   Descend\(int iSteps\) \| 77$',
		 r'Long\.cpp \(focus\) line 77: ', r'^Breadcrumbs: Deep > CLadder > Descend$'], []),
	('nav-sticky-lines', {
		#Sticky lines: none while the view is at the top; scrolled into the class, the namespace's and the class's
		#first lines are kept over the code; into a function, its first line too, and the next function's once that
		#is what the top of the view is in.  A press on a line puts the caret on what it starts.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Long.cpp', 'CARET': '1:1',
		'DEBUG': 'edit:printsticky,edit:scroll:4,edit:printsticky,edit:scroll:30,edit:printsticky,edit:scroll:80,edit:printsticky,'
		         'edit:stickyclick:2,edit:print'},
		[r'^Sticky lines: \(none\)$', r'^Sticky lines: \[namespace Deep\] \[class CLadder\]$',
		 r'^Sticky lines: \[namespace Deep\] \[class CLadder\] \[\tint Climb\(int iSteps\)\]$',
		 r'^Sticky lines: \[namespace Deep\] \[class CLadder\] \[\tint Descend\(int iSteps\)\]$',
		 r'Long\.cpp \(focus\) line 77: \[\tint Descend\(int iSteps\)\]'], []),
	('nav-editor-settings', {
		#Settings' Editor page: breadcrumbs and sticky lines are shown until each is unticked and kept by OK, which
		#takes them off the open editors and is written with the settings.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Long.cpp', 'CARET': '40:5',
		'SETTINGS': MakeSettingsFile(), 'EDITOR_EDITS': 'breadcrumbs:false;sticky:false', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:scroll:30,edit:printcrumbs,edit:printsticky,clickmenu:File/Settings...,answered:1,printsettings,edit:printcrumbs,edit:printsticky'},
		[r'^Breadcrumbs: Deep > CLadder > Climb$', r'^Sticky lines: \[namespace Deep\] \[class CLadder\] \[\tint Climb\(int iSteps\)\]$',
		 r'^Dialog \[Settings\] answered OK$', r'<Editor Breadcrumbs="false" StickyLines="false"/>', r'^Breadcrumbs: off$', r'^Sticky lines: off$'], []),
	('nav-editor-settings-read', {
		#The settings as they were written: no breadcrumbs, sticky lines.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Long.cpp', 'CARET': '40:5',
		'SETTINGS': MakeSettingsFile('<?xml version="1.0" encoding="UTF-8"?>\n<Settings>\n  <Editor Breadcrumbs="false" StickyLines="true"/>\n</Settings>\n'),
		'DEBUG': 'edit:scroll:30,edit:printcrumbs,edit:printsticky'},
		[r'^Breadcrumbs: off$', r'^Sticky lines: \[namespace Deep\] \[class CLadder\] \[\tint Climb\(int iSteps\)\]$'], []),
	('nav-structure-window', {
		#The Structure tool window: the active file's outline as a tree, the entry the caret is in selected as the
		#caret moves.  A click on a row puts the caret on its entry.  Its menu's Hide Fields leaves fields out (a caret
		#in one selects its class) and Sort by Name orders each node's entries; both are written with the settings.
		#View lists it after Solution Explorer, which it is tabbed with.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '20:5', 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'edit:printstructure,edit:caret:12:10,edit:printstructure,edit:structureclick:5,edit:print,edit:structure:fields,edit:printstructure,'
		         'edit:structure:sort,edit:printstructure,printsettings,printmenus'},
		[r'^Structure: 10 rows$', r'^  CCircle$', r'^    miRadius$', r'^    Draw\(void\) override$', r'^  CSquare$', r'^>   miSide$', r'^  CRoundedSquare$',
		 r'^Structure: 10 rows$', r'^>   Draw\(void\) override$', r'^  CSquare$', r'Shapes\.h \(focus\) line 20: \[\tint\t\tmiSide;\]',
		 r'^Structure: 8 rows, no fields$', r'^  CCircle$', r'^    Draw\(void\) override$', r'^> CSquare$',
		 r'^Structure: 8 rows, by name, no fields$', r'^  CCircle$', r'^    Area\(void\) override$', r'^    Draw\(void\) override$', r'^  CRoundedSquare$', r'^> CSquare$',
		 r'<Structure SortByName="true" ShowFields="false" ShowMacros="true"/>', r'^Menu View: Solution Explorer \[Alt\+1\], Structure \[Alt\+7\], Commit, Find Usages \[Alt\+3\], '], []),
	('nav-structure-settings-read', {
		#The Structure tree's choices as they were written.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '20:5',
		'SETTINGS': MakeSettingsFile('<?xml version="1.0" encoding="UTF-8"?>\n<Settings>\n  <Structure SortByName="true" ShowFields="true"/>\n</Settings>\n'),
		'DEBUG': 'edit:printstructure'},
		[r'^Structure: 10 rows, by name$', r'^  CCircle$', r'^    Area\(void\) override$', r'^    Draw\(void\) override$', r'^    miRadius$', r'^  CRoundedSquare$', r'^>   miSide$'], []),
	('nav-type-to-find', {
		#Typing finds a row.  Structure (Alt+7) has the keys: "are" selects the next entry from the selected one with
		#it, CSquare's Area, and Enter puts the caret there.  In Solution Explorer "sha" selects the first file from the
		#selected one with it, Down the next round the end, and Escape ends the find and leaves that one selected, for
		#Enter to open.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '20:5',
		'DEBUG': 'command:View.Structure,edit:printstructure,edit:key:type:are,edit:printstructure,edit:key:enter,edit:print,'
		         'edit:focus:explorer,edit:key:type:sha,printexplorer,edit:key:down,printexplorer,edit:key:escape,edit:key:enter,edit:print'},
		[r'^>   miSide$', r'^Structure: 10 rows$', r'^  CSquare$', r'^    Draw\(void\) override$', r'^>   Area\(void\) override$', r'^  CRoundedSquare$',
		 r'Shapes\.h \(focus\) line 24: \[\tint\t\tArea\(void\) override;\]', r'^Explorer: \[.*Navigation[/\\]Shapes\.h\]$', r'^Explorer: \[.*Navigation[/\\]Shape\.cpp\]$',
		 r'Shape\.cpp \(focus\) line 1: '], []),
	('nav-type-to-find-usages', {
		#In the Find Usages tree too: characters typed find a row, where once they did nothing.  Escape ends the find
		#and the keys stay in the tree; Escape again goes back to the editor.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '14:17',
		'EDIT': 'usagegroups:,usages,focus:usages,printselected,key:type:squ,printselected,key:escape,print,key:escape,print'},
		[r'^Usages of Draw and 3 overrides  4 usages$', r'^Selected: 12: pcShape->Draw\(\);$', r'^Selected: 29: CSquare::Draw\(\);$',
		 r'Shape\.h line 14: \[\tvirtual void\tDraw\(void\);\]$', r'Shape\.h \(focus\) line 14: '], []),
	('bookmarks', dict(MakeNavigationCopy(), **{
		#Toggle Bookmark (Control+F11) marks the caret's line: it is listed, shown in the gutter and marked on the
		#scroll bar.  Toggle Bookmark with Mnemonic (Control+Shift+F11) asks for a digit or a letter in a prompt, and
		#says what it wants of anything else.  Next and Previous Bookmark (Alt+F2, Alt+Shift+F2) go through the file's, round
		#its ends; Control+3 goes to bookmark 3 from another file.  They move with their lines as the file is edited,
		#and are written in the workspace's user's file.
		'SAVE_LAYOUT': '1', 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'edit:printbookmarks,command:Bookmarks.Toggle,edit:printbookmarks,edit:caret:23:3,command:Bookmarks.ToggleMnemonic,edit:printprompt,edit:key:type:xx,edit:key:enter,edit:printprompt,'
		         'edit:key:backspace,edit:key:backspace,edit:key:type:3,edit:key:enter,edit:printprompt,edit:printbookmarks,edit:caret:4:1,command:Bookmarks.Toggle,edit:printbookmarks,'
		         'command:Bookmarks.Next,edit:print,command:Bookmarks.Next,edit:print,command:Bookmarks.Next,edit:print,command:Bookmarks.Previous,edit:print,'
		         'edit:open:Shapes.h,command:Bookmarks.Next,printstatus,command:Bookmarks.GoTo5,printstatus,command:Bookmarks.GoTo3,edit:print,'
		         'edit:caret:1:1,edit:tap:Enter,edit:printbookmarks,edit:caret:5:1,command:Bookmarks.Toggle,edit:printbookmarks,printuserfile'}),
		[r'^Bookmarks: 0$', r'^Bookmark gutter:, 0 marks$', r'^Bookmarks: 1$', r'^  Shapes\.cpp:12$', r'^Bookmark gutter: 12\[ \], 1 marks$',
		 r'^Prompt: Mnemonic \(0-9, A-Z\): \[\] $', r'^Prompt: Mnemonic \(0-9, A-Z\): \[xx\] Type one digit or one letter\.$', r'^Prompt: none$',
		 r'^Bookmarks: 2$', r'^  Shapes\.cpp:23 \[3\]$', r'^Bookmark gutter: 12\[ \] 23\[3\], 2 marks$',
		 r'^Bookmarks: 3$', r'^  Shapes\.cpp:4$', r'^  Shapes\.cpp:12$', r'^Bookmark gutter: 4\[ \] 12\[ \] 23\[3\], 3 marks$',
		 r'Shapes\.cpp \(focus\) line 12: ', r'Shapes\.cpp \(focus\) line 23: ', r'Shapes\.cpp \(focus\) line 4: ', r'Shapes\.cpp \(focus\) line 23: ',
		 r'^Status line: This file has no bookmarks: Toggle Bookmark \(Control\+F11\) makes one\.$',
		 r'^Status line: There is no bookmark 5: Toggle Bookmark with Mnemonic \(Control\+Shift\+F11\) makes one\.$', r'Shapes\.cpp \(focus\) line 23: ',
		 r'^Bookmarks: 3$', r'^  Shapes\.cpp:5$', r'^  Shapes\.cpp:13$', r'^  Shapes\.cpp:24 \[3\]$', r'^Bookmark gutter: 5\[ \] 13\[ \] 24\[3\], 3 marks$',
		 r'^Bookmarks: 2$', r'^Bookmark gutter: 13\[ \] 24\[3\], 2 marks$',
		 r'^  <Bookmark File=".*Navigation[/\\]Shapes\.cpp" Line="13"/>$', r'^  <Bookmark File=".*Navigation[/\\]Shapes\.cpp" Line="24" Mnemonic="3"/>$'], []),
	('bookmarks-gutter-menu', dict(MakeNavigationCopy(), **{
		#The right button in the gutter opens IntelliJ's bookmark items for the line under the pointer, the caret staying
		#where it was and the keys going back to the code: Add Bookmark and Add Mnemonic Bookmark... on a line without
		#one, Delete Bookmark and Assign Mnemonic... on a plain one, Delete Bookmark, Remove Mnemonic and Change
		#Mnemonic... on one with a mnemonic, each with the keys of the command that does it at the caret.  The
		#mnemonic's prompt gives the clicked line the digit typed.  Annotate with Git Blame is first, greyed as the copy
		#isn't in git.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'edit:guttermenu:10,edit:guttermenuclick:Add Bookmark,edit:printbookmarks,edit:print,'
		         'edit:guttermenu:10,edit:guttermenuclick:Assign Mnemonic...,edit:printprompt,edit:key:type:3,edit:key:enter,edit:printbookmarks,'
		         'edit:guttermenu:10,edit:guttermenuclick:Remove Mnemonic,edit:printbookmarks,'
		         'edit:guttermenu:16,edit:guttermenuclick:Add Mnemonic Bookmark...,edit:key:type:5,edit:key:enter,edit:printbookmarks,'
		         'edit:guttermenu:10,edit:guttermenuclick:Delete Bookmark,edit:printbookmarks,edit:print'}),
		[r'^Menu Gutter: Annotate with Git Blame\(disabled\), Add Bookmark \[Ctrl\+F11\], Add Mnemonic Bookmark\.\.\. \[Ctrl\+Shift\+F11\]$',
		 r'^Bookmarks: 1$', r'^  Shapes\.cpp:10$', r'^Bookmark gutter: 10\[ \], 1 marks$', r'Shapes\.cpp \(focus\) line 12: ',
		 r'^Menu Gutter: Annotate with Git Blame\(disabled\), Delete Bookmark \[Ctrl\+F11\], Assign Mnemonic\.\.\. \[Ctrl\+Shift\+F11\]$', r'^Prompt: Mnemonic \(0-9, A-Z\): \[\] $',
		 r'^  Shapes\.cpp:10 \[3\]$', r'^Bookmark gutter: 10\[3\], 1 marks$',
		 r'^Menu Gutter: Annotate with Git Blame\(disabled\), Delete Bookmark \[Ctrl\+F11\], Remove Mnemonic, Change Mnemonic\.\.\. \[Ctrl\+Shift\+F11\]$', r'^Bookmark gutter: 10\[ \], 1 marks$',
		 r'^Menu Gutter: Annotate with Git Blame\(disabled\), Add Bookmark \[Ctrl\+F11\], ', r'^Bookmark gutter: 10\[ \] 16\[5\], 2 marks$',
		 r'^Menu Gutter: Annotate with Git Blame\(disabled\), Delete Bookmark \[Ctrl\+F11\], Assign Mnemonic', r'^Bookmark gutter: 16\[5\], 1 marks$', r'Shapes\.cpp \(focus\) line 12: '], []),
	('bookmarks-empty-toolbar', dict(MakeNavigationCopy(), **{
		#The last bookmark taken away: the Bookmarks window's toolbar is an empty tree's, Expand All, Collapse All and
		#Export... off (CleanupPlan3 W14: the show of an empty list didn't end, so they stayed on).
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'clickmenu:View/Bookmarks,edit:focus:editor,command:Bookmarks.Toggle,resultstoolbar:bookmarks,command:Bookmarks.Toggle,resultstoolbar:bookmarks,edit:printbookmarks'}),
		[r'^Toolbar: .*Expand All, Collapse All, .*Export\.\.\.$', r'^Toolbar: .*Expand All\(disabled\), Collapse All\(disabled\), .*Export\.\.\.\(disabled\)$', r'^Bookmarks: 0$'], []),
	('results-empty-text', {
		#Before its first results a results window shows one dim line saying how to fill it, its keys from the keymap,
		#where it showed an empty preview (NextIDEWork item 12d for Find Usages, 14c for the others); Find Usages'
		#results bring its tree and preview back.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '6:18',
		'DEBUG': 'resultsempty:usages,resultsempty:find,resultsempty:duplicates,resultsempty:hierarchy,command:Navigate.FindUsages,resultsempty:usages'},
		[r'^Results empty: Find usages of a symbol with Alt\+F7$', r'^Results empty: Find in files with Ctrl\+Shift\+F$',
		 r'^Results empty: Find duplicates with Ctrl\+Alt\+Shift\+D$',
		 r'^Results empty: Show a type, method or call hierarchy with Ctrl\+H, Ctrl\+Shift\+H or Ctrl\+Alt\+H$',
		 r'^Results empty: none$'], [r'ERROR']),
	('nav-offsetof-member', dict(MakeLabelsCopy(), **{
		#offsetof's member is a use of the field (NextIDEWork item 14a): Ctrl+B on iTop in offsetof(SPoint, iTop) goes to
		#SPoint::iTop, Find Usages lists the offsetof beside sPoint.iTop, and renaming the field renames it in offsetof.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '7:31',
		'DEBUG': 'command:Navigate.GoToDefinition,edit:print,edit:open:Main.cpp,edit:caret:7:31,edit:usages,edit:printusages,'
		         'edit:focus:editor,edit:open:Main.cpp,edit:caret:7:31,edit:renamesearch:---s,edit:rename:iUpper,printdiskfile:Main.cpp,printdiskfile:Point.h'}),
		[r'Point\.h \(focus\) line 8: \[\tint\tiTop;\]', r'^Usages of iTop  3 usages$', r'^        7: return \(int\)offsetof\(SPoint, iTop\);$', r'^        50: sPoint\.iTop = 1;$',
		 r'^Status: Renamed iTop to iUpper', r'^\treturn \(int\)offsetof\(SPoint, iUpper\);$', r'^\tsPoint\.iUpper = 1;$', r'^\tint\tiUpper;$'],
		[r'ERROR', r'^\t.*\biTop\b']),
	('nav-goto-label', dict(MakeLabelsCopy(), **{
		#A goto label is a symbol of its function (NextIDEWork item 14b): Ctrl+B on the goto goes to its label,
		#occurrences mark both (the label as the declaration), and Find Usages lists the goto as an unclassified usage;
		#Scan's label of the same name, another function's, is no part of it.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '19:10',
		'DEBUG': 'command:Navigate.GoToDefinition,edit:print,edit:caret:19:10,waitdelay:caretusages,edit:printcaretusages,edit:usages,edit:printusages'}),
		[r'Main\.cpp \(focus\) line 28: \[found:\]$', r'^Caret usages: 2 at 19:9 28:1w$', r'^Usages of found  1 usage$', r'^  Unclassified usage  1 usage$',
		 r'^        19: goto found;$'], [r'ERROR', r'^        37: ']),
	('nav-goto-label-rename', dict(MakeLabelsCopy(), **{
		#Renaming a label renames its gotos, not another function's label of the name; a name another label of its
		#function has is refused, as the dialog refuses it.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '19:10',
		'DEBUG': 'edit:renamesearch:---s,edit:rename:missing,edit:rename:located,printdiskfile:Main.cpp'}),
		[r"^Rename: found \[@.*Main\.cpp:28:1:found\] can't be missing: Another label of the function has that name\.$",
		 r'^Status: Renamed found to located: 2 places in 1 file\.$', r'^\t\t\tgoto located;$', r'^\t\t\tgoto missing;$', r'^missing:$', r'^located:$',
		 r'^\t\tgoto found;$', r'^found:$'], [r'Renamed found to missing']),
	('nav-goto-label-completion', dict(MakeLabelsCopy(), **{
		#Completion after goto offers the function's labels alone (not Scan's, not every name in scope); with one
		#that fits, it is written.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '19:1',
		'DEBUG': 'edit:printcrumbs,edit:key:escape,edit:caret:19:1,edit:selectto:19:200,edit:key:type:\t\t\tgoto ,command:Edit.CompleteCode,edit:printcompletion,edit:key:escape,edit:key:type:m,'
		         'command:Edit.CompleteCode,edit:printline:19'}),
		[r'^Completion: label \[\] 2 rows$', r'^  > found$', r'^    missing$', r'goto missing'], [r'^    [a-eg-ln-z_]']),
	('bookmarks-read', dict(MakeNavigationCopy('  <Breakpoint File="{folder}/Start.asm" Line="42" Enabled="true"/>\n  <Bookmark File="{folder}/Shapes.cpp" Line="16" Mnemonic="A"/>\n  <Bookmark File="{folder}/Shapes.h" Line="6"/>\n'), **{
		#A workspace's bookmarks are read from its user's file when it opens, beside the breakpoints that are there;
		#a mnemonic given to another line leaves the line that had it, and both parts are written again.
		'SAVE_LAYOUT': '1', 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '4:1',
		'DEBUG': 'edit:printbookmarks,command:Bookmarks.ToggleMnemonic,edit:key:type:a,edit:key:enter,edit:printbookmarks,printuserfile'}),
		[r'^Bookmarks: 2$', r'^  Shapes\.cpp:16 \[A\]$', r'^  Shapes\.h:6$', r'^Bookmark gutter: 16\[A\], 1 marks$',
		 r'^Bookmarks: 2$', r'^  Shapes\.cpp:4 \[A\]$', r'^  Shapes\.h:6$', r'^Bookmark gutter: 4\[A\], 1 marks$',
		 r'^  <Breakpoint File=".*Navigation[/\\]Start\.asm" Line="42" Enabled="true"/>$', r'^  <Bookmark File=".*Navigation[/\\]Shapes\.h" Line="6"/>$',
		 r'^  <Bookmark File=".*Navigation[/\\]Shapes\.cpp" Line="4" Mnemonic="A"/>$'], [r'Line="16"']),
	('nav-override-marks', {
		#The gutter's override marks, from the file's outline and the index: ^ beside a function that overrides, v
		#beside one that is overridden and a class with derived classes, x beside one that does both.  A press on ^
		#goes to the super method, on v to the implementation, and on x opens Go to Related Symbol's chooser.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '1:1',
		'DEBUG': 'edit:printmarks,edit:overrideclick:12,edit:print,edit:open:Shapes.h,edit:overrideclick:17,edit:print,edit:open:Shapes.h,edit:overrideclick:23,edit:printchooser,edit:key:escape,edit:open:Shape.h,edit:printmarks'},
		[r'^Marks: 0 usages kept, overrides 12\[\^\] 13\[\^\] 17\[v\] 23\[x\] 24\[\^\] 31\[\^\], 0 scroll marks$',
		 r'Shape\.cpp \(focus\) line 11: \[void CShape::Draw\(void\)\]', r'Shapes\.h \(focus\) line 28: \[class CRoundedSquare : public CSquare\]',
		 r'^Chooser: CSquare::Draw$', r'^   \[Super methods\]$', r'^   CShape::Draw \| Shape\.cpp:11$', r'^   \[Implementations\]$', r'^   CRoundedSquare::Draw \| Shapes\.cpp:27$',
		 r'^Marks: 0 usages kept, overrides 6\[v\] 14\[v\] 15\[v\], 0 scroll marks$'], []),
	('nav-highlight-usages', {
		#Highlight Usages in File (Control+Shift+F7): the caret's symbol's usages in the file are kept highlighted and
		#marked on the scroll bar while the caret goes elsewhere, and the status line says how many.  F3 and Shift+F3
		#step through them; Escape ends it, and F3 has nothing to find again.  On no name, the status line says so.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '23:10',
		'DEBUG': 'command:Navigate.HighlightUsages,printstatus,edit:printmarks,edit:caret:1:1,edit:printmarks,command:Edit.FindNext,edit:printselection,command:Edit.FindNext,edit:printselection,'
		         'command:Edit.FindNext,edit:printselection,command:Edit.FindPrevious,edit:printselection,edit:key:escape,edit:printmarks,command:Edit.FindNext,printstatus,'
		         'edit:caret:2:1,command:Navigate.HighlightUsages,printstatus'},
		[r'^Status line: 2 usages highlighted: F3 and Shift\+F3 step through them, Escape ends it\.$', r'^Marks: 2 usages kept, .*, 1 scroll marks$',
		 r'^Marks: 2 usages kept, .*, 1 scroll marks$', r'^Selection: \[miSide\] on line 23, caret line 23$', r'^Selection: \[miSide\] on line 23, caret line 23$',
		 r'^Marks: 0 usages kept, .*, 0 scroll marks$', r'^Status line: There is nothing to find again: ',
		 r"^Status line: The caret isn't on a name whose usages in this file are known\.$"], []),
	('nav-next-change', {
		#Next Change and Previous Change (Control+Alt+Shift+Down and Up): the caret goes to the next line changed since
		#the last commit, or the one before; with none that way the status line says so.  The changed lines are marked
		#on the scroll bar.
		'OPEN': 'CalculatorParser.cpp', 'CARET': '35:2', 'TYPE': 'X', 'DIALOG_ANSWER': "Don't Save",
		'DEBUG': 'edit:caret:59:1,edit:type:Y,edit:caret:1:1,command:Navigate.NextChange,edit:print,command:Navigate.NextChange,edit:print,command:Navigate.NextChange,printstatus,'
		         'command:Navigate.PreviousChange,edit:print,command:Navigate.PreviousChange,printstatus,edit:printmarks,exit'},
		[r'CalculatorParser\.cpp \* \(focus\) line 35: ', r'CalculatorParser\.cpp \* \(focus\) line 59: ', r'^Status line: There is no change after the caret\.$',
		 r'CalculatorParser\.cpp \* \(focus\) line 35: ', r'^Status line: There is no change before the caret\.$', r'^Marks: 0 usages kept, overrides, 2 scroll marks$'], []),
	('recent-files', dict(MakeNavigationCopy(), **{
		#Recent Files (Control+E): the files shown in editors but the active one, the one shown before it first, so
		#Enter goes back to it; a closed one is listed after the open ones and opens where its caret was; typing
		#filters.  Reopen Closed Tab opens the tab closed last where its caret was, and is disabled with none.  The
		#workspace's user's file gets them, most recent first, each with its caret's place.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5', 'SAVE_LAYOUT': '1',
		'DEBUG': 'edit:printrecent,command:Navigate.RecentFiles,printstatus,edit:open:Shapes.h,edit:caret:6:2,edit:open:Main.cpp,edit:printrecent,command:Navigate.RecentFiles,edit:printchooser,edit:key:enter,edit:print,'
		         'command:Navigate.RecentFiles,edit:printchooser,edit:key:escape,closetab,edit:printrecent,printtabs,command:Navigate.RecentFiles,edit:printchooser,edit:key:type:sha,edit:printchooser,edit:key:escape,'
		         'command:Window.ReopenClosedTab,edit:print,printtabs,command:Window.ReopenClosedTab,printstatus,edit:printrecent,printuserfile'}),
		[r'^Recent files: Shapes\.cpp$', r'^Status line: There are no other recent files\.$', r'^Recent files: Main\.cpp, Shapes\.h, Shapes\.cpp$',
		 r'^Chooser: Recent Files$', r'^  >Shapes\.h \| .*Navigation$', r'^   Shapes\.cpp \| .*Navigation$', r'Shapes\.h \(focus\) line 6: ',
		 r'^Chooser: Recent Files$', r'^  >Main\.cpp \| ', r'^   Shapes\.cpp \| ', r'^Recent files: Main\.cpp, Shapes\.h:6 \(closed\), Shapes\.cpp$', r'^Tabs: Shapes\.cpp >Main\.cpp$',
		 r'^Chooser: Recent Files$', r'^  >Shapes\.cpp \| ', r'^   Shapes\.h \| ', r'^Chooser: Recent Files$', r'^  >Shapes\.cpp \| ', r'^   Shapes\.h \| ', r'^Chooser filter: \[sha\]$',
		 r'Shapes\.h \(focus\) line 6: ', r'^Tabs: Shapes\.cpp Main\.cpp >Shapes\.h$', r'^Command \[Window\.ReopenClosedTab\] not found, not enabled or did nothing\.$',
		 r'^Recent files: Shapes\.h, Main\.cpp, Shapes\.cpp$',
		 r'^  <RecentFile File=".*Navigation[/\\]Shapes\.h" Line="6" Column="2"/>$', r'^  <RecentFile File=".*Navigation[/\\]Main\.cpp" Line="1" Column="1"/>$',
		 r'^  <RecentFile File=".*Navigation[/\\]Shapes\.cpp" Line="12" Column="5"/>$'], [r'ERROR']),
	('recent-files-read', dict(MakeNavigationCopy('  <RecentFile File="{folder}/Shapes.h" Line="6" Column="2"/>\n  <RecentFile File="{folder}/Shapes.cpp" Line="12" Column="5"/>\n  <RecentFile File="{folder}/Main.cpp" Line="2" Column="1"/>\n'), **{
		#A workspace's recent files are read from its user's file when it opens: with no file open Recent Files lists
		#them all, and one chosen opens where its caret was.
		'WAIT_INDEX': '1', 'SAVE_LAYOUT': '1',
		'DEBUG': 'edit:printrecent,command:Navigate.RecentFiles,edit:printchooser,edit:key:down,edit:key:enter,edit:print,edit:printrecent,printuserfile'}),
		[r'^Recent files: Shapes\.h:6 \(closed\), Shapes\.cpp:12 \(closed\), Main\.cpp:2 \(closed\)$',
		 r'^Chooser: Recent Files$', r'^  >Shapes\.h \| ', r'^   Shapes\.cpp \| ', r'^   Main\.cpp \| ', r'Shapes\.cpp \(focus\) line 12: ',
		 r'^Recent files: Shapes\.cpp, Shapes\.h:6 \(closed\), Main\.cpp:2 \(closed\)$',
		 r'^  <RecentFile File=".*Navigation[/\\]Shapes\.cpp" Line="12" Column="5"/>$', r'^  <RecentFile File=".*Navigation[/\\]Shapes\.h" Line="6" Column="2"/>$',
		 r'^  <RecentFile File=".*Navigation[/\\]Main\.cpp" Line="2" Column="1"/>$'], [r'ERROR']),
	('recent-files-not-kept', {
		#A run that doesn't keep settings leaves no user's file beside the solution for the files it showed.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'edit:open:Shapes.h,edit:printrecent,printuserfile'},
		[r'^Recent files: Shapes\.h, Shapes\.cpp$', r'^User file: none$'], [r'RecentFile']),
	('recent-locations', dict(MakeNavigationCopy(), **{
		#Recent Locations (Control+Shift+E): the places Back has, the newest first, each its line's text with its file
		#and line, previewed; typing filters.  Its button lists only the places edited (all of them, the status line
		#saying so, while nothing has been), and back; one chosen is gone to, which Back remembers.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '1:1',
		'DEBUG': 'command:Navigate.RecentLocations,printstatus,edit:caret:6:19,gotosource,edit:open:Main.cpp,edit:caret:24:3,gotosource,edit:printhistory,command:Navigate.RecentLocations,edit:printchooser,'
		         'edit:chooserbutton,printstatus,edit:printchooser,edit:key:type:area,edit:printchooser,edit:key:escape,'
		         'edit:caret:20:1,edit:tap:Enter,edit:caret:2:1,edit:key:type:x,edit:printrecent,command:Navigate.RecentLocations,edit:chooserbutton,edit:printchooser,edit:key:down,edit:key:enter,edit:print,edit:printhistory,'
		         'command:Navigate.RecentLocations,edit:printchooser,edit:chooserbutton,edit:printchooser,edit:key:escape'}),
		[r'^Status line: There are no recent locations yet\.$', r'^History: back \[Main\.cpp:6, Shape\.h:15, Main\.cpp:24\] forward \[\]$',
		 r'^Chooser: Recent Locations$', r'^  >DrawAll\(&cCircle, &cCircle\); \| Main\.cpp:24$', r'^   virtual int Area\(void\) = 0; \| Shape\.h:15$',
		 r'^   return pcFirst->Area\(\) \+ pcSecond->Area\(\); \| Main\.cpp:6$', r'^Chooser preview: Main\.cpp$',
		 r'^Status line: Nothing has been edited yet: every recent location is listed\.$', r'^Chooser: Recent Locations$', r'^  >DrawAll',
		 r'^Chooser: Recent Locations$', r'^  >virtual int Area\(void\) = 0; \| Shape\.h:15$', r'^   return pcFirst', r'^Chooser filter: \[area\]$', r'^Chooser preview: Shape\.h$',
		 r'^Edit locations: 2 at 2$', r'^Chooser: Recent Locations: Changed$', r'^  >x \| Main\.cpp:2$', r'^   CRoundedSquare cSquare; \| Main\.cpp:21$',
		 r'Main\.cpp \* \(focus\) line 21: ', r'^History: back \[Main\.cpp:6, Shape\.h:15, Main\.cpp:25, Main\.cpp:2\] forward \[\]$',
		 r'^Chooser: Recent Locations: Changed$', r'^  >x \| Main\.cpp:2$', r'^Chooser: Recent Locations$', r'^  >x \| Main\.cpp:2$', r'^   DrawAll\(&cCircle, &cCircle\); \| Main\.cpp:25$',
		 r'^   virtual int Area\(void\) = 0; \| Shape\.h:15$'], [r'ERROR', r'not found, not enabled']),
	('edit-locations', dict(MakeNavigationCopy(), **{
		#Last Edit Location (Control+Shift+Backspace) goes back through the places edited, an edit near the last one
		#being the same place, skipping the newest while the caret is still on it; Next Edit Location comes forward.
		#Each says so at its end.  Back returns from one.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '1:1',
		'DEBUG': 'command:Navigate.LastEditLocation,printstatus,edit:caret:6:1,edit:tap:Enter,edit:caret:8:1,edit:tap:Enter,edit:printrecent,edit:caret:20:1,edit:tap:Enter,edit:open:Shapes.cpp,edit:caret:12:1,edit:tap:Enter,edit:printrecent,'
		         'command:Navigate.LastEditLocation,edit:print,command:Navigate.LastEditLocation,edit:print,command:Navigate.LastEditLocation,printstatus,'
		         'command:Navigate.NextEditLocation,edit:print,command:Navigate.NextEditLocation,edit:print,command:Navigate.NextEditLocation,printstatus,edit:printrecent,command:Navigate.Back,edit:print'}),
		[r'^Status line: Nothing has been edited yet\.$', r'^Edit locations: 1 at 1$', r'^Edit locations: 3 at 3$',
		 r'Main\.cpp \* \(focus\) line 21: ', r'Main\.cpp \* \(focus\) line 9: ', r'^Status line: There is no edit location before this one\.$',
		 r'Main\.cpp \* \(focus\) line 21: ', r'Shapes\.cpp \* \(focus\) line 13: ', r'^Status line: There is no edit location after this one\.$',
		 r'^Edit locations: 3 at 2$', r'Main\.cpp \* \(focus\) line 21: '], [r'ERROR']),
	('switcher', {
		#The Switcher (Control+Tab): held open, the open files most recent first (each with its folder, from the folder above
		#its repository) then the tool windows, the file before
		#this one selected; each Control+Tab moves on and Control+Shift+Tab back, round the ends, and letting Control go
		#chooses.  A quick Control+Tab goes straight to the file before this one.  Select Next Tab and Select Previous
		#Tab (Alt+Right, Alt+Left) go along the tabs, round the ends.  A tool window chosen is shown.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'edit:open:Shapes.h,edit:open:Main.cpp,edit:switcher:hold,edit:printchooser,command:Window.Switcher,edit:printchooser,command:Window.SwitcherBackward,command:Window.SwitcherBackward,edit:printchooser,'
		         'command:Window.Switcher,edit:switcher:release,printtabs,command:Window.Switcher,printtabs,command:Window.Switcher,printtabs,'
		         'command:Window.NextTab,printtabs,command:Window.NextTab,printtabs,command:Window.PreviousTab,printtabs,'
		         'edit:switcher:hold,command:Window.SwitcherBackward,command:Window.SwitcherBackward,edit:printchooser,edit:switcher:release,edit:print,edit:printrecent'},
		[r'^Chooser: Switcher$', r'^   Main\.cpp \| HCP65-IDE[/\\]HCP65IDE[/\\]Checks[/\\]Input[/\\]Navigation$', r'^  >Shapes\.h \| ', r'^   Shapes\.cpp \| ', r'^   \[Tool Windows\]$', r'^   Solution Explorer \| $', r'^   Structure \| $', r'^   Claude \| $',
		 r'^Chooser: Switcher$', r'^  >Shapes\.cpp \| ', r'^   \[Tool Windows\]$', r'^Chooser: Switcher$', r'^  >Main\.cpp \| ',
		 r'^Tabs: Shapes\.cpp >Shapes\.h Main\.cpp$', r'^Tabs: Shapes\.cpp Shapes\.h >Main\.cpp$', r'^Tabs: Shapes\.cpp >Shapes\.h Main\.cpp$',
		 r'^Tabs: Shapes\.cpp Shapes\.h >Main\.cpp$', r'^Tabs: >Shapes\.cpp Shapes\.h Main\.cpp$', r'^Tabs: Shapes\.cpp Shapes\.h >Main\.cpp$',
		 r'^Chooser: Switcher$', r'^   Main\.cpp \| ', r'^   \[Tool Windows\]$', r'^  >Git \| $', r'Main\.cpp line 1: ', r'^Recent files: Main\.cpp, Shapes\.cpp, Shapes\.h$'],
		[r'ERROR', r'not found, not enabled', r'\(focus\) line']),
	('switcher-keys', {
		#The Switcher with real keys: Control+Tab opens it and it stays while Control is down, Tab and Control+Up moving
		#the selection; letting Control go chooses.  Control+Tab let go at once goes to the file before.  Control+Shift+
		#Tab opens it at its last row, a tool window, which is shown: no editor has the keys.  Alt+Left is the tab to the
		#left, and Control+E lists the recent files.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'edit:open:Shapes.h,edit:open:Main.cpp,edit:press:Left Control,edit:tap:Tab,edit:printchooser,edit:tap:Tab,edit:tap:Cursor Up,edit:release:Left Control,edit:printchooser,printtabs,edit:print,'
		         'edit:press:Left Control,edit:tap:Tab,edit:release:Left Control,printtabs,edit:press:Left Control,edit:press:Left Shift,edit:tap:Tab,edit:release:Left Shift,edit:tap:Cursor Up,edit:tap:Cursor Up,edit:printchooser,'
		         'edit:release:Left Control,printtabs,edit:press:Left Alt,edit:tap:Cursor Left,edit:release:Left Alt,printtabs,edit:press:Left Control,edit:tap:E,edit:release:Left Control,edit:printchooser,edit:tap:Enter,edit:print'},
		[r'^Chooser: Switcher$', r'^  >Shapes\.h \| ', r'^Chooser: none$', r'^Tabs: Shapes\.cpp >Shapes\.h Main\.cpp$', r'Shapes\.h \(focus\) line 1: ',
		 r'^Tabs: Shapes\.cpp Shapes\.h >Main\.cpp$', r'^Chooser: Switcher$', r'^  >Profiler \| $', r'^Tabs: Shapes\.cpp Shapes\.h >Main\.cpp$', r'^Tabs: Shapes\.cpp >Shapes\.h Main\.cpp$',
		 r'^Chooser: Recent Files$', r'^  >Main\.cpp \| ', r'^   Shapes\.cpp \| ', r'Main\.cpp \(focus\) line 1: '], [r'ERROR']),
	('switcher-close', {
		#Delete in the Switcher closes the selected file and leaves the Switcher open, the row that took its place
		#selected; on a tool window's row it does nothing.  With real keys: Control+Tab, Delete, and letting Control go
		#chooses the row that is selected then.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'edit:open:Shapes.h,edit:open:Shape.h,edit:open:Main.cpp,edit:switcher:hold,edit:printchooser,edit:switcher:close,edit:printchooser,printtabs,'
		         'command:Window.Switcher,command:Window.Switcher,command:Window.Switcher,edit:switcher:close,edit:printchooser,edit:switcher:release,printtabs,'
		         'edit:press:Left Control,edit:tap:Tab,edit:printchooser,edit:tap:Delete,edit:printchooser,edit:release:Left Control,printtabs,edit:print'},
		[r'^Chooser: Switcher$', r'^   Main\.cpp \| ', r'^  >Shape\.h \| ', r'^   Shapes\.h \| ', r'^   Shapes\.cpp \| ',
		 r'^Chooser: Switcher$', r'^   Main\.cpp \| ', r'^  >Shapes\.h \| ', r'^   Shapes\.cpp \| ', r'^   \[Tool Windows\]$', r'^Tabs: Shapes\.cpp Shapes\.h >Main\.cpp$',
		 r'^Switcher: nothing to close$', r'^Chooser: Switcher$', r'^  >Structure \| $', r'^Tabs: Shapes\.cpp Shapes\.h >Main\.cpp$',
		 r'^Chooser: Switcher$', r'^  >Shapes\.h \| ', r'^Chooser: Switcher$', r'^   Main\.cpp \| ', r'^  >Shapes\.cpp \| ', r'^   \[Tool Windows\]$',
		 r'^Tabs: >Shapes\.cpp Main\.cpp$', r'Shapes\.cpp \(focus\) line 12: '], [r'ERROR']),
	('recent-files-edited', {
		#Recent Files' button, Show Edited Only, lists only the files edited this session, and Show All every one
		#again.  When none of the others was edited, all are listed and the status line says so.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'edit:open:Shape.h,edit:open:Shapes.cpp,edit:caret:12:5,edit:type:x,edit:open:Shapes.h,edit:open:Main.cpp,command:Navigate.RecentFiles,edit:printchooser,'
		         'edit:chooserbutton,edit:printchooser,edit:chooserbutton,edit:printchooser,edit:key:escape,'
		         'edit:open:Shapes.cpp,command:Navigate.RecentFiles,edit:chooserbutton,edit:printchooser,printstatus'},
		[r'^Chooser: Recent Files$', r'^  >Shapes\.h \| ', r'^   Shapes\.cpp \| ', r'^   Shape\.h \| ',
		 r'^Chooser: Recent Files: Edited$', r'^  >Shapes\.cpp \| ', r'^Chooser filter: \[\]$',
		 r'^Chooser: Recent Files$', r'^  >Shapes\.h \| ', r'^   Shapes\.cpp \| ', r'^   Shape\.h \| ',
		 r'^Chooser: Recent Files$', r'^  >Main\.cpp \| ', r'^   Shapes\.h \| ', r'^Status line: No other recent file has been edited: every recent file is listed\.$'],
		[r'ERROR']),
	('select-in', {
		#Select In (Alt+F1): a chooser of where the active file can be shown selected.  Solution Explorer selects it
		#in the tree, which gets the keys; Structure shows the file's outline with the caret's entry selected.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'command:Navigate.SelectIn,edit:printchooser,edit:key:enter,printexplorer,edit:print,edit:focus:editor,command:Navigate.SelectIn,edit:key:down,edit:key:enter,edit:printstructure'},
		[r'^Chooser: Select In$', r'^  >Solution Explorer \| $', r'^   Structure \| $', r'^Explorer: \[.*Navigation[/\\]Shapes\.cpp\]$', r'Shapes\.cpp line 12: ',
		 r'^Structure: 5 rows$', r'^> CCircle::Area\(void\)$'], [r'ERROR', r'not found, not enabled']),
	('select-in-bookmarks-problems', dict(MakeNavigationCopy('  <Bookmark File="{folder}/Shapes.cpp" Line="4"/>\n  <Bookmark File="{folder}/Shapes.cpp" Line="16"/>\n  <Bookmark File="{folder}/Shapes.h" Line="6"/>\n'), **{
		#Select In offers Bookmarks when the file has a bookmark and Problems when it has a problem.  Bookmarks selects
		#the file's bookmark nearest the caret, Problems the file's first problem at or after it, each in its tool window
		#with the keys, so Enter goes there.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'command:Navigate.SelectIn,edit:printchooser,edit:key:down,edit:key:down,edit:key:enter,edit:key:enter,edit:print,'
		         'edit:caret:12:5,edit:replace:23|miSide * miSide|miSide * ,wait:700,checked,command:Navigate.SelectIn,edit:printchooser,'
		         'edit:key:down,edit:key:down,edit:key:down,edit:key:enter,edit:key:enter,edit:print,edit:problems:file'}),
		[r'^Chooser: Select In$', r'^  >Solution Explorer \| $', r'^   Structure \| $', r'^   Bookmarks \| $', r'Shapes\.cpp \(focus\) line 16: ',
		 r'^Chooser: Select In$', r'^  >Solution Explorer \| $', r'^   Structure \| $', r'^   Bookmarks \| $', r'^   Problems \| $',
		 r'Shapes\.cpp \* \(focus\) line 23: ', r'^Problems selected: '], [r'ERROR', r'not found, not enabled']),
	('todo-project', dict(MakeUsagesKernel(TODO_KERNEL, {'Other.cpp': '// FIXME: the other file\nint H(void) { return 3; }\n'}), **{
		#The TODO tool window's Project tab: the comments of the workspace's files that match a pattern (TODO and FIXME,
		#case not mattering, as whole words), grouped by file, each row its comment's line with the item marked; not a
		#word that only starts with TODO, and not a string.  A block comment's item ends before its */.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'checked,edit:todo:project'}),
		[r'^TODO tab: Project$', r'^Kernel\.cpp\{d:  3 items\} \(icon\)$', r'^  \{d:1: \}\{c:// \}\{m:TODO: first thing\}$',
		 r'^  \{d:2: \}.*\{c:/\* \}\{m:fixme later\}\{c: \*/\}$', r'^  \{d:4: \}\{m:todo spans lines\} \*/$',
		 r'^Other\.cpp\{d:  1 item\} \(icon\)$', r'^  \{d:1: \}\{c:// \}\{m:FIXME: the other file\}$',
		 r'^TODO selected: 1: // TODO: first thing$'], [r'TODOS', r'in a string']),
	('todo-current-file', dict(MakeUsagesKernel(TODO_KERNEL), **{
		#The Current File tab: the active editor's items, again after an edit.  The editor colours each item, from the
		#match to its comment's end on the line, in the TODO colour.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'checked,edit:todo:file,edit:printtodocolours,edit:replace:5|not a TODOS item|todo: now an item,wait:700,checked,'
				 'edit:todo:file,edit:printtodocolours'}),
		[r'^TODO tab: Current File$', r'^Kernel\.cpp\{d:  3 items\} \(icon\)$', r'^TODO colour: 1:4 \[TODO: first thing\]$',
		 r'^TODO colour: 2:31 \[fixme later\]$', r'^TODO colour: 4:4 \[todo spans lines\]$',
		 r'^Kernel\.cpp\{d:  4 items\} \(icon\)$', r'\{m:todo: now an item\}$', r'^TODO colour: 5:31 \[todo: now an item\]$'], []),
	('todo-next-occurrence', dict(MakeUsagesKernel(TODO_KERNEL), **{
		#The TODO window shown, Next Occurrence steps through its items, opening each.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'checked,edit:todo:file,command:Navigate.NextOccurrence,edit:print,command:Navigate.NextOccurrence,edit:print'}),
		[r'Kernel\.cpp \(focus\) line 2: ', r'Kernel\.cpp \(focus\) line 4: '], [r'Nothing to step through']),
	('todo-settings', dict(MakeUsagesKernel(TODO_KERNEL + '// NOTE: a note\n'), **{
		#Settings' TODO page: the patterns typed, one a line, are kept by OK and written with the settings; the tabs and
		#the editor's colours follow them.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'SETTINGS': MakeSettingsFile(), 'TODO_EDITS': 'clear;pattern:\\bNOTE\\b', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'checked,clickmenu:File/Settings...,answered:1,printsettings,edit:todo:project,edit:printtodocolours'}),
		[r'^Dialog \[Settings\] answered OK$', r'<Todo ', r'<Pattern Text="\\bNOTE\\b"/>', r'^TODO tab: Project$',
		 r'^Kernel\.cpp\{d:  1 item\} \(icon\)$', r'\{m:NOTE: a note\}$', r'^TODO colour: 8:4 \[NOTE: a note\]$'], [r'fixme', r'FIXME']),
	('todo-settings-bad-pattern', dict(MakeUsagesKernel(TODO_KERNEL), **{
		#A pattern that isn't a regular expression is shown on the page; OK keeps the others.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'SETTINGS': MakeSettingsFile(), 'TODO_EDITS': 'clear;pattern:(;pattern:\\bFIXME\\b', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'checked,clickmenu:File/Settings...,answered:1,printsettings,edit:todo:file'}),
		[r'^Dialog \[Settings\] answered OK$', r'<Pattern Text="\\bFIXME\\b"/>', r'^Kernel\.cpp\{d:  1 item\} \(icon\)$'], [r'Pattern Text="\("']),
	('hierarchy-type', {
		#Type Hierarchy (Control+H): the class at the caret under its base class with the classes derived from it under
		#it, in the Hierarchy tool window; the toolbar shows its base classes alone or its derived classes alone, the
		#buttons for calls dim.  Enter goes to the selected class.  From a member, its class's; a pinned tab is left
		#and a new one made.  Where there is no class the status line says so.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '17:8',
		'DEBUG': 'edit:printhierarchy,command:Navigate.TypeHierarchy,edit:printhierarchy,edit:printhierarchytoolbar,edit:hierarchytool:Supertypes Hierarchy,edit:printhierarchy,edit:hierarchytool:Subtypes Hierarchy,'
		         'edit:printhierarchy,edit:key:down,edit:key:enter,edit:print,edit:hierarchytabs,edit:hierarchytool:Pin Tab,edit:open:Main.cpp,edit:caret:6:19,command:Navigate.TypeHierarchy,edit:printhierarchy,edit:hierarchytabs,'
		         'edit:focus:editor,edit:caret:1:1,command:Navigate.TypeHierarchy,printstatus'},
		[r'^Hierarchy: none$', r'^Hierarchy: Type: CSquare \(class hierarchy\)$', r'^  CShape  Shape\.h$', r'^ >  CSquare  Shapes\.h$', r'^      CRoundedSquare  Shapes\.h$',
		 r'^Toolbar: Rerun, Previous Occurrence, Next Occurrence, Expand All, Collapse All, Class Hierarchy\(on\), Supertypes Hierarchy, Subtypes Hierarchy, Caller Hierarchy\(disabled\), Callee Hierarchy\(disabled\), Scope\(disabled\), Preview\(on\), Navigate with Single Click, Autoscroll from Source, Export\.\.\., Pin Tab$',
		 r'^Hierarchy: Type: CSquare \(supertypes\)$', r'^ >CSquare  Shapes\.h$', r'^    CShape  Shape\.h$', r'^Hierarchy: Type: CSquare \(subtypes\)$', r'^ >CSquare  Shapes\.h$', r'^    CRoundedSquare  Shapes\.h$',
		 r'Shapes\.h \(focus\) line 28: \[class CRoundedSquare : public CSquare\]', r'^Hierarchy tabs: >Type: CSquare$',
		 r'^Hierarchy: Type: CShape \(class hierarchy\)$', r'^ >CShape  Shape\.h$', r'^    CCircle  Shapes\.h$', r'^    CSquare  Shapes\.h$', r'^      CRoundedSquare  Shapes\.h$',
		 r'^Hierarchy tabs: \* Type: CSquare, >Type: CShape$', r'^Status line: There is no class at the caret to show the hierarchy of\.$'], [r'ERROR', r'not found, not enabled']),
	('class-diagram', {
		#Show Class Uses Diagram (Control+Alt+Shift+U) and Show Class Users Diagram (Control+Alt+Shift+I): a popup of one
		#side of the ring diagram of the class at the caret, its centre selected, under a title bar naming the side's
		#command.  Dragging the title bar moves it; it grows for a bigger diagram and never shrinks; it stays open until
		#its cross is clicked or Escape is pressed in it, and a press anywhere in it gives it the keys.  The box under
		#the pointer is drawn round; a click on a box makes it the centre, as Enter does the selected one; Back and
		#Forward's keys, or its arrows, step through the centres; the diagram commands' keys switch to their side of the
		#class shown, and given in the editor show the caret's class in it; F4 and Go to Source's keys open the
		#declaration of the class under the pointer, else of the selected one, the popup keeping the keys.  Where there
		#is no class the status line says so.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '28:8',
		'DEBUG': 'edit:printclassdiagram,command:Navigate.ClassUsesDiagram,edit:printclassdiagram,edit:classdiagrammove:160:-120,'
		         'edit:classdiagramhover:CShape,edit:printclassdiagram,'
		         'edit:classdiagramclick:CSquare,edit:printclassdiagram,'
		         'edit:press:Left Control,edit:press:Left Alt,edit:tap:Cursor Left,edit:release:Left Alt,edit:release:Left Control,edit:printclassdiagram,'
		         'edit:press:Left Control,edit:press:Left Alt,edit:tap:Cursor Right,edit:release:Left Alt,edit:release:Left Control,edit:printclassdiagram,'
		         'edit:classdiagramtool:Back,edit:printclassdiagram,edit:classdiagramtool:Forward,edit:printclassdiagram,'
		         'edit:keys:Control+Alt+Shift+I,edit:printclassdiagram,edit:keys:Control+Alt+Shift+U,edit:printclassdiagram,'
		         'edit:press:Left Control,edit:press:Left Alt,edit:tap:Cursor Left,edit:release:Left Alt,edit:release:Left Control,edit:tap:Enter,edit:printclassdiagram,'
		         'edit:classdiagramclick:CShape,edit:printclassdiagram,edit:key:f4,edit:printclassdiagram,edit:print,'
		         'command:Navigate.ClassUsersDiagram,edit:printclassdiagram,edit:classdiagramhover:CRoundedSquare,edit:key:f4,edit:print,'
		         'edit:classdiagramclick:CCircle,edit:printclassdiagram,'
		         'edit:keys:Control+B,edit:printclassdiagram,edit:print,'
		         'edit:focus:editor,edit:tap:Escape,edit:printclassdiagram,edit:classdiagrammove:0:0,edit:printclassdiagram,edit:tap:Escape,edit:printclassdiagram,'
		         'command:Navigate.ClassUsesDiagram,edit:printclassdiagram,edit:classdiagramclose,edit:printclassdiagram,'
		         'edit:caret:1:1,command:Navigate.ClassUsesDiagram,printstatus'},
		[r'^Class diagram: closed$', r'^Title: Show Class Uses Diagram$', r'^Moved: 0, 0$', r'^Toolbar: Back\(disabled\) Forward\(disabled\)$',
		 r'^Class diagram: uses of CRoundedSquare$',
		 r'^Centres: \[CRoundedSquare\]$', r'^Selected: CRoundedSquare$', r'^Hovered: \(none\)$',
		 r'^  Ring 0: CRoundedSquare$', r'^  Ring 1: CShape$', r'^  Ring 1: CSquare$',
		 r'^Moved: 120, -90$', r'^Selected: CRoundedSquare$', r'^Hovered: CShape$',
		 r'^Class diagram: uses of CSquare$', r'^Centres: CRoundedSquare \[CSquare\]$', r'^Selected: CSquare$',
		 r'^Class diagram: uses of CRoundedSquare$', r'^Centres: \[CRoundedSquare\] CSquare$', r'^Selected: CSquare$',
		 r'^Toolbar: Back Forward\(disabled\)$', r'^Class diagram: uses of CSquare$', r'^Centres: CRoundedSquare \[CSquare\]$',
		 r'^Toolbar: Back\(disabled\) Forward$', r'^Class diagram: uses of CRoundedSquare$', r'^Centres: \[CRoundedSquare\] CSquare$',
		 r'^Toolbar: Back Forward\(disabled\)$', r'^Class diagram: uses of CSquare$', r'^Centres: CRoundedSquare \[CSquare\]$',
		 r'^Title: Show Class Users Diagram$', r'^Class diagram: users of CSquare$', r'^Centres: CRoundedSquare \[CSquare\]$', r'^  Ring 1: CRoundedSquare$',
		 r'^Title: Show Class Uses Diagram$', r'^Class diagram: uses of CSquare$', r'^Class diagram: uses of CSquare$', r'^Centres: CRoundedSquare \[CSquare\]$',
		 r'^Moved: 120, -90$', r'^Pane bigger than the diagram: yes$', r'^Class diagram: uses of CShape$', r'^Centres: CRoundedSquare CSquare \[CShape\]$',
		 r'^Has the keys: yes$', r'^Class diagram: uses of CShape$', r'Shape\.h line 6: \[class CShape\]',
		 r'^Title: Show Class Users Diagram$', r'^Moved: 120, -90$', r'^Class diagram: users of CShape$', r'^Centres: \[CShape\]$',
		 r'^  Ring 1: CCircle$', r'^  Ring 1: CRoundedSquare$', r'Shapes\.h line 28: \[class CRoundedSquare : public CSquare\]',
		 r'^Class diagram: users of CCircle$', r'^Centres: CShape \[CCircle\]$', r'^Class diagram: users of CCircle$',
		 r'Shapes\.h line 6: \[class CCircle : public CShape\]',
		 r'^Has the keys: no$', r'^Class diagram: users of CCircle$', r'^Has the keys: yes$', r'^Class diagram: users of CCircle$', r'^Class diagram: closed$',
		 r'^Class diagram: uses of CCircle$', r'^Class diagram: closed$',
		 r'^Status line: There is no class at the caret to show the diagram of\.$'], [r'ERROR', r'not found, not enabled', r'no box of', r'no title bar', r'no close button', r'No tool button', r'no toolbar']),
	('hierarchy-follows-edits', dict(MakeNavigationCopy(), **{
		#Lines put in above a class in the hierarchy move its row's place with it: enter goes where it is now
		#(CleanupPlan3 G1, question 10: it went to the old line).
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '17:8',
		'DEBUG': 'command:Navigate.TypeHierarchy,edit:hierarchytool:Subtypes Hierarchy,edit:focus:editor,edit:caret:1:1,edit:tap:Enter,edit:tap:Enter,'
		         'edit:focus:hierarchy,edit:key:down,edit:key:enter,edit:print'}),
		[r'Shapes\.h \* \(focus\) line 30: \[class CRoundedSquare : public CSquare\]'], []),
	('bookmarks-step', dict(MakeNavigationCopy(), **{
		#Next and Previous Occurrence step through the bookmarks from the Bookmarks window, as through any results
		#window's (CleanupPlan3 G1, question 10: Bookmarks couldn't be stepped through).
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:caret:5:1,command:Bookmarks.Toggle,edit:caret:10:1,command:Bookmarks.Toggle,edit:caret:1:1,clickmenu:View/Bookmarks,'
		         'edit:focus:bookmarks,command:Navigate.NextOccurrence,edit:print,command:Navigate.NextOccurrence,printstatus,command:Navigate.PreviousOccurrence,edit:print'}),
		[r'Shapes\.h( \(focus\))? line 10: ', r'No bookmarks after this one\.$', r'Shapes\.h( \(focus\))? line 5: '], []),
	('hierarchy-method', {
		#Method Hierarchy (Control+Shift+H): the classes of the member function at the caret, each saying whether it
		#only declares it (abstract), defines it (+) or inherits it (-); Enter on a class that defines it goes to its
		#function, on one that doesn't to the class.  From anywhere inside a function, that function's.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '21:15',
		'DEBUG': 'command:Navigate.MethodHierarchy,edit:printhierarchy,edit:key:enter,edit:print,command:View.Hierarchy,edit:key:down,edit:key:enter,edit:print,'
		         'edit:open:Shapes.cpp,edit:caret:28:1,command:Navigate.MethodHierarchy,edit:printhierarchy,edit:key:up,edit:key:up,edit:key:enter,edit:print,'
		         'edit:open:Main.cpp,edit:caret:11:1,command:Navigate.MethodHierarchy,printstatus'},
		[r'^Hierarchy: Method: CSquare::Area \(class hierarchy\)$', r'^  CShape  abstract  Shape\.h$', r'^ >  CSquare  \+  Shapes\.h$', r'^      CRoundedSquare  -  Shapes\.h$',
		 r'Shapes\.cpp \(focus\) line 21: \[int CSquare::Area\(void\)\]', r'Shapes\.h \(focus\) line 28: \[class CRoundedSquare : public CSquare\]',
		 r'^Hierarchy: Method: CRoundedSquare::Draw \(class hierarchy\)$', r'^  CShape  \+  Shape\.h$', r'^    CSquare  \+  Shapes\.h$', r'^ >    CRoundedSquare  \+  Shapes\.h$',
		 r'Shape\.cpp \(focus\) line 11: \[void CShape::Draw\(void\)\]', r'^Status line: There is no member function at the caret to show the hierarchy of\.$'], [r'ERROR']),
	('hierarchy-calls', {
		#Call Hierarchy (Control+Alt+H): the function at the caret, or the one the caret is in, with the functions that
		#call it under it, each closed until it is opened, when its own callers are found; Enter goes to the call.
		#The toolbar turns it to what the function calls, in the order it calls them, with how many calls of each.
		#Expand All shows a row standing for what hasn't been looked for, and Enter on it looks.  Next Occurrence steps
		#through the rows; Rerun makes it again.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '4:15',
		'DEBUG': 'command:Navigate.CallHierarchy,edit:printhierarchy,edit:hierarchyexpand:DrawAll,edit:printhierarchy,edit:hierarchyexpand:main,edit:printhierarchy,edit:key:enter,edit:print,'
		         'edit:caret:19:1,command:Navigate.CallHierarchy,edit:printhierarchy,edit:printhierarchytoolbar,edit:hierarchytool:Callee Hierarchy,edit:printhierarchy,edit:hierarchyexpand:DrawAll,edit:printhierarchy,'
		         'edit:focus:editor,command:Navigate.NextOccurrence,edit:print,edit:open:Shape.cpp,edit:caret:18:1,command:Navigate.CallHierarchy,edit:hierarchytool:Expand All,edit:printhierarchy,'
		         'edit:key:down,edit:key:down,edit:key:enter,edit:printhierarchy,edit:hierarchytool:Rerun,edit:printhierarchy,edit:open:Shapes.h,edit:caret:9:7,command:Navigate.CallHierarchy,printstatus'},
		[r'^Hierarchy: Calls: CCircle::Draw \(callers\)$', r'^ >CCircle::Draw$', r'^    \+ DrawAll  Main\.cpp:13$', r'^ >  DrawAll  Main\.cpp:13$', r'^      \+ main  Main\.cpp:24$',
		 r'^  CCircle::Draw$', r'^    DrawAll  Main\.cpp:13$', r'^ >    main  Main\.cpp:24$', r'Main\.cpp \(focus\) line 24: \[\tDrawAll\(&cCircle, &cCircle\);\]',
		 r'^Hierarchy: Calls: main \(callers\)$', r'^ >main$',
		 r'^Toolbar: Rerun, Previous Occurrence\(disabled\), Next Occurrence\(disabled\), Expand All, Collapse All, Class Hierarchy\(disabled\), Supertypes Hierarchy\(disabled\), Subtypes Hierarchy\(disabled\), Caller Hierarchy\(on\), Callee Hierarchy, Scope, Preview\(on\), Navigate with Single Click, Autoscroll from Source, Export\.\.\., Pin Tab$',
		 r'^Hierarchy: Calls: main \(callees\)$', r'^ >main$', r'^    \+ CShape::Init  2 calls  Main\.cpp:22$', r'^    \+ DrawAll  Main\.cpp:24$', r'^    \+ TotalArea  Main\.cpp:25$',
		 r'^ >  DrawAll  Main\.cpp:24$', r'^      \+ CShape::Draw  Main\.cpp:12$', r'^      \+ CCircle::Draw  Main\.cpp:13$', r'^    \+ TotalArea  Main\.cpp:25$', r'Main\.cpp \(focus\) line 12: \[\tpcShape->Draw\(\);\]',
		 r'^Hierarchy: Calls: CShape::Move \(callers\)$', r'^ >CShape::Move$', r'^    CCircle::Draw  Shapes\.cpp:6$', r'^      \.\.\.$',
		 r'^Hierarchy: Calls: CShape::Move \(callers\)$', r'^ >  CCircle::Draw  Shapes\.cpp:6$', r'^      \+ DrawAll  Main\.cpp:13$',
		 r'^Hierarchy: Calls: CShape::Move \(callers\)$', r'^ >CShape::Move$', r'^    \+ CCircle::Draw  Shapes\.cpp:6$', r'^Status line: There is no function at the caret to show the calls of\.$'], [r'ERROR', r'No hierarchy row']),
	('hierarchy-calls-scope', dict(MakeUsagesKernel('class CShape\n{\npublic:\n\tvoid Draw(void);\n\tvoid Move(void);\n\tvoid Paint(void);\n};\n'
	                                                'void CShape::Draw(void) { }\nvoid CShape::Move(void) { Draw(); }\nvoid CShape::Paint(void) { Draw(); Draw(); }\n'
	                                                'void Free(CShape* p) { p->Draw(); }\nint main(void) { CShape c; Free(&c); return 0; }\n'), **{
		#Call Hierarchy's toolbar Scope: a menu of the scopes (This Class, the function's class, as it is a member; no
		#Directory), the one shown saying so.  This Class keeps the callers to those in the class, the header saying
		#so; a new Call Hierarchy is in the scope chosen, but a function of no class's is in the solution.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '8:15',
		'DEBUG': 'command:Navigate.CallHierarchy,edit:hierarchytool:Scope,edit:hierarchyscopemenu,edit:hierarchyscopemenu:5,edit:printhierarchy,'
		         'edit:hierarchytool:Scope,edit:hierarchyscopemenu,edit:caret:11:7,command:Navigate.CallHierarchy,edit:printhierarchy,edit:printhierarchytoolbar'}),
		[r'^Hierarchy scope menu \(open\): Solution  \(shown\), Startup Solution, Project, Current File, Open Files, This Class$',
		 r'^Hierarchy: Calls: CShape::Draw \(callers, in CShape\)$', r'^ >CShape::Draw$', r'^    \+ CShape::Move  Kernel\.cpp:9$', r'^    \+ CShape::Paint  2 calls  Kernel\.cpp:10$',
		 r'^Hierarchy scope menu \(open\): Solution, Startup Solution, Project, Current File, Open Files, This Class  \(shown\)$',
		 r'^Hierarchy: Calls: Free \(callers\)$', r'^    \+ main  Kernel\.cpp:12$', r'Callee Hierarchy, Scope, Preview'],
		[r'ERROR', r'^    \+ Free', r'No tool button']),
	('goto-recent-preview', {
		#The Go to dialog previews its selected result's code, and with nothing typed lists what was gone to last
		#first: on the Files tab the recent files, this one at the top and the one shown before it selected, as
		#IntelliJ's (NavigationGapsPlan.txt H); on the Classes and Symbols tabs what each went to before.  A line typed after a file's name is the line previewed and gone to.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'edit:open:Shapes.h,edit:open:Main.cpp,edit:gotolist:1:,printtabs,edit:gotolist:0:,edit:gotolist:0:CSquare,edit:gotolist:0:,edit:gotolist:2:Area,edit:gotolist:2:,edit:gotolist:1:Shape.h:15,edit:print'},
		[r'^Go to \[\]: 6 results', r'^  Main\.cpp  \[.*Navigation\]  score 1000000$', r'^  Shapes\.h  \[.*Navigation\]  score 999999$',
		 r'^  Shapes\.cpp  \[.*Navigation\]  score 999998$', r'^Go to preview: Shapes\.h$',
		 r'^Tabs: Shapes\.cpp >Shapes\.h Main\.cpp$', r'^Go to \[\]: 5 results', r'^  CShape  \[Shape\.h:6\]  score -\d+$', r'^Go to preview: Shape\.h$',
		 r'^Go to \[CSquare\]: 2 results', r'^  CSquare  \[Shapes\.h:17\]', r'^Go to preview: Shapes\.h$', r'^Go to \[\]: 5 results', r'^  CSquare  \[Shapes\.h:17\]  score 1000000$',
		 r'^  CShape  \[Shape\.h:6\]  score 999999$', r'^Go to \[Area\]: 4 results', r'^  Area\(\)  \[CCircle  Shapes\.cpp:10\]', r'^Go to preview: Shapes\.cpp$',
		 r'^Go to \[\]: 28 results', r'^  Area\(\)  \[CCircle  Shapes\.cpp:10\]  score 1000000$', r'^Go to \[Shape\.h:15\]: 1 results', r'^Go to preview: Shape\.h$',
		 r'Shape\.h \(focus\) line 15: \[\tvirtual int\t\tArea\(void\) = 0;\]'], [r'ERROR']),
	('goto-recent-kept', dict(MakeNavigationCopy(), **{
		#What Go to Class and Go to Symbol went to is written to the workspace's user's file, the oldest first, and the
		#commands Go to Action ran to the settings; with nothing typed the Actions tab lists those first, the last run
		#at the top.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5', 'SAVE_LAYOUT': '1', 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'edit:gotolist:0:CSquare,edit:gotolist:0:CShape,edit:gotolist:2:Area,edit:gotolist:2:DrawAll,printuserfile,'
		         'edit:gotolist:3:recfil,edit:key:escape,edit:caret:6:8,edit:gotolist:3:typhie,edit:gotolist:3:,printsettings'}),
		[r'^  <RecentClass Key="CSquare"/>$', r'^  <RecentClass Key="CShape"/>$', r'^  <RecentSymbol Key="CCircle::Area\(\)"/>$', r'^  <RecentSymbol Key="DrawAll\(CShape\*, CCircle\*\)"/>$',
		 r'^Go to \[\]: \d\d\d results', r'^  Type Hierarchy  \[Navigate  Ctrl\+H\]  score 1000000$', r'^  Recent Files  \[Navigate  Ctrl\+E\]  score 999999$',
		 r'^  <GoTo>$', r'^    <RecentAction Name="Navigate\.RecentFiles"/>$', r'^    <RecentAction Name="Navigate\.TypeHierarchy"/>$', r'^  </GoTo>$'], [r'ERROR']),
	('goto-recent-read', dict(MakeNavigationCopy('  <RecentClass Key="CGone"/>\n  <RecentClass Key="CCircle"/>\n  <RecentClass Key="CSquare"/>\n  <RecentSymbol Key="DrawAll(CShape*, CCircle*)"/>\n'), **{
		#A workspace's recent classes and symbols are read from its user's file when it opens, and the recent actions
		#from the settings: with nothing typed each tab lists its own first, the last gone to at the top.  A class that
		#isn't there any more puts nothing first.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5', 'SAVE_LAYOUT': '1',
		'SETTINGS': MakeSettingsFile('<Settings>\n  <GoTo>\n    <RecentAction Name="Navigate.RecentLocations"/>\n    <RecentAction Name="No.SuchCommand"/>\n    <RecentAction Name="Navigate.SelectIn"/>\n  </GoTo>\n</Settings>\n'),
		'DEBUG': 'edit:gotolist:0:,edit:gotolist:2:,edit:key:escape,edit:gotolist:3:,edit:key:escape'}),
		[r'^Go to \[\]: 5 results', r'^  CSquare  \[Shapes\.h:17\]  score 1000000$', r'^  CCircle  \[Shapes\.h:6\]  score 999999$',
		 r'^Go to \[\]: 28 results', r'^  DrawAll\(CShape\*, CCircle\*\)  \[Main\.cpp:10\]  score 1000000$',
		 r'^Go to \[\]: \d\d\d results', r'^  Select In  \[Navigate  Alt\+F1\]  score 1000000$', r'^  Recent Locations  \[Navigate  Ctrl\+Shift\+E\]  score 99999\d$'], [r'ERROR', r'CGone']),
	('goto-actions', {
		#Go to Action (Control+Shift+A), the dialog's Actions tab: a command found by its caption, with its menu and its
		#keys after it and nothing to preview; choosing it runs it (Recent Files opens its chooser).  With nothing typed
		#every command is listed.  One that can't be run where the caret is says so.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'edit:open:Shapes.h,edit:gotolist:3:recfil,edit:printchooser,edit:key:escape,edit:gotolist:3:,edit:caret:6:8,edit:gotolist:3:typhie,edit:printhierarchy,closeall,edit:gotolist:3:quickdef,printstatus'},
		[r'^Go to \[recfil\]: 1 results', r'^  Recent Files  \[Navigate  Ctrl\+E\]', r'^Go to preview: none$', r'^Chooser: Recent Files$', r'^  >Shapes\.cpp \| ',
		 r'^Go to \[\]: \d\d\d results', r'^Go to \[typhie\]: 1 results', r'^  Type Hierarchy  \[Navigate  Ctrl\+H\]', r'^Hierarchy: Type: CCircle \(class hierarchy\)$',
		 r'^Go to \[quickdef\]: 1 results', r'^  Quick Definition  \[View  Ctrl\+Shift\+I\]', r"^Status line: Quick Definition isn.t available here\.$"], [r'ERROR']),
	('hierarchy-calls-via', {
		#The callers of a function that overrides another have after them the callers of what it overrides, each
		#saying which, as a call through the base class may land in it; a caller that is the function itself says
		#recursive.  A call that names its class (CSquare::Draw()) is that class's function's alone: it isn't a caller
		#of what overrides it, and is one of the function it names.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '4:15',
		'DEBUG': 'command:Navigate.CallHierarchy,edit:printhierarchy,edit:hierarchyexpand:CShape::Move,edit:printhierarchy,edit:key:enter,edit:print,'
		         'edit:open:Shapes.cpp,edit:caret:27:25,command:Navigate.CallHierarchy,edit:printhierarchy,edit:open:Shapes.cpp,edit:caret:16:15,command:Navigate.CallHierarchy,edit:printhierarchy,'
		         'edit:open:Shape.cpp,edit:caret:11:15,command:Navigate.CallHierarchy,edit:printhierarchy'},
		[r'^Hierarchy: Calls: CCircle::Draw \(callers\)$', r'^ >CCircle::Draw$', r'^    \+ DrawAll  Main\.cpp:13$', r'^    \+ DrawAll  via CShape::Draw  Main\.cpp:12$',
		 r'^    \+ CShape::Move  via CShape::Draw  Shape\.cpp:20$', r'^ >  CShape::Move  via CShape::Draw  Shape\.cpp:20$', r'^      CCircle::Draw  Shapes\.cpp:6  recursive$',
		 r'Shape\.cpp \(focus\) line 20: \[\tDraw\(\);\]', r'^Hierarchy: Calls: CRoundedSquare::Draw \(callers\)$', r'^ >CRoundedSquare::Draw$',
		 r'^    \+ DrawAll  via CShape::Draw  Main\.cpp:12$', r'^    \+ CShape::Move  via CShape::Draw  Shape\.cpp:20$',
		 r'^Hierarchy: Calls: CSquare::Draw \(callers\)$', r'^    \+ CRoundedSquare::Draw  Shapes\.cpp:29$', r'^    \+ DrawAll  via CShape::Draw  Main\.cpp:12$',
		 r'^Hierarchy: Calls: CShape::Draw \(callers\)$', r'^ >CShape::Draw$', r'^    \+ DrawAll  Main\.cpp:12$', r'^    \+ CShape::Move  Shape\.cpp:20$'], [r'ERROR', r'via CSquare::Draw', r'No hierarchy row']),
	('hierarchy-other-bases', {
		#The class view of Type Hierarchy goes up by every base class: each way down to the class from a class with no
		#base is a row of it, the ways that start alike sharing their rows, so a class with several bases is under each
		#of them, the first way's selected, and the classes derived from it under each.  The Supertypes view has every
		#base as a row under the class.  Method Hierarchy's rows are the class view's.
		'SOLUTION': BASES, 'WAIT_INDEX': '1', 'OPEN': 'Bases.h', 'CARET': '44:8',
		'DEBUG': 'command:Navigate.TypeHierarchy,edit:printhierarchy,edit:hierarchytool:Supertypes Hierarchy,edit:printhierarchy,'
		         'edit:open:Bases.h,edit:caret:39:8,command:Navigate.TypeHierarchy,edit:printhierarchy,'
		         'edit:open:Bases.cpp,edit:caret:15:14,command:Navigate.MethodHierarchy,edit:printhierarchy'},
		[r'^Hierarchy: Type: CLamp \(class hierarchy\)$', r'^  CCounted  Bases\.h$', r'^    CThing  Bases\.h$', r'^      CWidget  Bases\.h$', r'^        CDial  Bases\.h$',
		 r'^ >        CLamp  Bases\.h$', r'^  CNamed  Bases\.h$', r'^    CWidget  Bases\.h$', r'^      CDial  Bases\.h$', r'^        CLamp  Bases\.h$', r'^    CLamp  Bases\.h$',
		 r'^  CSwitchable  Bases\.h$', r'^    CLamp  Bases\.h$',
		 r'^Hierarchy: Type: CLamp \(supertypes\)$', r'^ >CLamp  Bases\.h$', r'^    CDial  Bases\.h$', r'^      CWidget  Bases\.h$',
		 r'^        CNamed  Bases\.h$', r'^    CSwitchable  Bases\.h$', r'^    CNamed  Bases\.h$',
		 r'^Hierarchy: Type: CDial \(class hierarchy\)$', r'^      CWidget  Bases\.h$', r'^ >      CDial  Bases\.h$', r'^          CLamp  Bases\.h$',
		 r'^  CNamed  Bases\.h$', r'^    CWidget  Bases\.h$', r'^      CDial  Bases\.h$', r'^        CLamp  Bases\.h$',
		 r'^Hierarchy: Method: CLamp::Switch \(class hierarchy\)$', r'^ >        CLamp  \+  Bases\.h$', r'^  CNamed  Bases\.h$', r'^        CLamp  \+  Bases\.h$',
		 r'^    CLamp  \+  Bases\.h$', r'^  CSwitchable  \+  Bases\.h$', r'^    CLamp  \+  Bases\.h$'], [r'ERROR', r'also:']),
	('type-of-expression', {
		#Where the caret is on no symbol with a type, Type Info is the type of the expression it is in: the & of an
		#address, an operator, a call's bracket, a number.  A name's is still its declared type, and outside any
		#expression there is none.  Go to Type Declaration goes to that type's class, says so when the type has no
		#declaration (int), and says there is no symbol where there is no expression either.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '24:10',
		'DEBUG': 'command:View.TypeInfo,edit:printinfo,edit:caret:6:25,command:View.TypeInfo,edit:printinfo,edit:caret:6:22,command:View.TypeInfo,edit:printinfo,'
		         'edit:caret:22:15,command:View.TypeInfo,edit:printinfo,edit:caret:6:10,command:View.TypeInfo,edit:printinfo,edit:caret:18:1,command:View.TypeInfo,printstatus,'
		         'edit:caret:24:10,command:Navigate.GoToTypeDeclaration,edit:print,edit:open:Main.cpp,edit:caret:25:29,command:Navigate.GoToTypeDeclaration,edit:print,'
		         'edit:open:Main.cpp,edit:caret:6:25,command:Navigate.GoToTypeDeclaration,printstatus,edit:caret:18:1,command:Navigate.GoToTypeDeclaration,printstatus'},
		[r'^Info: type$', r'^  CCircle\*$', r'^Info: type$', r'^  int$', r'^Info: type$', r'^  int$', r'^Info: type$', r'^  int$', r'^Info: type$', r'^  CShape\*$',
		 r'^Status line: No type is known for what is at the caret\.$',
		 r'Shapes\.h \(focus\) line 6: \[class CCircle : public CShape\]', r'Shapes\.h \(focus\) line 28: \[class CRoundedSquare : public CSquare\]',
		 r'^Status line: The type of the expression at the caret, int, has no declaration to go to\.$',
		 r'^Status line: There is no symbol at the caret to go to the type of\.$'], [r'ERROR']),
	('nav-type-declaration', {
		#Go to Type Declaration (Control+Shift+B): from a parameter and from a local variable, the class each is declared
		#with; from a field of a built in type, the status line says its type has nothing to go to.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '6:10',
		'DEBUG': 'command:Navigate.GoToTypeDeclaration,edit:print,edit:open:Main.cpp,edit:caret:23:3,command:Navigate.GoToTypeDeclaration,edit:print,'
		         'edit:open:Shapes.cpp,edit:caret:12:14,command:Navigate.GoToTypeDeclaration,printstatus'},
		[r'Shape\.h \(focus\) line 6: \[class CShape\]', r'Shapes\.h \(focus\) line 28: \[class CRoundedSquare : public CSquare\]',
		 r'^Status: The type of CCircle::miRadius has no declaration to go to\.$'], []),
	('nav-type-declaration-second', {
		#The second of two parameters has its own type, not the first's; a class is its own type.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '13:5',
		'DEBUG': 'command:Navigate.GoToTypeDeclaration,edit:print,edit:open:Main.cpp,edit:caret:20:5,command:Navigate.GoToTypeDeclaration,edit:print'},
		[r'Shapes\.h \(focus\) line 6: \[class CCircle : public CShape\]', r'Shapes\.h \(focus\) line 28: \[class CRoundedSquare : public CSquare\]'], []),
	('paths-repository', {
		#A path in a git repository is shown from the folder above it, where the repositories are side by side: a file, a
		#repository's own folder, and a path given from the IDE's folder (NextIDEWork.txt item 18).
		'RECENT': CALCULATOR_RECENT,
		'DEBUG': 'printpath:' + os.path.join(BASELIB, 'Calculator.cpp') + ',printpath:' + os.path.join(ROOT, 'HCP65') + ',printpath:../Checks/IDEChecks.py'},
		[r'^Path shown: CommonLibraries[/\\]Libraries[/\\]BaseLib[/\\]Calculator\.cpp$', r'^Path shown: HCP65$',
		 r'^Path shown: HCP65-IDE[/\\]HCP65IDE[/\\]Checks[/\\]IDEChecks\.py$'], []),
	('paths-solution', dict(PATHS_COPY, **{
		#A path in no repository is shown from the open solution's folder when it is in it, else as it is.
		'DEBUG': 'printpath:' + os.path.join(os.path.dirname(PATHS_COPY['SOLUTION']), 'Docs', 'shapes.md') + ',printpath:' + PATHS_OUTSIDE}),
		[r'^Path shown: Docs[/\\]shapes\.md$', r'^Path shown: ' + re.escape(PATHS_OUTSIDE) + '$'], []),
]
