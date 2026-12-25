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
#include "BaseLib/ArrayChars.h"
#include "BaseLib/FileUtil.h"
#include "WindowLib/FillContainer.h"
#include "IDEContent.h"
#include "IDEClaudePage.h"


#define IDE_REGISTER_CAPTION	"Register with Claude Code"
#define IDE_REGISTER_POLL		50	//Milliseconds between looks at how it is going.


//////////////////////////////////////////////////////////////////////////
//
// The page shows where Claude is started as it is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClaudePage::Init(CIDEContent* pcContent, Ptr<CDialog> pDialog)
{
	Ptr<CWindow>		pWindow;
	int32				iFolderRow;
	Ptr<CIDEAskClaude>	pAskClaude;
	SDialogLook*		psLook;
	size				i;

	PreInit();
	CSettingsPage::Init();
	mpcContent = pcContent;
	mpDialog = pDialog;
	pWindow = pDialog->GetWindow();
	psLook = pDialog->GetLook();
	pAskClaude = pcContent->GetAskClaude();

	OTMallocHeld<CComboBox>(mpDirectory, pWindow, psLook->pcTheme);
	for (i = 0; i < ICD_NumDirectories; i++)
	{
		mpDirectory->AddItem(GetIDEClaudeDirectoryText((EIDEClaudeDirectory)i));
	}
	mpDirectory->Select((int32)pAskClaude->GetDirectorySetting());
	mpDirectory->SetAlignment(CSH_Stretch, CSV_Center);
	OTMallocHeld<CTextField>(mpFolder, pWindow, psLook->pcTheme, pAskClaude->GetFolderSetting());
	mpFolder->SetAlignment(CSH_Stretch, CSV_Center);
	OTMallocHeld<CButton>(mpBrowse, pWindow, psLook->pcTheme, "...");
	mpBrowse->SetAlignment(CSH_Right, CSV_Center);
	mpBrowse->GetClickEvent()->Add(this, &CIDEClaudePage::BrowseClicked);
	mpChooser = NULL;
	OTMallocHeld<CCheckBox>(mpServe, pWindow, psLook->pcTheme, "Serve the index to Claude Code", pcContent->GetIndexServer()->IsServing());
	mpServe->SetAlignment(CSH_Left, CSV_Center);
	OTMallocHeld<CButton>(mpRegister, pWindow, psLook->pcTheme, IDE_REGISTER_CAPTION);
	mpRegister->SetAlignment(CSH_Left, CSV_Center);
	mpRegister->GetClickEvent()->Add(this, &CIDEClaudePage::RegisterClicked);

	CreateForm(mpBody, pWindow, psLook);
	mpBody->AddRow("Claude Code is started in:", mpDirectory);
	iFolderRow = mpBody->AddRow("Folder:", mpFolder);
	mpBody->AddPair(iFolderRow, NULL, mpBrowse);
	mpBody->AddRow(NULL, mpBody->CreateLabel("Folder is for \"The folder below\"; one that isn't a full path is from the startup solution's folder.", false));
	mpBody->AddRow(NULL, mpBody->CreateLabel("Wherever it is started, Claude can also work in the repositories of the open solutions' projects.", false));
	mpBody->AddRow(NULL, mpServe);
	mpBody->AddRow(NULL, mpBody->CreateLabel("Claude Code can then ask this IDE where a symbol is defined and used, while a solution is open.", false));
	mpBody->AddRow(NULL, mpRegister);
	mpBody->AddRow(NULL, mpBody->CreateLabel("The Claude tab needs nothing more.  Register it once for your sessions in a terminal to ask as well.", false));
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEClaudePage::Class(void)
{
	CSettingsPage::Class();
	U_Pointer(mpcContent);
	M_Pointer(mpDialog);
	M_Pointer(mpDirectory);
	M_Pointer(mpFolder);
	M_Pointer(mpBrowse);
	M_Pointer(mpChooser);
	M_Pointer(mpServe);
	M_Pointer(mpRegister);
	M_Pointer(mpBody);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEClaudePage::Free(void)
{
	if (mpBrowse.IsNotNull())
	{
		mpBrowse->GetClickEvent()->Remove(this);
	}
	if (mpRegister.IsNotNull())
	{
		mpRegister->GetClickEvent()->Remove(this);
	}
	CSettingsPage::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// OK: where Claude is started, the folder typed, and whether the index is
// served.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClaudePage::Keep(void)
{
	int32	iSelected;

	iSelected = mpDirectory->GetSelected();
	if ((iSelected < 0) || (iSelected >= ICD_NumDirectories))
	{
		iSelected = ICD_Solution;
	}
	mpcContent->GetAskClaude()->SetDirectorySettings((EIDEClaudeDirectory)iSelected, mpFolder->GetText());
	mpcContent->GetIndexServer()->SetServing(mpServe->IsTicked());
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE's checks' edits, as if chosen and typed (HCP65_IDE_CLAUDE_EDITS):
// "directory:Folder;folder:/home/me/Code;serve:false", the directory by its
// name in the settings file (Solution, Repository or Folder).  "register"
// clicks Register with Claude Code.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClaudePage::ApplyEdits(const char* szEdits)
{
	CArrayChars			aszEdits;
	size				i;
	char*				sz;
	const char*			szArgument;
	EIDEClaudeDirectory	eDirectory;

	aszEdits.Init();
	aszEdits.Split(szEdits, ';');
	for (i = 0; i < aszEdits.NumElements(); i++)
	{
		sz = aszEdits.GetText(i);
		if ((szArgument = FindIDEStepArgument(sz, "directory:")) != NULL)
		{
			if (FindIDEClaudeDirectory(szArgument, &eDirectory))
			{
				mpDirectory->Select((int32)eDirectory);
			}
		}
		ApplyIDETextEdit(sz, "folder:", mpFolder);
		ApplyIDETickEdit(sz, "serve:", mpServe);
		if (StringCompare(sz, "register") == 0)
		{
			mpRegister->Click();
		}
	}
	aszEdits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The button beside the folder: it is chosen at the next tick (a dialog
// can't be shown from the click).
//
//////////////////////////////////////////////////////////////////////////
void CIDEClaudePage::BrowseClicked(void)
{
	mpDialog->GetWindow()->Post(this, &CIDEClaudePage::ChooseFolder);
}


//////////////////////////////////////////////////////////////////////////
//
// A chooser of folders over the settings dialog, starting in the folder
// typed (one that isn't a full path is from the startup solution's
// folder), or the startup solution's folder if that isn't one.  The
// folder chosen goes in the field, and Claude is to be started in it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClaudePage::ChooseFolder(void)
{
	CFileUtil	cFileUtil;
	CChars		szSolution;
	CChars		szStart;
	const char*	szTyped;

	szSolution.Init();
	mpcContent->GetAskClaude()->GetSolutionDirectory(&szSolution);
	szStart.Init();
	szTyped = mpFolder->GetText();
	if ((szTyped != NULL) && (szTyped[0] != '\0'))
	{
		if (cFileUtil.IsAbsolutePath(szTyped))
		{
			szStart.Set(szTyped);
		}
		else
		{
			szStart.Set(szSolution.Text());
			cFileUtil.AppendToPath(&szStart, szTyped);
		}
	}
	if (szStart.Empty() || !cFileUtil.IsDirectory(szStart.Text()))
	{
		szStart.Set(szSolution.Text());
	}
	szSolution.Kill();

	//The chooser starts in the folder of the file it is given.
	cFileUtil.AppendToPath(&szStart, "x");
	OTMallocHeld<CFileChooser>(mpChooser, mpDialog->GetWindow(), mpcContent->GetDialogLook(), "Choose Folder", false, szStart.Text(), (SFileChooserType*)NULL, 0, mpcContent->GetFolderIcon(), mpcContent->GetFileIcon());
	szStart.Kill();
	mpChooser->SetChoosesFolder();
	if (mpChooser->Show())
	{
		mpFolder->SetText(mpChooser->GetChosen());
		mpDirectory->Select((int32)ICD_Folder);
	}
	mpChooser = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The index is registered with Claude Code, which takes a second or two: the
// button says so and can't be clicked until it has ended.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClaudePage::RegisterClicked(void)
{
	mpRegister->SetEnabled(false);
	mpRegister->SetCaption("Registering...");
	mpcContent->GetAskClaude()->RegisterIndex();
	mpDialog->GetWindow()->PostAfter(IDE_REGISTER_POLL, this, &CIDEClaudePage::PollRegistration);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEClaudePage::PollRegistration(void)
{
	if (mpcContent->GetAskClaude()->PollRegistration())
	{
		mpDialog->GetWindow()->PostAfter(IDE_REGISTER_POLL, this, &CIDEClaudePage::PollRegistration);
		return;
	}
	mpRegister->SetCaption(IDE_REGISTER_CAPTION);
	mpRegister->SetEnabled(true);
	mpcContent->GetAskClaude()->ShowRegistered(mpDialog->GetWindow());
}


const char* CIDEClaudePage::GetTitle(void) const { return "Claude"; }
Ptr<CComponent> CIDEClaudePage::GetBody(void) const { return mpBody; }
Ptr<CComponent> CIDEClaudePage::GetFirstEditor(void) const { return mpDirectory; }

