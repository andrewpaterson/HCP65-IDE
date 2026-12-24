#ifndef __INDEX_TEXT_H__
#define __INDEX_TEXT_H__
#include "CppCompilerLib/CPPIndex.h"
#include "InspectionLib/Analysis.h"


class CCPPTarget;


void IndexText(CCPPIndex* pcIndex, const char* szFileName, const char* szSource, CCPPTarget* pcTarget = NULL);
void PrintAnalysis(CAnalysis* pcAnalysis, CChars* pszDest);
void PortableFindingFiles(CChars* psz);


//Indexes each file, adds a check (szOnly; NULL for every one), runs the analysis and prints it.  The tests name files
//with /: each is indexed and written with the platform's separator, and the printed findings' files are given / again
//(PrintAnalysis), so one expected text holds on Linux and on Windows.
class CIndexedText
{
public:
	CCPPIndex		mcIndex;
	CAnalysis		mcAnalysis;
	CCPPTarget*		mpcTarget;		//What the files are checked for: NULL for the host.

	void	Init(const char* szRoot = NULL, const char* szOnly = "UnusedStaticFunction");
	void	Kill(void);
	void	Add(const char* szFileName, const char* szSource);
	void	AddWritten(const char* szFileName, const char* szSource);
	void	AddWrittenPage(const char* szFileName, const char* szSource, const char* szKey, ECPPSymbolKind eKind);
	void	AddProgramFile(const char* szFileName);
	void	AddPageReference(const char* szPage, const char* szKey, ECPPSymbolKind eKind, int iColumn = 0, int iLength = 1, int iLine = 0);
	void	SetChanged(CChangedLines* pcChanged);
	void	SetWorkspace(CWorkspaceIndex* pcWorkspace, CWorkspaceFileTexts* pcTexts);
	char*	Run(CChars* pszDest);
};


#endif // __INDEX_TEXT_H__

