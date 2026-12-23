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
#ifndef __IDE_FINDING_FIXES_H__
#define __IDE_FINDING_FIXES_H__
#include "BaseLib/ArrayChars.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "InspectionLib/Analysis.h"
#include "IDEFeature.h"


class CIDEContent;
struct SIDEMerging;


//A finding of the last Analyse Solution that a refactoring fixes, kept after the run has gone.
struct SIDEFindingFix
{
	CChars			szFile;
	CChars			szCheck;
	CChars			szMessage;
	EInspectionFix	eFix;
	CChars			szSymbol;	//The index's key of what is fixed (several: a line each).
	CChars			szStatements;	//Merge Duplicates' run in each of them (SInspectionFinding::szStatements), empty for whole bodies.
	int32			iParameter;
	CChars			szNewName;	//Rename's new name.
	size			uiFinding;	//The finding's index in the run (the Inspection Results tab's row).
	CChars			szFunction;	//A local's function's key, to find it once lines above it have moved (its own key is its place).

	void	Init(SInspectionFinding* psFinding, size uiIndex);
	void	Kill(void);
};


typedef CArrayTemplate<SIDEFindingFix>	CArrayIDEFindingFixes;


//A finding's own fix, applied from the finding, as IntelliJ's quick fix in its inspection results: Alt+Enter on a
//finding in the Inspection Results tab, or its Apply Fix (CIDEInspectionResults::ApplyFix), runs the refactoring its
//message names, on the symbol Analyse found it for.  The unused checks' is Safe Delete, with its dialog;
//UnusedParameter's and UnusedResult's are Change Signature's change made at once (the parameter taken out, void
//returned), Problems Detected shown first if anything stands in the way; InconsistentDeclarationParameterName's is
//Unify Parameter Names; IncludeHygiene's is Optimise #includes of the file; MemberPrefix's and ParameterPrefix's is
//Rename, to the name the finding gives (a parameter's comments in its function renamed with it).  DuplicatedCode's of
//whole bodies is Merge Duplicates, with its dialog, and of a run of statements Extract Method, whose dialog has the
//places it was written in.  A finding that takes a person (a field written but never read) has
//none.
//
//The fix is made where the symbol is now, found by its key in the index, not at the finding's line: an edit outside
//an open file may have moved it since.  A symbol no longer in the index was fixed or changed, and the status line
//says so.  A local's key is its place, so one is found by its function and its name.  Taking a parameter out changes
//its function's key, so the findings kept for that function are given the new one.  A finding of several symbols (a
//library's family, an enum's unused enumerators) is fixed one after another, each once the index has the last one's
//edit (Continue, on the window's tick).  One merge fixes the findings of every copy merged, and the kept one's once no
//other copy is left (ForgetMerged).  A run's fix finds it again by its statements' tokens, since an edit above it in
//its function moves it.
//
//Fix All (the tab's menu's, IntelliJ's "Fix all problems" of an inspection) applies every fix of one check, one at a
//time, each once the index has the last one's edit; one that can't be made keeps its fix, and why is kept for the
//end's status line and printnotfixed.
//
//The Inspection Results tab has every finding of the run; it asks which of them still have a fix here (NumChanges,
//GetFinding) to know which are resolved, so however a fix goes its finding is.
//
//The findings are the IDE's own run's, in the configuration it ran in (D4): once another configuration is chosen
//they are refused, since what is unused in one may be used in the other.
//Design page: Docs/ide/design/analysis.md
class CIDEFindingFixes : public CIDEFeature
{
CONSTRUCTABLE(CIDEFindingFixes);
DESTRUCTABLE(CIDEFindingFixes);
protected:
	CArrayIDEFindingFixes	masFixes;			//The last run's findings that have a fix and haven't had it applied.
	CChars					mszConfiguration;	//The configuration the run read.
	CArrayChars				maszPending;		//The symbols of the finding being fixed that are still to delete.
	bool					mbPendingAsk;
	bool					mbDeleting;			//One of them is being deleted, its dialog perhaps shown.
	CChars					mszFixingAll;		//The check Fix All is applying the fixes of, empty if none.
	size					muiNextOfAll;		//One past the fix it looks at next: it goes from the last back.
	size					muiFixedOfAll;
	CArrayChars				maszNotFixed;		//Each fix it couldn't make: its name and why.
	size					muiFixedFinding;	//The finding whose fix was made last, of which more symbols may be pending.
	size					muiChanges;			//How many times the fixes kept have changed (NumChanges).

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	Keep(CAnalysis* pcAnalysis);
	void	Clear(void);
	size	NumFixes(void) const;
	size	NumChanges(void) const;
	size	GetFinding(size uiFix);
	int32	FindFixOf(size uiFinding);
	bool	HasFixOfCheck(const char* szCheck);
	bool	IsForConfiguration(void);
	void	StopFixing(void);
	int32	FindFixWith(const char* szText);
	void	ApplyAll(const char* szCheck);
	size	NumNotFixed(void) const;
	const char*	GetNotFixed(size uiIndex);
	bool	Apply(size uiFix, bool bAsk);
	bool	IsFixing(void) const;
	void	Continue(void);
	char*	AppendFixName(size uiFix, CChars* pszDest);
	void	ForgetRemoved(const char* szKey);
	void	ForgetMerged(SIDEMerging* psMerging);

	static bool	RemoveKeyParameter(const char* szKey, size uiParameter, CChars* pszDest);

protected:
	bool	IsIndexBusy(void);
	bool	IsFixOfCheck(size uiFix, const char* szCheck);
	bool	OpenSymbol(const char* szKey);
	bool	DeleteNext(void);
	void	DeletePending(void);
	void	DeletePosted(void);
	bool	ChangeSignature(SIDEFindingFix* psFix, bool bAsk);
	bool	UnifyNames(SIDEFindingFix* psFix);
	bool	OptimiseIncludes(SIDEFindingFix* psFix);
	bool	Rename(SIDEFindingFix* psFix);
	bool	RemoveVariable(SIDEFindingFix* psFix, bool bAsk);
	bool	MergeDuplicates(SIDEFindingFix* psFix, bool bAsk);
	bool	ExtractRuns(SIDEFindingFix* psFix, bool bAsk);
	void	ForgetCopies(CArrayChars* paszKeys, CArrayChars* paszStatements);
	bool	FindLocal(SIDEFindingFix* psFix);
	void	FindLocalFunction(SIDEFindingFix* psFix);
	void	ApplyNextOfAll(void);
	void	RemoveFix(size uiFix);
	void	KeyChanged(const char* szOldKey, const char* szNewKey, int32 iRemoved);
	void	ShowGone(const char* szKey);
};


#endif // __IDE_FINDING_FIXES_H__

