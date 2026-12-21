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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "IDEContent.h"
#include "IDESwitcher.h"


#define IDE_SWITCHER_NOT_TOOL	-1


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDESwitcher::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	maiChoices.Init();
	mszClose.Init();
	muiCloseRow = 0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDESwitcher::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpChooser);
	U_Unknown(CArrayInt, maiChoices);
	U_String(mszClose);
	U_Size(muiCloseRow);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDESwitcher::Free(void)
{
	if (mpChooser.IsNotNull())
	{
		mpChooser->GetChosenEvent()->Remove(this);
	}
	mszClose.Kill();
	maiChoices.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Window's, with IntelliJ IDEA's keys.
//
//////////////////////////////////////////////////////////////////////////
void CIDESwitcher::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Window.Switcher", "Switcher", "Control+Tab", Ptr<CImageCel>(), this, &CIDESwitcher::ShowSwitcher);
	pCommands->Add("Window.SwitcherBackward", "Switcher Backward", "Control+Shift+Tab", Ptr<CImageCel>(), this, &CIDESwitcher::ShowSwitcherBackward);
	pCommands->Add("Window.NextTab", "Select Next Tab", "Alt+Cursor Right", Ptr<CImageCel>(), this, &CIDESwitcher::SelectNextTab)->SetEnabledCheck(this, &CIDESwitcher::HasEditor);
	pCommands->Add("Window.PreviousTab", "Select Previous Tab", "Alt+Cursor Left", Ptr<CImageCel>(), this, &CIDESwitcher::SelectPreviousTab)->SetEnabledCheck(this, &CIDESwitcher::HasEditor);
}


void CIDESwitcher::AddWindowItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddItem(mpcContent->GetCommands()->Find("Window.Switcher"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Window.NextTab"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Window.PreviousTab"));
}


bool CIDESwitcher::HasEditor(void) { return HasActiveTab(); }
bool CIDESwitcher::IsOpen(void) { return mpChooser.IsNotNull() && mpChooser->IsOpen(); }


//////////////////////////////////////////////////////////////////////////
//
// The Switcher (Control+Tab, and with Shift backwards): the open files,
// most recent first, then the tool windows.  Held (Control is down) it
// stays open with the file before this one selected (or the last row,
// backwards), each Control+Tab moving on, and letting Control go chooses.
// Not held, as a quick Control+Tab is by the time it gets here, it goes
// straight to the file before this one.  uiSelected is the row's place to
// select instead (the last, if there are fewer), MAX_SIZE for those.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESwitcher::OpenSwitcher(bool bBackward, bool bHeld, size uiSelected)
{
	Ptr<CIDERecent>		pRecent;
	Ptr<CIDEEditorTab>	pTab;
	Ptr<CDockPane>		pPane;
	SIDELocation		sLocation;
	size				i;
	size				uiFiles;
	size				uiPlaces;
	int					iLine;
	int					iColumn;
	int					iNotTool;
	int					iTool;

	if (StepSwitcher(bBackward))
	{
		return true;
	}

	if (mpChooser.IsNull())
	{
		OTMallocHeld<CIDEChooser>(mpChooser, mpcContent);
		mpChooser->GetChosenEvent()->Add(this, &CIDESwitcher::Chosen);
	}
	maiChoices.ReInit();
	mpChooser->Begin("Switcher", false, false, NULL);
	mpChooser->SetSelectName(false);
	mpChooser->SetGoesToChosen(false);
	pRecent = mpcContent->GetRecent();
	iNotTool = IDE_SWITCHER_NOT_TOOL;
	uiFiles = 0;
	for (i = 0; i < pRecent->NumFiles(); i++)
	{
		pTab = mpcContent->GetDocuments()->FindTab(pRecent->GetFile(i)->szFile.Text());
		if (pTab.IsNotNull())
		{
			iLine = 0;
			iColumn = 0;
			pTab->GetCaretPlace(&iLine, &iColumn);
			mpChooser->AddFilePlace(pTab->GetFileName(), iLine, iColumn);
			maiChoices.Add(iNotTool);
			uiFiles++;
		}
	}
	uiPlaces = uiFiles;
	for (i = 0; i < mpcContent->GetDock()->NumPanes(); i++)
	{
		pPane = mpcContent->GetDock()->GetPane(i);
		if (pPane->GetKind() == DPK_Tool)
		{
			if (uiPlaces == uiFiles)
			{
				mpChooser->AddHeading("Tool Windows");
			}
			sLocation.Init();
			mpChooser->AddPlace(pPane->GetTitle(), "", -1, &sLocation);
			sLocation.szFileName.Kill();
			iTool = (int)i;
			maiChoices.Add(iTool);
			uiPlaces++;
		}
	}
	if (uiPlaces == 0)
	{
		return false;
	}
	if (uiSelected == MAX_SIZE)
	{
		uiSelected = bBackward ? uiPlaces - 1 : ((uiFiles > 1) ? 1 : 0);
	}
	else if (uiSelected >= uiPlaces)
	{
		uiSelected = uiPlaces - 1;
	}
	if (!mpChooser->OpenAtWindowTop(uiSelected))
	{
		return false;
	}
	if (!bHeld)
	{
		return mpChooser->GetPopup()->ChooseSelected();
	}

	//Letting Control go chooses: whichever Control, heard by the list, which has the keys.  Up and Down, which the
	//list doesn't take with Control held, move as Control+Shift+Tab and Control+Tab do.
	mpChooser->GetPopup()->GetList()->AddInputAction(IAF_KeyUp, "Left Control", this, &CIDESwitcher::SwitcherReleased);
	mpChooser->GetPopup()->GetList()->AddInputAction(IAF_KeyUp, "Right Control", this, &CIDESwitcher::SwitcherReleased);
	mpChooser->GetPopup()->GetList()->AddInputAction(IAF_Chord, "Control+Cursor Up", this, &CIDESwitcher::SwitcherUp);
	mpChooser->GetPopup()->GetList()->AddInputAction(IAF_Chord, "Control+Cursor Down", this, &CIDESwitcher::SwitcherDown);

	//Delete and Backspace close the selected file, with Control held as it is and without.
	mpChooser->GetPopup()->GetList()->AddInputAction(IAF_Chord, "Control+Delete", this, &CIDESwitcher::SwitcherClose);
	mpChooser->GetPopup()->GetList()->AddInputAction(IAF_Chord, "Control+Backspace", this, &CIDESwitcher::SwitcherClose);
	mpChooser->GetPopup()->GetList()->AddInputAction(IAF_KeyDown, "Delete", this, &CIDESwitcher::SwitcherClose);
	mpChooser->GetPopup()->GetList()->AddInputAction(IAF_KeyDown, "Backspace", this, &CIDESwitcher::SwitcherClose);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Delete or Backspace in the Switcher: the selected row's file is closed
// and the Switcher is left open, the row that took its place selected.  A
// tool window's row does nothing.  The Switcher closes first and the file
// at the next tick, as its popup may be over the editor that goes; it is
// opened again then, held.  A file with changes is asked about as any
// closing is, and the Switcher isn't opened again over the question.
// False if the Switcher isn't open on a file.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESwitcher::CloseSwitcherFile(void)
{
	Ptr<CChooserPopup>	pPopup;
	SGoToItem*			psItem;

	if (!IsOpen())
	{
		return false;
	}
	pPopup = mpChooser->GetPopup();
	psItem = pPopup->GetSelectedItem();
	if ((psItem == NULL) || (psItem->uiData >= maiChoices.NumElements()) || (maiChoices.GetValue(psItem->uiData) != IDE_SWITCHER_NOT_TOOL))
	{
		return false;
	}
	mszClose.Set(mpChooser->GetPlace(psItem->uiData)->szFileName.Text());
	muiCloseRow = psItem->uiData;
	mpChooser->Close();
	mpcContent->GetWindow()->Post(this, &CIDESwitcher::CloseFileAndReopen);
	return true;
}


void CIDESwitcher::SwitcherClose(SComponentInputEvent* psEvent) { CloseSwitcherFile(); }


void CIDESwitcher::CloseFileAndReopen(void)
{
	if (mszClose.Empty())
	{
		return;
	}
	mpcContent->GetDocuments()->CloseFile(mszClose.Text());
	if (mpcContent->GetDocuments()->FindTab(mszClose.Text()).IsNull())
	{
		OpenSwitcher(false, true, muiCloseRow);
	}
	mszClose.Clear();
}


//////////////////////////////////////////////////////////////////////////
//
// The open Switcher's next row is selected, or the one before, round the
// ends and over the heading.  False if it isn't open.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESwitcher::StepSwitcher(bool bBackward)
{
	Ptr<CChooserPopup>	pPopup;
	size				i;
	int32				iRow;
	int32				iStep;

	if (!IsOpen())
	{
		return false;
	}
	pPopup = mpChooser->GetPopup();
	iStep = bBackward ? -1 : 1;
	iRow = pPopup->GetSelectedRow();
	for (i = 0; i < pPopup->NumRows(); i++)
	{
		iRow = (iRow + iStep + (int32)pPopup->NumRows()) % (int32)pPopup->NumRows();
		if (pPopup->SelectRow(iRow))
		{
			break;
		}
	}
	return true;
}


void CIDESwitcher::SwitcherUp(SComponentInputEvent* psEvent) { StepSwitcher(true); }
void CIDESwitcher::SwitcherDown(SComponentInputEvent* psEvent) { StepSwitcher(false); }


bool CIDESwitcher::ShowSwitcher(void) { return OpenSwitcher(false, mpcContent->GetWindow()->GetComponentInput()->IsControl()); }
bool CIDESwitcher::ShowSwitcherBackward(void) { return OpenSwitcher(true, mpcContent->GetWindow()->GetComponentInput()->IsControl()); }


void CIDESwitcher::SwitcherReleased(SComponentInputEvent* psEvent) { ChooseSelected(); }


//////////////////////////////////////////////////////////////////////////
//
// Control let go: the open Switcher's selected row is chosen.  False if
// it isn't open.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESwitcher::ChooseSelected(void)
{
	if (!IsOpen())
	{
		return false;
	}
	return mpChooser->GetPopup()->ChooseSelected();
}


//////////////////////////////////////////////////////////////////////////
//
// A row was chosen: its file or tool window is shown, with the keys.
//
//////////////////////////////////////////////////////////////////////////
void CIDESwitcher::Chosen(void)
{
	Ptr<CIDEEditorTab>	pTab;
	SIDELocation*		psPlace;
	int32				iChosen;
	int					iTool;

	iChosen = mpChooser->GetChosenIndex();
	if (iChosen < 0)
	{
		return;
	}
	iTool = ((size)iChosen < maiChoices.NumElements()) ? maiChoices.GetValue((size)iChosen) : IDE_SWITCHER_NOT_TOOL;
	if (iTool != IDE_SWITCHER_NOT_TOOL)
	{
		if ((size)iTool < mpcContent->GetDock()->NumPanes())
		{
			mpcContent->GetDock()->Activate(mpcContent->GetDock()->GetPane((size)iTool));
		}
		return;
	}
	psPlace = mpChooser->GetPlace((size)iChosen);
	pTab = mpcContent->GetDocuments()->FindTab(psPlace->szFileName.Text());
	if (pTab.IsNotNull())
	{
		mpcContent->GetDock()->Activate(pTab->GetDockPane());
		mpcContent->GetDocuments()->FocusActiveEditor();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Select Next Tab and Select Previous Tab (Alt+Right, Alt+Left): the
// document beside the active one in its group's tabs, round the ends.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESwitcher::StepTab(bool bNext)
{
	Ptr<CDockPane>	pActive;
	Ptr<CDockGroup>	pGroup;
	size			uiNumPanes;
	size			i;

	pActive = mpcContent->GetDock()->GetActiveDocument();
	if (pActive.IsNull() || pActive->GetGroup().IsNull())
	{
		return false;
	}
	pGroup = pActive->GetGroup();
	uiNumPanes = pGroup->NumPanes();
	for (i = 0; i < uiNumPanes; i++)
	{
		if (pGroup->GetPane(i) == pActive)
		{
			break;
		}
	}
	if ((i == uiNumPanes) || (uiNumPanes < 2))
	{
		return false;
	}
	i = bNext ? ((i + 1) % uiNumPanes) : ((i + uiNumPanes - 1) % uiNumPanes);
	mpcContent->GetDock()->Activate(pGroup->GetPane(i));
	return true;
}


bool CIDESwitcher::SelectNextTab(void) { return StepTab(true); }
bool CIDESwitcher::SelectPreviousTab(void) { return StepTab(false); }


//////////////////////////////////////////////////////////////////////////
//
// The IDE is closing: its chooser lets go of the documents (CleanupPlan3
// H5).
//
//////////////////////////////////////////////////////////////////////////
void CIDESwitcher::Detach(void)
{
	if (mpChooser.IsNotNull())
	{
		mpChooser->Detach();
	}
}

