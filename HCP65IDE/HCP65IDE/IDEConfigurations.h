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
#ifndef __IDE_CONFIGURATIONS_H__
#define __IDE_CONFIGURATIONS_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/CommandSet.h"
#include "BaseLib/Chars.h"
#include "BuildLib/BuildConfiguration.h"
#include "BuildLib/RunConfiguration.h"
#include "IDERunConfigurationsDialog.h"


class CIDEContent;


//The toolbar's configuration and platform, in two combo boxes as Visual Studio has them, each ending in Edit Build
//Configurations (Visual Studio's Configuration Manager).  The pair chosen is the build configuration built and
//debugged, each solution's of that name, and the code model parses as its solution configuration.  How it runs is
//the run configuration (CRunConfiguration) that builds it, the first in Edit Configurations' list, or a default one
//named after it if none does.  Choosing a run configuration (Edit Configurations' OK) chooses its pair.
class CIDEConfigurations : public CIDEFeature
{
friend class CIDEScript;
CONSTRUCTABLE(CIDEConfigurations);
DESTRUCTABLE(CIDEConfigurations);
protected:
	CChars						mszRunConfiguration;	//The chosen run configuration's name; empty if none.
	CChars						mszConfiguration;	//The name of the build configuration chosen ("Release|HCP65C816"); empty if none has it.
	Ptr<CComboBox>				mpConfigurations;	//Each solution configuration's configuration ("Release"), then Edit Build Configurations.
	Ptr<CComboBox>				mpPlatforms;		//Each platform ("HCP65C816"), then Edit Build Configurations.
	Ptr<CIDERunConfigurationsDialog>	mpDialog;  //While it's shown.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void				AddCommands(Ptr<CCommandSet> pCommands);
	Ptr<CComboBox>		CreateConfigurationBox(void);
	Ptr<CComboBox>		CreatePlatformBox(void);
	Ptr<CComboBox>		GetConfigurationBox(void) const;
	Ptr<CComboBox>		GetPlatformBox(void) const;
	bool			SetRunConfiguration(const char* szName);
	CRunConfiguration*	GetRunConfiguration(void);
	char*			GetRunConfigurationName(void);
	void			SetRunConfigurationName(const char* szName);
	void			SetRunConfigurationChoosable(bool bChoosable);
	bool			SetConfiguration(const char* szConfiguration);
	CBuildConfiguration*	GetConfiguration(void);
	char*			GetConfigurationName(void);
	void			SetConfigurationName(const char* szName);
	bool			HasConfiguration(void) const;
	void				ShowConfigurations(void);

protected:
	void			ConfigurationChosen(void);
	void			Choose(CRunConfiguration* pcRun, const char* szConfiguration);
	void			SetComboBoxItems(Ptr<CComboBox> pComboBox, bool bPlatforms);
	void			SelectComboBoxItem(Ptr<CComboBox> pComboBox, const char* szText);
	void			ShowConfiguration(void);
	void			RequestBuildEditDialog(void);
	void			RequestEditDialog(void);
	void			ShowEditDialog(void);
};


#endif // __IDE_CONFIGURATIONS_H__

