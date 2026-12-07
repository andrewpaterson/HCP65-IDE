#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// Four parameters passed together to three functions are one clump, its
// threes not reported again.  Not a buffer's plumbing (iKeySize too),
// three components (x, y, z), three of a kind by letter (psA, psB, psC), a
// family's Init or Load*, an output (pszDest), nor three passed to two
// functions, nor a small clump of one file's helpers (Open, Close and
// Shut).
//
//////////////////////////////////////////////////////////////////////////
void TestDataClumpFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "DataClump");
	cText.AddWritten("Output/DataClump/Mark.cpp", "\
struct SVertex { int i; };\n\
void Mark(int iLevel, const char* szFile, int iLine, int iColumn, bool bWarning) { }\n\
void Clear(void* pvData, int iSize, int iStride, int iCount) { }\n\
void Turn(float x, float y, float z) { }\n\
void Area(SVertex* psA, SVertex* psB, SVertex* psC) { }\n\
class CRadio { public: void Init(const char* szCaption, int iWidth, int iHeight); };\n\
void CRadio::Init(const char* szCaption, int iWidth, int iHeight) { }\n\
void Dump(char* pszDest, int iIndent, bool bQuote) { }\n\
void Remove(int iKeySize, int iSlot, bool bNew) { }\n\
void LoadTGA(const char* szPath, int iFlags, bool bAlpha) { }\n");
	cText.AddWritten("Output/DataClump/Clump.cpp", "\
struct SVertex { int i; };\n\
void Report(const char* szFile, int iLine, int iColumn, bool bWarning) { }\n\
void Note(const char* szFile, int iLine, int iColumn, bool bWarning, int iLevel) { }\n\
void Copy(void* pvData, int iSize, int iStride, int iCount) { }\n\
void Fill(void* pvData, int iSize, int iStride, int iCount) { }\n\
void Move(float x, float y, float z) { }\n\
void Scale(float x, float y, float z) { }\n\
void Edge(SVertex* psA, SVertex* psB, SVertex* psC) { }\n\
void Face(SVertex* psA, SVertex* psB, SVertex* psC) { }\n\
class CButton { public: void Init(const char* szCaption, int iWidth, int iHeight); };\n\
class CCheck { public: void Init(const char* szCaption, int iWidth, int iHeight); };\n\
void CButton::Init(const char* szCaption, int iWidth, int iHeight) { }\n\
void CCheck::Init(const char* szCaption, int iWidth, int iHeight) { }\n\
void Open(const char* szName, int iMode, bool bCreate) { }\n\
void Close(const char* szName, int iMode, bool bCreate) { }\n\
void Shut(const char* szName, int iMode, bool bCreate) { }\n\
void Write(char* pszDest, int iIndent, bool bQuote) { }\n\
void Print(char* pszDest, int iIndent, bool bQuote) { }\n\
void Put(int iKeySize, int iSlot, bool bNew) { }\n\
void Get(int iKeySize, int iSlot, bool bNew) { }\n\
void LoadBMP(const char* szPath, int iFlags, bool bAlpha) { }\n\
void LoadPNG(const char* szPath, int iFlags, bool bAlpha) { }\n");

	AssertString("\
Output/DataClump/Clump.cpp:2:6: note: [DataClump] bool bWarning, char const* szFile, int iColumn and int iLine are passed together to 3 functions: Report(char const*, int, int, bool) (Clump.cpp:2), Note(char const*, int, int, bool, int) (Clump.cpp:3), Mark(int, char const*, int, int, bool) (Mark.cpp:2).  Group them into a struct and pass that (Introduce Parameter Object).\n\
Analysed 2 files: 0 warnings, 1 for review, 0 suppressed.\n\
  DataClump (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDataClump(void)
{
	BeginTests();

	TestDataClumpFound();

	TestStatistics();
}

