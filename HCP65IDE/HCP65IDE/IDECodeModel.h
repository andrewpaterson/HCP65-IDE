/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65IDE

Codaphela HCP65IDE is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65IDE is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65IDE.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __IDE_CODE_MODEL_H__
#define __IDE_CODE_MODEL_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/ThreadRole.h"
#include "BaseLib/Mutex.h"
#include "BaseLib/ConditionVariable.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "CppCompilerLib/CPPSyntaxTree.h"
#include "CppCompilerLib/CPPHighlighter.h"
#include "IndexLib/WorkspaceIndex.h"
#include "IndexLib/ClassRings.h"
#include "IndexLib/MemberUsages.h"
#include "IndexLib/SymbolNames.h"
#include "IDEProblemList.h"
#include "IDEOutline.h"


class CArrayInt;
class CMapIntInt;
class CSourceFile;
class CMarkdownDocument;
struct SCPPIndexLocation;
class CCPPIndexSymbol;
class CBuildWorkspace;
class CNameMatcher;
class CGoToItems;
class CAnalysis;


THREAD_NAME(Edits);		//The IDE's edits thread, CIDECodeModel::mcEdits.
THREAD_NAME(EditsWorkers);	//Many edited files parsed side by side, CIDECodeModel::mcEditsWorkers.
THREAD_NAME(Analysis);	//Analyse Solution's thread, CIDECodeModel::mcAnalysisThread.


//A place found in the index, copied out of it for the editor.
struct SIDELocation
{
	CChars	szFileName;
	int32	iLine;		//0 based.
	int32	iColumn;	//0 based.
	int32	iLength;
	uint8	uiRole;		//ECPPIndexRole.
	uint16	uiFlags;	//CPPIF_ (CPPIF_AMBIGUOUS read here).
	uint8	uiUsage;	//ECPPUsageType.
	int32	iContainer;	//The index's symbol of the class or function it is in, -1 if neither.

	void	Init(const char* szFileName = "");
	void	Init(SIDELocation* psSource);
	void	Kill(void);
};


typedef CArrayTemplate<SIDELocation>	CArrayIDELocations;



//A symbol a "go to" can go to (Go to Implementation, Super Method...): its key and kind, and the one place of it
//that is gone to, its definition or else its declaration.
struct SIDETarget
{
	CChars			szKey;
	uint8			uiKind;		//ECPPSymbolKind.
	SIDELocation	sLocation;
};


typedef CArrayTemplate<SIDETarget>	CArrayIDETargets;


//A function that calls another, or that another calls (CIDECodeModel::FindCallers, FindCallees): its key and kind,
//where it is (its definition, or else its declaration; its file name empty if the index has neither) and the calls,
//in the order the index has them.
struct SIDECallRelation
{
	CChars				szKey;
	uint8				uiKind;		//ECPPSymbolKind.
	SIDELocation		sPlace;
	CArrayIDELocations	asCalls;
};


typedef CArrayTemplate<SIDECallRelation>	CArrayIDECallRelations;


//A symbol a scope declares (CIDECodeModel::FindScopeSymbols): its key in parts ("CChars", "Append", "(char const*)"),
//its kind, where it is (its definition, or else its declaration) and where it is declared (its first declaration, as
//a class's member's is in the class; its definition if it has no other).  A local variable or a parameter has no
//scope and no parameters.
struct SIDEScopeSymbol
{
	CChars			szKey;
	CChars			szScope;
	CChars			szName;
	CChars			szParameters;
	uint8			uiKind;		//ECPPSymbolKind.
	SIDELocation	sPlace;
	SIDELocation	sDeclared;
};


typedef CArrayTemplate<SIDEScopeSymbol>	CArrayIDEScopeSymbols;


//What CIDECodeModel::FindScopeSymbols is asked for: what the scopes paszScopes declare themselves (a class's or an
//enum's members, what a namespace has; "" is what is outside any), in the scopes' order and then the index's.  With a
//function (the place of its name in szFunctionFile, lines and columns from 0; NULL for none) its parameters and
//local variables come first: those whose declaration the index has inside it.  With bEnumerators the enumerators of
//the enums the scopes declare come last, as they are written without their enum.
//
//Fewer can be asked for, so that a large workspace's are found on a key: only those of one name (szName, NULL for
//any), only those with a word of their name starting with a character whatever its case (cWordStart, 0 for any: the
//first character of what is typed, which the name matcher wants at a word's start), and no more than uiMaximum of
//them (0 for all).
struct SIDEScopeQuery
{
	//noinspection LockConsistency: the asker's own scopes, not shared; the lock taken after is the index's.
	CArrayChars*	paszScopes;
	const char*		szFunctionFile;
	int32			iFunctionLine;
	int32			iFunctionColumn;
	bool			bEnumerators;
	bool			bLabels;		//Only the function's goto labels, which are no names of a scope.
	const char*		szName;
	size			uiNameLength;
	char			cWordStart;
	size			uiMaximum;

	void	Init(CArrayChars* paszInScopes);
};


//What Rename found at a place in a file: the symbol (its key and name), every place its name is written (the
//declarations, definitions and uses, a class's constructors and destructor too) and, if it can't be renamed, why.
struct SIDERenameTarget;
typedef CArrayTemplatePtr<SIDERenameTarget>	CArrayIDERenameTargets;


struct SIDERenameTarget
{
	CChars				szKey;
	CChars				szName;
	CArrayIDELocations	asLocations;
	bool				bRenamable;
	CChars				szWhyNot;
	size				uiOverrides;	//The virtual member functions renamed with it: what overrides it and what it overrides.
	bool				bType;			//A class, enum, typedef, template or namespace: Rename's searches are remembered apart for them.
	size				uiFamily;		//The members of other classes renamed with it: a template's body names them and it by one name
										//(mp->Init() in CHolder<M>, instantiated with each of their classes), and theirs in turn.
	CChars				szFamily;		//Their keys' names with their scopes, for showing: "CBar::Init, CBaz::Init".
	CChars				szFamilyWhere;	//The template's class or function that names them (the first found): "CHolder::Start".
	CArrayIDERenameTargets	apsWith;	//What is renamed with it, its overrides and its family: each one's key, name, scope and
										//assembly, without its places (which are in asLocations).
	uint8				uiAssembly;		//How hand written assembly's labels name it (EIDEAssemblyRename).
	CChars				szScope;		//The scopes its name is in, as its key has them ("NS::CFat"), empty for none.
	bool				bCLinkage;		//A function or variable declared inside extern "C": its label is its name alone.
	bool				bOverloaded;	//A function with others of its name in its scope.
	CArrayChars			aszOverloads;	//Then every one's key, its own too: assembly labels are told apart by their parameters.

	void	Init(void);
	void	Kill(void);
};


//A range of a file's text that a refactoring changes or takes out: lines and columns from 0, its end exclusive, as
//the syntax tree gives a node's (CIDERefactorUnit::GetRange); then where it starts and ends in the file's text.
struct SIDEFileRange
{
	CChars	szFileName;
	int32	iLine;
	int32	iColumn;
	int32	iEndLine;
	int32	iEndColumn;
	size	uiStart;
	size	uiEnd;

	void	Init(const char* szFile, int32 iStartLine, int32 iStartColumn, int32 iLastLine, int32 iLastColumn);
	void	Kill(void);
	bool	Has(const char* szFile, int32 iAtLine, int32 iAtColumn);
};


typedef CArrayTemplate<SIDEFileRange>	CArrayIDEFileRanges;


//An open file worked out again after it was edited (CIDECodeModel::ProcessEditedFiles): highlighted, indexed again, or
//both, from one parse.  A header is parsed in a unit that includes it (its text set with SetHeaderText first), or on
//its own if there is none.  The texts are copies: the editors can change while it is processed on the edits thread.
struct SIDEEditedFile
{
	size				uiProject;		//The workspace's.
	CChars				szFileName;
	CChars				szText;			//Its editor's text.
	bool				bText;			//False: the file is read.
	size				uiChanges;		//Its editor's change count when the text was copied.
	bool				bHighlight;
	bool				bIndex;

	//noinspection LockConsistency: set before the file is given to ProcessEditedFiles, which waits for the edits thread first.
	bool				bUnit;			//A header: the unit it is parsed in.
	size				uiUnitProject;
	//noinspection LockConsistency: set before the file is given to ProcessEditedFiles, which waits for the edits thread first.
	CChars				szUnit;
	CChars				szUnitText;		//The unit's editor's text.
	bool				bUnitText;		//False: the unit is read.

	CArrayHighlights	acHighlights;	//Made: the file's highlights, if bHighlighted.
	bool				bHighlighted;
	CArrayCPPSyntaxRanges	asSyntaxRanges;	//Made with the highlights: what each node of its syntax was parsed from.
	CIDEOutline				cOutline;		//Made with the highlights: what the file declares.
	CMarkdownDocument*		pcMarkdown;		//Made with a page's highlights: the page parsed, for its preview; NULL for none.
	bool				bIndexed;		//Made: the index has the file from szText (or the file's own text).
	bool				bCheck;			//Its problems are wanted (an editor's, not a preview's).
	CIDEProblemList		cProblems;		//Made, if bChecked: what a build of it would say of it (the Problems pane's).
	bool				bChecked;

	void	Init(size uiProject, const char* szFileName, const char* szText, size uiChanges, bool bHighlight, bool bIndex);
	void	SetUnit(size uiProject, const char* szUnit, const char* szText);
	void	Kill(void);
};


typedef CArrayTemplatePtr<SIDEEditedFile>	CArrayIDEEditedFiles;


//More edited files than this, a refactoring's edit of many, are parsed side by side on worker threads, as the
//workspace is when it is opened, and merged into the index in their order (ProcessEditedFilesOnWorkers).  The
//default of CIDECodeModel::SetEditsOnWorkers.
#define IDE_EDITS_ON_WORKERS	8


class CIDECodeModel;


//One of many edited files, parsed on a worker thread: what it gathered for the index is kept until the files before
//it are merged.
struct SIDEEditsWork
{
	CIDECodeModel*		pcModel;
	SIDEEditedFile*		psFile;
	CCPPIndexUnit		cGathered;
	//noinspection LockConsistency: set before the jobs are given the work, then under mcEditsWorkMutex.
	bool				bParsed;
	//noinspection LockConsistency: as bParsed.
	bool				bDone;		//With the model's mcEditsWorkMutex.
	//noinspection LockConsistency: linked before the jobs are given the work, and followed by the one it hangs from.
	SIDEEditsWork*		psWaiting;	//The next of its project's files that are parsed once this one has recorded its headers (RunWaitingWork), or NULL.
};


typedef CArrayTemplate<SIDEEditsWork>	CArrayIDEEditsWork;


//What the IDE knows of the workspace's code: the workspace's index (CWorkspaceIndex: each file preprocessed and parsed as
//its solution's configuration builds it, and an index of every name the solutions' .cpp files declare and use), and
//what the IDE asks of it: highlights, edited files worked out on the edits thread, and the queries its features make.
//Design page: Docs/ide/design/code-model.md
class CIDECodeModel : public CWorkspaceIndex
{
friend class CIDERefactorUnit;
protected:
	uint32				muiIndexingThreads;		//The threads StartIndexing is to run, 0 for as many as the memory holds.

	THREAD_ROLE(Edits);
	CWorkerThreadJobs	mcEdits;				//The edits thread: one, working out the edited files away from the UI thread.
	bool				mbEdits;				//It has been started.
	CArrayIDEEditedFiles	mapsEdited;			//The files given it, until they are taken: its count with mcEditsMutex.
	CMutex				mcEditsMutex;			//Whether the edits thread is busy and its jobs' counts, asked on the UI thread's
	bool				mbEditsBusy;			//ticks: never behind the index's mutex, which the edits thread's merge holds.
	int					miEditsDelay;			//Milliseconds the edits thread waits before it starts, for checking.
	JobFunction			mfEditsJob;				//Something else the edits thread is doing (RunEditsJob), with its data,
	void*				mpvEditsJobData;
	size				muiEditsJobs;			//how many such it has been given, and how many it has finished: with mcEditsMutex.
	size				muiEditsJobsDone;

	size				muiEditsOnWorkers;		//More edited files than this are parsed side by side (IDE_EDITS_ON_WORKERS).
	THREAD_ROLE(EditsWorkers);
	//noinspection SharedPool: the UI thread waits for the edits thread before it uses the pool or gives that thread more (ProcessEditedFiles).
	CWorkerThreadJobs	mcEditsWorkers;			//More than muiEditsOnWorkers edited files parsed side by side, for the edits
	bool				mbEditsWorkers;			//thread, or for the UI thread once the edits thread is idle.  Started.
	CMutex				mcEditsWorkMutex;		//Which of them are parsed (SIDEEditsWork::bDone), signalled to the thread
	CConditionVariable	mcEditsWorkDone;		//merging them in order.

	THREAD_ROLE(Analysis);
	//noinspection SharedPool: only the UI thread Waits on the pool; the edits thread waits for the run's end on mcAnalysisEnded.
	CWorkerThreadJobs	mcAnalysisThread;		//Analyse Solution's thread: one, running an analysis with the index held shared.
	bool				mbAnalysisThread;		//It has been started.
	CAnalysis*			mpcAnalysis;			//The analysis it runs (StartAnalysis); the caller's.  With mcAnalysisMutex, as is its delay.
	CMutex				mcAnalysisMutex;		//Whether one runs, and its end signalled.  No edit is given to be indexed while one
	CConditionVariable	mcAnalysisEnded;		//runs (CIDEEditedFiles); a merge given one anyway waits for it (WaitForAnalysisEnd).
	bool				mbAnalysing;
	int					miAnalysisDelay;		//Milliseconds the next run waits, the index held, before its checks: for checking.
	int					miAnalysisRunDelay;		//This run's.

	//The class links of the index (the class explorer's, BuildClassDiagram), made when first asked for and again once
	//the index has changed.  Only the UI thread asks, with the index held shared, so they need no mutex of their own.
	CClassRelations		mcClassRelations;
	CClassRings			mcClassRings;
	bool				mbClassRelations;		//They are made,
	size				muiClassChanges;		//from the index as it was at this count of its changes (GetIndexChanges).

public:
	void	Init(CBuildWorkspace* pcWorkspace);
	void	Kill(void);
	void	Reset(void) override;
	void	StartIndexing(void) override;
	void	SetIndexingThreads(uint32 uiThreads);
	bool	FindDocsSite(CChars* pszMkdocsFile) override;


	bool	Highlight(size uiProject, const char* szFileName, const char* szContents, CArrayHighlights* pacDest, CChars* pszErrors);

	void	ProcessEditedFiles(CArrayIDEEditedFiles* papsFiles, bool bNow);
	void	ForgetFiles(CArrayChars* paszFiles);
	bool	TakeEditedFiles(CArrayIDEEditedFiles* papsDest, bool bWait);
	bool	IsProcessingEditedFiles(void);
	bool	HasEditedFiles(void);
	void	RunEditsThread(void);
	void	ParseEditedWork(SIDEEditsWork* psWork);
	THREAD_RUNS(Edits);
	size	RunEditsJob(JobFunction fJob, void* pvData);
	bool	IsEditsJobDone(size uiJob);
	void	RunEditsThreadJob(void);
	void	WaitForEditsThread(void);
	void	SetEditsDelay(int iMilliseconds);
	void	SetEditsOnWorkers(size uiFiles);
	THREAD_RUNS(Analysis);
	void	StartAnalysis(CAnalysis* pcAnalysis);
	void	RunAnalysisThread(void);
	bool	IsAnalysing(void);
	void	CancelAnalysis(void);
	void	WaitForAnalysis(void);
	void	SetAnalysisDelay(int iMilliseconds);
	bool	FindDefinition(const char* szFileName, int iLine, int iColumn, SIDELocation* psDest);
	bool	FindDefinition(const char* szKey, SIDELocation* psDest, bool bOrDeclaration);
	bool	FindSymbolKindAt(const char* szFileName, int iLine, int iColumn, ECPPSymbolKind* peKind);
	bool	FindReferences(const char* szFileName, int iLine, int iColumn, CArrayIDELocations* pasDest, CChars* pszKey);
	bool	FindRoleAt(const char* szFileName, int iLine, int iColumn, uint8* puiRole);
	bool	FindFileReferences(const char* szFileName, int iLine, int iColumn, CArrayIDELocations* pasDest);
	void	ForgetProjectFiles(void) override;
	size	FindFilesNamed(const char* szName, CArrayChars* paszDest);
	void	FindGoToSymbols(CNameMatcher* pcMatcher, bool bClasses, int32* aiIcons, CGoToItems* pcDest);
	bool	GetSymbolLocation(size uiSymbol, SIDELocation* psDest);
	ESymbolNameFound	FindNamed(const char* szName, CArrayChars* paszKeys);
	size	FindMatching(const char* szPattern, size uiMaximum, CArrayIDETargets* pasDest);
	size	FindUses(CArrayChars* paszKeys, CArrayChars* paszOverrides, CArrayMemberUsages* pasDest);
	bool	FindRenameTarget(const char* szFileName, int iLine, int iColumn, SIDERenameTarget* psDest);
	void	FindAssemblyRename(CCPPIndexSymbol* pcSymbol, SIDERenameTarget* psDest);
	bool	HasSymbol(const char* szKey);
	size	FindSameBodies(const char* szKey, CArrayChars* paszKeys);
	size	FindFixRuns(CArrayChars* paszKeys, CArrayChars* paszStatements, CArrayIDEFileRanges* pasDest);
	bool	HasConstructor(const char* szClassKey);
	bool	HasDestructor(const char* szClassKey);
	size	FindLocals(const char* szFunctionKey, const char* szFileName, const char* szName, CArrayChars* paszKeys);
	bool	HasOtherLabel(const char* szKey, const char* szName);
	bool	GetSymbolAt(const char* szFileName, int iLine, int iColumn, CChars* pszKey, uint8* puiKind);
	bool	GetSymbolLocations(const char* szKey, CArrayIDELocations* pasDest, uint8* puiKind);
	bool	GetSymbolDeclarations(const char* szKey, CArrayIDELocations* pasDest, uint8* puiKind);
	bool	GetSymbolKind(const char* szKey, uint8* puiKind);
	size	FindSymbolsDeclaredIn(CArrayIDEFileRanges* pasRanges, CArrayChars* paszKeys);
	size	FindMembersOf(const char* szClassKey, CArrayIDEFileRanges* pasRanges, CArrayChars* paszKeys);
	size	FindSymbolsUsedIn(CArrayIDEFileRanges* pasRanges, CArrayChars* paszKeys);
	size	FindMacrosUsedIn(CArrayIDEFileRanges* pasRanges, CArrayChars* paszKeys);
	size	FindSymbolsIn(CArrayIDEFileRanges* pasRanges, CArrayChars* paszKeys, bool bUsed, bool bMacros = false);
	bool	IsClassOrDerived(const char* szClass, const char* szOf);
	size	FindClassBases(const char* szKey, bool bAll, CArrayChars* paszKeys);
	size	FindClassDerived(const char* szKey, bool bAll, CArrayChars* paszKeys);
	bool	GetSymbolKey(int32 iSymbol, CChars* pszKey, uint8* puiKind);
	int32	FindSymbolIndex(const char* szKey);
	void	FindNamespaces(CArrayChars* paszDest);
	size	FindOverriders(const char* szKey, CArrayIDELocations* pasDest);
	bool	FindHiding(CArrayChars* paszKeys, const char* szFrom, CChars* pszKey, CChars* pszClass);
	size	FindImplementations(const char* szKey, CArrayIDETargets* pasDest);
	size	FindSuperMethods(const char* szKey, CArrayIDETargets* pasDest);
	bool	FindTarget(const char* szKey, CArrayIDETargets* pasDest);
	bool	BuildClassDiagram(const char* szKey, EClassRingSide eSide, CDiagramFonts* pcFonts, CDiagram* pcDest);
	size	FindCallers(const char* szKey, CArrayIDECallRelations* pasDest);
	size	FindCallers(CArrayChars* paszKeys, CArrayIDECallRelations* pasDest);
	size	FindCallees(const char* szKey, CArrayIDECallRelations* pasDest);
	size	FindCallees(CArrayChars* paszKeys, CArrayIDECallRelations* pasDest);
	size	FindSiblingFunctions(const char* szKey, const char* szFileName, CArrayIDELocations* pasDeclared, CArrayIDELocations* pasDefined);
	size	FindUsingFunctions(const char* szKey, CArrayChars* paszDest);
	size	FindClassFiles(const char* szClass, CArrayChars* paszDest);
	bool	IsClassKey(const char* szKey);
	bool	FindAssemblyTarget(const char* szKey, SIDERenameTarget* psDest);
	size	FindOverrideLocations(const char* szKey, CArrayIDELocations* pasDest);
	void	GetUsageGroup(SIDELocation* psLocation, CChars* pszProject, CChars* pszClass);
	size	FindIncludesOf(const char* szFileName, CWorkspaceFileTexts* pcTexts, CArrayIDELocations* pasDest);
	size	FindHeadersDeclaring(const char* szName, CArrayChars* paszDest);
	size	FindScopeSymbols(SIDEScopeQuery* psQuery, CArrayIDEScopeSymbols* pasDest);
	bool	FindTypeSymbol(const char* szName, CArrayChars* paszScopes, CChars* pszKey, uint8* puiKind);
	size	FindIncludeNames(const char* szIncluder, const char* szFolder, bool bSystem, CArrayChars* paszFiles, CArrayChars* paszFolders);

protected:
	void				WaitForProjectUsers(bool bForget) override;
	CSourceFile*		FindFileInUnit(CParsedUnit* pcUnit, const char* szFileName);
	void				WaitForEditedFiles(void);
	THREAD_WAITS(Analysis);
	void				WaitForAnalysisEnd(void);
	void				ProcessEditedFile(SIDEEditedFile* psFile);
	THREAD_RUNS(EditsWorkers);
	void				ProcessEditedFilesOnWorkers(void);
	THREAD_WAITS(EditsWorkers);
	void				WaitForEditedWork(SIDEEditsWork* psWork);
	bool				ParseEditedFile(SIDEEditedFile* psFile, CCPPIndexUnit* pcGathered, CCPP65UnitWorkspace* pcWorkspace, SIDEEditsWork* psWork);
	void				RunWaitingWork(SIDEEditsWork* psWork);
	static size			GetEditedProject(SIDEEditedFile* psFile);
	void				MergeEditedFile(SIDEEditedFile* psFile, CCPPIndexUnit* pcGathered);
	void				ProcessEditedPage(SIDEEditedFile* psFile);
	CMarkdownDocument*	ParsePage(const char* szFileName, const char* szText, CArrayPageReferences* pasReferences);
	void				CheckEditedFile(CParsedUnit* pcUnit, const char* szErrors, SIDEEditedFile* psFile);
	void				HighlightFile(CParsedUnit* pcUnit, CSourceFile* pcFile, CArrayHighlights* pacDest, CArrayCPPSyntaxRanges* pasRanges);
	void				CopyLocation(SCPPIndexLocation* psLocation, SIDELocation* psDest);
	void				CopyLocations(CCPPIndexSymbol* pcSymbol, CArrayIDELocations* pasDest);
	void				CopyLocationsInFile(CCPPIndexSymbol* pcSymbol, const char* szFileName, CArrayIDELocations* pasDest);
	void				FindOverrides(CCPPIndexSymbol* pcSymbol, CArrayInt* paiDest);
	size				FindClassRelatives(const char* szKey, bool bAll, bool bBases, CArrayChars* paszKeys);
	void				FindClassClosure(CCPPIndexSymbol* pcClass, bool bBases, CArrayInt* paiDest);
	void				AddOverridesIn(CCPPIndexSymbol* pcFunction, CArrayInt* paiOverrides, CArrayInt* paiClasses, CArrayIDETargets* pasDest);
	bool				AddTarget(CCPPIndexSymbol* pcSymbol, CArrayIDETargets* pasDest);
	void				AddCall(int iFunction, SCPPIndexLocation* psCall, CMapIntInt* pcRelations, CArrayIDECallRelations* pasDest);
	CCPPIndexSymbol*	FindScopeClass(const char* szKey);
	SCPPIndexLocation*	GetGoToPlace(CCPPIndexSymbol* pcSymbol, bool bClasses);
};


void KillIDELocations(CArrayIDELocations* pasLocations);
void SortIDELocations(CArrayIDELocations* pasLocations);
void KillIDETargets(CArrayIDETargets* pasTargets);
void KillIDECallRelations(CArrayIDECallRelations* pasRelations);
int GetIDESymbolIconType(uint8 uiKind);
void KillIDEFileRanges(CArrayIDEFileRanges* pasRanges);
void KillIDEScopeSymbols(CArrayIDEScopeSymbols* pasSymbols);
void SplitIDESymbolKey(const char* szKey, CChars* pszScope, CChars* pszName, CChars* pszParameters);
SCPPIndexLocation* GetIDESymbolPlace(CCPPIndexSymbol* pcSymbol);
bool FindIDEKeyName(const char* szKey, const char* szScope, size uiScopeLength, size* puiName);
void MoveIDELocation(SIDELocation* psDest, SIDELocation* psSource);
bool KeepIDERefusal(CChars* pszProblem, const char* szWhyNot, const char* szFileName, int32 iLine);
void KillIDEEditedFiles(CArrayIDEEditedFiles* papsFiles);
void GetIDESymbolName(const char* szKey, CChars* pszDest);
void GetIDEScopedName(const char* szKey, CChars* pszDest);
void GetIDESymbolScope(const char* szKey, CChars* pszDest);


#endif // __IDE_CODE_MODEL_H__

