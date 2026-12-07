#ifndef __INDEX_TEXT_H__
#define __INDEX_TEXT_H__
#include "CppCompilerLib/CPPIndex.h"
#include "InspectionLib/Analysis.h"


void IndexText(CCPPIndex* pcIndex, const char* szFileName, const char* szSource);


//Indexes each file, adds UnusedStaticFunction and the rest, runs the analysis and prints it.
class CIndexedText
{
public:
	CCPPIndex		mcIndex;
	CAnalysis		mcAnalysis;

	void	Init(const char* szRoot = NULL);
	void	Kill(void);
	void	Add(const char* szFileName, const char* szSource);
	char*	Run(CChars* pszDest);
};


#endif // __INDEX_TEXT_H__

