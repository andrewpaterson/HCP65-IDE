/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BuildLib

Codaphela BuildLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BuildLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BuildLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __PROJECT_TEMPLATE_H__
#define __PROJECT_TEMPLATE_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"


#define PROJECT_TEMPLATE_FILE			"Template.xml"
#define PROJECT_TEMPLATE_MAX_NAME		64


//A project template (HCP65-IDE's NewProjectPlan.txt): a folder that is a project which builds as it is, and a
//Template.xml in it saying what New Project makes of it:
//
//	<ProjectTemplate Name="Coprocessor program" Word="Squares" Open="Squares.hcp65workspace">
//		<Description>A program for a Coprocessor Board's processor, and the host that runs it.</Description>
//		<Keep>squares each value</Keep>
//	</ProjectTemplate>
//
//Make copies the folder to Location/Name (but Template.xml and what builds and the IDE leave in it: Output, Listing,
//the .hcp65user and .layout.user files).  In the copy the name replaces the word in file and folder names and in the
//text of the source, project, solution, workspace, card and run configuration files, in each of three forms (Squares
//to Mandel, squares to mandel, SQUARES to MANDEL), each only as a whole word or a whole part of an identifier
//(SSquaresJob, squares.cop, SQUARES_ID) and never in a Keep text.  Each of the template's projects (a .vcxproj's
//ProjectGuid) and solutions (a .sln's SolutionGuid) gets a new GUID, wherever it is written; another project's (one
//outside the template, as Libc65) is kept.  A relative path in a project, filters, solution, workspace, card or run
//configuration file that leads out of the template is written again to reach the same file from the copy (absolute
//if there is no relative path), so the copy builds wherever it is made.  Bytes are kept: line endings and BOMs.
//
//The copy is written into a hidden folder beside the target, Location/.Name.new, and renamed to Location/Name only
//when every file is written, so a failure leaves nothing.
//Design page: Docs/ide/design/editing.md
class CProjectTemplate
{
protected:
	CChars		mszDirectory;  //The template's folder, full.
	CChars		mszName;
	CChars		mszDescription;
	CChars		mszWord;
	CChars		mszOpen;
	CArrayChars	maszKeep;

public:
	void		Init(void);
	void		Kill(void);

	bool		Read(const char* szDirectory, CChars* pszWhyNot);
	bool		Make(const char* szName, const char* szLocation, CChars* pszOpen, CChars* pszWhyNot);

	const char*	GetDirectory(void) const;
	const char*	GetName(void) const;
	const char*	GetDescription(void) const;
	const char*	GetWord(void) const;
	const char*	GetOpen(void) const;

	void		ReplaceWord(const char* szText, const char* szName, CChars* pszDest, bool bKeep);
	void		MadeFileName(const char* szRelative, const char* szName, CChars* pszDest);

protected:
	bool		FindFiles(CArrayChars* paszRelative);
	bool		FindGuids(CArrayChars* paszRelative, CArrayChars* paszOld, CArrayChars* paszNew);
	bool		MakeFile(const char* szRelative, const char* szName, const char* szTemporary, const char* szTarget, CArrayChars* paszOldGuids, CArrayChars* paszNewGuids, CChars* pszWhyNot);
	void		ChangeText(const char* szRelative, const char* szName, const char* szTarget, CChars* pszText, CArrayChars* paszOldGuids, CArrayChars* paszNewGuids);
	void		ChangePath(const char* szPath, const char* szName, const char* szOldBase, const char* szNewBase, CChars* pszDest);
	void		GetPathBase(const char* szRelative, const char* szRoot, CChars* pszDest);
	bool		IsInTemplate(const char* szFullPath);
};


bool IsProjectNameUsable(const char* szName, CChars* pszWhyNot);
bool IsProjectLocationUsable(const char* szLocation, const char* szName, CChars* pszWhyNot);
void FindProjectTemplates(const char* szDirectory, CArrayChars* paszDirectories);
void MakeProjectGuid(CChars* pszDest);


#endif // __PROJECT_TEMPLATE_H__

