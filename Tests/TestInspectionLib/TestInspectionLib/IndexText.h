#ifndef __INDEX_TEXT_H__
#define __INDEX_TEXT_H__
#include "BaseLib/ArrayChars.h"
#include "CppCompilerLib/CPPIndex.h"
#include "InspectionLib/Analysis.h"


void IndexText(CCPPIndex* pcIndex, const char* szFileName, const char* szSource);


//An analysis whose files' text is given, not read from the disk.
class CTextAnalysis : public CAnalysis
{
protected:
	CArrayChars		maszFiles;
	CArrayChars		maszTexts;

public:
	void	Init(CCPPIndex* pcIndex, const char* szRoot);
	void	Kill(void) override;
	void	AddText(const char* szFileName, const char* szText);

protected:
	bool	ReadText(const char* szFileName, CChars* pszDest) override;
};


//Indexes each file, adds UnusedStaticFunction and the rest, runs the analysis and prints it.
class CIndexedText
{
public:
	CCPPIndex		mcIndex;
	CTextAnalysis	mcAnalysis;

	void	Init(const char* szRoot = NULL);
	void	Kill(void);
	void	Add(const char* szFileName, const char* szSource);
	char*	Run(CChars* pszDest);
};


#endif // __INDEX_TEXT_H__

