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
#include "BaseLib/TextFile.h"
#include "InspectionLib/InspectionProfile.h"
#include "IDEContent.h"
#include "IDEProfileFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfileFile::Init(CIDEContent* pcContent)
{
	CFileUtil	cFileUtil;

	mpcContent = pcContent;
	mszRoot.Init();
	mszFile.Init();
	mszText.Init();
	mbChanged = false;
	if (pcContent->GetSolutions()->IsSolutionOpen())
	{
		pcContent->GetBuilding()->FindAnalysisRoot(&mszRoot);
		if (!mszRoot.EndsWith('/') && !mszRoot.EndsWith('\\'))
		{
			mszRoot.Append('/');
		}
		mszFile.Set(mszRoot);
		mszFile.Append(INSPECTION_PROFILE_FILE);
		if (pcContent->GetDocuments()->FindTab(mszFile.Text()).IsNotNull() || cFileUtil.Exists(mszFile.Text()))
		{
			pcContent->GetDocuments()->ReadFileText(mszFile.Text(), &mszText);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfileFile::Kill(void)
{
	mszText.Kill();
	mszFile.Kill();
	mszRoot.Kill();
}
bool CIDEProfileFile::HasFile(void) { return !mszRoot.Empty(); }
bool CIDEProfileFile::IsChanged(void) { return mbChanged; }
const char* CIDEProfileFile::GetRoot(void) { return mszRoot.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// Whether this file, by itself, turns a check off.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProfileFile::IsOff(const char* szCheck)
{
	SInspectionProfileFile	sFile;
	SInspectionProfileLine*	psLine;
	bool					bOff;

	sFile.Init(mszFile.Text());
	sFile.Read(mszText.Text());
	psLine = sFile.Find(szCheck);
	bOff = psLine && (psLine->eState == IPS_Off);
	sFile.Kill();
	return bOff;
}


//////////////////////////////////////////////////////////////////////////
//
// A check turned off or on in the text read (Write writes it).
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfileFile::Set(const char* szCheck, bool bOn)
{
	CChars	szText;

	szText.Init();
	if (CInspectionProfile::SetLine(mszText.Text(), szCheck, bOn ? IPS_On : IPS_Off, &szText))
	{
		mszText.Set(szText);
		mbChanged = true;
	}
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The file written, and made if there is none.  In its editor, if it is
// open, it is one edit, and saved.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProfileFile::Write(void)
{
	Ptr<CIDEEditorTab>	pTab;
	CTextFile			cFile;
	STextRange			sRange;
	bool				bResult;

	pTab = mpcContent->GetDocuments()->FindTab(mszFile.Text());
	if (pTab.IsNotNull())
	{
		sRange.uiStart = 0;
		sRange.uiEnd = strlen(pTab->GetEditor()->GetText());
		return pTab->GetEditor()->ReplaceRanges(&sRange, 1, mszText.Text()) && mpcContent->GetDocuments()->SaveFile(pTab);
	}
	cFile.Init(mszText.Text());
	bResult = cFile.Write(mszFile.Text());
	mpcContent->GetExternalChanges()->FileWritten(mszFile.Text());
	mpcContent->GetGitStatus()->GitFileSaved(mszFile.Text());
	cFile.Kill();
	return bResult;
}
