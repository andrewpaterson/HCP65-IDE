#include "CppCompilerLib/HeaderFileMap.h"
#include "CppCompilerLib/HeaderFiles.h"
#include "CppCompilerLib/CPPPreprocessor.h"
#include "CppCompilerLib/CppTokeniser.h"
#include "CppCompilerLib/CppParser.h"
#include "CppCompilerLib/CPPSemanticPass.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// Preprocesses, parses and checks szSource as szFileName and adds it to
// pcIndex (as TestCppIndex.cpp's IndexText does with bSemantic): the
// semantic pass resolves members after -> and ., as the IDE's index has
// them.
//
//////////////////////////////////////////////////////////////////////////
void IndexText(CCPPIndex* pcIndex, const char* szFileName, const char* szSource)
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
	cPass.Check(&cTree);
	pcIndex->AddUnit(&cTokeniser, &cTree, &cPass);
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
	IndexText(&mcIndex, szFileName, szSource);
}


//////////////////////////////////////////////////////////////////////////
//
// The analysis run, printed with its files relative to the root.
//
//////////////////////////////////////////////////////////////////////////
char* CIndexedText::Run(CChars* pszDest)
{
	mcAnalysis.Run();
	pszDest->Init();
	mcAnalysis.Print(pszDest, true);
	return pszDest->Text();
}

