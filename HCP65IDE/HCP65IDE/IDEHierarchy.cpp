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
#include <string.h>
#include "BaseLib/TimSort.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "CppCompilerLib/CPPIndex.h"
#include "IDEContent.h"
#include "IDEHierarchy.h"
#include "IDESymbolInfo.h"


#define IDE_HIERARCHY_SETTINGS_TAG	"Hierarchy"	//Its pane's part of the settings' file (CIDESettings).
#define IDE_HIERARCHY_SCOPE_ATTRIBUTE	"CallScope"	//The Call Hierarchy's scope, by its name.


//////////////////////////////////////////////////////////////////////////
//
// A tab's search as the CIDEHierarchySearch it is: the one cast of the tabs'
// searches (CleanupPlan3 G1: each use cast it).
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CIDEHierarchySearch> AsIDEHierarchySearch(Ptr<CIDEResultsSearch> pSearch)
{
	return Ptr<CIDEHierarchySearch>((CIDEHierarchySearch*)&pSearch);
}


//////////////////////////////////////////////////////////////////////////
//
// The scope of a symbol's key, appended: "CFoo" for "CFoo::Init(int)",
// nothing for one with none.
//
//////////////////////////////////////////////////////////////////////////
static void AppendIDEKeyScope(const char* szKey, CChars* pszDest)
{
	CChars		szScoped;
	const char*	szName;

	szScoped.Init();
	GetIDEScopedName(szKey, &szScoped);
	szName = strrchr(szScoped.Text(), ':');
	if (szName && (szName > szScoped.Text()) && (szName[-1] == ':'))
	{
		pszDest->Append(szScoped.Text(), (size)(szName - szScoped.Text()) - 1);
	}
	szScoped.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchySearch::Init(Ptr<CIDEResultsPane> pPane)
{
	PreInit();
	InitSearch(pPane);
	meKind = IHK_Type;
	meMode = IHM_Class;
	mszKey.Init();
	mszClassKey.Init();
	masNodes.Init();
	miSubject = -1;
	mbShown = false;
	mcScope.Init();
	PostInit();
}


void CIDEHierarchySearch::Class(void)
{
	CIDEResultsSearch::Class();
	U_Enum(meKind);
	U_Enum(meMode);
	U_String(mszKey);
	U_String(mszClassKey);
	U_Unknown(CArrayIDEHierarchyNodes, masNodes);
	U_Int32(miSubject);
	U_Bool(mbShown);
	U_Unknown(CIDEScope, mcScope);
}


void CIDEHierarchySearch::Free(void)
{
	ClearNodes();
	mcScope.Kill();
	masNodes.Kill();
	mszClassKey.Kill();
	mszKey.Kill();
	CIDEResultsSearch::Free();
}


bool CIDEHierarchySearch::Save(CObjectWriter* pcFile) { return false; }
bool CIDEHierarchySearch::Load(CObjectReader* pcFile) { return false; }


void CIDEHierarchySearch::ClearNodes(void)
{
	SIDEHierarchyNode*	psNode;
	size				i;

	for (i = 0; i < masNodes.NumElements(); i++)
	{
		psNode = masNodes.Get(i);
		psNode->sPlace.szFileName.Kill();
		psNode->szDetail.Kill();
		psNode->szName.Kill();
		psNode->szKey.Kill();
	}
	masNodes.ReInit();
	miSubject = -1;
}


//////////////////////////////////////////////////////////////////////////
//
// A row under the row iParent (-1 for the top), with nowhere to go and
// nothing said of it yet; its own rows are taken as found.
//
//////////////////////////////////////////////////////////////////////////
SIDEHierarchyNode* CIDEHierarchySearch::AddNode(int32 iParent, const char* szKey, uint8 uiKind)
{
	SIDEHierarchyNode*	psNode;

	psNode = masNodes.Add();
	psNode->szKey.Init(szKey);
	psNode->uiKind = uiKind;
	psNode->szName.Init();
	GetIDEScopedName(szKey, &psNode->szName);
	psNode->szDetail.Init();
	psNode->sPlace.Init();
	psNode->iParent = iParent;
	psNode->bChildrenFound = true;
	psNode->bExpanded = true;
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	miExpandedData = 0;
	mbShowing = false;
	meCallScope = IS_Solution;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpTabs);
	M_Pointer(mpTool);
	M_Pointer(mpExpandedPane);
	U_Int64(miExpandedData);
	U_Bool(mbShowing);
	U_Enum(meCallScope);
	M_Pointer(mpScopeMenu);
	U_Data(EIDEScope[IS_Count], maeMenuScopes);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off the trees still here.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::Free(void)
{
	size	i;

	for (i = 0; mpTabs.IsNotNull() && (i < mpTabs->NumSearches()); i++)
	{
		if (mpTabs->GetSearch(i)->mpPane.IsNotNull() && mpTabs->GetSearch(i)->mpPane->GetTree().IsNotNull())
		{
			mpTabs->GetSearch(i)->mpPane->GetTree()->GetExpandedEvent()->Remove(this);
			mpTabs->GetSearch(i)->mpPane->GetTree()->GetActivationEvent()->Remove(this);
		}
	}
	if (mpScopeMenu.IsNotNull())
	{
		mpScopeMenu->GetItemClickEvent()->Remove(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Navigate's, with IntelliJ IDEA's keys.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Navigate.TypeHierarchy", "Type Hierarchy", "Control+H", Ptr<CImageCel>(), this, &CIDEHierarchy::ShowTypeHierarchy)->SetEnabledCheck(this, &CIDEHierarchy::HasEditor);
	pCommands->Add("Navigate.MethodHierarchy", "Method Hierarchy", "Control+Shift+H", Ptr<CImageCel>(), this, &CIDEHierarchy::ShowMethodHierarchy)->SetEnabledCheck(this, &CIDEHierarchy::HasEditor);
	pCommands->Add("Navigate.CallHierarchy", "Call Hierarchy", "Control+Alt+H", Ptr<CImageCel>(), this, &CIDEHierarchy::ShowCallHierarchy)->SetEnabledCheck(this, &CIDEHierarchy::HasEditor);
	pCommands->Add("View.Hierarchy", "Hierarchy", "Alt+8", Ptr<CImageCel>(), this, &CIDEHierarchy::ShowHierarchyWindow);
}


//////////////////////////////////////////////////////////////////////////
//
// Alt+8, as IntelliJ IDEA's older keymaps have it (Alt+8 is Services in
// its newer ones): the Hierarchy tool window is shown and its tree has
// the keys.  Pressed while it has them, it is hidden (CIDEToolWindows).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEHierarchy::ShowHierarchyWindow(void)
{
	if (mpTool.IsNull() || GetSearch().IsNull())
	{
		return false;
	}
	if (mpcContent->GetToolWindows()->HideWithKeys(IDE_HIERARCHY_ID))
	{
		return true;
	}
	mpcContent->GetDock()->Activate(mpTool);
	GetSearch()->mpPane->Focus();
	return true;
}


void CIDEHierarchy::AddNavigateItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddItem(mpcContent->GetCommands()->Find("Navigate.TypeHierarchy"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Navigate.MethodHierarchy"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Navigate.CallHierarchy"));
}


bool CIDEHierarchy::HasEditor(void) { return HasActiveTab(); }


//////////////////////////////////////////////////////////////////////////
//
// The Hierarchy tool window, put at psPlace: tabs of results panes, as
// the Find tool window's.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::CreatePane(SDockPlace* psPlace)
{
	OMallocHeld<CIDEResultsTabs>(mpTabs, mpcContent, this, "Hierarchy");
	mpTabs->AddSearch();
	mpTool = mpcContent->GetDock()->AddPane(IDE_HIERARCHY_ID, "Hierarchy", NULL, mpTabs->GetComponent(), DPK_Tool, psPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// The tabs' owner: a new, empty hierarchy with its results pane.  Its
// toolbar has, after the pane's own, how the hierarchy is shown (those
// that aren't its kind's dim), the pane's view commands and Pin Tab.
// Enter on a row goes to its place: its chevron opens and closes it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEResultsSearch> CIDEHierarchy::CreateResultsSearch(void)
{
	Ptr<CIDEResultsPane>	pPane;
	Ptr<CCommand>			pCommand;

	pPane = OMalloc<CIDEResultsPane>(mpcContent, this, "rows", true);
	pPane->GetTree()->SetActivationToggles(false);
	pPane->GetTree()->GetExpandedEvent()->Add(this, &CIDEHierarchy::NodeExpanded);
	pPane->GetTree()->GetActivationEvent()->Add(this, &CIDEHierarchy::RowActivated);
	pPane->AddToolbarSeparator();
	AddModeCommand(pPane, "Hierarchy.Class", "Class Hierarchy", ITI_ClassHierarchy, &CIDEHierarchy::ShowClassMode, &CIDEHierarchy::IsClassMode, &CIDEHierarchy::IsOfClasses);
	AddModeCommand(pPane, "Hierarchy.Supertypes", "Supertypes Hierarchy", ITI_Supertypes, &CIDEHierarchy::ShowSupertypesMode, &CIDEHierarchy::IsSupertypesMode, &CIDEHierarchy::IsOfClasses);
	AddModeCommand(pPane, "Hierarchy.Subtypes", "Subtypes Hierarchy", ITI_Subtypes, &CIDEHierarchy::ShowSubtypesMode, &CIDEHierarchy::IsSubtypesMode, &CIDEHierarchy::IsOfClasses);
	AddModeCommand(pPane, "Hierarchy.Callers", "Caller Hierarchy", ITI_Callers, &CIDEHierarchy::ShowCallersMode, &CIDEHierarchy::IsCallersMode, &CIDEHierarchy::IsOfCalls);
	AddModeCommand(pPane, "Hierarchy.Callees", "Callee Hierarchy", ITI_Callees, &CIDEHierarchy::ShowCalleesMode, &CIDEHierarchy::IsCalleesMode, &CIDEHierarchy::IsOfCalls);
	pCommand = pPane->GetCommands()->Add("Hierarchy.Scope", "Scope", "", mpcContent->GetToolIcon(ITI_Settings), this, &CIDEHierarchy::OpenScopeMenu);
	pCommand->SetEnabledCheck(this, &CIDEHierarchy::CanChooseScope);
	pPane->AddToolbarCommand(pCommand, ITI_Settings);
	pPane->AddToolbarSeparator();
	pPane->AddViewCommands();
	mpTabs->AddPinCommand(pPane);
	return OMalloc<CIDEHierarchySearch>(pPane);
}


void CIDEHierarchy::AddModeCommand(Ptr<CIDEResultsPane> pPane, const char* szName, const char* szCaption, EIDEToolIcon eIcon, void(CIDEHierarchy::*fShow)(void), bool(CIDEHierarchy::*fIsShown)(void), bool(CIDEHierarchy::*fCanShow)(void))
{
	Ptr<CCommand>	pCommand;

	pCommand = pPane->GetCommands()->Add(szName, szCaption, "", mpcContent->GetToolIcon(eIcon), this, fShow);
	pCommand->SetCheckedCheck(this, fIsShown);
	pCommand->SetEnabledCheck(this, fCanShow);
	pPane->AddToolbarCommand(pCommand, eIcon);
}


void CIDEHierarchy::ShowClassMode(void) { SetMode(IHM_Class); }
void CIDEHierarchy::ShowSupertypesMode(void) { SetMode(IHM_Supertypes); }
void CIDEHierarchy::ShowSubtypesMode(void) { SetMode(IHM_Subtypes); }
void CIDEHierarchy::ShowCallersMode(void) { SetMode(IHM_Callers); }
void CIDEHierarchy::ShowCalleesMode(void) { SetMode(IHM_Callees); }
bool CIDEHierarchy::IsClassMode(void) { return IsOfClasses() && (GetSearch()->meMode == IHM_Class); }
bool CIDEHierarchy::IsSupertypesMode(void) { return IsOfClasses() && (GetSearch()->meMode == IHM_Supertypes); }
bool CIDEHierarchy::IsSubtypesMode(void) { return IsOfClasses() && (GetSearch()->meMode == IHM_Subtypes); }
bool CIDEHierarchy::IsCallersMode(void) { return IsOfCalls() && (GetSearch()->meMode == IHM_Callers); }
bool CIDEHierarchy::IsCalleesMode(void) { return IsOfCalls() && (GetSearch()->meMode == IHM_Callees); }
bool CIDEHierarchy::IsOfClasses(void) { return GetSearch().IsNotNull() && GetSearch()->mbShown && (GetSearch()->meKind != IHK_Call); }
bool CIDEHierarchy::IsOfCalls(void) { return GetSearch().IsNotNull() && GetSearch()->mbShown && (GetSearch()->meKind == IHK_Call); }


//////////////////////////////////////////////////////////////////////////
//
// The chosen tab's hierarchy is shown another way, made again.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::SetMode(EIDEHierarchyMode eMode)
{
	Ptr<CIDEHierarchySearch>	pSearch;

	pSearch = GetSearch();
	if (pSearch.IsNull() || !pSearch->mbShown || (pSearch->meMode == eMode))
	{
		return;
	}
	pSearch->meMode = eMode;
	Build(pSearch);
	ShowTree(pSearch, (int64)pSearch->miSubject + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The solutions have gone: so have the hierarchies of what was in them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::Clear(void)
{
	Ptr<CIDEHierarchySearch>	pSearch;

	mpExpandedPane = NULL;
	while (mpTabs.IsNotNull() && (mpTabs->NumSearches() > 1))
	{
		mpTabs->RemoveSearch(mpTabs->GetSearch(mpTabs->NumSearches() - 1), true);
	}
	pSearch = GetSearch();
	if (pSearch.IsNotNull())
	{
		pSearch->ClearNodes();
		pSearch->mbShown = false;
		pSearch->mszKey.Clear();
		pSearch->mszClassKey.Clear();
		pSearch->mpPane->Clear();
		mpTabs->SetPinned(false);
		mpTabs->SetName(pSearch, "");
	}
}


void CIDEHierarchy::Detach(void)
{
	if (mpTabs.IsNotNull())
	{
		mpTabs->Detach();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The class Type Hierarchy is of: the class named at the caret, the class
// of a member named there, or the class a variable, field or parameter
// named there is declared with.  False if the caret is on none of them.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEHierarchy::FindCaretClass(CChars* pszKey)
{
	CChars				szKey;
	CChars				szScope;
	uint8				uiKind;
	uint8				uiScopeKind;
	bool				bFound;

	szKey.Init();
	uiKind = 0;
	bFound = false;
	if (mpcContent->GetNavigator()->FindCaretSymbol(&szKey, &uiKind))
	{
		if (IsCPPClassKind(uiKind))
		{
			pszKey->Set(szKey);
			bFound = true;
		}
		else
		{
			//A member's class.
			szScope.Init();
			AppendIDEKeyScope(szKey.Text(), &szScope);
			uiScopeKind = 0;
			if (!szScope.Empty() && mpcContent->GetCodeModel()->GetSymbolKind(szScope.Text(), &uiScopeKind) && IsCPPClassKind(uiScopeKind) &&
				((uiKind == CPPSK_Field) || IsCPPFunctionKind(uiKind)))
			{
				pszKey->Set(szScope);
				bFound = true;
			}
			szScope.Kill();

			//What a variable is declared with.
			if (!bFound && mpcContent->GetNavigator()->FindTypeOf(szKey.Text(), uiKind, pszKey))
			{
				bFound = mpcContent->GetCodeModel()->GetSymbolKind(pszKey->Text(), &uiScopeKind) && IsCPPClassKind(uiScopeKind);
			}
		}
	}
	szKey.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Type Hierarchy (Control+H).  False, the status line saying so, if the
// caret is on no class.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEHierarchy::ShowTypeHierarchy(void)
{
	CChars	szKey;
	bool	bResult;

	if (!HasEditor())
	{
		return false;
	}
	szKey.Init();
	bResult = FindCaretClass(&szKey);
	if (bResult)
	{
		bResult = Show(IHK_Type, IHM_Class, szKey.Text(), szKey.Text());
	}
	else
	{
		mpcContent->ShowStatus("There is no class at the caret to show the hierarchy of.");
	}
	szKey.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Method Hierarchy (Control+Shift+H): of the member function named at the
// caret, or the one the caret is in.  False, the status line saying so,
// if that is no class's.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEHierarchy::ShowMethodHierarchy(void)
{
	CChars				szKey;
	CChars				szClass;
	uint8				uiKind;
	uint8				uiClassKind;
	bool				bResult;

	if (!HasEditor())
	{
		return false;
	}
	szKey.Init();
	szClass.Init();
	uiKind = 0;
	bResult = (mpcContent->GetNavigator()->FindCaretSymbol(&szKey, &uiKind) && IsCPPFunctionKind(uiKind)) ||
			  (mpcContent->GetNavigator()->FindCaretFunction(&szKey, &uiKind) && IsCPPFunctionKind(uiKind));
	if (bResult)
	{
		AppendIDEKeyScope(szKey.Text(), &szClass);
		uiClassKind = 0;
		bResult = !szClass.Empty() && mpcContent->GetCodeModel()->GetSymbolKind(szClass.Text(), &uiClassKind) && IsCPPClassKind(uiClassKind);
	}
	if (bResult)
	{
		bResult = Show(IHK_Method, IHM_Class, szKey.Text(), szClass.Text());
	}
	else
	{
		mpcContent->ShowStatus("There is no member function at the caret to show the hierarchy of.");
	}
	szClass.Kill();
	szKey.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Call Hierarchy (Control+Alt+H): of the function named at the caret, or
// the one the caret is in.  False, the status line saying so, with none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEHierarchy::ShowCallHierarchy(void)
{
	CChars	szKey;
	uint8	uiKind;
	bool	bResult;

	if (!HasEditor())
	{
		return false;
	}
	szKey.Init();
	uiKind = 0;
	bResult = (mpcContent->GetNavigator()->FindCaretSymbol(&szKey, &uiKind) && IsCPPFunctionKind(uiKind)) ||
			  (mpcContent->GetNavigator()->FindCaretFunction(&szKey, &uiKind) && IsCPPFunctionKind(uiKind));
	if (bResult)
	{
		bResult = Show(IHK_Call, IHM_Callers, szKey.Text(), "");
	}
	else
	{
		mpcContent->ShowStatus("There is no function at the caret to show the calls of.");
	}
	szKey.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A hierarchy of szKey is made and shown in the chosen tab (a new one if
// that is pinned), named for it, with what it is of selected; the tool
// window is shown and its tree has the keys.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEHierarchy::Show(EIDEHierarchyKind eKind, EIDEHierarchyMode eMode, const char* szKey, const char* szClassKey)
{
	Ptr<CIDEHierarchySearch>	pSearch;
	CChars						szName;

	if (mpTabs.IsNull())
	{
		return false;
	}
	pSearch = AsIDEHierarchySearch(mpTabs->GetSearchForNew());
	pSearch->meKind = eKind;
	pSearch->meMode = eMode;
	pSearch->mszKey.Set(szKey);
	pSearch->mszClassKey.Set(szClassKey);
	pSearch->mbShown = true;
	if (eKind == IHK_Call)
	{
		//Its scope as the IDE is now; This Class is the function's class, and with none it is the solution.
		pSearch->mcScope.Capture(mpcContent, meCallScope, NULL);
		szName.Init();
		AppendIDEKeyScope(szKey, &szName);
		pSearch->mcScope.SetClass(mpcContent, (!szName.Empty() && mpcContent->GetCodeModel()->IsClassKey(szName.Text())) ? szName.Text() : "");
		szName.Kill();
		if ((meCallScope == IS_ThisClass) && (pSearch->mcScope.GetClass()[0] == '\0'))
		{
			pSearch->mcScope.SetScope(IS_Solution);
		}
	}
	Build(pSearch);

	szName.Init((eKind == IHK_Type) ? "Type: " : ((eKind == IHK_Method) ? "Method: " : "Calls: "));
	GetIDEScopedName(szKey, &szName);
	mpTabs->SetName(pSearch, szName.Text());
	szName.Kill();

	ShowTree(pSearch, (int64)pSearch->miSubject + 1);
	mpcContent->GetDock()->Activate(mpTool);
	pSearch->mpPane->Focus();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A hierarchy's rows, from the index as it is now.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::Build(Ptr<CIDEHierarchySearch> pSearch)
{
	CArrayChars			aszChain;
	CArrayChars			aszUp;
	CArrayChars			aszPaths;
	CArrayInt			aiLeaves;
	SIDEHierarchyNode*	psNode;
	CArrayIDETargets	asTargets;
	size				i;
	size				j;
	int32				iNode;
	uint8				uiKind;

	pSearch->ClearNodes();
	if (pSearch->meKind == IHK_Call)
	{
		//The function, and what calls it or what it calls.
		asTargets.Init();
		uiKind = CPPSK_Function;
		if (mpcContent->GetCodeModel()->FindTarget(pSearch->mszKey.Text(), &asTargets))
		{
			uiKind = asTargets.Get(0)->uiKind;
		}
		psNode = pSearch->AddNode(-1, pSearch->mszKey.Text(), uiKind);
		if (asTargets.NumElements() > 0)
		{
			psNode->sPlace.szFileName.Set(asTargets.Get(0)->sLocation.szFileName);
			psNode->sPlace.iLine = asTargets.Get(0)->sLocation.iLine;
			psNode->sPlace.iColumn = asTargets.Get(0)->sLocation.iColumn;
			psNode->sPlace.iLength = asTargets.Get(0)->sLocation.iLength;
		}
		KillIDETargets(&asTargets);
		pSearch->miSubject = 0;
		FindCalls(pSearch, 0);
		return;
	}

	if (pSearch->meMode == IHM_Class)
	{
		//Every way down to the class from a class with no base, the ways that start alike sharing their rows: a
		//class with several base classes is under each of them.  The classes derived from it are under each.
		aszUp.Init();
		aszPaths.Init();
		FindBasePaths(pSearch->mszClassKey.Text(), &aszUp, &aszPaths);
		aiLeaves.Init();
		for (i = 0; (i < aszPaths.NumElements()) && (pSearch->masNodes.NumElements() < IDE_HIERARCHY_NODES); i++)
		{
			aszChain.Init();
			aszChain.Split(aszPaths.GetText(i), '\n');
			iNode = -1;
			for (j = 0; j < aszChain.NumElements(); j++)
			{
				iNode = FindOrAddClass(pSearch, iNode, aszChain.GetText(j));
			}
			aszChain.Kill();
			aiLeaves.Add(iNode);
		}
		pSearch->miSubject = (aiLeaves.NumElements() > 0) ? aiLeaves.GetValue(0) : -1;
		for (i = 0; i < aiLeaves.NumElements(); i++)
		{
			AddClasses(pSearch, aiLeaves.GetValue(i), true, 0);
		}
		aiLeaves.Kill();
		aszPaths.Kill();
		aszUp.Kill();
	}
	else
	{
		iNode = AddClass(pSearch, -1, pSearch->mszClassKey.Text());
		pSearch->miSubject = iNode;
		AddClasses(pSearch, iNode, pSearch->meMode == IHM_Subtypes, 0);
	}
	if (pSearch->meKind == IHK_Method)
	{
		MarkMethod(pSearch);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A class's row, under the row iParent: its name, the file it is defined
// in after it, and its definition to go to.  Its index.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEHierarchy::AddClass(Ptr<CIDEHierarchySearch> pSearch, int32 iParent, const char* szKey)
{
	CArrayIDETargets	asTargets;
	SIDEHierarchyNode*	psNode;

	psNode = pSearch->AddNode(iParent, szKey, CPPSK_Class);
	asTargets.Init();
	if (mpcContent->GetCodeModel()->FindTarget(szKey, &asTargets))
	{
		psNode->uiKind = asTargets.Get(0)->uiKind;
		psNode->sPlace.szFileName.Set(asTargets.Get(0)->sLocation.szFileName);
		psNode->sPlace.iLine = asTargets.Get(0)->sLocation.iLine;
		psNode->sPlace.iColumn = asTargets.Get(0)->sLocation.iColumn;
		psNode->sPlace.iLength = asTargets.Get(0)->sLocation.iLength;
		psNode->szDetail.Append("  ");
		psNode->szDetail.Append(FindPathFileName(asTargets.Get(0)->sLocation.szFileName.Text()));
	}
	KillIDETargets(&asTargets);
	return (int32)pSearch->masNodes.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The ways up from the class szKey through its base classes, every one
// of them, to a class with none, added to paszPaths each as its classes'
// keys from the top down, a line each.  paszUp is the way up to szKey so
// far: a class that is over itself (it shouldn't be) isn't followed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::FindBasePaths(const char* szKey, CArrayChars* paszUp, CArrayChars* paszPaths)
{
	CArrayChars	aszBases;
	CChars		szPath;
	size		i;
	bool		bFollowed;

	paszUp->Add(szKey);
	aszBases.Init();
	if (paszUp->NumElements() < IDE_HIERARCHY_DEPTH)
	{
		mpcContent->GetCodeModel()->FindClassBases(szKey, false, &aszBases);
	}
	bFollowed = false;
	for (i = 0; (i < aszBases.NumElements()) && (paszPaths->NumElements() < IDE_HIERARCHY_NODES); i++)
	{
		if (!paszUp->Contains(aszBases.GetText(i)))
		{
			FindBasePaths(aszBases.GetText(i), paszUp, paszPaths);
			bFollowed = true;
		}
	}
	aszBases.Kill();
	if (!bFollowed && (paszPaths->NumElements() < IDE_HIERARCHY_NODES))
	{
		szPath.Init();
		for (i = paszUp->NumElements(); i > 0; i--)
		{
			szPath.Append(paszUp->GetText(i - 1));
			if (i > 1)
			{
				szPath.Append('\n');
			}
		}
		paszPaths->Add(szPath.Text());
		szPath.Kill();
	}
	paszUp->RemoveTail();
}


//////////////////////////////////////////////////////////////////////////
//
// The row of the class szKey under the row iParent: the one there is, or
// a new one.  Its index.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEHierarchy::FindOrAddClass(Ptr<CIDEHierarchySearch> pSearch, int32 iParent, const char* szKey)
{
	SIDEHierarchyNode*	psNode;
	size				i;

	for (i = 0; i < pSearch->masNodes.NumElements(); i++)
	{
		psNode = pSearch->masNodes.Get(i);
		if ((psNode->iParent == iParent) && psNode->szKey.Equals(szKey))
		{
			return (int32)i;
		}
	}
	return AddClass(pSearch, iParent, szKey);
}


//////////////////////////////////////////////////////////////////////////
//
// The classes derived from the row iNode's class (or, not bDerived, its
// base classes) under it, and theirs under them, a level at a time.  A
// class that is over itself (it shouldn't be) isn't followed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::AddClasses(Ptr<CIDEHierarchySearch> pSearch, int32 iNode, bool bDerived, int32 iDepth)
{
	CArrayChars	aszKeys;
	CChars		szKey;
	size		i;
	int32		iChild;
	int32		iAncestor;
	bool		bOver;

	if ((iDepth >= IDE_HIERARCHY_DEPTH) || (pSearch->masNodes.NumElements() >= IDE_HIERARCHY_NODES))
	{
		return;
	}
	szKey.Init(pSearch->masNodes.Get((size)iNode)->szKey);
	aszKeys.Init();
	if (bDerived)
	{
		mpcContent->GetCodeModel()->FindClassDerived(szKey.Text(), false, &aszKeys);
	}
	else
	{
		mpcContent->GetCodeModel()->FindClassBases(szKey.Text(), false, &aszKeys);
	}
	for (i = 0; (i < aszKeys.NumElements()) && (pSearch->masNodes.NumElements() < IDE_HIERARCHY_NODES); i++)
	{
		bOver = false;
		for (iAncestor = iNode; (iAncestor >= 0) && !bOver; iAncestor = pSearch->masNodes.Get((size)iAncestor)->iParent)
		{
			bOver = pSearch->masNodes.Get((size)iAncestor)->szKey.Equals(aszKeys.GetText(i));
		}
		if (!bOver)
		{
			iChild = AddClass(pSearch, iNode, aszKeys.GetText(i));
			AddClasses(pSearch, iChild, bDerived, iDepth + 1);
		}
	}
	aszKeys.Kill();
	szKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Method Hierarchy: each class's row says what it has of the function.
// The function, what overrides it and what it overrides are one family,
// each a class's; a class with one of them defines it (enter goes to it),
// or with "= 0" only declares it.  A class without inherits it if a base
// class of its defines it, should define it if a base class only declares
// it, and otherwise has nothing to do with it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::MarkMethod(Ptr<CIDEHierarchySearch> pSearch)
{
	CArrayIDETargets	asFamily;
	CArrayChars			aszClasses;
	CArrayChars			aszBases;
	CArrayInt			aiAbstract;
	SIDEHierarchyNode*	psNode;
	SIDESymbolInfo		sInfo;
	CChars				szScope;
	size				i;
	size				j;
	size				k;
	int					iAbstract;
	int					iOwn;
	bool				bDefined;
	bool				bDeclared;

	asFamily.Init();
	mpcContent->GetCodeModel()->FindTarget(pSearch->mszKey.Text(), &asFamily);
	mpcContent->GetCodeModel()->FindImplementations(pSearch->mszKey.Text(), &asFamily);
	mpcContent->GetCodeModel()->FindSuperMethods(pSearch->mszKey.Text(), &asFamily);

	aszClasses.Init();
	aiAbstract.Init();
	for (i = 0; i < asFamily.NumElements(); i++)
	{
		szScope.Init();
		AppendIDEKeyScope(asFamily.Get(i)->szKey.Text(), &szScope);
		aszClasses.Add(szScope.Text());
		szScope.Kill();

		sInfo.Init();
		iAbstract = 0;
		if (ReadIDESymbolInfo(mpcContent, asFamily.Get(i)->szKey.Text(), &sInfo) && sInfo.szDeclaration.EndsWith("= 0"))
		{
			iAbstract = 1;
		}
		aiAbstract.Add(iAbstract);
		sInfo.Kill();
	}

	for (i = 0; i < pSearch->masNodes.NumElements(); i++)
	{
		psNode = pSearch->masNodes.Get(i);
		iOwn = -1;
		for (j = 0; (j < aszClasses.NumElements()) && (iOwn < 0); j++)
		{
			if (aszClasses.Get(j)->Equals(psNode->szKey))
			{
				iOwn = (int)j;
			}
		}
		if (iOwn >= 0)
		{
			//Its own: enter goes to it.
			psNode->szDetail.Insert(0, aiAbstract.GetValue((size)iOwn) ? "  abstract" : "  +");
			psNode->sPlace.szFileName.Set(asFamily.Get((size)iOwn)->sLocation.szFileName);
			psNode->sPlace.iLine = asFamily.Get((size)iOwn)->sLocation.iLine;
			psNode->sPlace.iColumn = asFamily.Get((size)iOwn)->sLocation.iColumn;
			psNode->sPlace.iLength = asFamily.Get((size)iOwn)->sLocation.iLength;
			continue;
		}

		//Its base classes', the nearest first.
		aszBases.Init();
		mpcContent->GetCodeModel()->FindClassBases(psNode->szKey.Text(), true, &aszBases);
		bDefined = false;
		bDeclared = false;
		for (j = 0; (j < aszBases.NumElements()) && !bDefined && !bDeclared; j++)
		{
			for (k = 0; k < aszClasses.NumElements(); k++)
			{
				if (aszClasses.Get(k)->Equals(aszBases.GetText(j)))
				{
					bDefined = bDefined || !aiAbstract.GetValue(k);
					bDeclared = bDeclared || (aiAbstract.GetValue(k) != 0);
				}
			}
		}
		aszBases.Kill();
		if (bDefined)
		{
			psNode->szDetail.Insert(0, "  -");
		}
		else if (bDeclared)
		{
			psNode->szDetail.Insert(0, "  !");
		}
	}
	aiAbstract.Kill();
	aszClasses.Kill();
	KillIDETargets(&asFamily);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function's first call comes before another's: in a file
// whose name is before the other's, or sooner in the same file.
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDECallBefore(SIDECallRelation* psLeft, SIDECallRelation* psRight)
{
	SIDELocation*	psLeftCall;
	SIDELocation*	psRightCall;
	int				iCompare;

	if ((psLeft->asCalls.NumElements() == 0) || (psRight->asCalls.NumElements() == 0))
	{
		return false;
	}
	psLeftCall = psLeft->asCalls.Get(0);
	psRightCall = psRight->asCalls.Get(0);
	iCompare = StringCompare(psLeftCall->szFileName.Text(), psRightCall->szFileName.Text());
	if (iCompare != 0)
	{
		return iCompare < 0;
	}
	return ComesBeforeIDEPlace(psLeftCall->iLine, psLeftCall->iColumn, psRightCall->iLine, psRightCall->iColumn);
}


//////////////////////////////////////////////////////////////////////////
//
// Two functions, each with a call, by their first calls (IsIDECallBefore).
//
//////////////////////////////////////////////////////////////////////////
static int CompareIDECallRelations(const void* pvLeft, const void* pvRight)
{
	if (IsIDECallBefore((SIDECallRelation*)pvLeft, (SIDECallRelation*)pvRight))
	{
		return -1;
	}
	return IsIDECallBefore((SIDECallRelation*)pvRight, (SIDECallRelation*)pvLeft) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Call Hierarchy: the rows under the function of the row iNode, found
// now: the functions that call it (or that it calls), each with how many
// calls after its name, and the first of them to go to.  Their own rows
// aren't looked for until each is opened; a function that is already
// over itself here (it calls itself, perhaps through others) says so and
// has none.
//
// A virtual function's callers are also the callers of each function it
// overrides, as a call through a base class may land in it: their rows
// come after its own and say which ("via CShape::Draw").  Only what it
// overrides is followed, not what else overrides that: a call on another
// derived class can't land here.  Nor can a call that names the class
// (CSquare::Draw()), which is of that class's function and no other.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::FindCalls(Ptr<CIDEHierarchySearch> pSearch, int32 iNode)
{
	CArrayIDECallRelations	asRelations;
	CArrayIDETargets		asSupers;
	CChars					szKey;
	CChars					szVia;
	size					i;

	szKey.Init(pSearch->masNodes.Get((size)iNode)->szKey);
	pSearch->masNodes.Get((size)iNode)->bChildrenFound = true;
	asRelations.Init();
	if (pSearch->meMode == IHM_Callees)
	{
		mpcContent->GetCodeModel()->FindCallees(szKey.Text(), &asRelations);
	}
	else
	{
		mpcContent->GetCodeModel()->FindCallers(szKey.Text(), &asRelations);
		RemoveCallsOutOfScope(pSearch, &asRelations);
	}
	AddCallRows(pSearch, iNode, &asRelations, NULL);
	KillIDECallRelations(&asRelations);

	if (pSearch->meMode == IHM_Callers)
	{
		asSupers.Init();
		mpcContent->GetCodeModel()->FindSuperMethods(szKey.Text(), &asSupers);
		for (i = 0; i < asSupers.NumElements(); i++)
		{
			asRelations.Init();
			mpcContent->GetCodeModel()->FindCallers(asSupers.Get(i)->szKey.Text(), &asRelations);
			RemoveQualifiedCalls(&asRelations);
			RemoveCallsOutOfScope(pSearch, &asRelations);
			szVia.Init();
			GetIDEScopedName(asSupers.Get(i)->szKey.Text(), &szVia);
			AddCallRows(pSearch, iNode, &asRelations, szVia.Text());
			szVia.Kill();
			KillIDECallRelations(&asRelations);
		}
		KillIDETargets(&asSupers);
	}
	szKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The calls out of the hierarchy's scope are taken out, and the callers
// left with none (IntelliJ's Call Hierarchy's scope).
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::RemoveCallsOutOfScope(Ptr<CIDEHierarchySearch> pSearch, CArrayIDECallRelations* pasRelations)
{
	SIDECallRelation*	psRelation;
	SIDELocation*		psCall;
	size				i;
	size				j;

	if (pSearch->mcScope.GetScope() == IS_Solution)
	{
		return;
	}
	for (i = pasRelations->NumElements(); i > 0; i--)
	{
		psRelation = pasRelations->Get(i - 1);
		for (j = psRelation->asCalls.NumElements(); j > 0; j--)
		{
			psCall = psRelation->asCalls.Get(j - 1);
			if (!pSearch->mcScope.ContainsLocation(mpcContent, psCall))
			{
				psCall->szFileName.Kill();
				psRelation->asCalls.RemoveAt(j - 1);
			}
		}
		if (psRelation->asCalls.NumElements() == 0)
		{
			psRelation->asCalls.Kill();
			psRelation->sPlace.szFileName.Kill();
			psRelation->szKey.Kill();
			pasRelations->RemoveAt(i - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The calls written with their class before them (CSquare::Draw()) are
// taken out, and the functions left with none: such a call isn't
// virtual, so it is of the function it names alone.  It is told from the
// call's line: "::" before the name.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::RemoveQualifiedCalls(CArrayIDECallRelations* pasRelations)
{
	CIDEFileLines		cLines;
	SIDECallRelation*	psRelation;
	SIDELocation*		psCall;
	CChars				szLine;
	size				uiTrimmed;
	size				i;
	size				j;
	int32				iAt;

	cLines.Init(&mpcContent->GetDocuments());
	for (i = pasRelations->NumElements(); i > 0; i--)
	{
		psRelation = pasRelations->Get(i - 1);
		for (j = psRelation->asCalls.NumElements(); j > 0; j--)
		{
			psCall = psRelation->asCalls.Get(j - 1);
			szLine.Init();
			uiTrimmed = 0;
			cLines.AppendLine(psCall->szFileName.Text(), psCall->iLine, &szLine, &uiTrimmed);
			iAt = psCall->iColumn - (int32)uiTrimmed;
			while ((iAt > 0) && ((size)iAt <= szLine.Length()) && ((szLine.GetChar((size)iAt - 1) == ' ') || (szLine.GetChar((size)iAt - 1) == '\t')))
			{
				iAt--;
			}
			if ((iAt >= 2) && ((size)iAt <= szLine.Length()) && (szLine.GetChar((size)iAt - 1) == ':') && (szLine.GetChar((size)iAt - 2) == ':'))
			{
				psCall->szFileName.Kill();
				psRelation->asCalls.RemoveAt(j - 1);
			}
			szLine.Kill();
		}
		if (psRelation->asCalls.NumElements() == 0)
		{
			psRelation->asCalls.Kill();
			psRelation->sPlace.szFileName.Kill();
			psRelation->szKey.Kill();
			pasRelations->RemoveAt(i - 1);
		}
	}
	cLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A row under the row iNode for each function of pasRelations, in the
// order of their first calls (what a function calls, as it calls them).
// With szVia the calls are of that function, one the row's overrides,
// and each row says so.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::AddCallRows(Ptr<CIDEHierarchySearch> pSearch, int32 iNode, CArrayIDECallRelations* pasRelations, const char* szVia)
{
	SIDECallRelation*	psRelation;
	SIDEHierarchyNode*	psNode;
	SIDELocation*		psCall;
	size				i;
	size				uiRun;
	int32				iAncestor;
	bool				bOver;

	//By first call, those alike in the order they are.  One without a call stays where it is, and the others aren't
	//moved past it: each run between them is sorted.
	uiRun = 0;
	for (i = 0; i <= pasRelations->NumElements(); i++)
	{
		if ((i == pasRelations->NumElements()) || (pasRelations->Get(i)->asCalls.NumElements() == 0))
		{
			if (i > uiRun + 1)
			{
				TimSort(&CompareIDECallRelations, pasRelations->Get(uiRun), sizeof(SIDECallRelation), i - uiRun);
			}
			uiRun = i + 1;
		}
	}
	for (i = 0; (i < pasRelations->NumElements()) && (pSearch->masNodes.NumElements() < IDE_HIERARCHY_NODES); i++)
	{
		psRelation = pasRelations->Get(i);
		bOver = false;
		for (iAncestor = iNode; (iAncestor >= 0) && !bOver; iAncestor = pSearch->masNodes.Get((size)iAncestor)->iParent)
		{
			bOver = pSearch->masNodes.Get((size)iAncestor)->szKey.Equals(psRelation->szKey);
		}

		psNode = pSearch->AddNode(iNode, psRelation->szKey.Text(), psRelation->uiKind);
		psNode->bChildrenFound = bOver;
		psNode->bExpanded = false;
		if (szVia)
		{
			psNode->szDetail.Append("  via ");
			psNode->szDetail.Append(szVia);
		}
		if (psRelation->asCalls.NumElements() > 0)
		{
			psCall = psRelation->asCalls.Get(0);
			psNode->sPlace.szFileName.Set(psCall->szFileName);
			psNode->sPlace.iLine = psCall->iLine;
			psNode->sPlace.iColumn = psCall->iColumn;
			psNode->sPlace.iLength = psCall->iLength;
			if (psRelation->asCalls.NumElements() > 1)
			{
				psNode->szDetail.Append("  ");
				psNode->szDetail.Append((uint32)psRelation->asCalls.NumElements());
				psNode->szDetail.Append(" calls");
			}
			psNode->szDetail.Append("  ");
			psNode->szDetail.Append(FindPathFileName(psCall->szFileName.Text()));
			psNode->szDetail.Append(':');
			psNode->szDetail.Append((int32)(psCall->iLine + 1));
		}
		if (bOver)
		{
			psNode->szDetail.Append("  recursive");
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The pane's tree is made from the hierarchy's rows, each open or closed
// as it is kept, with the row iSelectedData (its index plus one) selected.
// A row whose own rows haven't been looked for has one saying so under
// it, so it can be opened.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::ShowTree(Ptr<CIDEHierarchySearch> pSearch, int64 iSelectedData)
{
	Ptr<CIDEResultsPane>	pPane;
	Ptr<CTreeContainer>		pTree;
	int32					iNode;
	int64					iData;

	pPane = pSearch->mpPane;
	pTree = pPane->GetTree();
	mbShowing = true;
	pPane->BeginShow(false);
	AddTreeRows(pSearch, -1, TREE_NO_NODE);
	for (iNode = 0; iNode < pTree->NumNodes(); iNode++)
	{
		iData = pTree->GetNodeData(iNode);
		if (iData > 0)
		{
			pTree->SetExpanded(iNode, pSearch->masNodes.Get((size)iData - 1)->bExpanded);
		}
	}
	pPane->EndShow(iSelectedData);
	mbShowing = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The rows under the row iParent (-1 for the top) are added to the tree
// under its node iParentNode, each followed by its own: the tree's nodes
// are in the order they are seen, which is the order they are stepped
// through.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::AddTreeRows(Ptr<CIDEHierarchySearch> pSearch, int32 iParent, int32 iParentNode)
{
	SIDEHierarchyNode*	psNode;
	size				i;
	int32				iTreeNode;

	for (i = (size)(iParent + 1); i < pSearch->masNodes.NumElements(); i++)
	{
		psNode = pSearch->masNodes.Get(i);
		if (psNode->iParent != iParent)
		{
			continue;
		}
		iTreeNode = pSearch->mpPane->AddSymbol(iParentNode, psNode->szName.Text(), psNode->szDetail.Text(), psNode->uiKind, (int64)i + 1);
		if (psNode->bChildrenFound)
		{
			AddTreeRows(pSearch, (int32)i, iTreeNode);
		}
		else
		{
			pSearch->mpPane->AddGroup(iTreeNode, IDE_HIERARCHY_MORE, NULL);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which rows are open is taken from the tree, before it is made again.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::KeepExpanded(Ptr<CIDEHierarchySearch> pSearch)
{
	Ptr<CTreeContainer>	pTree;
	int32				iNode;
	int64				iData;

	pTree = pSearch->mpPane->GetTree();
	for (iNode = 0; iNode < pTree->NumNodes(); iNode++)
	{
		iData = pTree->GetNodeData(iNode);
		if ((iData > 0) && ((size)iData <= pSearch->masNodes.NumElements()))
		{
			pSearch->masNodes.Get((size)iData - 1)->bExpanded = pTree->IsExpanded(iNode);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The toolbar's Scope, for a Call Hierarchy's callers.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEHierarchy::CanChooseScope(void)
{
	return IsCallersMode();
}


//////////////////////////////////////////////////////////////////////////
//
// The toolbar's Scope: a menu of the scopes the callers can be kept to,
// right of its button, the one shown saying so.  This Class is there if
// the function is a class's; Directory isn't, as there is no directory
// to type.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::OpenScopeMenu(void)
{
	Ptr<CIDEHierarchySearch>	pSearch;
	Ptr<CToolbar>				pToolbar;
	Ptr<CButton>				pButton;
	EIDEScope					aeScopes[IS_Count];
	CInt32Rect					cBounds;
	SInt32Vec2					sPosition;
	CChars						szText;
	size						uiScopes;
	size						uiItems;
	size						i;

	pSearch = GetSearch();
	if (pSearch.IsNull() || !IsCallersMode())
	{
		return;
	}
	if (mpScopeMenu.IsNull())
	{
		OMallocHeld<CMenuContainer>(mpScopeMenu, mpcContent->GetWindow(), mpcContent->GetTheme());
		mpScopeMenu->GetItemClickEvent()->Add(this, &CIDEHierarchy::ScopeMenuClicked);
	}
	mpScopeMenu->RemoveAllItems();
	uiScopes = CIDEScope::ListOffered(mpcContent, aeScopes);
	uiItems = 0;
	for (i = 0; i < uiScopes; i++)
	{
		if ((aeScopes[i] != IS_Directory) && (aeScopes[i] != IS_ThisClass))
		{
			maeMenuScopes[uiItems++] = aeScopes[i];
		}
	}
	if (pSearch->mcScope.GetClass()[0] != '\0')
	{
		maeMenuScopes[uiItems++] = IS_ThisClass;
	}
	for (i = 0; i < uiItems; i++)
	{
		szText.Init(CIDEScope::GetScopeName(maeMenuScopes[i]));
		if (pSearch->mcScope.GetScope() == maeMenuScopes[i])
		{
			szText.Append("  (shown)");
		}
		mpScopeMenu->AddItem(szText.Text());
		szText.Kill();
	}

	//Right of the button whose command it is.
	pToolbar = pSearch->mpPane->GetToolbar();
	for (i = 0; i < pToolbar->NumCommandButtons(); i++)
	{
		pButton = pToolbar->GetCommandButton(i);
		if (StringCompare(pButton->GetCommand()->GetName(), "Hierarchy.Scope") == 0)
		{
			pButton->GetActualBounds(&cBounds);
			sPosition.Init(cBounds.GetRight(), cBounds.GetTop());
			mpScopeMenu->Open(sPosition, pButton, true);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A scope was chosen from the toolbar's menu: the hierarchy is made again
// in it, and new ones are made in it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::ScopeMenuClicked(CMenuItem* pcItem)
{
	Ptr<CIDEHierarchySearch>	pSearch;
	size						i;

	pSearch = GetSearch();
	for (i = 0; pSearch.IsNotNull() && (i < mpScopeMenu->NumItems()); i++)
	{
		if (&mpScopeMenu->GetItem(i) == pcItem)
		{
			meCallScope = maeMenuScopes[i];
			pSearch->mcScope.SetScope(meCallScope);
			Build(pSearch);
			ShowTree(pSearch, (int64)pSearch->miSubject + 1);
			mpcContent->GetSettings()->WriteSettings();
			return;
		}
	}
}


Ptr<CMenuContainer> CIDEHierarchy::GetScopeMenu(void) const { return mpScopeMenu; }


//////////////////////////////////////////////////////////////////////////
//
// A row of a hierarchy's tree was opened.  If its own rows haven't been
// looked for they are, at the next tick, once the tree is done with the
// press that opened it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::NodeExpanded(CTreeContainer* pcTree, int32 iNode)
{
	Ptr<CIDEHierarchySearch>	pSearch;
	int64						iData;
	size						i;

	if (mbShowing || mpTabs.IsNull() || mpExpandedPane.IsNotNull())
	{
		return;
	}
	iData = pcTree->GetNodeData(iNode);
	for (i = 0; i < mpTabs->NumSearches(); i++)
	{
		pSearch = AsIDEHierarchySearch(mpTabs->GetSearch(i));
		if ((&pSearch->mpPane->GetTree() == pcTree) && (iData > 0) && ((size)iData <= pSearch->masNodes.NumElements()) && !pSearch->masNodes.Get((size)iData - 1)->bChildrenFound)
		{
			mpExpandedPane = pSearch->mpPane;
			miExpandedData = iData;
			mpcContent->GetWindow()->Post(this, &CIDEHierarchy::ExpandPending);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Enter or a double click on a row.  A result's is the pane's (it goes
// to the row's place); on the row that stands for rows not looked for
// yet (Expand All shows them), the row it is under has them found.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::RowActivated(CListContainer* pcList)
{
	CTreeContainer*	pcTree;
	int32			iNode;

	pcTree = (CTreeContainer*)pcList;
	iNode = pcTree->GetSelectedNode();
	if ((iNode != TREE_NO_NODE) && (pcTree->GetNodeData(iNode) == 0) && (pcTree->GetNodeParent(iNode) != TREE_NO_NODE))
	{
		NodeExpanded(pcTree, pcTree->GetNodeParent(iNode));
	}
}


void CIDEHierarchy::ExpandPending(void)
{
	Ptr<CIDEHierarchySearch>	pSearch;
	Ptr<CIDEResultsPane>		pPane;
	int64						iData;

	pPane = mpExpandedPane;
	iData = miExpandedData;
	mpExpandedPane = NULL;
	miExpandedData = 0;
	if (pPane.IsNull() || mpTabs.IsNull())
	{
		return;
	}
	pSearch = AsIDEHierarchySearch(mpTabs->FindSearch(&pPane));
	if (pSearch.IsNull() || (iData <= 0) || ((size)iData > pSearch->masNodes.NumElements()) || pSearch->masNodes.Get((size)iData - 1)->bChildrenFound)
	{
		return;
	}
	KeepExpanded(pSearch);
	pSearch->masNodes.Get((size)iData - 1)->bExpanded = true;
	FindCalls(pSearch, (int32)iData - 1);
	ShowTree(pSearch, iData);
}


//////////////////////////////////////////////////////////////////////////
//
// The results' source: a row's place.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEHierarchy::GetResultLocation(CIDEResultsPane* pcPane, int64 iData, SIDELocation* psDest)
{
	Ptr<CIDEHierarchySearch>	pSearch;
	SIDEHierarchyNode*			psNode;

	pSearch = mpTabs.IsNotNull() ? AsIDEHierarchySearch(mpTabs->FindSearch(pcPane)) : Ptr<CIDEHierarchySearch>();
	if (pSearch.IsNull() || (iData <= 0) || ((size)iData > pSearch->masNodes.NumElements()))
	{
		return false;
	}
	psNode = pSearch->masNodes.Get((size)iData - 1);
	if (psNode->sPlace.szFileName.Empty())
	{
		return false;
	}
	psDest->Init(&psNode->sPlace);
	return true;
}


bool CIDEHierarchy::CanRerunResults(CIDEResultsPane* pcPane)
{
	Ptr<CIDEHierarchySearch>	pSearch;

	pSearch = mpTabs.IsNotNull() ? AsIDEHierarchySearch(mpTabs->FindSearch(pcPane)) : Ptr<CIDEHierarchySearch>();
	return pSearch.IsNotNull() && pSearch->mbShown;
}


void CIDEHierarchy::RerunResults(CIDEResultsPane* pcPane)
{
	Ptr<CIDEHierarchySearch>	pSearch;

	pSearch = mpTabs.IsNotNull() ? AsIDEHierarchySearch(mpTabs->FindSearch(pcPane)) : Ptr<CIDEHierarchySearch>();
	if (pSearch.IsNotNull() && pSearch->mbShown)
	{
		mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
		Build(pSearch);
		ShowTree(pSearch, (int64)pSearch->miSubject + 1);
	}
}


Ptr<CDockPane> CIDEHierarchy::GetSteppablePane(void) const { return mpTool; }
const char* CIDEHierarchy::GetSteppableName(void) { return "Hierarchy"; }
bool CIDEHierarchy::HasSteps(void) { return GetSearch().IsNotNull() && GetSearch()->mbShown && (GetSearch()->masNodes.NumElements() > 0); }
bool CIDEHierarchy::Step(bool bNext, bool bKeepKeys) { return GetSearch()->mpPane->Step(bNext, bKeepKeys); }


Ptr<CDockPane> CIDEHierarchy::GetTool(void) const { return mpTool; }
Ptr<CIDEResultsTabs> CIDEHierarchy::GetTabs(void) const { return mpTabs; }
Ptr<CIDEHierarchySearch> CIDEHierarchy::GetSearch(void) { return mpTabs.IsNotNull() ? AsIDEHierarchySearch(mpTabs->GetSearch()) : Ptr<CIDEHierarchySearch>(); }
Ptr<CIDEResultsPane> CIDEHierarchy::GetResultsPane(void) { return GetSearch().IsNotNull() ? GetSearch()->mpPane : Ptr<CIDEResultsPane>(); }


//////////////////////////////////////////////////////////////////////////
//
// For checking: the row named szName (as it is shown, without what is
// said after it) is opened, as its chevron's press would, and what that
// asks for is done.  False if there is no such row.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEHierarchy::ExpandRow(const char* szName)
{
	Ptr<CIDEHierarchySearch>	pSearch;
	Ptr<CTreeContainer>			pTree;
	int32						iNode;
	int64						iData;

	pSearch = GetSearch();
	if (pSearch.IsNull())
	{
		return false;
	}
	pTree = pSearch->mpPane->GetTree();
	for (iNode = 0; iNode < pTree->NumNodes(); iNode++)
	{
		iData = pTree->GetNodeData(iNode);
		if ((iData > 0) && ((size)iData <= pSearch->masNodes.NumElements()) && pSearch->masNodes.Get((size)iData - 1)->szName.Equals(szName) && !pTree->IsExpanded(iNode))
		{
			pTree->SetExpanded(iNode, true);
			ExpandPending();
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// For checking: "Hierarchy: Type: CShape (class hierarchy)" and the
// tree's rows that can be seen, each indented by its depth, the selected
// one after a '>', a closed one that has rows after a '+'.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::Print(CChars* pszDest)
{
	static const char*			aszModes[] = { "class hierarchy", "supertypes", "subtypes", "callers", "callees" };
	Ptr<CIDEHierarchySearch>	pSearch;
	Ptr<CTreeContainer>			pTree;
	CChars						szNode;
	int32						iRow;
	int32						iNode;
	int32						iDepth;

	pSearch = GetSearch();
	pszDest->Append("Hierarchy: ");
	if (pSearch.IsNull() || !pSearch->mbShown)
	{
		pszDest->Append("none\n");
		return;
	}
	pszDest->Append(pSearch->mszName);
	pszDest->Append(" (");
	pszDest->Append(aszModes[pSearch->meMode]);
	if ((pSearch->meMode == IHM_Callers) && (pSearch->mcScope.GetScope() != IS_Solution))
	{
		pszDest->Append(", ");
		pSearch->mcScope.AppendName(mpcContent, pszDest);
	}
	pszDest->Append(")\n");
	pTree = pSearch->mpPane->GetTree();
	pTree->UpdateRows();
	for (iRow = 0; iRow < pTree->NumRows(); iRow++)
	{
		iNode = pTree->GetRowNode(iRow);
		pszDest->Append((iNode == pTree->GetSelectedNode()) ? " >" : "  ");
		for (iDepth = pTree->GetNodeDepth(iNode); iDepth > 0; iDepth--)
		{
			pszDest->Append("  ");
		}
		if (pTree->HasChildren(iNode) && !pTree->IsExpanded(iNode))
		{
			pszDest->Append("+ ");
		}
		szNode.Init();
		pTree->GetNodeText(iNode, &szNode);
		pszDest->Append(szNode);
		szNode.Kill();
		pszDest->Append('\n');
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The places of every tab's rows in a renamed file are in it by its new
// name.
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::FileRenamed(const char* szFrom, const char* szTo)
{
	Ptr<CIDEHierarchySearch>	pSearch;
	size						uiSearch;
	size						i;

	for (uiSearch = 0; mpTabs.IsNotNull() && (uiSearch < mpTabs->NumSearches()); uiSearch++)
	{
		pSearch = AsIDEHierarchySearch(mpTabs->GetSearch(uiSearch));
		for (i = 0; i < pSearch->masNodes.NumElements(); i++)
		{
			RenameIDEFileName(&pSearch->masNodes.Get(i)->sPlace.szFileName, szFrom, szTo);
		}
	}
}


const char* CIDEHierarchy::GetResultsWindowName(void) { return "hierarchy"; }


//////////////////////////////////////////////////////////////////////////
//
// Its part of how the IDE was left, in the settings' file (see
// CIDESettings): its pane's, <Hierarchy NavigateWithSingleClick="true"
// .../> (CleanupPlan3 G1: it kept none).
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::ReadSettings(CMarkupTag* pcSettings)
{
	CMarkupTag*				pcTag;
	Ptr<CIDEResultsPane>	pPane;

	pcTag = pcSettings->GetTag(IDE_HIERARCHY_SETTINGS_TAG);
	pPane = GetResultsPane();
	if ((pcTag == NULL) || pPane.IsNull())
	{
		return;
	}
	CIDEScope::FindScope(pcTag->GetStringAttribute(IDE_HIERARCHY_SCOPE_ATTRIBUTE), &meCallScope);
	if (meCallScope == IS_Directory)
	{
		meCallScope = IS_Solution;
	}
	pPane->ReadSettings(pcTag);
	pPane->RefreshToolbar();
}


void CIDEHierarchy::WriteSettings(CXMLWriter* pcWriter)
{
	Ptr<CIDEResultsPane>	pPane;

	pPane = GetResultsPane();
	if (pPane.IsNull())
	{
		return;
	}
	pcWriter->Begin(IDE_HIERARCHY_SETTINGS_TAG);
	pcWriter->Attribute(IDE_HIERARCHY_SCOPE_ATTRIBUTE, CIDEScope::GetScopeName(meCallScope));
	pPane->WriteSettings(pcWriter);
	pcWriter->End();
}


//////////////////////////////////////////////////////////////////////////
//
// An edit of the open file szFile: each row's place in it moves with its
// text, so enter on a row goes where its class or call is now
// (CleanupPlan3 G1: they stayed where they were found).
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::AdjustPlaces(const char* szFile, SIDEPlaceChange* psChange)
{
	Ptr<CIDEHierarchySearch>	pSearch;
	SIDEHierarchyNode*			psNode;
	size						i;
	size						j;

	for (i = 0; mpTabs.IsNotNull() && (i < mpTabs->NumSearches()); i++)
	{
		pSearch = AsIDEHierarchySearch(mpTabs->GetSearch(i));
		for (j = 0; j < pSearch->masNodes.NumElements(); j++)
		{
			psNode = pSearch->masNodes.Get(j);
			if (psNode->sPlace.szFileName.EqualsIgnoreCase(szFile))
			{
				AdjustIDEPlace(&psNode->sPlace.iLine, &psNode->sPlace.iColumn, psChange);
			}
		}
	}
}


bool CIDEHierarchy::RerunsResults(void) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// Before its first results the pane says how to fill it, the keys of the hierarchies
// as the keymap has them now (CIDEResultsPane::UpdateEmpty shows it only
// while the tree is empty: a search always adds its title).
//
//////////////////////////////////////////////////////////////////////////
void CIDEHierarchy::GetEmptyText(CIDEResultsPane* pcPane, CChars* pszDest)
{
	const char*	aszCommands[] = { "Navigate.TypeHierarchy", "Navigate.MethodHierarchy", "Navigate.CallHierarchy" };

	AppendIDEEmptyText(mpcContent, "Show a type, method or call hierarchy", aszCommands, 3, pszDest);
}
