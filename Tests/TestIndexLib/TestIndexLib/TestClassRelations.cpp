#include "BaseLib/FileUtil.h"
#include "BuildLib/BuildWorkspace.h"
#include "IndexLib/WorkspaceIndex.h"
#include "CppCompilerLib/CPPIndex.h"
#include "IndexLib/ClassRelations.h"
#include "TestLib/Assert.h"


#define TEST_CLASS_RELATIONS_FOLDER		"Input" _FS_ "ClassRelations"
#define TEST_CLASS_RELATIONS_SOLUTION	TEST_CLASS_RELATIONS_FOLDER _FS_ "ClassRelations.sln"


//////////////////////////////////////////////////////////////////////////
//
// The members making a link, each "<name> <places>", by name.
//
//////////////////////////////////////////////////////////////////////////
static void PrintClassRelationMembers(CClassRelations* pcRelations, const char* szFrom, const char* szTo, EClassRelationKind eKind, CChars* pszDest)
{
	CArrayClassRelationMembers	asMembers;
	CArrayChars					aszNames;
	CChars						szName;
	SClassRelationMember*		psMember;
	size						i;

	asMembers.Init();
	pcRelations->GetMembers(pcRelations->FindRelation(pcRelations->FindClass(szFrom), pcRelations->FindClass(szTo), eKind), &asMembers);
	aszNames.Init();
	for (i = 0; i < asMembers.NumElements(); i++)
	{
		psMember = asMembers.Get(i);
		szName.Init();
		AppendClassRelationMemberName(pcRelations->GetIndex()->GetSymbol(psMember->iMember)->mszKey.Text(), &szName);
		szName.Append(' ')->Append(psMember->iCount);
		if (psMember->bPointers)
		{
			szName.Append(" pointers");
		}
		aszNames.InsertIntoSorted(&szName);
		szName.Kill();
	}
	for (i = 0; i < aszNames.NumElements(); i++)
	{
		if (i > 0)
		{
			pszDest->Append(", ");
		}
		pszDest->Append(aszNames.Get(i));
	}
	aszNames.Kill();
	asMembers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The members making Input/ClassRelations' links (the class diagrams'
// labels): the fields holding a class, the member functions whose
// declarations or bodies name it, those overriding its virtual
// functions; a base has none.  And a class's fields as declared, with
// their types.
//
//////////////////////////////////////////////////////////////////////////
static void AssertClassRelationMembers(CClassRelations* pcRelations)
{
	CChars		szFound;
	CArrayInt	aiFields;
	size		i;

	szFound.Init();
	PrintClassRelationMembers(pcRelations, "CMap", "CImage", CRK_Pointer, &szFound);
	szFound.Append(" | ");
	PrintClassRelationMembers(pcRelations, "CMap", "CImage", CRK_Value, &szFound);
	szFound.Append(" | ");
	PrintClassRelationMembers(pcRelations, "CMap", "CImage", CRK_Contains, &szFound);
	szFound.Append(" | ");
	PrintClassRelationMembers(pcRelations, "CMap", "CCel", CRK_Contains, &szFound);
	szFound.Append(" | ");
	PrintClassRelationMembers(pcRelations, "CMap", "CImage", CRK_Uses, &szFound);
	szFound.Append(" | ");
	PrintClassRelationMembers(pcRelations, "CMap", "CCel", CRK_Uses, &szFound);
	szFound.Append(" | ");
	PrintClassRelationMembers(pcRelations, "CLeaf", "CImage", CRK_Body, &szFound);
	szFound.Append(" | ");
	PrintClassRelationMembers(pcRelations, "CLeaf", "CBase", CRK_Body, &szFound);
	szFound.Append(" | ");
	PrintClassRelationMembers(pcRelations, "CLeaf", "CRoot", CRK_Overrides, &szFound);
	szFound.Append(" | ");
	PrintClassRelationMembers(pcRelations, "CLeaf", "CMiddle", CRK_Overrides, &szFound);
	szFound.Append(" | ");
	PrintClassRelationMembers(pcRelations, "CMap", "CBase", CRK_Base, &szFound);
	AssertString("mpcConst 1, mpcFront 1 | mcBack 1 | macImages 1 | macCels 1 | Add 1, Draw 1 | FirstCel 1 | Count 2 | Count 1, Inline 1 | Free 1 | Show 1 | ", szFound.Text());

	szFound.ReInit();
	aiFields.Init();
	AssertSize(7, pcRelations->GetFields(pcRelations->FindClass("CMap"), &aiFields));
	for (i = 0; i < aiFields.NumElements(); i++)
	{
		AssertTrue(pcRelations->ReadFieldType(aiFields.GetValue(i), &szFound));
		szFound.Append(';');
	}
	AssertString("CImage;CImage*;const CImage*;Ptr<CCel>;CArrayCels;CArrayTemplate<CImage>;CMap*;", szFound.Text());
	AssertSize(0, pcRelations->GetFields(-1, &aiFields));
	aiFields.Kill();
	szFound.Kill();

	AssertTrue(IsClassRelationPointerTemplate("CArrayTemplatePtr", 17));
	AssertTrue(IsClassRelationPointerTemplate("CArray", 6));
	AssertTrue(IsClassRelationPointerTemplate("CSet", 4));
	AssertFalse(IsClassRelationPointerTemplate("CArrayTemplate", 14));
	AssertFalse(IsClassRelationPointerTemplate("CSetString", 10));
}


//////////////////////////////////////////////////////////////////////////
//
// Input/ClassRelations' links: a base; fields holding a class by value,
// by pointer (const too), by Ptr<> and in a template written out or
// through a typedef; member functions taking and returning classes; a
// link to itself left out; and a class in a Tests folder marked a test's.
//
//////////////////////////////////////////////////////////////////////////
void TestClassRelationsWorkspace(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CClassRelations		cRelations;
	CArrayChars			aszProblems;
	CChars				szFound;
	CChars				szRoot;
	CFileUtil			cFileUtil;
	int32				iMap;
	int32				iImage;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_CLASS_RELATIONS_SOLUTION));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();
	aszProblems.Init();
	cIndex.TakeIndexingProblems(&aszProblems);
	AssertSize(0, aszProblems.NumElements());
	aszProblems.Kill();

	cRelations.Init();
	cRelations.Run(&cIndex);
	szRoot.Init(TEST_CLASS_RELATIONS_FOLDER);
	cFileUtil.FullPath(&szRoot);
	szFound.Init();
	cRelations.Print(&szFound, szRoot.Text());
	szFound.Replace('\\', '/');
	AssertString(
		"class\tCArrayTemplate\tMap.h\t6\t0\n"
		"class\tCBase\tMap.h\t39\t0\n"
		"class\tCCel\tMap.h\t29\t0\n"
		"class\tCHelper\tMap.h\t63\t0\n"
		"class\tCImage\tMap.h\t22\t0\n"
		"class\tCLeaf\tMap.h\t87\t0\n"
		"class\tCMap\tMap.h\t46\t0\n"
		"class\tCMiddle\tMap.h\t79\t0\n"
		"class\tCRoot\tMap.h\t70\t0\n"
		"class\tCTestMap\tTests/TestMap.h\t6\t1\n"
		"class\tPtr\tMap.h\t15\t0\n"
		"link\tCCel\tCImage\tpointer\t1\n"
		"link\tCLeaf\tCBase\tbody\t2\n"
		"link\tCLeaf\tCCel\tvalue\t1\n"
		"link\tCLeaf\tCHelper\tbody\t1\n"
		"link\tCLeaf\tCImage\tbody\t2\n"
		"link\tCLeaf\tCMap\tbody\t1\n"
		"link\tCLeaf\tCMiddle\tbase\t1\n"
		"link\tCLeaf\tCMiddle\toverrides\t1\n"
		"link\tCLeaf\tCRoot\toverrides\t1\n"
		"link\tCLeaf\tPtr\tbody\t1\n"
		"link\tCMap\tCArrayTemplate\tvalue\t2\n"
		"link\tCMap\tCBase\tbase\t1\n"
		"link\tCMap\tCCel\tcontains\t1\n"
		"link\tCMap\tCCel\tpointer\t1\n"
		"link\tCMap\tCCel\tuses\t1\n"
		"link\tCMap\tCImage\tcontains\t1\n"
		"link\tCMap\tCImage\tpointer\t2\n"
		"link\tCMap\tCImage\tuses\t2\n"
		"link\tCMap\tCImage\tvalue\t1\n"
		"link\tCMap\tPtr\tuses\t1\n"
		"link\tCMap\tPtr\tvalue\t1\n"
		"link\tCMiddle\tCRoot\tbase\t1\n"
		"link\tCMiddle\tCRoot\toverrides\t1\n"
		"link\tCTestMap\tCMap\tvalue\t1\n", szFound.Text());
	szFound.Kill();
	szRoot.Kill();

	iMap = cRelations.FindClass("CMap");
	iImage = cRelations.FindClass("CImage");
	AssertTrue(iMap >= 0);
	AssertInt(2, cRelations.GetCount(iMap, iImage, CRK_Pointer));
	AssertInt(0, cRelations.GetCount(iImage, iMap, CRK_Pointer));
	AssertInt(0, cRelations.GetCount(iMap, iMap, CRK_Pointer));
	AssertInt(-1, cRelations.FindClass("CMissing"));
	AssertTrue(cRelations.GetClass(cRelations.FindClass("CTestMap"))->bTest);
	AssertSize(24, cRelations.NumRelations());
	AssertInt(1, cRelations.GetCount(cRelations.FindClass("CLeaf"), cRelations.FindClass("CRoot"), CRK_Overrides));	//Free: CMiddle's own virtual isn't the topmost.
	AssertInt(0, cRelations.GetCount(cRelations.FindClass("CLeaf"), cRelations.FindClass("CRoot"), CRK_Body));
	AssertInt(0, cRelations.GetCount(iMap, iImage, CRK_Body));	//CMap::Add's Ptr<CImage> is its parameters', not its body's.
	AssertString("base", CClassRelations::GetKindName(cRelations.GetRelation(0)->uiKind));	//The bases are found first.
	AssertClassRelationMembers(&cRelations);

	cRelations.Kill();
	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestClassRelations(void)
{
	BeginTests();

	AssertString("contains", CClassRelations::GetKindName(CRK_Contains));
	AssertString("overrides", CClassRelations::GetKindName(CRK_Overrides));
	AssertString("body", CClassRelations::GetKindName(CRK_Body));
	AssertString("?", CClassRelations::GetKindName(CRK_NumKinds));
	AssertTrue(IsClassRelationTestFile("/a/Tests/TestMap.h", "/a/Map/Map.sln"));
	AssertTrue(IsClassRelationTestFile("/a/Map/Tests/TestMap.h", "/a/Map/Map.sln"));
	AssertFalse(IsClassRelationTestFile("/a/Testsuite/Map.h", "/a/Map/Map.sln"));
	AssertFalse(IsClassRelationTestFile("/Tests/Input/Map/Map.h", "/Tests/Input/Map/Map.sln"));
	TestClassRelationsWorkspace();

	TestStatistics();
}
