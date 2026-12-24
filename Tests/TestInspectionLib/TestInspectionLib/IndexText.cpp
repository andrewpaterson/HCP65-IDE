#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/HeaderFileMap.h"
#include "CppCompilerLib/CPPPreprocessor.h"
#include "CppCompilerLib/CppTokeniser.h"
#include "CppCompilerLib/CppParser.h"
#include "CppCompilerLib/CPPSemanticPass.h"
#include "CppCompilerLib/TranslationUnit.h"
#include "TestLib/Assert.h"
#include "InspectionLib/UnitInspections.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// Preprocesses, parses and checks szSource as szFileName and adds it to
// pcIndex (as TestCppIndex.cpp's IndexText does with bSemantic): the
// semantic pass resolves members after -> and ., as the IDE's index has
// them.
//
//////////////////////////////////////////////////////////////////////////
void IndexText(CCPPIndex* pcIndex, const char* szFileName, const char* szSource, CCPPTarget* pcTarget)
{
	CCPPSemanticPass	cPass;
	CTranslationUnit	cFile;
	CCPPPreprocessor	cPreprocessor;
	CCPPTokeniser		cTokeniser;
	CCPPSyntaxTree		cTree;
	CCPPParser			cParser;

	cFile.Init((char*)szFileName, NULL, false);
	cFile.SetContents((char*)szSource);
	cPreprocessor.Init(NULL);
	AssertTrue(cPreprocessor.PreprocessTranslationUnit(&cFile));
	cPreprocessor.Kill();
	cTokeniser.Init();
	AssertTrue(cTokeniser.Tokenise(cFile.GetTokens()));
	cTree.Init(&cTokeniser);
	cParser.Init(&cTokeniser, &cTree);
	cParser.Parse();
	cParser.Kill();

	cPass.Init();
	cPass.Check(&cTree, pcTarget);
	pcIndex->AddUnit(&cTokeniser, &cTree, &cPass, GetUnitInspections());
	cPass.Kill();

	cTree.Kill();
	cTokeniser.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedText::Init(const char* szRoot, const char* szOnly)
{
	mcIndex.Init();
	mpcTarget = NULL;
	mcAnalysis.Init(&mcIndex, szRoot);
	mcAnalysis.AddInspections(szOnly);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedText::Kill(void)
{
	mcAnalysis.Kill();
	mcIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedText::Add(const char* szFileName, const char* szSource)
{
	CFileUtil	cFileUtil;
	CChars		szName;

	szName.Init(szFileName);
	cFileUtil.FixSeparators(&szName);
	IndexText(&mcIndex, szName.Text(), szSource, mpcTarget);
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The source written to szFileName (under Output) as well as indexed, for
// a check that reads the file's text (CAnalysis::IsConditional).
//
//////////////////////////////////////////////////////////////////////////
void CIndexedText::AddWritten(const char* szFileName, const char* szSource)
{
	CFileUtil	cFileUtil;
	CTextFile	cFile;
	CChars		szName;

	szName.Init(szFileName);
	cFileUtil.FixSeparators(&szName);
	cFileUtil.TouchDir(szName.Text(), true);
	cFile.Init(szSource);
	AssertTrue(cFile.Write(szName.Text()));
	cFile.Kill();
	IndexText(&mcIndex, szName.Text(), szSource, mpcTarget);
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A documentation page written to disk and in the index as the workspace
// has one: by its reference to szKey (AddPageReference), not parsed.
//
//////////////////////////////////////////////////////////////////////////
void CIndexedText::AddWrittenPage(const char* szFileName, const char* szSource, const char* szKey, ECPPSymbolKind eKind)
{
	CFileUtil	cFileUtil;
	CTextFile	cFile;
	CChars		szName;

	szName.Init(szFileName);
	cFileUtil.FixSeparators(&szName);
	cFileUtil.TouchDir(szName.Text(), true);
	cFile.Init(szSource);
	AssertTrue(cFile.Write(szName.Text()));
	cFile.Kill();
	AddPageReference(szName.Text(), szKey, eKind);
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The analysis run, printed with its files relative to the root.
//
//////////////////////////////////////////////////////////////////////////
char* CIndexedText::Run(CChars* pszDest)
{
	mcAnalysis.Run();
	PrintAnalysis(&mcAnalysis, pszDest);
	return pszDest->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// A file of the program (CAnalysis::AddProgramFile), named as the files
// are indexed: with the platform's separator.
//
//////////////////////////////////////////////////////////////////////////
void CIndexedText::AddProgramFile(const char* szFileName)
{
	CFileUtil	cFileUtil;
	CChars		szName;

	szName.Init(szFileName);
	cFileUtil.FixSeparators(&szName);
	mcAnalysis.AddProgramFile(szName.Text());
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The analysis run with a workspace, for a check that follows #includes.
//
//////////////////////////////////////////////////////////////////////////
void CIndexedText::SetWorkspace(CWorkspaceIndex* pcWorkspace, CWorkspaceFileTexts* pcTexts)
{
	mcAnalysis.SetWorkspace(pcWorkspace, pcTexts);
}


//////////////////////////////////////////////////////////////////////////
//
// Run prints only the findings on pcChanged's lines (CAnalysis::SetChanged).
//
//////////////////////////////////////////////////////////////////////////
void CIndexedText::SetChanged(CChangedLines* pcChanged)
{
	mcAnalysis.SetChanged(pcChanged);
}


//////////////////////////////////////////////////////////////////////////
//
// pcAnalysis's run printed into pszDest (initialised here) with its files
// relative to the root (PortableFindingFiles).
//
//////////////////////////////////////////////////////////////////////////
void PrintAnalysis(CAnalysis* pcAnalysis, CChars* pszDest)
{
	pszDest->Init();
	pcAnalysis->Print(pszDest, true);
	PortableFindingFiles(pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Each finding's file in printed findings (a line's text before its
// first ':') written with /, as the tests expect it on every platform.
// A \ in a message is left as it is.
//
//////////////////////////////////////////////////////////////////////////
void PortableFindingFiles(CChars* psz)
{
	char*	sz;
	bool	bFile;

	bFile = true;
	for (sz = psz->Text(); *sz != '\0'; sz++)
	{
		if (*sz == '\n')
		{
			bFile = true;
		}
		else if (*sz == ':')
		{
			bFile = false;
		}
		else if (bFile && (*sz == '\\'))
		{
			*sz = '/';
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A page naming the symbol szKey (a place of usage CPPUT_Documentation in
// szPage, at iLine (from 0, line 1 by default) and iColumn, as
// CWorkspaceIndex::AddPagePlace adds one,
// CCPPIndexUnit::AddDocumentationPlace),
// for a check reading the pages' references (CFacilityCopy).
//
//////////////////////////////////////////////////////////////////////////
void CIndexedText::AddPageReference(const char* szPage, const char* szKey, ECPPSymbolKind eKind, int iColumn, int iLength, int iLine)
{
	CCPPIndexUnit	cUnit;
	CFileUtil		cFileUtil;
	CChars			szName;

	szName.Init(szPage);
	cFileUtil.FixSeparators(&szName);
	cUnit.Init();
	cUnit.AddDocumentationPlace(szKey, eKind, szName.Text(), iLine, iColumn, iLength);
	mcIndex.Merge(&cUnit);
	cUnit.Kill();
	szName.Kill();
}
