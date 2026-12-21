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
#ifndef __IDE_NEW_PROJECT_H__
#define __IDE_NEW_PROJECT_H__
#include "BaseLib/Chars.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/CommandSet.h"
#include "IDEFeature.h"
#include "IDENewProjectDialog.h"


class CMarkupTag;
class CXMLWriter;


#define IDE_NEW_PROJECT_SETTINGS_TAG		"NewProject"
#define IDE_NEW_PROJECT_TEMPLATE_ATTRIBUTE	"Template"
#define IDE_NEW_PROJECT_LOCATION_ATTRIBUTE	"Location"
#define IDE_NEW_PROJECT_USER_TEMPLATES		"projectTemplates"  //The user's own, beside their settings file (Q3).
#define IDE_NEW_PROJECT_GITIGNORE			"Output/\nListing/\n*.hcp65user\n*.layout.user\n"


//File, New, Project...: a project made from a template (BuildLib's CProjectTemplate)
//chosen in its dialog (CIDENewProjectDialog), and opened in place of the open workspace (Q4).  The templates are
//HCP65's (HCP65/Templates, beside the IDE's checkout) and the user's (projectTemplates beside their settings file).  In
//a git working tree the made folder is staged; outside one, with the box ticked, it becomes a repository of its own
//with a .gitignore, its files staged (Q7).  The template chosen and the location are kept in the user's settings; the
//first location is the folder holding the checkouts (Q8).
//Design page: Docs/ide/design/editing.md
class CIDENewProject : public CIDEFeature
{
CONSTRUCTABLE(CIDENewProject);
DESTRUCTABLE(CIDENewProject);
protected:
	Ptr<CIDENewProjectDialog>	mpDialog;  //While it's shown.
	CArrayChars					maszTemplatesDirectories;  //Those the IDE comes with: HCP65's, SFT65's.
	CChars						mszTemplate;  //The template's folder chosen last.
	CChars						mszLocation;  //The location chosen last, or the default.
	CChars						mszDrawnEdits;  //For checking, the dialog's edits from a size: on, run once it is drawn.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;
	void	AddCommands(Ptr<CCommandSet> pCommands);
	void	AddTemplatesDirectory(const char* szDirectory);
	void	SetDefaultLocation(const char* szLocation);
	void	ReadSettings(CMarkupTag* pcSettings);
	void	WriteSettings(CXMLWriter* pcWriter);
	void	RequestDialog(void);
	bool	Create(const char* szTemplateDirectory, const char* szName, const char* szLocation, bool bGit, CChars* pszOpen, CChars* pszWhyNot);
	void	FindTemplates(CArrayChars* paszHCP65, CArrayChars* paszYours);

protected:
	void	ShowDialog(void);
	void	ApplyEdits(const char* szEdits);
	void	DialogDrawn(void);
	bool	AddToGit(const char* szFolder, bool bGit, CChars* pszWhyNot);
};


#endif // __IDE_NEW_PROJECT_H__

