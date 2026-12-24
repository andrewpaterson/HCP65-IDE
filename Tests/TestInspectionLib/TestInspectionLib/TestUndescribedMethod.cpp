#include "BaseLib/Chars.h"
#include "BaseLib/FileUtil.h"
#include "TestLib/Assert.h"
#include "InspectionLib/ChangedLines.h"
#include "IndexText.h"


#define UNDESCRIBED_FOLDER	"Output/UndescribedMethod/"


//CShape, described by Shapes.md beside Shapes.h, which has sections for it and for Corners; CCanvas and CPrinter call
//its methods.  The harness indexes each file alone, so the callers are in the header too.
static const char* gszUndescribedShapes = "\
#ifndef __SHAPES_H__\n\
#define __SHAPES_H__\n\
\n\
\n\
//A shape.\n\
class CShape\n\
{\n\
public:\n\
	int		Sides(void) { return Edges(); }\n\
	int		Area(void) { return 1; }\n\
	int		Corners(void) { return 4; }\n\
	int		Corners(int i) { return i; }\n\
	void	Init(void) { }\n\
\n\
protected:\n\
	int		Edges(void) { return 4; }\n\
};\n\
\n\
\n\
class CCanvas\n\
{\n\
public:\n\
	int Paint(CShape* pcShape)\n\
	{\n\
		pcShape->Init();\n\
		return pcShape->Sides() + pcShape->Area() + pcShape->Corners() + pcShape->Corners(3);\n\
	}\n\
};\n\
\n\
\n\
class CPrinter\n\
{\n\
public:\n\
	int Print(CShape* pcShape)\n\
	{\n\
		return pcShape->Area();\n\
	}\n\
};\n\
\n\
\n\
#endif // __SHAPES_H__\n";

static const char* gszUndescribedPage = "\
## [`CShape`]\n\
\n\
A shape.\n\
\n\
### [`CShape::Corners`]\n\
\n\
How many.\n";


//////////////////////////////////////////////////////////////////////////
//
// The shapes indexed, CShape's description with its class's and Corners'
// headings, and the analysis given the changed lines, if any.
//
//////////////////////////////////////////////////////////////////////////
static void AddUndescribedShapes(CIndexedText* pcText)
{
	pcText->AddWritten(UNDESCRIBED_FOLDER "Shapes.h", gszUndescribedShapes);
	pcText->AddWrittenPage(UNDESCRIBED_FOLDER "Shapes.md", gszUndescribedPage, "CShape", CPPSK_Class);
	pcText->AddPageReference(UNDESCRIBED_FOLDER "Shapes.md", "CShape::Corners()", CPPSK_Function, 4, 17, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// Paint's body is new (lines 25 and 26 of Shapes.h): Sides gets its
// first caller from another class and has no section, so it is
// reported.  Area isn't (CPrinter called it before), nor either Corners
// (its section is both's), nor Init (every class has one), nor Edges
// (CShape's own).
//
//////////////////////////////////////////////////////////////////////////
void TestUndescribedMethodChanged(void)
{
	CIndexedText	cText;
	CChangedLines	cChanged;
	CFileUtil		cFileUtil;
	CChars			szFolder;
	CChars			sz;

	szFolder.Init();
	cFileUtil.CurrentDirectory(&szFolder);
	cChanged.Init();
	cChanged.AddDiff(szFolder.Text(), "\
diff --git a/" UNDESCRIBED_FOLDER "Shapes.h b/" UNDESCRIBED_FOLDER "Shapes.h\n\
--- a/" UNDESCRIBED_FOLDER "Shapes.h\n\
+++ b/" UNDESCRIBED_FOLDER "Shapes.h\n\
@@ -24,0 +25,2 @@\n\
+		pcShape->Init();\n\
+		return pcShape->Sides() + pcShape->Area() + pcShape->Corners() + pcShape->Corners(3);\n");

	cText.Init(NULL, "UndescribedMethod");
	AddUndescribedShapes(&cText);
	cText.SetChanged(&cChanged);
	AssertString("\
" UNDESCRIBED_FOLDER "Shapes.h:26:19: note: [UndescribedMethod] CShape::Sides is called from another class (CCanvas) for the first time and its class's description, Shapes.md, has no ### section for it: describe it there.\n\
Analysed 2 files: 0 warnings, 1 for review, 0 suppressed.\n\
On the changed lines: 1 finding, shown above.\n\
  UndescribedMethod (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
	cChanged.Kill();
	szFolder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A run without changed lines: nothing reported.
//
//////////////////////////////////////////////////////////////////////////
void TestUndescribedMethodWholeRun(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UndescribedMethod");
	AddUndescribedShapes(&cText);
	AssertString("\
Analysed 2 files: 0 warnings, 0 for review, 0 suppressed.\n\
  UndescribedMethod (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUndescribedMethod(void)
{
	BeginTests();

	TestUndescribedMethodChanged();
	TestUndescribedMethodWholeRun();

	TestStatistics();
}

