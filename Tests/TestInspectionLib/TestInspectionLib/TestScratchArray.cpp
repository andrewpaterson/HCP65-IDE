#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//The declarations the tests' files use.
#define SCRATCH_ARRAY_DECLARATIONS "\
typedef unsigned long long size_t;\n\
void* malloc(size_t uiSize);\n\
void* calloc(size_t uiCount, size_t uiSize);\n\
void free(void* pv);\n\
struct SRange { int iFirst; int iLast; };\n\
void Use(SRange* asRanges, int iCount);\n"


//////////////////////////////////////////////////////////////////////////
//
// Arrays allocated and freed in one function, each reported at its
// allocation: a local, a count after the size and before it, calloc of
// a count, and a field freed before the function returns.
//
//////////////////////////////////////////////////////////////////////////
void TestScratchArrayFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "ScratchArray");
	cText.Add("A.cpp", SCRATCH_ARRAY_DECLARATIONS "\
void Local(int iCount)\n\
{\n\
	SRange*	asRanges;\n\
	asRanges = (SRange*)malloc(iCount * sizeof(SRange));\n\
	Use(asRanges, iCount);\n\
	free(asRanges);\n\
}\n\
void After(int iCount)\n\
{\n\
	SRange*	asRanges;\n\
	asRanges = (SRange*)malloc(sizeof(SRange) * (iCount + 1));\n\
	Use(asRanges, iCount);\n\
	free(asRanges);\n\
}\n\
void Zeroed(int iCount)\n\
{\n\
	SRange*	asRanges;\n\
	asRanges = (SRange*)calloc(iCount, sizeof(SRange));\n\
	Use(asRanges, iCount);\n\
	free(asRanges);\n\
}\n\
class CPass\n\
{\n\
public:\n\
	SRange*	masRanges;\n\
	void	Run(int iCount);\n\
};\n\
void CPass::Run(int iCount)\n\
{\n\
	masRanges = (SRange*)malloc(sizeof(SRange) * iCount);\n\
	Use(masRanges, iCount);\n\
	free(masRanges);\n\
}\n");

	AssertString("\
A.cpp:10:2: note: [ScratchArray] Local's asRanges is an array of SRange allocated and freed here by hand, as a CArrayTemplate<SRange> local (BaseLib/ArrayTemplate.h; Init, Resize, Kill) does.  Use one.\n\
A.cpp:17:2: note: [ScratchArray] After's asRanges is an array of SRange allocated and freed here by hand, as a CArrayTemplate<SRange> local (BaseLib/ArrayTemplate.h; Init, Resize, Kill) does.  Use one.\n\
A.cpp:24:2: note: [ScratchArray] Zeroed's asRanges is an array of SRange allocated and freed here by hand, as a CArrayTemplate<SRange> local (BaseLib/ArrayTemplate.h; Init, Resize, Kill) does.  Use one.\n\
A.cpp:36:2: note: [ScratchArray] CPass::Run's masRanges is an array of SRange allocated and freed here by hand, as a CArrayTemplate<SRange> local (BaseLib/ArrayTemplate.h; Init, Resize, Kill) does.  Use one.\n\
Analysed 1 files: 0 warnings, 4 for review, 0 suppressed.\n\
  ScratchArray (review): 4\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Allocations that aren't a function's scratch array: one returned, one
// kept in another pointer, one never freed here (another function frees
// it), one object, and a block of bytes with no element type's size.
// None reported (the one object is MallocObject's).
//
//////////////////////////////////////////////////////////////////////////
void TestScratchArrayNotReported(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "ScratchArray");
	cText.Add("A.cpp", SCRATCH_ARRAY_DECLARATIONS "\
SRange* Returned(int iCount)\n\
{\n\
	SRange*	asRanges;\n\
	asRanges = (SRange*)malloc(iCount * sizeof(SRange));\n\
	Use(asRanges, iCount);\n\
	return asRanges;\n\
}\n\
SRange*	gasKept;\n\
void Kept(int iCount)\n\
{\n\
	SRange*	asRanges;\n\
	asRanges = (SRange*)malloc(iCount * sizeof(SRange));\n\
	gasKept = asRanges;\n\
	free(asRanges);\n\
}\n\
SRange*	gasLater;\n\
void Later(int iCount)\n\
{\n\
	gasLater = (SRange*)malloc(iCount * sizeof(SRange));\n\
}\n\
void One(void)\n\
{\n\
	SRange*	psRange;\n\
	psRange = (SRange*)malloc(sizeof(SRange));\n\
	free(psRange);\n\
}\n\
void Bytes(int iCount)\n\
{\n\
	char*	pc;\n\
	pc = (char*)malloc(iCount);\n\
	free(pc);\n\
}\n");

	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  ScratchArray (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestScratchArray(void)
{
	BeginTests();

	TestScratchArrayFound();
	TestScratchArrayNotReported();

	TestStatistics();
}

