#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// Comments naming a member a class the index has hasn't, and a class
// starting as five of the index's do that it hasn't: once a file.  Not
// a member a base has, std's, a template parameter's, an example's
// class (CGauge), a plural, an assembler's name, a call, a name quoted
// in the comment, nor a name in a string.
//
//////////////////////////////////////////////////////////////////////////
void TestStaleCommentNameRenamed(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "StaleCommentName");
	cText.AddWritten("Output/StaleCommentName/A.cpp", "\
class CWidgetA { public: void Draw(void); };\n\
class CWidgetB : public CWidgetA { };\n\
class CWidgetC { };\n\
class CWidgetD { };\n\
class CWidgetE { };\n\
//CWidgetA::Paint draws it; CWidgetB::Draw is CWidgetA's.\n\
/* CWidgetOld was the first,\n\
   and CWidgetOld the last. */\n\
//std::vector, Class::member, CGauge::Reset, CGauge, CWidgetAs, CWidget_Init, DrawAll(), \"CWidgetA::Quoted\".\n\
const char* gsz = \"//CWidgetGone\";\n\
template<class Class> void Fill(Class* pc) { pc->Draw(); }\n");

	AssertString("\
Output/StaleCommentName/A.cpp:6:3: note: [StaleCommentName] The comment names CWidgetA::Paint, which nothing in the solution is called: renamed or deleted?  Name what it is now.\n\
Output/StaleCommentName/A.cpp:7:4: note: [StaleCommentName] The comment names CWidgetOld, which nothing in the solution is called: renamed or deleted?  Name what it is now.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  StaleCommentName (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestStaleCommentName(void)
{
	BeginTests();

	TestStaleCommentNameRenamed();

	TestStatistics();
}
