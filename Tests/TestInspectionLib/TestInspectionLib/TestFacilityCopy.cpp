#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//A facility's: an array's InsertAt, moving the elements after the place up by one.
#define FACILITY_COPY_LIBRARY "\
void* memmove(void* pvDest, const void* pvSource, unsigned long long uiSize);\n\
class CArrayLike\n\
{\n\
public:\n\
	char*	mpvData;\n\
	int		miUsed;\n\
	int		miElementSize;\n\
	void	Grow(int iBy);\n\
	char*	InsertAt(int iIndex);\n\
};\n\
char* CArrayLike::InsertAt(int iIndex)\n\
{\n\
	char*	pvTo;\n\
	char*	pvFrom;\n\
	int		iMove;\n\
\n\
	Grow(1);\n\
	pvFrom = mpvData + iIndex * miElementSize;\n\
	pvTo = pvFrom + miElementSize;\n\
	iMove = (miUsed - 1 - iIndex) * miElementSize;\n\
	if (iMove > 0)\n\
	{\n\
		memmove(pvTo, pvFrom, iMove);\n\
	}\n\
	return pvFrom;\n\
}\n"


//The same body in another class with the same fields and grow (copied with them), its locals named otherwise.
#define FACILITY_COPY_COPIED "\
void* memmove(void* pvDest, const void* pvSource, unsigned long long uiSize);\n\
class CItems\n\
{\n\
public:\n\
	char*	mpvData;\n\
	int		miUsed;\n\
	int		miElementSize;\n\
	void	Grow(int iBy);\n\
	char*	InsertItem(int iAt);\n\
};\n\
char* CItems::InsertItem(int iAt)\n\
{\n\
	char*	pcDest;\n\
	char*	pcSource;\n\
	int		iBytes;\n\
\n\
	Grow(1);\n\
	pcSource = mpvData + iAt * miElementSize;\n\
	pcDest = pcSource + miElementSize;\n\
	iBytes = (miUsed - 1 - iAt) * miElementSize;\n\
	if (iBytes > 0)\n\
	{\n\
		memmove(pcDest, pcSource, iBytes);\n\
	}\n\
	return pcSource;\n\
}\n"


//The same body in another class, its fields, its own grow and its locals named otherwise.
#define FACILITY_COPY_RENAMED "\
void* memmove(void* pvDest, const void* pvSource, unsigned long long uiSize);\n\
class CItems\n\
{\n\
public:\n\
	char*	mpcItems;\n\
	int		miCount;\n\
	int		miItemSize;\n\
	void	Enlarge(int iBy);\n\
	char*	InsertItem(int iAt);\n\
};\n\
char* CItems::InsertItem(int iAt)\n\
{\n\
	char*	pcDest;\n\
	char*	pcSource;\n\
	int		iBytes;\n\
\n\
	Enlarge(1);\n\
	pcSource = mpcItems + iAt * miItemSize;\n\
	pcDest = pcSource + miItemSize;\n\
	iBytes = (miCount - 1 - iAt) * miItemSize;\n\
	if (iBytes > 0)\n\
	{\n\
		memmove(pcDest, pcSource, iBytes);\n\
	}\n\
	return pcSource;\n\
}\n"


//A sibling of InsertAt in its own class: the same body, named otherwise.
#define FACILITY_COPY_SIBLING "\
class CArrayLike\n\
{\n\
public:\n\
	char*	mpvData;\n\
	int		miUsed;\n\
	int		miElementSize;\n\
	void	Grow(int iBy);\n\
	char*	InsertBefore(int iIndex);\n\
};\n\
void* memmove(void* pvDest, const void* pvSource, unsigned long long uiSize);\n\
char* CArrayLike::InsertBefore(int iIndex)\n\
{\n\
	char*	pvTo;\n\
	char*	pvFrom;\n\
	int		iMove;\n\
\n\
	Grow(1);\n\
	pvFrom = mpvData + iIndex * miElementSize;\n\
	pvTo = pvFrom + miElementSize;\n\
	iMove = (miUsed - 1 - iIndex) * miElementSize;\n\
	if (iMove > 0)\n\
	{\n\
		memmove(pvTo, pvFrom, iMove);\n\
	}\n\
	return pvFrom;\n\
}\n"


//////////////////////////////////////////////////////////////////////////
//
// The same body in another class with the same fields and grow, its
// locals named otherwise, the array class named by the facilities page:
// reported at it, naming the facility's.
//
//////////////////////////////////////////////////////////////////////////
void TestFacilityCopyCopied(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "FacilityCopy");
	cText.Add("BaseLib/ArrayLike.cpp", FACILITY_COPY_LIBRARY);
	cText.Add("B.cpp", FACILITY_COPY_COPIED);
	cText.AddPageReference("Docs/libraries/facilities.md", "CArrayLike", CPPSK_Class);

	AssertString("\
B.cpp:11:1: note: [FacilityCopy] CItems::InsertItem's body is 100% CArrayLike::InsertAt (ArrayLike.cpp:11): a facility written again (Existing Facilities).  Call it, or use what it is part of.\n\
Analysed 3 files: 0 warnings, 1 for review, 0 suppressed.\n\
  FacilityCopy (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Choosing a Container naming the function, not its class: the same.
//
//////////////////////////////////////////////////////////////////////////
void TestFacilityCopyFunction(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "FacilityCopy");
	cText.Add("BaseLib/ArrayLike.cpp", FACILITY_COPY_LIBRARY);
	cText.Add("B.cpp", FACILITY_COPY_COPIED);
	cText.AddPageReference("Docs/libraries/baselib/choosing.md", "CArrayLike::InsertAt(int)", CPPSK_Function);

	AssertString("\
B.cpp:11:1: note: [FacilityCopy] CItems::InsertItem's body is 100% CArrayLike::InsertAt (ArrayLike.cpp:11): a facility written again (Existing Facilities).  Call it, or use what it is part of.\n\
Analysed 3 files: 0 warnings, 1 for review, 0 suppressed.\n\
  FacilityCopy (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A page naming the array's GetSize only: the array class's place in it (its
// first name's) doesn't make its other members facilities.
//
//////////////////////////////////////////////////////////////////////////
void TestFacilityCopyMemberOnly(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "FacilityCopy");
	cText.Add("BaseLib/ArrayLike.cpp", FACILITY_COPY_LIBRARY);
	cText.Add("B.cpp", FACILITY_COPY_COPIED);
	cText.AddPageReference("Docs/libraries/facilities.md", "CArrayLike", CPPSK_Class, 3, 10);
	cText.AddPageReference("Docs/libraries/facilities.md", "CArrayLike::GetSize()", CPPSK_Function, 15, 7);

	AssertString("\
Analysed 3 files: 0 warnings, 0 for review, 0 suppressed.\n\
  FacilityCopy (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The same body with its class's fields and grow named otherwise: names
// are compared as written (ExistingFacilitiesPlan.txt question 25), so it
// is too far from the facility's to report.
//
//////////////////////////////////////////////////////////////////////////
void TestFacilityCopyRenamedFields(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "FacilityCopy");
	cText.Add("BaseLib/ArrayLike.cpp", FACILITY_COPY_LIBRARY);
	cText.Add("B.cpp", FACILITY_COPY_RENAMED);
	cText.AddPageReference("Docs/libraries/facilities.md", "CArrayLike", CPPSK_Class);

	AssertString("\
Analysed 3 files: 0 warnings, 0 for review, 0 suppressed.\n\
  FacilityCopy (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A copy of InsertAt in the array class itself, the page naming InsertAt only:
// the library's own sibling, not a copy to report.
//
//////////////////////////////////////////////////////////////////////////
void TestFacilityCopySibling(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "FacilityCopy");
	cText.Add("BaseLib/ArrayLike.cpp", FACILITY_COPY_LIBRARY);
	cText.Add("BaseLib/ArrayLikeInsert.cpp", FACILITY_COPY_SIBLING);
	cText.AddPageReference("Docs/libraries/facilities.md", "CArrayLike::InsertAt(int)", CPPSK_Function);

	AssertString("\
Analysed 3 files: 0 warnings, 0 for review, 0 suppressed.\n\
  FacilityCopy (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The copy in the facility's own library (its folder), another class's:
// the library's sibling, NearDuplicate's to report, not this check's.
//
//////////////////////////////////////////////////////////////////////////
void TestFacilityCopySameLibrary(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "FacilityCopy");
	cText.Add("BaseLib/ArrayLike.cpp", FACILITY_COPY_LIBRARY);
	cText.Add("BaseLib/Items.cpp", FACILITY_COPY_COPIED);
	cText.AddPageReference("Docs/libraries/facilities.md", "CArrayLike", CPPSK_Class);

	AssertString("\
Analysed 3 files: 0 warnings, 0 for review, 0 suppressed.\n\
  FacilityCopy (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// No page naming the array class, so its copies elsewhere are NearDuplicate's,
// not this check's; and Sum, named, has no copy: nothing reported.
//
//////////////////////////////////////////////////////////////////////////
void TestFacilityCopyNot(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "FacilityCopy");
	cText.Add("BaseLib/ArrayLike.cpp", FACILITY_COPY_LIBRARY);
	cText.Add("D.cpp", FACILITY_COPY_COPIED);
	cText.AddPageReference("Docs/libraries/facilities.md", "Sum", CPPSK_Function);
	cText.Add("BaseLib/Sum.cpp", "\
int Sum(int* aiValues, int iCount)\n\
{\n\
	int	i;\n\
	int	iTotal;\n\
	int	iLast;\n\
\n\
	iTotal = 0;\n\
	iLast = 0;\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		iTotal += aiValues[i];\n\
		iLast = aiValues[i];\n\
	}\n\
	return iTotal + iLast;\n\
}\n");

	AssertString("\
Analysed 4 files: 0 warnings, 0 for review, 0 suppressed.\n\
  FacilityCopy (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFacilityCopy(void)
{
	BeginTests();

	TestFacilityCopyCopied();
	TestFacilityCopyFunction();
	TestFacilityCopyMemberOnly();
	TestFacilityCopyRenamedFields();
	TestFacilityCopySibling();
	TestFacilityCopySameLibrary();
	TestFacilityCopyNot();

	TestStatistics();
}
