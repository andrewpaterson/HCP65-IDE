/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela InspectionLib

Codaphela InspectionLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela InspectionLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela InspectionLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __ANALYSIS_H__
#define __ANALYSIS_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/MapStringInt.h"
#include "BaseLib/HashMapString.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"


class CWorkspaceIndex;
class CWorkspaceFileTexts;
class CIncludeGraph;
class CProjectLayers;
class CChangedLines;
class CChangeHistory;
class CInspectionProfile;


//The git command line, as GitLib's RunGit: git run in szDirectory, its output added to pszOutput, why it failed to
//pszErrors.  InspectionLib doesn't link GitLib; whoever runs the analysis gives it (CAnalysis::SetHistory).
typedef bool (*FAnalysisRunGit)(const char* szDirectory, CArrayChars* paszArguments, CChars* pszOutput, CChars* pszErrors);


//What CAnalysis::GetUses finds of a symbol.
#define ANALYSIS_USE_READ		0x01	//A reference that isn't only a write: read, called, its address taken.
#define ANALYSIS_USE_WRITE		0x02	//A reference that assigns it, increments or decrements it.
#define ANALYSIS_USE_LISTED		0x04	//Named in its class's Class() and read nowhere else (CVariableTypes::GetUses).

#define ANALYSIS_MOST_CLASS_DEPTH	16	//The deepest a class hierarchy is searched below a base (FindDerivedClass).


//Where a function is defined: its name's place, and its symbol's index (CAnalysis::FindFunctionPlaces).
struct SFunctionPlace
{
	uint32	uiFile;
	int32	iLine;
	int32	iColumn;
	int32	iSymbol;
};


typedef CArrayTemplate<SFunctionPlace>	CArrayFunctionPlaces;


//A parameter of a function's definition: its symbol and its function's, where it is, and its position among the function's.
struct SDefinitionParameter
{
	int32	iSymbol;
	int32	iFunction;
	int32	iLine;
	int32	iColumn;
	int32	iPosition;
};


typedef CArrayTemplate<SDefinitionParameter>	CArrayDefinitionParameters;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The Analyse command's run: every check over an index, its findings in the files under a root, those a
//"//noinspection Name" comment suppresses (the index keeps them) taken out, printed as a build prints its messages with a summary after.
//The index doesn't change while it runs: a code model's is held shared (CIDECodeModel::StartAnalysis).  Run may be on
//a thread of its own: another thread may Cancel it and ask how far it has got (NumInspected); nothing else.
class CAnalysis
{
protected:
	CCPPIndex*					mpcIndex;
	CChars						mszRoot;			//Only files under it are analysed; empty, every file.
	CArrayInspections			mapcInspections;
	CArrayInspectionFindings	masFindings;		//After Run, in order of file, line and column.
	CArrayInt					maiSuppressed;		//Each inspection's suppressed findings.
	CArrayChars					maszUnparsed;		//The units that didn't parse: no check sees their code.
	CMapStringInt				mcUnparsedNames;	//Every name those units have (FindUnparsedNames), found when first asked for
	bool						mbUnparsedNames;	//(IsNamedUnseen).
	CMapStringInt				mcLeftOut;			//The symbols the unused checks left out for being named there, by key.
	CMapStringInt				mcConditionalNames;	//Every name in conditional code that the index has no place for
	bool						mbConditionalNames;	//(FindConditionalNames), found when first asked for, and the symbols
	CMapStringInt				mcLeftOutConditional;	//left out for being named there (IsNamedUnseen).
	CMapStringInt				mcProgramFiles;		//The files of the solution's programs (AddProgramFile); the rest are libraries'.
	CArrayChars					maszItems;			//Project items given without a workspace (AddItem: a test's plans).
	CWorkspaceIndex*			mpcWorkspace;		//The projects, their include directories and the files' texts (SetWorkspace): the
	CWorkspaceFileTexts*		mpcTexts;			//includes checks need them, and do nothing without them.
	CIncludeGraph*				mpcIncludeGraph;	//Made as a check first asks for it (GetIncludeGraph).
	CProjectLayers*				mpcProjectLayers;	//The same (GetProjectLayers).
	CChangedLines*				mpcChanged;			//Print shows only the findings on these lines, if set (SetChanged).
	FAnalysisRunGit				mfRunGit;			//How the repositories' histories are read (SetHistory), and which; NULL,
	CArrayChars					maszRepositories;	//none is.
	CChangeHistory*				mpcHistory;			//Read as a check first asks for it (GetHistory).
	int32						miCancelled;		//1 once Cancel is called (AtomicStore): Run stops at the next check, the long
													//checks inside their loops (IsCancelled).
	CInspectionProfile*			mpcProfile;			//Which checks the .inspections files turn off (Run makes it).
	CArrayInt					maiOff;				//Whether each check is off everywhere, so wasn't run.
	bool						mbOffToo;			//The checks an .inspections file turns off run all the same (RunOffToo).
	int32						miInspected;		//The checks Run has finished (AtomicStore).

public:
			void					Init(CCPPIndex* pcIndex, const char* szRoot);
	virtual	void					Kill(void);

			void					AddInspections(const char* szOnly = NULL);
			void					AddInspection(CInspection* pcInspection);
			void					AddUnparsed(const char* szFileName);
			void					FindUnparsedNames(CMapStringInt* pcDest);
			void					FindConditionalNames(CMapStringInt* pcDest);
			bool					IsNamedUnseen(CCPPIndexSymbol* pcSymbol, CCPPIndexSymbol* pcWith = NULL);
			size					NumLeftOut(void);
			size					NumLeftOutConditional(void);
			bool					IsUnseenName(CMapStringInt* pcNames, CCPPIndexSymbol* pcSymbol);
			void					AddProgramFile(const char* szFileName);
			void					AddItem(const char* szFileName);
			size					NumItems(void);
			const char*				GetItem(size uiItem);
			void					SetWorkspace(CWorkspaceIndex* pcWorkspace, CWorkspaceFileTexts* pcTexts);
			void					SetChanged(CChangedLines* pcChanged);
			CChangedLines*			GetChanged(void);
			void					SetHistory(FAnalysisRunGit fRunGit, CArrayChars* paszRepositories);
			CChangeHistory*			GetHistory(void);
			bool					IsProgramFile(const char* szFileName);
			bool					HasProgramFiles(void);
			void					RunOffToo(void);
			void					Run(void);
			void					Cancel(void);
			bool					IsOff(size uiInspection);
			CInspectionProfile*		GetProfile(void);
			EInspectionTier			GetRootTier(CInspection* pcInspection);
			bool					IsCancelled(void);
			size					NumInspected(void);
			size					NumInspections(void);

			CCPPIndex*				GetIndex(void);
			CWorkspaceIndex*		GetWorkspace(void);
			CWorkspaceFileTexts*	GetFileTexts(void);
			CIncludeGraph*			GetIncludeGraph(void);
			CProjectLayers*			GetProjectLayers(void);
			CInspection*			GetInspection(const char* szName);
			CInspection*			GetInspection(size uiIndex);
			void					SortInspections(void);
			bool					IsAnalysed(const char* szFileName);
			bool					IsAnalysedCode(const char* szFileName);
			bool					IsAnalysedBody(SCPPIndexBody* psBody);
			SCPPIndexLocation*		GetAnalysedDeclaredPlace(CCPPIndexSymbol* pcSymbol);
			//noinspection LongParameterList: eFix, szSymbol and iParameter are the refactoring a finding offers, defaulted for the checks that offer none.
			SInspectionFinding*		AddFinding(CInspection* pcInspection, const char* szFileName, int32 iLine, int32 iColumn, const char* szMessage, EInspectionFix eFix = IF_None, const char* szSymbol = NULL, int32 iParameter = -1);
			SInspectionFinding*		AddBodyFinding(CInspection* pcInspection, SCPPIndexBody* psBody, int32 iLine, int32 iColumn, const char* szMessage);
			SInspectionFinding*		AddPlaceFinding(CInspection* pcInspection, SCPPIndexLocation* psPlace, const char* szMessage);
	static	void					SetFindingPair(SInspectionFinding* psFinding, SCPPIndexBody* psPair, int32 iPairLine, int32 iPairColumn);
			void					AddStatementFinding(CInspection* pcInspection, SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, const char* szMessage);

			size					NumFindings(void);
			SInspectionFinding*		GetFinding(size uiIndex);
			void					RemoveFinding(size uiIndex);
			size					NumFindings(EInspectionTier eTier);
			size					NumSuppressed(void);
			bool					IsPlaceSuppressed(const char* szName, int32 iFile, int32 iLine, int32 iColumn);
			size					NumAnalysedFiles(void);
			void					GetCounts(CMapStringInt* pcDest);
			void					Print(CChars* pszDest, bool bRelative, CMapStringInt* pcLastCounts = NULL, bool bFindings = true);
			void					PrintChecks(CChars* pszDest);
			void					PrintFinding(CChars* pszDest, SInspectionFinding* psFinding, bool bRelative);
	static	void					AppendPlace(const char* szFunction, const char* szFileName, int32 iLine, CChars* pszDest);
	static	void					AppendOtherPlaces(size uiOthers, CChars* pszDest);
	static	int						ComparePlaces(const char* szLeftFile, int32 iLeftLine, int32 iLeftColumn, const char* szRightFile, int32 iRightLine, int32 iRightColumn);
	static	bool					IsSignatureFixed(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction);
	static	SCPPIndexLocation*		GetDefinitionParameter(CCPPIndex* pcIndex, size uiSymbol, CCPPIndexSymbol** ppcSymbol);
	static	void					FindDefinitionParameters(CCPPIndex* pcIndex, CArrayDefinitionParameters* pasDest);
	static	int						CompareFilePlaces(uint32 uiLeftFile, int32 iLeftLine, int32 iLeftColumn, uint32 uiRightFile, int32 iRightLine, int32 iRightColumn);
	static	int						CompareInts(int64 iLeft, int64 iRight);
	static	int						CompareHashPlaces(uint64 uiLeftHash, int32 iLeftBody, int32 iLeftStatement, uint64 uiRightHash, int32 iRightBody, int32 iRightStatement);
	static	uint64					MixHash(uint64 uiHash, uint64 uiValue);
	static	bool					MatchRenamed(CArrayInt* paiPairs, int32 iLeft, int32 iRight);
	template<class S>
	static	int						CompareStructPlaces(S* psLeft, S* psRight);
	static	SCPPIndexStatement*		FindInnermostStatement(SCPPIndexBody* psBody, int32 iToken);
	static	bool					IsSameTokens(SCPPIndexBody* psBody, int32 iFirst, int32 iOtherFirst, int32 iLength);

	static	bool					NamesInclude(const char* szNames, const char* szName);
	static	int						GetUses(CCPPIndexSymbol* pcSymbol, int32 iExcept);
	static	const char*				GetLocalName(CCPPIndexSymbol* pcSymbol);
	static	SCPPIndexLocation*		GetFirstPlace(CCPPIndexSymbol* pcSymbol);
	static	SCPPIndexLocation*		GetDeclaredPlace(CCPPIndexSymbol* pcSymbol);
	static	void					AppendPages(CCPPIndex* pcIndex, CCPPIndexSymbol* pcSymbol, const char* szSubject, CChars* pszDest);
	static	size					FindFunctionName(const char* szKey, size* puiOpen);
	static	void					InitFunctionName(CChars* pszName, const char* szKey);
	static	bool					IsSpecialMember(const char* szKey);
	static	bool					IsOverride(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction);
	static	int						FindScopedSymbolIndex(CCPPIndex* pcIndex, const char* szScope, size uiScopeLength, const char* szName);
	static	CCPPIndexSymbol*		FindDerivedClass(CCPPIndex* pcIndex, CCPPIndexSymbol* pcClass, const char* szName, int iDepth);
	static	void					FindNamesInBodies(CCPPIndexBodies* pcBodies, int64 iFile, CMapStringInt* pcDest);
	static	void					FindBodyFunctions(CCPPIndex* pcIndex, CHashMapString<int32>* pcDest);
	static	void					FindFunctionPlaces(CCPPIndex* pcIndex, CArrayFunctionPlaces* pasDest);
	static	CCPPIndexSymbol*		FindBodyFunction(CCPPIndex* pcIndex, CArrayFunctionPlaces* pasPlaces, SCPPIndexBody* psBody);
	static	int32					GetInt(CHashMapString<int32>* pcMap, const char* szKey, int32 iMissing);
	static	bool					IsConditional(const char* szFileName, SCPPIndexBody* psBody);
	static	int32					GetLastStatementLine(SCPPIndexBody* psBody);
	static	bool					IsFieldName(const char* szName);
	static	bool					IsConditional(const char* szFileName, int32 iFirst, int32 iLast);
	static	bool					HasConditional(const char* szFileName);
	static	bool					IsTestFile(const char* szFileName);
	static	bool					HasPathPart(const char* szFileName, const char* szPart, bool bFolder);
	static	bool					IsThirdParty(const char* szFileName);
	static	bool					HasFolderStarting(const char* szFileName, const char* szStart, const char* szNotIn);
	static	bool					IsTestSymbol(CCPPIndex* pcIndex, CCPPIndexSymbol* pcSymbol);
	static	bool					IsOwnSignature(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction);
	static	void					FindEnumerators(CCPPIndex* pcIndex, CMapStringInt* pcDest);
	static	int32					FindConstant(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, int32 iFirst, int32 iEnd, CMapStringInt* pcEnumerators);
	static	bool					IsNamedElsewhere(CCPPIndexBodies* pcBodies, CMapStringInt* pcNamed, CCPPIndexSymbol* pcFunction);
	static	size					CountParameters(const char* szKey, size uiOpen);
	static	size					FindParametersClose(const char* szKey, size uiOpen);
	static	void					GetCountsFile(const char* szSolution, CChars* pszDest);
	static	bool					ReadCounts(const char* szFileName, CMapStringInt* pcDest);
			bool					WriteCounts(const char* szFileName);

protected:
			void					Suppress(void);
			bool					IsSuppressed(SInspectionFinding* psFinding, int32 iFile);
			size					FindInspection(const char* szName);
			void					ReadProfile(void);
			int32					CountWarnings(const char* szName);
			void					PrintProfile(CChars* pszDest, bool bRelative);
			const char*				Shown(const char* szFileName, bool bRelative);
	static	bool					IsIncludeGuard(CArrayChars* paszLines, size uiLine, bool bOutermost);
};


//////////////////////////////////////////////////////////////////////////
//
// Two structs' places (their uiFile, iLine and iColumn) by
// CompareFilePlaces: a sort's comparator's.
//
//////////////////////////////////////////////////////////////////////////
template<class S>
int CAnalysis::CompareStructPlaces(S* psLeft, S* psRight)
{
	return CompareFilePlaces(psLeft->uiFile, psLeft->iLine, psLeft->iColumn, psRight->uiFile, psRight->iLine, psRight->iColumn);
}


#endif // __ANALYSIS_H__

