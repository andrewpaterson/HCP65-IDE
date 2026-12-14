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
#ifndef __IDE_NEW_PROJECT_DIALOG_H__
#define __IDE_NEW_PROJECT_DIALOG_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BuildLib/ProjectTemplate.h"
#include "WindowLib/Button.h"
#include "WindowLib/CheckBox.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/FileChooser.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Label.h"
#include "WindowLib/ListContainer.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/TextArea.h"
#include "WindowLib/TextField.h"


#define IDE_NEW_PROJECT_CREATE			"Create"
#define IDE_NEW_PROJECT_YOURS			"Your templates"
#define IDE_NEW_PROJECT_GIT_CREATE		"Create Git repository"
#define IDE_NEW_PROJECT_GIT_ADD			"Add the files to Git"
#define IDE_NEW_PROJECT_DEFAULT_NAME	"Untitled"


typedef CArrayTemplate<CProjectTemplate>	CArrayIDEProjectTemplates;


//File, New, Project... (HCP65-IDE's NewProjectPlan.txt D7), as IntelliJ IDEA's New Project: the project templates on
//the left (HCP65's, then the user's under a heading), and on the right the chosen one's description, the new project's
//name and location, the folder that will be made, and the git box.  Create isn't allowed while the name or the location
//won't do (IsProjectNameUsable, IsProjectLocationUsable), and why is shown under them.  Outside a git working tree the
//box is "Create Git repository"; in one it is "Add the files to Git" (WindowLib can't hide it, as IntelliJ does).
//The dialog only chooses: CIDENewProject makes the project.
//Design page: Docs/ide/design/editing.md
class CIDENewProjectDialog : public CObject
{
CONSTRUCTABLE(CIDENewProjectDialog);
DESTRUCTABLE(CIDENewProjectDialog);
protected:
	Ptr<CDialog>				mpDialog;
	Ptr<CListContainer>			mpList;
	Ptr<CScrollPane>			mpScrollPane;
	Ptr<CTextArea>				mpDescription;  //The chosen template's description, read-only, wrapped to the dialog's width.
	Ptr<CTextField>				mpName;
	Ptr<CTextField>				mpLocation;
	Ptr<CButton>				mpChoose;
	Ptr<CLabel>					mpFolder;
	Ptr<CCheckBox>				mpGit;
	Ptr<CLabel>					mpError;
	Ptr<CFileChooser>			mpChooser;  //While the location is being chosen.
	Ptr<CImageCel>				mpFolderIcon;
	Ptr<CImageCel>				mpFileIcon;
	CArrayIDEProjectTemplates	macTemplates;  //Each template, read.
	CArrayInt					maiRows;  //Each list row's template, -1 for the heading.
	int32						miTemplate;  //-1 if there are none.
	bool						mbInRepository;  //The location is in a git working tree.
	bool						mbUpdating;

public:
	void				Init(Ptr<CWindow> pOwner, SDialogLook* psLook, CArrayChars* paszHCP65, CArrayChars* paszYours, const char* szTemplate, const char* szLocation, Ptr<CImageCel> pFolderIcon, Ptr<CImageCel> pFileIcon);
	void				Class(void) override;
	void				Free(void) override;
	bool				Save(CObjectWriter* pcFile) override;
	bool				Load(CObjectReader* pcFile) override;

	bool				Show(void);
	void				ApplyEdits(const char* szEdits);
	bool				Approve(void);
	void				PrintDescriptionRows(void);

	Ptr<CDialog>		GetDialog(void) const;
	const char*			GetTemplateDirectory(void);
	const char*			GetName(void);
	const char*			GetLocation(void);
	bool				IsGit(void);
	bool				IsInRepository(void) const;

protected:
	Ptr<CComponent>		CreateBody(void);
	void				AddTemplates(CArrayChars* paszDirectories, const char* szHeading);
	void				SelectTemplate(int32 iTemplate);
	void				SelectionChanged(void);
	void				FieldChanged(void);
	void				ChooseClicked(CButton* pcButton);
	void				ShowFolder(void);
	bool				FindProblem(CChars* pszDest);
	void				DefaultName(void);
};


#endif // __IDE_NEW_PROJECT_DIALOG_H__

