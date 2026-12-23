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
#ifndef __IDE_INSPECTION_RESULTS_H__
#define __IDE_INSPECTION_RESULTS_H__
#include "BaseLib/HashMapString.h"
#include "BaseLib/MapStringInt.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "InspectionLib/Analysis.h"
#include "InspectionLib/InspectionProfile.h"
#include "IDEFeature.h"
#include "IDEResultsPane.h"


class CIDEContent;
class CIDEInspectionDetail;
class CTextArea;
class CWorkspaceFileTexts;
struct STextUndoChange;


//A finding of the last Analyse Solution, kept for its row after the run has gone.  Its index in the run, and one, is
//its row's data.
struct SIDEInspectionFinding
{
	CChars			szFile;
	int32			iLine;		//Both from 0, moved as its file is edited (AdjustPlaces).
	int32			iColumn;
	EInspectionTier	eTier;
	CChars			szCheck;
	CChars			szMessage;
	CChars			szFix;		//What its fix does (CIDEFindingFixes::AppendFixName), empty if it had none.
	int32			iLastRun;	//How many its check found in the run before, -1 if that isn't known.
	bool			bResolved;	//CIDEFindingFixes was given its fix and has it no longer: it was made.  Or it was suppressed, or its check turned off.
	bool			bSuppressed;
	size			uiFirstFix;		//The undo groups its fix, or its suppression, was made in (FixMade), MAX_SIZE if neither was.
	size			uiLastFix;
	CChars			szLine;			//Its line as the run read it, without the white space around it.
	bool			bCheckLine;		//An edit has touched its line since bEdited was last worked out (UpdateEdited).
	bool			bEdited;		//Its line isn't szLine any more,
	bool			bStale;			//or its file was changed outside the IDE, or its fix undone: its row says it has changed.
	int32			iTouchedLine;	//Where it was before the first edit that touched its line, -1 if none has, and the undo
	int32			iTouchedColumn;	//id its file's text had then (MAX_SIZE until that edit is kept), to put it back there
	size			uiTouchedState;	//when the text is what it was (EditorUndoChanged).

	void	Init(SInspectionFinding* psFinding, int32 iLastRunCount);
	void	Kill(void);
	bool	IsChanged(void) const;
	void	ForgetTouched(void);
};


typedef CArrayTemplate<SIDEInspectionFinding>	CArrayIDEInspectionFindings;


//A finding to be shown, while the tree is made.
struct SIDEInspectionRow
{
	SIDEInspectionFinding*	psFinding;
	size					uiFinding;
	EInspectionTier			eTier;		//What it is grouped by before its check: its tier if they are grouped by severity, all alike if not.
	size					uiFolder;	//How much of its file's name is the folder it is grouped by, 0 if they aren't.
};


typedef CArrayTemplate<SIDEInspectionRow>	CArrayIDEInspectionRows;


//The levels of the tree under its root, outermost first.
enum EIDEInspectionLevel
{
	IIL_Tier,	//Group by Severity's,
	IIL_Check,
	IIL_Folder,	//and Group by Directory's: the tree hasn't these two otherwise.
	IIL_File,
	IIL_Finding,
};


//The Inspection Results tab of the Problems tool window, as IntelliJ IDEA shows what Inspect Code found: the findings
//of the last Analyse Solution (Build.Analyse) in a tree, each check with its files and each file with its findings,
//and the checks under Warnings and For Review, or the files under their folders, if they are grouped by those.
//The run is kept here when it ends (Keep, from CIDEBuilding::FinishAnalysis).  The tab comes with the first run that
//finds something, is used again by each run after it, and has a cross, which forgets the run (Forget).
//
//A row that groups others says how many findings under it are open, by tier; a finding is open until its fix is made
//or it is excluded.
//The fixes are CIDEFindingFixes': a finding given to it with a fix is resolved once it hasn't that fix any more,
//however the fix went (Poll sees that its fixes changed), and one suppressed (CIDESuppression) or whose check is
//turned off (CIDEProfileFile) is resolved at once.  One whose check's severity is set has its new tier at once too.
//
//A finding whose line isn't what the run read any more says "changed since the run" and is dim, but is open still: only
//another run knows whether it was fixed.  So does one whose file was changed outside the IDE (FileChangedOutside), and
//one whose fix is undone, which is open again (GroupUndone).  An edit undone leaves its finding as it was.
//
//The tree can't have a row taken out or changed, so it is made again whenever what it shows changes (ShowFindings),
//its rows known by their keys (a check's name, a file's under its check): those that were open are open again, and the
//row selected is selected again, or the next one of its kind that is still there.
//
//It is a results window (CIDEContent::GetResultsWindows) but not one of the steppable ones: CIDEProblems is the tool
//window's, and steps this pane while its tab is the one shown.
//Design page: Docs/ide/design/analysis.md
class CIDEInspectionResults : public CIDEFeature, public CIDEResultsSource, public CIDEResultsWindow
{
CONSTRUCTABLE(CIDEInspectionResults);
DESTRUCTABLE(CIDEInspectionResults);
protected:
	Ptr<CIDEResultsPane>		mpPane;
	Ptr<CIDEInspectionDetail>	mpDetail;		//Its right side.
	CAnalysis					mcChecks;		//Every check, by name, for what each says of itself; never run.
	bool						mbCanFix;		//Whether CanApplyFix or CanFixAll when it was last shown.
	CArrayIDEInspectionFindings	masFindings;	//The last run's, in its order: by file, line and column.
	CChars						mszTitle;		//The root's row: the solution and the configuration the run read.
	bool						mbRun;			//A run has ended since the tab was last forgotten.
	CArrayChars					maszKeys;		//Each of the tree's nodes' key, empty for a finding's.
	CHashMapString<bool>		mcOpen;			//Every key shown, and whether its row was open when the tree was last made again.
	size						muiShownFixes;	//CIDEFindingFixes::NumChanges when the findings were last told of their fixes.
	bool						mbBySeverity;		//Group by Severity,
	bool						mbByDirectory;		//and Group by Directory.
	bool						mbCanRerun;			//Whether CanRerunResults when the toolbar was last refreshed (Poll).
	bool						mbFilterResolved;	//Filter Resolved Items: only the open findings have rows.
	int64						miMoved;		//When an edit last moved a finding (GetDebugTickCount), -1 if none has since they were shown.

public:
	void					Init(CIDEContent* pcContent);
	void					Class(void) override;
	void					Free(void) override;

	void					CreatePane(void);
	void					Keep(CAnalysis* pcAnalysis, const char* szSolution, CMapStringInt* pcLastCounts);
	void					Forget(void);
	void					FileRenamed(const char* szFrom, const char* szTo);
	void					FileChangedOutside(const char* szFile);
	void					FileClosed(const char* szFile);
	void					EditorUndoChanged(CTextArea* pcEditor, STextUndoChange* psUndo);
	void					FixMade(size uiFinding);
	void					GroupUndone(size uiGroup);
	void					GroupRedone(size uiGroup);
	size					NumFindings(void) const;
	CAnalysis*				GetChecks(void);
	bool					IsShownNow(void);
	bool					IsFindingExcluded(size uiFinding);
	bool					IsFindingOpen(size uiFinding);
	bool					HasKeys(void);
	void					ApplyFix(void);
	bool					CanApplyFix(void);
	void					FixAll(void);
	bool					CanFixAll(void);
	void					Suppress(void);
	bool					CanSuppress(void);
	void					Disable(void);
	bool					CanDisable(void);
	void					SetWarning(void);
	void					SetReview(void);
	void					SetOwnSeverity(void);
	void					EditSettings(void);
	void					ToggleFilterResolved(void);
	bool					IsFilterResolved(void);
	void					ToggleBySeverity(void);
	bool					IsBySeverity(void);
	void					ToggleByDirectory(void);
	bool					IsByDirectory(void);

	const char*				GetResultsWindowName(void) override;
	Ptr<CIDEResultsPane>	GetResultsPane(void) override;
	void					Clear(void) override;
	void					AdjustPlaces(const char* szFile, SIDEPlaceChange* psChange) override;
	int64					Poll(int64 iNow) override;
	void					ReadSettings(CMarkupTag* pcSettings) override;
	void					WriteSettings(CXMLWriter* pcWriter) override;

	bool					GetResultLocation(CIDEResultsPane* pcPane, int64 iData, SIDELocation* psDest) override;
	void					GetEmptyText(CIDEResultsPane* pcPane, CChars* pszDest) override;
	bool					IsResultResolved(CIDEResultsPane* pcPane, int64 iData) override;
	bool					IsResultChanged(CIDEResultsPane* pcPane, int64 iData) override;
	bool					RerunsResults(void) override;
	bool					CanRerunResults(CIDEResultsPane* pcPane) override;
	void					RerunResults(CIDEResultsPane* pcPane) override;
	void					ShowResultDetail(CIDEResultsPane* pcPane) override;
	Ptr<CIDEInspectionDetail>	GetDetail(void) const;
	bool					ExcludesResults(void) override;
	bool					RemovesResults(void) override;
	void					ExcludedResultsChanged(CIDEResultsPane* pcPane) override;

protected:
	void					AddSeverityCommand(Ptr<CMenuContainer> pMenu, const char* szName, const char* szCaption, void (CIDEInspectionResults::*fSet)(void));
	void					SetState(EInspectionState eState);
	void					SelectCheck(const char* szCheck);
	static void				AppendStateStatus(EInspectionState eState, EInspectionTier eOwn, bool bChanged, bool bWritten, const char* szRoot, CChars* pszDest);
	void					KillFindings(void);
	void					FindResolved(void);
	void					KeepLines(CWorkspaceFileTexts* pcTexts);
	void					UpdateEdited(void);
	void					Moved(void);
	void					ShowFindings(void);
	void					ViewChanged(void);
	void					KeepOpenRows(void);
	void					AddTree(void);
	void					AddRows(int32 iParent, SIDEInspectionRow* pasRows, size uiRows, EIDEInspectionLevel eLevel);
	int32					AddGroupRow(int32 iParent, SIDEInspectionRow* pasRows, size uiRows, size uiFirst, size uiCount, EIDEInspectionLevel eLevel);
	EIDEInspectionLevel		GetNextLevel(EIDEInspectionLevel eLevel);
	void					AppendFolder(SIDEInspectionFinding* psFinding, CChars* pszDest);
	void					AppendKey(SIDEInspectionFinding* psFinding, EIDEInspectionLevel eLevel, CChars* pszDest);
	void					AddKey(int32 iNode, const char* szKey, bool bOpen);
	void					AppendCounts(SIDEInspectionRow* pasRows, size uiCount, CChars* pszDest);
	bool					IsFindingShown(size uiFinding);
	bool					IsSplit(SIDEInspectionFinding* psFinding);
	SIDEInspectionFinding*	GetSelectedFinding(void);
	const char*				GetSelectedCheck(void);
	bool					HasFixes(const char* szCheck);
	int32					FindKeyNode(const char* szKey);
	int32					FindLikeNode(SIDEInspectionFinding* psWanted, const char* szKey);
	int32					FindNodeAfter(CArrayInt64* paiOldData, CArrayChars* paszOldKeys, int32 iOldNode);
	static bool				IsTouched(int32 iLine, SIDEPlaceChange* psChange);
	static const char*		FindLine(const char* szText, const char* szEnd, int32 iLines);
	static void				SetLine(CChars* pszDest, const char* szLine, const char* szEnd);
	static bool				IsSameGroup(SIDEInspectionRow* psLeft, SIDEInspectionRow* psRight, EIDEInspectionLevel eLevel);
	static int				CompareRows(const void* pvLeft, const void* pvRight);
};


#endif // __IDE_INSPECTION_RESULTS_H__

