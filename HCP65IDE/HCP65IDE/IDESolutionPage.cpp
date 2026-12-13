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
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BuildLib/BuildWorkspace.h"
#include "IndexLib/SolutionSettings.h"
#include "IDEContent.h"
#include "IDEText.h"
#include "IDESolutionPage.h"


//////////////////////////////////////////////////////////////////////////
//
// The page shows the open solutions' settings as their .hcp65solution
// files have them, the startup solution's first.
//
//////////////////////////////////////////////////////////////////////////
void CIDESolutionPage::Init(CIDEContent* pcContent, Ptr<CDialog> pDialog)
{
	Ptr<CWindow>		pWindow;
	SDialogLook*		psLook;
	CBuildWorkspace*	pcWorkspace;
	SSolutionSettings	sSettings;
	CChars				szName;
	size				uiStartup;
	size				uiNumSolutions;
	size				uiSolution;
	size				i;

	PreInit();
	CSettingsPage::Init();
	mpcContent = pcContent;
	mpDialog = pDialog;
	pWindow = pDialog->GetWindow();
	psLook = pDialog->GetLook();
	maiSolutions.Init();
	maszTestData.Init();
	maszExported.Init();
	maszNeeded.Init();
	maszWasTestData.Init();
	maszWasExported.Init();
	maszWasNeeded.Init();
	miShown = -1;

	OMallocHeld<CComboBox>(mpSolution, pWindow, psLook->pcTheme);
	mpSolution->SetAlignment(CSH_Left, CSV_Center);
	pcWorkspace = pcContent->GetWorkspace();
	uiNumSolutions = pcWorkspace ? pcWorkspace->NumSolutions() : 0;
	uiStartup = pcWorkspace ? pcWorkspace->GetStartup() : MAX_SIZE;
	sSettings.Init();
	for (i = 0; i < uiNumSolutions; i++)
	{
		//The startup solution first, then the others as the workspace has them.
		if (uiStartup >= uiNumSolutions)
		{
			uiSolution = i;
		}
		else if (i == 0)
		{
			uiSolution = uiStartup;
		}
		else
		{
			uiSolution = (i <= uiStartup) ? i - 1 : i;
		}
		sSettings.Read(pcWorkspace->GetSolution(uiSolution)->mszFile.Text());
		maiSolutions.Add((int)uiSolution);
		maszTestData.Add(sSettings.szTestData.Text());
		maszExported.Add(sSettings.szExported.Text());
		maszWasTestData.Add(sSettings.szTestData.Text());
		maszWasExported.Add(sSettings.szExported.Text());
		maszNeeded.Add(sSettings.szNeeded.Text());
		maszWasNeeded.Add(sSettings.szNeeded.Text());
		szName.Init(FindPathFileName(pcWorkspace->GetSolution(uiSolution)->mszFile.Text()));
		mpSolution->AddItem(szName.Text());
		szName.Kill();
	}
	sSettings.Kill();

	OMallocHeld<CTextField>(mpTestData, pWindow, psLook->pcTheme, "");
	mpTestData->SetAlignment(CSH_Stretch, CSV_Center);
	OMallocHeld<CTextField>(mpExported, pWindow, psLook->pcTheme, "");
	mpExported->SetAlignment(CSH_Stretch, CSV_Center);
	OMallocHeld<CTextField>(mpNeeded, pWindow, psLook->pcTheme, "");
	mpNeeded->SetAlignment(CSH_Stretch, CSV_Center);
	if (maiSolutions.NumElements() > 0)
	{
		mpSolution->Select(0);
		miShown = 0;
		ShowFields();
	}
	else
	{
		mpSolution->SetEnabled(false);
	}

	OMallocHeld<CForm>(mpBody, pWindow, psLook);
	mpBody->SetRowGap(SETTINGS_PAGE_ROW_GAP);
	mpBody->AddRow("Solution:", mpSolution);
	mpBody->AddRow(NULL, mpBody->CreateLabel("Files, ; between, relative to the solution's folder (*, ?, a folder ending in /):", true));
	mpBody->AddRow("Test data, left as it is:", mpTestData);
	mpBody->AddRow("Exported headers:", mpExported);
	mpBody->AddRow(NULL, mpBody->CreateLabel("An exported header's #includes are what it gives the files that #include it.", true));
	mpBody->AddRow("#includes found needed:", mpNeeded);
	mpBody->AddRow(NULL, mpBody->CreateLabel("File>Include, ; between: what Optimise #includes found a file doesn't compile without, and writes itself.", true));
	mpSolution->GetSelectionEvent()->Add(this, &CIDESolutionPage::SolutionChanged);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDESolutionPage::Class(void)
{
	CSettingsPage::Class();
	U_Pointer(mpcContent);
	M_Pointer(mpDialog);
	M_Pointer(mpSolution);
	M_Pointer(mpTestData);
	M_Pointer(mpExported);
	M_Pointer(mpNeeded);
	M_Pointer(mpBody);
	U_Unknown(CArrayInt, maiSolutions);
	U_Unknown(CArrayChars, maszTestData);
	U_Unknown(CArrayChars, maszExported);
	U_Unknown(CArrayChars, maszNeeded);
	U_Unknown(CArrayChars, maszWasTestData);
	U_Unknown(CArrayChars, maszWasExported);
	U_Unknown(CArrayChars, maszWasNeeded);
	U_Int32(miShown);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running so the page
// takes itself off the drop-down still here.
//
//////////////////////////////////////////////////////////////////////////
void CIDESolutionPage::Free(void)
{
	if (mpSolution.IsNotNull())
	{
		mpSolution->GetSelectionEvent()->Remove(this);
	}
	maszWasNeeded.Kill();
	maszWasExported.Kill();
	maszWasTestData.Kill();
	maszNeeded.Kill();
	maszExported.Kill();
	maszTestData.Kill();
	maiSolutions.Kill();
	CSettingsPage::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// Another solution chosen: the fields' text kept for the one they showed,
// and the chosen one's shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDESolutionPage::SolutionChanged(void)
{
	TakeFields();
	miShown = mpSolution->GetSelected();
	ShowFields();
}


void CIDESolutionPage::TakeFields(void)
{
	if ((miShown >= 0) && ((size)miShown < maiSolutions.NumElements()))
	{
		maszTestData.Get((size)miShown)->Set(mpTestData->GetText());
		maszExported.Get((size)miShown)->Set(mpExported->GetText());
		maszNeeded.Get((size)miShown)->Set(mpNeeded->GetText());
	}
}


void CIDESolutionPage::ShowFields(void)
{
	if ((miShown >= 0) && ((size)miShown < maiSolutions.NumElements()))
	{
		mpTestData->SetText(maszTestData.GetText((size)miShown));
		mpExported->SetText(maszExported.GetText((size)miShown));
		mpNeeded->SetText(maszNeeded.GetText((size)miShown));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// OK: each solution whose settings changed has its .hcp65solution
// written.
//
//////////////////////////////////////////////////////////////////////////
void CIDESolutionPage::Keep(void)
{
	SSolutionSettings	sSettings;
	CBuildWorkspace*	pcWorkspace;
	const char*			szSolutionFile;
	CChars				szStatus;
	size				i;

	TakeFields();
	pcWorkspace = mpcContent->GetWorkspace();
	for (i = 0; i < maiSolutions.NumElements(); i++)
	{
		if (maszTestData.Get(i)->Equals(maszWasTestData.Get(i)) && maszExported.Get(i)->Equals(maszWasExported.Get(i)) && maszNeeded.Get(i)->Equals(maszWasNeeded.Get(i)))
		{
			continue;
		}
		szSolutionFile = pcWorkspace->GetSolution((size)maiSolutions.GetValue(i))->mszFile.Text();
		sSettings.Init();
		sSettings.Read(szSolutionFile);
		sSettings.szTestData.Set(maszTestData.Get(i));
		sSettings.szTestData.StripWhitespace();
		sSettings.szExported.Set(maszExported.Get(i));
		sSettings.szExported.StripWhitespace();
		sSettings.szNeeded.Set(maszNeeded.Get(i));
		sSettings.szNeeded.StripWhitespace();
		szStatus.Init(FindPathFileName(szSolutionFile));
		if (sSettings.Write(szSolutionFile))
		{
			maszWasTestData.Get(i)->Set(maszTestData.Get(i));
			maszWasExported.Get(i)->Set(maszExported.Get(i));
			maszWasNeeded.Get(i)->Set(maszNeeded.Get(i));
			szStatus.Append("'s settings are saved in its .hcp65solution.");
		}
		else
		{
			szStatus.Append("'s settings couldn't be saved: its .hcp65solution couldn't be written.");
		}
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
		sSettings.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE's checks' edits, as if typed (HCP65_IDE_SOLUTION_EDITS), in
// order: "solution:IncludeFaults.sln;testdata:Sample*.cpp;exported:Rack.h;
// needed:Sink.cpp>Units.h".  solution: chooses the drop-down's item of
// that name.  A list's ; is written , here.
//
//////////////////////////////////////////////////////////////////////////
void CIDESolutionPage::ApplyEdits(const char* szEdits)
{
	CArrayChars	aszEdits;
	CChars		szList;
	size		i;
	size		j;
	const char*	szArgument;

	aszEdits.Init();
	aszEdits.Split(szEdits, ';');
	for (i = 0; i < aszEdits.NumElements(); i++)
	{
		if ((szArgument = FindIDEStepArgument(aszEdits.GetText(i), "solution:")) != NULL)
		{
			for (j = 0; j < mpSolution->NumItems(); j++)
			{
				if (StringInsensitiveCompare(mpSolution->GetItemText(j), szArgument) == 0)
				{
					mpSolution->Select((int32)j);
					SolutionChanged();
				}
			}
		}
		else if ((szArgument = FindIDEStepArgument(aszEdits.GetText(i), "testdata:")) != NULL)
		{
			szList.Init(szArgument);
			szList.Replace(',', ';');
			mpTestData->SetText(szList.Text());
			szList.Kill();
		}
		else if ((szArgument = FindIDEStepArgument(aszEdits.GetText(i), "exported:")) != NULL)
		{
			szList.Init(szArgument);
			szList.Replace(',', ';');
			mpExported->SetText(szList.Text());
			szList.Kill();
		}
		else if ((szArgument = FindIDEStepArgument(aszEdits.GetText(i), "needed:")) != NULL)
		{
			szList.Init(szArgument);
			szList.Replace(',', ';');
			mpNeeded->SetText(szList.Text());
			szList.Kill();
		}
	}
	aszEdits.Kill();
}


bool CIDESolutionPage::Save(CObjectWriter* pcFile) { return false; }
bool CIDESolutionPage::Load(CObjectReader* pcFile) { return false; }
const char* CIDESolutionPage::GetTitle(void) const { return "Solution"; }
Ptr<CComponent> CIDESolutionPage::GetBody(void) const { return mpBody; }
Ptr<CComponent> CIDESolutionPage::GetFirstEditor(void) const { return mpSolution; }
