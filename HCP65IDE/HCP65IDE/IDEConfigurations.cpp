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
#include "BaseLib/Logger.h"
#include "BaseLib/Timer.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "SupportLib/ImageColour.h"
#include "SupportLib/ImageColourConverter.h"
#include "SupportLib/TrueTypeFont.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/Label.h"
#include "WindowLib/JewelColours.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/JewelImageGenerator.h"
#include "IDEGit.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDEConfigurations.h"


#define IDE_EDIT_CONFIGURATIONS			"Edit Configurations..."
#define IDE_EDIT_BUILD_CONFIGURATIONS	"Edit Build Configurations..."


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEConfigurations::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mszRunConfiguration.Init();
	mszConfiguration.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEConfigurations::Class(void)
{
	CIDEFeature::Class();
	U_String(mszRunConfiguration);
	U_String(mszConfiguration);
	M_Pointer(mpConfigurations);
	M_Pointer(mpPlatforms);
	M_Pointer(mpDialog);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEConfigurations::Free(void)
{
	mszConfiguration.Kill();
	mszRunConfiguration.Kill();
	if (mpConfigurations.IsNotNull())
	{
		mpConfigurations->GetSelectionEvent()->Remove(this);
	}
	if (mpPlatforms.IsNotNull())
	{
		mpPlatforms->GetSelectionEvent()->Remove(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Edit Configurations.
//
//////////////////////////////////////////////////////////////////////////
void CIDEConfigurations::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Run.EditConfigurations", IDE_EDIT_CONFIGURATIONS, "", Ptr<CImageCel>(), this, &CIDEConfigurations::RequestEditDialog);
}


//////////////////////////////////////////////////////////////////////////
//
// The workspace's configurations and platforms in the toolbar; it is
// given default run configurations if it has none.  The run configuration
// chosen stays chosen if it is still there, with its pair; otherwise the
// build configuration chosen does, as a workspace saved before there were
// run configurations remembers only that; otherwise the first run
// configuration's.  The code model is told but not indexed again.
//
//////////////////////////////////////////////////////////////////////////
void CIDEConfigurations::ShowConfigurations(void)
{
	CBuildWorkspace*	pcWorkspace;
	CRunConfiguration*	pcRun;

	pcWorkspace = mpcContent->GetWorkspace();
	pcWorkspace->AddDefaultRunConfigurations();
	pcRun = pcWorkspace->FindRunConfiguration(mszRunConfiguration.Text());
	if ((pcRun == NULL) && !mszConfiguration.Empty() && (pcWorkspace->FindAnyConfiguration(mszConfiguration.Text()) != NULL))
	{
		pcRun = pcWorkspace->FindRunConfigurationBuilding(mszConfiguration.Text());
	}
	else if (pcRun == NULL)
	{
		pcRun = pcWorkspace->GetRunConfiguration(0);
		mszConfiguration.Set(pcRun ? pcRun->GetConfiguration() : "");
	}
	else
	{
		mszConfiguration.Set(pcRun->GetConfiguration());
	}
	mszRunConfiguration.Set(pcRun ? pcRun->GetName() : "");
	if (pcWorkspace->FindAnyConfiguration(mszConfiguration.Text()) == NULL)
	{
		mszConfiguration.Set("");
	}
	SetComboBoxItems(mpConfigurations, false);
	SetComboBoxItems(mpPlatforms, true);
	if (!mszConfiguration.Empty() && (StringCompare(mszConfiguration.Text(), mpcContent->GetCodeModel()->GetConfiguration()) != 0))
	{
		mpcContent->GetCodeModel()->SetConfiguration(mszConfiguration.Text());
	}
	ShowConfiguration();
}


//////////////////////////////////////////////////////////////////////////
//
// Every solution's configurations' configuration names, or platforms, in
// pComboBox, then Edit Build Configurations while a solution is open.
//
//////////////////////////////////////////////////////////////////////////
void CIDEConfigurations::SetComboBoxItems(Ptr<CComboBox> pComboBox, bool bPlatforms)
{
	CArrayChars		aszNames;
	size			i;

	aszNames.Init();
	mpcContent->GetWorkspace()->GetConfigurationNames(&aszNames, bPlatforms);
	pComboBox->RemoveAllItems();
	for (i = 0; i < aszNames.NumElements(); i++)
	{
		pComboBox->AddItem(aszNames.GetText(i));
	}
	aszNames.Kill();
	if (mpcContent->GetSolutions()->IsSolutionOpen())
	{
		pComboBox->AddItem(IDE_EDIT_BUILD_CONFIGURATIONS);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The configuration and platform chosen in the toolbar.  If there's no
// build configuration with both, the one changed is kept: the first with
// it is chosen.  Edit Build Configurations, the last item of each, isn't
// kept: the pair before stays chosen, and the dialog is shown once the
// input has been read.
//
//////////////////////////////////////////////////////////////////////////
void CIDEConfigurations::ConfigurationChosen(void)
{
	const char*				szConfiguration;
	const char*				szPlatform;
	CBuildConfiguration*	pcCurrent;
	CBuildConfiguration*	pcChosen;

	szConfiguration = mpConfigurations->GetSelectedText();
	szPlatform = mpPlatforms->GetSelectedText();
	if ((szConfiguration == NULL) || (szPlatform == NULL))
	{
		return;
	}
	if ((StringCompare(szConfiguration, IDE_EDIT_BUILD_CONFIGURATIONS) == 0) || (StringCompare(szPlatform, IDE_EDIT_BUILD_CONFIGURATIONS) == 0))
	{
		ShowConfiguration();
		RequestBuildEditDialog();
		return;
	}
	pcCurrent = GetConfiguration();
	if ((pcCurrent != NULL) && pcCurrent->Is(szConfiguration, szPlatform))
	{
		return;
	}

	pcChosen = mpcContent->GetWorkspace()->FindAnyConfiguration(szConfiguration, szPlatform);
	if (pcChosen == NULL)
	{
		if ((pcCurrent != NULL) && pcCurrent->Is(NULL, szPlatform))
		{
			pcChosen = mpcContent->GetWorkspace()->FindAnyConfiguration(szConfiguration, NULL);
		}
		else
		{
			pcChosen = mpcContent->GetWorkspace()->FindAnyConfiguration(NULL, szPlatform);
		}
	}
	if (pcChosen != NULL)
	{
		SetConfiguration(pcChosen->GetName());
	}
	else
	{
		ShowConfiguration();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The chosen run configuration applied (CBuildWorkspace::
// ApplyRunConfiguration), its build configuration's configuration and
// platform selected in the toolbar, and its programs' line tables bind
// the source breakpoints.
//
//////////////////////////////////////////////////////////////////////////
void CIDEConfigurations::ShowConfiguration(void)
{
	CChars					szError;
	CChars					szName;
	CBuildConfiguration*	pcConfiguration;

	//How it is debugged (its card, what is loaded first) is the build configurations' to hand on from here.
	szError.Init();
	if (!mpcContent->GetWorkspace()->ApplyRunConfiguration(mpcContent->GetWorkspace()->FindRunConfiguration(mszRunConfiguration.Text()), &szError))
	{
		mpcContent->ShowStatus(szError.Text());
	}
	szError.Kill();
	pcConfiguration = mpcContent->GetWorkspace()->FindAnyConfiguration(mszConfiguration.Text());
	if (pcConfiguration == NULL)
	{
		return;
	}
	szName.Init();
	pcConfiguration->GetConfigurationName(&szName);
	SelectComboBoxItem(mpConfigurations, szName.Text());
	szName.Clear();
	pcConfiguration->GetPlatformName(&szName);
	SelectComboBoxItem(mpPlatforms, szName.Text());
	szName.Kill();
	mpcContent->GetDebugging()->ReadLineTables();
}


//////////////////////////////////////////////////////////////////////////
//
// pComboBox's item szText selected (selecting doesn't tell the listeners).
//
//////////////////////////////////////////////////////////////////////////
void CIDEConfigurations::SelectComboBoxItem(Ptr<CComboBox> pComboBox, const char* szText)
{
	size	i;

	for (i = 0; i < pComboBox->NumItems(); i++)
	{
		if (StringCompare(pComboBox->GetItemText(i), szText) == 0)
		{
			pComboBox->Select((int32)i);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The run configuration szName is chosen, and with it its build
// configuration (Choose).  False if there's no such run configuration.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEConfigurations::SetRunConfiguration(const char* szName)
{
	CRunConfiguration*	pcRun;

	pcRun = mpcContent->GetWorkspace()->FindRunConfiguration(szName);
	if (pcRun == NULL)
	{
		return false;
	}
	Choose(pcRun, pcRun->GetConfiguration());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The build configuration szConfiguration is chosen, with the run
// configuration chosen if it builds it, or else the first that does, or
// else a default one named after it (its name and nothing more, as
// AddDefaultRunConfigurations gives).  False if no solution has it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEConfigurations::SetConfiguration(const char* szConfiguration)
{
	CRunConfiguration*	pcRun;

	if (mpcContent->GetWorkspace()->FindAnyConfiguration(szConfiguration) == NULL)
	{
		return false;
	}
	pcRun = GetRunConfiguration();
	if ((pcRun == NULL) || (StringCompare(pcRun->GetConfiguration(), szConfiguration) != 0))
	{
		pcRun = mpcContent->GetWorkspace()->FindRunConfigurationBuilding(szConfiguration);
	}
	if (pcRun == NULL)
	{
		pcRun = mpcContent->GetWorkspace()->AddRunConfiguration(szConfiguration, szConfiguration);
	}
	Choose(pcRun, szConfiguration);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pcRun and the build configuration szConfiguration it builds chosen,
// and if pcRun is a shared one, the solution it is beside as the startup
// solution: it says how that solution's program is debugged
// (ConfigurationsPlan.txt question 28).  The code is parsed as that
// builds it: if it changed the solutions are indexed again and the open
// files are highlighted again.
//
//////////////////////////////////////////////////////////////////////////
void CIDEConfigurations::Choose(CRunConfiguration* pcRun, const char* szConfiguration)
{
	size	uiSolution;
	size	i;

	mszRunConfiguration.Set(pcRun ? pcRun->GetName() : "");
	mszConfiguration.Set(mpcContent->GetWorkspace()->FindAnyConfiguration(szConfiguration) ? szConfiguration : "");
	uiSolution = pcRun ? mpcContent->GetWorkspace()->FindRunConfigurationSolution(pcRun) : MAX_SIZE;
	if (uiSolution != MAX_SIZE)
	{
		mpcContent->GetSolutions()->SetStartupSolution(uiSolution);
	}
	if ((StringCompare(mpcContent->GetWorkspace()->GetConfiguration(), mszConfiguration.Text()) != 0) || (StringCompare(mpcContent->GetWorkspace()->GetRunConfigurationName(), mszRunConfiguration.Text()) != 0))
	{
		//Remembered in the workspace file for next time.
		mpcContent->GetSolutions()->WriteWorkspace();
	}
	ShowConfiguration();
	if (!mszConfiguration.Empty() && (StringCompare(mszConfiguration.Text(), mpcContent->GetCodeModel()->GetConfiguration()) != 0))
	{
		mpcContent->GetCodeModel()->SetConfiguration(mszConfiguration.Text());
		mpcContent->GetCodeModel()->StartIndexing();
		for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
		{
			mpcContent->GetDocuments()->RequestHighlight(mpcContent->GetDocuments()->GetTab(i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Edit Build Configurations, chosen in a box, runs on the next tick (its
// command is posted).
//
//////////////////////////////////////////////////////////////////////////
void CIDEConfigurations::RequestBuildEditDialog(void)
{
	mpcContent->GetCommands()->Find("Build.EditConfigurations")->Run();
}


//////////////////////////////////////////////////////////////////////////
//
// Edit Configurations waits for the next tick: a dialog can't be shown
// from an input listener (see CWindow::ShowModal).
//
//////////////////////////////////////////////////////////////////////////
void CIDEConfigurations::RequestEditDialog(void)
{
	mpcContent->GetWindow()->Post(this, &CIDEConfigurations::ShowEditDialog);
}


//////////////////////////////////////////////////////////////////////////
//
// What is edited replaces the workspace's run configurations if OK closes
// it, and the one selected in it is chosen.  Open Card File opens the
// selected one's card file instead.
//
//////////////////////////////////////////////////////////////////////////
void CIDEConfigurations::ShowEditDialog(void)
{
	CBuildWorkspace*	pcWorkspace;
	CChars				szSelected;

	if (!mpcContent->GetSolutions()->IsSolutionOpen())
	{
		return;
	}
	pcWorkspace = mpcContent->GetWorkspace();
	OMallocHeld<CIDERunConfigurationsDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), pcWorkspace, mszRunConfiguration.Text());
	if (mpcContent->GetScript()->GetVariables()->szRunEdits != NULL)
	{
		mpDialog->ApplyEdits(mpcContent->GetScript()->GetVariables()->szRunEdits);
	}
	if (mpDialog->Show())
	{
		szSelected.Init(mpDialog->GetSelectedName());
		pcWorkspace->SetRunConfigurations(mpDialog->GetEdited());
		pcWorkspace->AddDefaultRunConfigurations();
		mszRunConfiguration.Set(szSelected.Text());
		szSelected.Kill();
		ShowConfigurations();
		SetRunConfiguration(mszRunConfiguration.Text());
		mpcContent->GetSolutions()->WriteWorkspace();
	}
	else if (StringCompare(mpDialog->GetDialog()->GetClicked(), IDE_RUN_DIALOG_OPEN_CARD) == 0)
	{
		//The card's programs are edited in its file.
		szSelected.Init();
		mpDialog->GetSelectedCard(&szSelected);
		if (!szSelected.Empty())
		{
			mpcContent->GetDocuments()->OpenFile(szSelected.Text());
		}
		szSelected.Kill();
	}
	mpDialog = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The startup solution's chosen build configuration: what is debugged.
// NULL if none is chosen or the startup solution hasn't it.
//
//////////////////////////////////////////////////////////////////////////
CBuildConfiguration* CIDEConfigurations::GetConfiguration(void)
{
	return mpcContent->GetWorkspace()->FindConfiguration(mpcContent->GetWorkspace()->GetStartup(), mszConfiguration.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// The chosen build configuration's name, "" if none is chosen.
//
//////////////////////////////////////////////////////////////////////////
char* CIDEConfigurations::GetConfigurationName(void)
{
	return mszConfiguration.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if none is chosen.
//
//////////////////////////////////////////////////////////////////////////
CRunConfiguration* CIDEConfigurations::GetRunConfiguration(void)
{
	return mpcContent->GetWorkspace()->FindRunConfiguration(mszRunConfiguration.Text());
}


char* CIDEConfigurations::GetRunConfigurationName(void) { return mszRunConfiguration.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// The toolbar's combo boxes, with Visual Studio's tool tips.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComboBox> CIDEConfigurations::CreateConfigurationBox(void)
{
	OMallocHeld<CComboBox>(mpConfigurations, mpcContent->GetWindow(), mpcContent->GetTheme());
	mpConfigurations->SetAlignment(CSH_Left, CSV_Center);
	mpConfigurations->SetToolTip("Solution Configurations");
	mpConfigurations->GetSelectionEvent()->Add(this, &CIDEConfigurations::ConfigurationChosen);
	return mpConfigurations;
}


Ptr<CComboBox> CIDEConfigurations::CreatePlatformBox(void)
{
	OMallocHeld<CComboBox>(mpPlatforms, mpcContent->GetWindow(), mpcContent->GetTheme());
	mpPlatforms->SetAlignment(CSH_Left, CSV_Center);
	mpPlatforms->SetToolTip("Solution Platforms");
	mpPlatforms->GetSelectionEvent()->Add(this, &CIDEConfigurations::ConfigurationChosen);
	return mpPlatforms;
}


Ptr<CComboBox> CIDEConfigurations::GetConfigurationBox(void) const { return mpConfigurations; }
Ptr<CComboBox> CIDEConfigurations::GetPlatformBox(void) const { return mpPlatforms; }


//////////////////////////////////////////////////////////////////////////
//
// What is chosen is called this (a workspace's when it is read, empty when
// the solutions go), before the combo box shows it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEConfigurations::SetConfigurationName(const char* szName) { mszConfiguration.Set(szName); }
void CIDEConfigurations::SetRunConfigurationName(const char* szName) { mszRunConfiguration.Set(szName); }


//////////////////////////////////////////////////////////////////////////
//
// The toolbar's configuration and platform can't be chosen while
// debugging, as Visual Studio's can't (CIDEDebugging::CheckSession).
//
//////////////////////////////////////////////////////////////////////////
void CIDEConfigurations::SetRunConfigurationChoosable(bool bChoosable)
{
	if (mpConfigurations.IsNotNull())
	{
		mpConfigurations->SetEnabled(bChoosable);
		mpPlatforms->SetEnabled(bChoosable);
	}
}
bool CIDEConfigurations::HasConfiguration(void) const { return !mszConfiguration.Empty(); }
