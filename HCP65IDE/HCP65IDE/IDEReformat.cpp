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
#include "BaseLib/StringHelper.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDERefactorUnit.h"
#include "IDEFileTemplates.h"
#include "IDEReformat.h"


//Reformat Code's settings (ReadSettings): <Reformat OptimiseIncludes="True"/>.
#define IDE_REFORMAT_SETTINGS_TAG		"Reformat"
#define IDE_REFORMAT_INCLUDES_ATTRIBUTE	"OptimiseIncludes"


//What the status line calls each kind of change, one of them and several.
static const char*	gaszIDEReformatChanges[CFC_NumChanges][2] =
{
	{ "line indented", "lines indented" }, { "brace moved", "braces moved" }, { "line split after a brace", "lines split after a brace" },
	{ "comma spaced", "commas spaced" }, { "keyword spaced", "keywords spaced" }, { "operator spaced", "operators spaced" },
	{ "declaration lined up", "declarations lined up" }, { "star put against its type", "stars put against their types" },
	{ "banner added", "banners added" }, { "line end trimmed", "line ends trimmed" },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEReformat::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	memset(mauiCounts, 0, sizeof(mauiCounts));
	mbOptimiseIncludes = false;
	PostInit();
}


void CIDEReformat::Class(void)
{
	CIDEFeature::Class();
	U_Data(size[CFC_NumChanges], mauiCounts);
	U_Bool(mbOptimiseIncludes);
	M_Pointer(mpDialog);
}


void CIDEReformat::Free(void) {}


//////////////////////////////////////////////////////////////////////////
//
// Reformat Code (Control+Alt+L, as IntelliJ's), Reformat File
// (Control+Alt+Shift+L, as its dialog's) and Solution Explorer's.
// Each is done at the next tick, outside the input: it can open files.
//
//////////////////////////////////////////////////////////////////////////
void CIDEReformat::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->AddPosted("Edit.ReformatCode", "Reformat Code", "Control+Alt+L", Ptr<CImageCel>(), this, &CIDEReformat::ReformatActiveFile)->SetEnabledCheck(this, &CIDEReformat::CanReformatActiveFile);
	pCommands->AddPosted("Edit.ReformatFile", "Reformat File...", "Control+Alt+Shift+L", Ptr<CImageCel>(), this, &CIDEReformat::ShowReformatFile)->SetEnabledCheck(this, &CIDEReformat::CanReformatActiveFile);
	pCommands->AddPosted("Explorer.ReformatCode", "Reformat Code", "", Ptr<CImageCel>(), this, &CIDEReformat::ExplorerReformatQueued)->SetEnabledCheck(this, &CIDEReformat::CanReformatExplorerSelection);
}


void CIDEReformat::AddEditItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddItem(mpcContent->GetCommands()->Find("Edit.ReformatCode"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Edit.ReformatFile"));
}


void CIDEReformat::ExplorerReformatQueued(void) { ReformatExplorerSelection(); }


//////////////////////////////////////////////////////////////////////////
//
// Whether a file is one Reformat Code lays out: C or C++, a source file
// or a header.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEReformat::IsReformatted(const char* szFileName)
{
	ESourceFileKind	eType;

	eType = FindSourceFileKind(szFileName);
	return eType != SFK_Other;
}


bool CIDEReformat::CanReformatActiveFile(void)
{
	return HasActiveTab() && IsReformatted(mpcContent->GetDocuments()->GetActiveTab()->GetFileName());
}


//////////////////////////////////////////////////////////////////////////
//
// The banner a function with no comment gets is the Definition Banner
// template's; the house's if the template has an error.
//
//////////////////////////////////////////////////////////////////////////
void CIDEReformat::SetBanner(CCodeFormatter* pcFormatter)
{
	CChars	szBanner;

	szBanner.Init();
	if (mpcContent->GetFileTemplates()->ApplyCode(IDE_TEMPLATE_DEFINITION_BANNER, &szBanner, NULL) && !szBanner.Empty())
	{
		pcFormatter->SetBanner(szBanner.Text());
	}
	szBanner.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The formatter's edits of a file added to pcEdits, those in [uiFrom,
// uiTo) of its text (MAX_SIZE: to its end), and counted.  The file's
// editor is opened, not shown, if it isn't open.  pcFormatted, if given,
// has formatted szFormatted already: it is used if that is the text
// (before, each changed file was formatted twice).  False if nothing of
// it changes.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEReformat::AddFileEdits(CIDEFileEdits* pcEdits, const char* szFileName, size uiFrom, size uiTo, CCodeFormatter* pcFormatted, const char* szFormatted)
{
	CCodeFormatter	cOwn;
	CCodeFormatter*	pcFormatter;
	CIDETextEdits*	pcFileEdits;
	SCodeEdit*		psEdit;
	CChars			szText;
	const char*		szSource;
	size			i;
	size			uiAdded;

	szSource = pcEdits->GetText(szFileName);
	if (szSource == NULL)
	{
		return false;
	}
	cOwn.Init();
	pcFormatter = &cOwn;
	if (pcFormatted && szFormatted && (StringCompare(szFormatted, szSource) == 0))
	{
		pcFormatter = pcFormatted;
	}
	else
	{
		SetBanner(&cOwn);
		cOwn.Format(szSource, FindSourceFileKind(szFileName) != SFK_Header);
	}
	uiAdded = 0;
	pcFileEdits = NULL;
	for (i = 0; i < pcFormatter->NumEdits(); i++)
	{
		psEdit = pcFormatter->GetEdit(i);
		if ((psEdit->uiStart >= uiFrom) && (psEdit->uiEnd <= uiTo))
		{
			if (pcFileEdits == NULL)
			{
				pcFileEdits = pcEdits->GetEdits(szFileName);
			}
			szText.Init();
			szText.Append(pcFormatter->GetEditText(psEdit), psEdit->uiLength);
			pcFileEdits->Replace(psEdit->uiStart, psEdit->uiEnd, szText.Text());
			szText.Kill();
			uiAdded++;
		}
	}
	if ((uiAdded == pcFormatter->NumEdits()) || (uiAdded == 0))
	{
		for (i = 0; (i < CFC_NumChanges) && (uiAdded > 0); i++)
		{
			mauiCounts[i] += pcFormatter->GetCount((ECodeFormatChange)i);
		}
	}
	cOwn.Kill();
	return uiAdded > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// What was changed, for the status line: "3 lines indented, 1 banner
// added".  Nothing for a selection's, which aren't counted by kind.
//
//////////////////////////////////////////////////////////////////////////
void CIDEReformat::AppendCounts(CChars* pszDest)
{
	size	i;
	bool	bFirst;

	bFirst = true;
	for (i = 0; i < CFC_NumChanges; i++)
	{
		if (mauiCounts[i] > 0)
		{
			pszDest->Append(bFirst ? ": " : ", ");
			pszDest->Append((uint64)mauiCounts[i]);
			pszDest->Append(' ');
			pszDest->Append(gaszIDEReformatChanges[i][(mauiCounts[i] == 1) ? 0 : 1]);
			bFirst = false;
		}
	}
	pszDest->Append('.');
}


//////////////////////////////////////////////////////////////////////////
//
// Reformat Code: the active file, or the lines its selection is on, laid
// out in the house style as one undo.  False if it isn't C or C++ or it
// is in the style already; the status line says which.  With Reformat
// File's tick its #includes are optimised first, in the same undo, unless
// lines are selected.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEReformat::ReformatActiveFile(void)
{
	Ptr<CIDEEditorTab>	pTab;
	Ptr<CTextArea>		pEditor;
	CIDEFileEdits		cEdits;
	CChars				szStatus;
	size				uiStart;
	size				uiEnd;
	bool				bSelection;
	bool				bChanged;
	bool				bOptimised;

	if (!CanReformatActiveFile())
	{
		mpcContent->ShowStatus("Reformat Code lays out C and C++: open a source file or a header.");
		return false;
	}
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	pEditor = pTab->GetEditor();
	bSelection = pEditor->GetSelection(&uiStart, &uiEnd);
	if (bSelection)
	{
		//The lines the selection is on, whole.
		uiStart = pEditor->GetLineStart(pEditor->FindLine(uiStart));
		uiEnd = pEditor->GetLineEnd(pEditor->FindLine((uiEnd > uiStart) ? uiEnd - 1 : uiEnd));
	}
	else
	{
		uiStart = 0;
		uiEnd = MAX_SIZE;
	}

	mpcContent->GetEdit()->BeginUndoGroup();
	bOptimised = mbOptimiseIncludes && !bSelection && OptimiseIncludes(pTab->GetFileName());
	memset(mauiCounts, 0, sizeof(mauiCounts));
	cEdits.Init(mpcContent);
	bChanged = AddFileEdits(&cEdits, pTab->GetFileName(), uiStart, uiEnd);
	if (bChanged)
	{
		cEdits.Apply();
	}
	cEdits.Kill();
	mpcContent->GetEdit()->EndUndoGroup();

	szStatus.Init(bChanged ? "Reformatted " : "");
	szStatus.Append(bSelection ? "the selected lines of " : "");
	szStatus.Append(FindPathFileName(pTab->GetFileName()));
	if (bChanged)
	{
		AppendCounts(&szStatus);
	}
	else
	{
		szStatus.Append(bSelection ? ": they are in the house style already." : " is in the house style already.");
	}
	szStatus.Append(bOptimised ? "  Its #includes were optimised." : "");
	mpcContent->ShowStatus(szStatus.Text());
	szStatus.Kill();
	return bChanged || bOptimised;
}


//////////////////////////////////////////////////////////////////////////
//
// Optimise #includes on a file, as its own command does it.  False if
// there was nothing to do, or the file can't be read as a project
// compiles it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEReformat::OptimiseIncludes(const char* szFileName)
{
	SIDEIncludePlan	sPlan;
	bool			bResult;

	sPlan.Init();
	bResult = mpcContent->GetIncludes()->FindFilePlan(szFileName, &sPlan) && mpcContent->GetIncludes()->Optimise(&sPlan);
	sPlan.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Reformat File: IntelliJ's dialog of the same name, with its Optimize
// imports tick.  Run keeps the tick and reformats the active file.
//
//////////////////////////////////////////////////////////////////////////
void CIDEReformat::ShowReformatFile(void)
{
	Ptr<CCheckBox>	pIncludes;
	CChars			szTitle;
	bool			bRun;

	if (!CanReformatActiveFile() || mpDialog.IsNotNull())
	{
		return;
	}
	szTitle.Init("Reformat File: ");
	szTitle.Append(FindPathFileName(mpcContent->GetDocuments()->GetActiveTab()->GetFileName()));
	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), szTitle.Text());
	szTitle.Kill();
	pIncludes = mpDialog->AddCheckBox("Optimise #includes", mbOptimiseIncludes);
	mpDialog->SetOKCaption("Run");
	bRun = mpDialog->Show(400);
	if (bRun)
	{
		mbOptimiseIncludes = pIncludes->IsTicked();
	}
	pIncludes = NULL;
	mpDialog = NULL;
	if (bRun)
	{
		ReformatActiveFile();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Reformat File's tick, in the settings' file (see CIDESettings).
//
//////////////////////////////////////////////////////////////////////////
void CIDEReformat::ReadSettings(CMarkupTag* pcSettings)
{
	CMarkupTag*	pcTag;

	pcTag = pcSettings->GetTag(IDE_REFORMAT_SETTINGS_TAG);
	if (pcTag)
	{
		pcTag->GetBoolAttribute(IDE_REFORMAT_INCLUDES_ATTRIBUTE, &mbOptimiseIncludes);
	}
}


void CIDEReformat::WriteSettings(CXMLWriter* pcWriter)
{
	pcWriter->Begin(IDE_REFORMAT_SETTINGS_TAG);
	pcWriter->Attribute(IDE_REFORMAT_INCLUDES_ATTRIBUTE, mbOptimiseIncludes);
	pcWriter->End();
}


//////////////////////////////////////////////////////////////////////////
//
// The files Reformat Code lays out under a node of Solution Explorer's
// tree: the node's own, or those of everything in it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEReformat::FindExplorerFiles(int32 iNode, CArrayChars* paszFiles)
{
	Ptr<CTreeContainer>	pTree;
	CChars				szFile;
	int32				iChild;

	pTree = mpcContent->GetSolutions()->GetExplorer()->GetTree();
	szFile.Init();
	if (mpcContent->GetSolutions()->GetExplorer()->GetNodeFilePath(iNode, &szFile) && IsReformatted(szFile.Text()) && (paszFiles->GetIndex(szFile.Text()) == ARRAY_ELEMENT_NOT_FOUND))
	{
		paszFiles->Add(szFile.Text());
	}
	szFile.Kill();
	for (iChild = pTree->GetFirstChild(iNode); iChild != TREE_NO_NODE; iChild = pTree->GetNextSibling(iChild))
	{
		FindExplorerFiles(iChild, paszFiles);
	}
}


bool CIDEReformat::CanReformatExplorerSelection(void)
{
	return mpcContent->GetSolutions()->GetExplorer()->IsCodeSelected();
}


//////////////////////////////////////////////////////////////////////////
//
// Solution Explorer's Reformat Code: the selected file, or every C and
// C++ file of the selected folder, project or solution, laid out as one
// undo.  A file that changes is opened, not shown, and left changed.
// How many files changed; the status line says, and what was changed.
//
//////////////////////////////////////////////////////////////////////////
size CIDEReformat::ReformatExplorerSelection(void)
{
	CCodeFormatter		cFormatter;
	CIDEFileEdits		cEdits;
	CArrayChars			aszFiles;
	CTextFile			cFile;
	CChars				szStatus;
	CChars				szFormatted;  //The text cFormatter formatted.
	const char*			szText;
	size				uiLength;
	size				uiChanged;
	size				i;
	bool				bChanges;

	aszFiles.Init();
	if (CanReformatExplorerSelection())
	{
		FindExplorerFiles(mpcContent->GetSolutions()->GetExplorer()->GetTree()->GetSelectedNode(), &aszFiles);
	}
	if (aszFiles.NumElements() == 0)
	{
		aszFiles.Kill();
		mpcContent->ShowStatus("Reformat Code lays out C and C++: select a source file or a header, or a folder or project that has some.");
		return 0;
	}

	memset(mauiCounts, 0, sizeof(mauiCounts));
	uiChanged = 0;
	cEdits.Init(mpcContent);
	for (i = 0; i < aszFiles.NumElements(); i++)
	{
		//A file is opened only if it changes: its text is read first, as its editor has it or from the disk.
		cFile.Init();
		cFormatter.Init();
		szFormatted.Init();
		bChanges = false;
		if (mpcContent->GetDocuments()->GetFileText(aszFiles.GetText(i), &cFile, &szText, &uiLength))
		{
			SetBanner(&cFormatter);
			cFormatter.Format(szText, FindSourceFileKind(aszFiles.GetText(i)) != SFK_Header);
			bChanges = cFormatter.IsChanged();
			szFormatted.Set(szText);
		}
		cFile.Kill();
		if (bChanges && AddFileEdits(&cEdits, aszFiles.GetText(i), 0, MAX_SIZE, &cFormatter, szFormatted.Text()))
		{
			uiChanged++;
		}
		szFormatted.Kill();
		cFormatter.Kill();
	}
	if (uiChanged > 0)
	{
		cEdits.Apply();
	}
	cEdits.Kill();

	szStatus.Init();
	if (uiChanged == 0)
	{
		szStatus.Append((aszFiles.NumElements() == 1) ? FindPathFileName(aszFiles.GetText(0)) : "Every file there");
		szStatus.Append(" is in the house style already.");
	}
	else
	{
		szStatus.Append("Reformatted ");
		if (aszFiles.NumElements() == 1)
		{
			szStatus.Append(FindPathFileName(aszFiles.GetText(0)));
		}
		else
		{
			szStatus.Append((uint64)uiChanged)->Append(" of ")->Append((uint64)aszFiles.NumElements())->Append(" files");
		}
		AppendCounts(&szStatus);
		szStatus.Append("  Save All keeps them.");
	}
	mpcContent->ShowStatus(szStatus.Text());
	szStatus.Kill();
	aszFiles.Kill();
	return uiChanged;
}

