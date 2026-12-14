#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//The declarations the tests' files use.
#define MALLOC_OBJECT_DECLARATIONS "\
typedef unsigned long long size_t;\n\
void* malloc(size_t uiSize);\n\
void* calloc(size_t uiCount, size_t uiSize);\n\
struct SNode { SNode* psNext; int iValue; };\n\
namespace NS { struct SItem { int i; }; }\n"


//////////////////////////////////////////////////////////////////////////
//
// One object allocated with a cast and its size, each reported at its
// statement: malloc, calloc of one, a type in a namespace, and one in a
// return.
//
//////////////////////////////////////////////////////////////////////////
void TestMallocObjectFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "MallocObject");
	cText.Add("A.cpp", MALLOC_OBJECT_DECLARATIONS "\
SNode* Add(SNode* psHead)\n\
{\n\
	SNode*	psNode;\n\
	psNode = (SNode*)malloc(sizeof(SNode));\n\
	psNode->psNext = psHead;\n\
	return psNode;\n\
}\n\
SNode* Zeroed(void)\n\
{\n\
	return (SNode*)calloc(1, sizeof(SNode));\n\
}\n\
NS::SItem* Item(void)\n\
{\n\
	NS::SItem*	psItem;\n\
	psItem = (NS::SItem*)malloc(sizeof(NS::SItem));\n\
	return psItem;\n\
}\n");

	AssertString("\
A.cpp:9:2: note: [MallocObject] Add allocates one SNode with a cast and its size, as NewMalloc<SNode>() (BaseLib/ConstructorCall.h) does, which also zeroes it and runs its constructor.  Call it.\n\
A.cpp:15:2: note: [MallocObject] Zeroed allocates one SNode with a cast and its size, as NewMalloc<SNode>() (BaseLib/ConstructorCall.h) does, which also zeroes it and runs its constructor.  Call it.\n\
A.cpp:20:2: note: [MallocObject] Item allocates one NS::SItem with a cast and its size, as NewMalloc<NS::SItem>() (BaseLib/ConstructorCall.h) does, which also zeroes it and runs its constructor.  Call it.\n\
Analysed 1 files: 0 warnings, 3 for review, 0 suppressed.\n\
  MallocObject (review): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Allocations that aren't one object's: an array (a count times the
// size), a size that isn't the cast's type's, calloc of several, a block
// with room after the struct, and NewMalloc's own body.  None reported.
//
//////////////////////////////////////////////////////////////////////////
void TestMallocObjectNotReported(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "MallocObject");
	cText.Add("A.cpp", MALLOC_OBJECT_DECLARATIONS "\
SNode* Nodes(int iCount)\n\
{\n\
	return (SNode*)malloc(sizeof(SNode) * iCount);\n\
}\n\
int* Other(void)\n\
{\n\
	return (int*)malloc(sizeof(SNode));\n\
}\n\
SNode* Several(void)\n\
{\n\
	return (SNode*)calloc(4, sizeof(SNode));\n\
}\n\
SNode* Room(int iExtra)\n\
{\n\
	return (SNode*)malloc(sizeof(SNode) + iExtra);\n\
}\n\
template<class Class>\n\
Class* NewMalloc(void)\n\
{\n\
	return (Class*)malloc(sizeof(Class));\n\
}\n");

	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  MallocObject (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMallocObject(void)
{
	BeginTests();

	TestMallocObjectFound();
	TestMallocObjectNotReported();

	TestStatistics();
}

