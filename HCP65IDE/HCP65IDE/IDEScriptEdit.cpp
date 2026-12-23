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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Timer.h"
#include "StandardLib/ClassDefines.h"
#include "SupportLib/PNGWriter.h"
#include "WindowLib/CompletionField.h"
#include "WindowLib/TreeContainer.h"
#include "IDEContent.h"
#include "WindowLib/ComponentInput.h"
#include "InputLib/ProgramDeviceDetail.h"
#include "WindowLib/ComponentInput.h"
#include "IDERefactorUnit.h"
#include "IDEScript.h"
#include "IDERenameAssembly.h"
#include "IndexLib/SolutionSettings.h"


//HCP65_IDE_EDIT's steps for the editor and the refactorings (CIDEScript::RunEditStep), the first of FindEditStep's
//tables in IDEScript.cpp.


//////////////////////////////////////////////////////////////////////////
//
// open:<...>: the solution's file of a name, or of the end of a path
// (either separator), opened as Solution Explorer opens it; "Open: no
// file <name>" if the solutions have none.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditOpen(const char* szArgument, Ptr<CIDEEditorTab>)
{
	int32	iNode;

	iNode = mpcContent->GetExplorer()->FindFileNode(szArgument);
	if (iNode != TREE_NO_NODE)
	{
		mpcContent->GetExplorer()->GetTree()->SelectNode(iNode);
		mpcContent->GetSolutions()->ExplorerActivated();
	}
	else
	{
		printf("Open: no file %s\n", szArgument);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// replace:<...> (with a file open):
// replace:<line>|<old>|<new>: the first <old> on the line (from 1) made <new>, as one edit.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditReplace(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CTextArea>	pEditor;
	size			uiLine;
	CArrayChars		aszParts;
	STextRange		sRange;
	const char*		szFound;

	aszParts.Init();
	aszParts.Split(szArgument, '|');
	if (aszParts.NumElements() >= 2)
	{
		pEditor = pTab->GetEditor();
		uiLine = (size)(atoi(aszParts.GetText(0)) - 1);
		if (uiLine < pEditor->NumLines())
		{
			szFound = strstr(&pEditor->GetText()[pEditor->GetLineStart(uiLine)], aszParts.GetText(1));
			if (szFound)
			{
				sRange.uiStart = (size)(szFound - pEditor->GetText());
				sRange.uiEnd = sRange.uiStart + strlen(aszParts.GetText(1));
				pEditor->ReplaceRanges(&sRange, 1, (aszParts.NumElements() > 2) ? aszParts.GetText(2) : "");
			}
		}
	}
	aszParts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// replacefile:<path> (with a file open):
// The open file's text made the text of the file at <path> (from the
// IDE's folder if relative), as one edit: for a check whose code has
// commas, which a script's steps can't.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditReplacefile(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CTextArea>	pEditor;
	CTextFile		cFile;
	STextRange		sRange;

	cFile.Init();
	if (cFile.Read(szArgument))
	{
		pEditor = pTab->GetEditor();
		sRange.uiStart = 0;
		sRange.uiEnd = pEditor->GetTextLength();
		pEditor->ReplaceRanges(&sRange, 1, cFile.Text());
	}
	else
	{
		printf("replacefile: can't read %s\n", szArgument);
		fflush(stdout);
	}
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// type:<...> (with a file open).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditType(const char* szArgument, Ptr<CIDEEditorTab>)
{
	const char*	szTyped;

	mpcContent->GetDocuments()->FocusActiveEditor();
	for (szTyped = szArgument; *szTyped != '\0'; szTyped++)
	{
		mpcContent->GetWindow()->InputPrintable(*szTyped, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// undo (with a file open).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditUndo(const char*, Ptr<CIDEEditorTab> pTab)
{
	pTab->GetEditor()->Undo();
}


//////////////////////////////////////////////////////////////////////////
//
// redo (with a file open).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditRedo(const char*, Ptr<CIDEEditorTab> pTab)
{
	pTab->GetEditor()->Redo();
}


//////////////////////////////////////////////////////////////////////////
//
// renamefilesearch:<...>:
// renamefilesearch:<c|-><t|->, the searches of the renamefile steps after it, in comments and strings (c) and for
// text occurrences (t); both off until it is given, whatever the settings say.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditRenamefilesearch(const char* szArgument, Ptr<CIDEEditorTab>)
{
	gbIDEScriptFileComments = (szArgument[0] == 'c');
	gbIDEScriptFileText = (szArgument[0] != '\0') && (szArgument[1] == 't');
}


//////////////////////////////////////////////////////////////////////////
//
// Rename File on the active tab's file (Rename File's core, without its dialog), with its related files if
// bRelated.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::RenameFileStep(Ptr<CIDEEditorTab> pTab, const char* szName, bool bRelated)
{
	CArrayIDEFileRenames	asRenames;
	CChars					szFileName;

	szFileName.Init(pTab->GetFileName());
	asRenames.Init();
	mpcContent->GetFileRename()->AddRenames(szFileName.Text(), szName, bRelated, &asRenames);
	mpcContent->GetFileRename()->RenameFiles(&asRenames, gbIDEScriptFileComments, gbIDEScriptFileText);
	KillIDEFileRenames(&asRenames);
	szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// renamefile:<...> (with a file open): the active tab's file renamed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditRenamefile(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	RenameFileStep(pTab, szArgument, false);
}


//////////////////////////////////////////////////////////////////////////
//
// renamefilerelated:<...> (with a file open): the active tab's file renamed, with its related files.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditRenamefilerelated(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	RenameFileStep(pTab, szArgument, true);
}


//////////////////////////////////////////////////////////////////////////
//
// printcheckerrors (with a file open):
// The active file's unit checked as a refactoring checks it (with its build configuration's compile options), and
// the check's errors in it printed: its line and message; then the parse's, and the count of all the errors a trial
// check counts (CIDERefactorUnit::NumErrors: the preprocessing's too).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditPrintcheckerrors(const char*, Ptr<CIDEEditorTab> pTab)
{
	CIDERefactorUnit	cUnit;
	CCPPErrors*			pcErrors;
	char*				szMessage;
	size				i;

	cUnit.Init();
	if (cUnit.Parse(mpcContent->GetCodeModel(), &mpcContent->GetDocuments(), pTab->GetFileName(), true))
	{
		pcErrors = cUnit.GetPass()->GetErrors();
		printf("Check errors: %d\n", (int)pcErrors->NumErrors());
		for (i = 0; i < pcErrors->NumErrors(); i++)
		{
			szMessage = strstr(pcErrors->Get(i), "): ");
			printf("  line %d: %s\n", pcErrors->GetLine(i) + 1,szMessage ? szMessage + 3 : pcErrors->Get(i));
		}
		pcErrors = cUnit.GetTree()->GetErrors();
		printf("Parse errors: %d\n", (int)pcErrors->NumErrors());
		for (i = 0; i < pcErrors->NumErrors(); i++)
		{
			szMessage = strstr(pcErrors->Get(i), "): ");
			printf("  line %d: %s\n", pcErrors->GetLine(i) + 1, szMessage ? szMessage + 3 : pcErrors->Get(i));
		}
		printf("All errors: %d\n", (int)cUnit.NumErrors());
	}
	else
	{
		printf("Check errors: not parsed\n");
	}
	cUnit.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// printincludes (with a file open):
// The #includes that find the active file (Rename File's), each includer named from the active file's directory.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditPrintincludes(const char*, Ptr<CIDEEditorTab> pTab)
{
	CArrayIDELocations	asIncludes;
	CFileUtil			cFileUtil;
	CChars				szName;
	CChars				szDirectory;
	size				uiDirectory;
	size				i;
	SIDELocation*		psInclude;
	char*				szIncluder;

	szName.Init();
	szDirectory.Init();
	cFileUtil.SplitPath(pTab->GetFileName(), &szName, &szDirectory);
	uiDirectory = szDirectory.Length() + 1;
	asIncludes.Init();
	printf("Includes of %s: %d\n", szName.Text(), (int)mpcContent->GetCodeModel()->FindIncludesOf(pTab->GetFileName(), &mpcContent->GetDocuments(), &asIncludes));
	for (i = 0; i < asIncludes.NumElements(); i++)
	{
		psInclude = asIncludes.Get(i);
		szIncluder = psInclude->szFileName.Text();
		if (strncmp(szIncluder, szDirectory.Text(), szDirectory.Length()) == 0)
		{
			szIncluder += uiDirectory;
		}
		printf("  %s %d:%d %d\n", szIncluder, (int)psInclude->iLine + 1, (int)psInclude->iColumn + 1, (int)psInclude->iLength);
		psInclude->szFileName.Kill();
	}
	asIncludes.Kill();
	szDirectory.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// renamesearch:<...>:
// renamesearch:<c|-><t|->[f|-][s], Rename's searches in comments and strings (c) and for text occurrences (t), for
// every kind of symbol, as if ticked in its dialog; with f a type's files renamed with it, and with s what each
// rename: edits saved (both off until given: checks rename the solution's own symbols and must not write them).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditRenamesearch(const char* szArgument, Ptr<CIDEEditorTab>)
{
	mpcContent->GetRename()->SetSearches(szArgument[0] == 'c', (szArgument[0] != '\0') && (szArgument[1] == 't'));
	gbIDEScriptClassFiles = (szArgument[0] != '\0') && (szArgument[1] != '\0') && (szArgument[2] == 'f');
	gbIDEScriptRenameSaves = (szArgument[0] != '\0') && (szArgument[1] != '\0') && (szArgument[2] != '\0') && (szArgument[3] == 's');
}


//////////////////////////////////////////////////////////////////////////
//
// What a refactoring step edited saved, if renamesearch's s is given.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::SaveScriptedEdits(void)
{
	if (gbIDEScriptRenameSaves)
	{
		mpcContent->GetDocuments()->SaveAllFiles();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// selecttext:<...> (with a file open):
// selecttext:<line>:<column>-<line>:<column>, from 1, the end exclusive: that text selected in the active editor.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditSelecttext(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	int	iLine;
	int	iColumn;
	int	iEndLine;
	int	iEndColumn;

	if (sscanf(szArgument, "%d:%d-%d:%d", &iLine, &iColumn, &iEndLine, &iEndColumn) == 4)
	{
		pTab->GetEditor()->Select(pTab->GetEditor()->GetLineStart((size)(iLine - 1)) + (size)(iColumn - 1), pTab->GetEditor()->GetLineStart((size)(iEndLine - 1)) + (size)(iEndColumn - 1));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// "Definitions: done" or "Definitions: refused" for what a definitions step did (CIDEDefinitions), after the
// status line's "Status: ...", and what is edited saved if it was done.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintDefinitionsDone(bool bDone)
{
	printf("Definitions: %s\n", bDone ? "done" : "refused");
	if (bDone)
	{
		SaveScriptedEdits();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// generatedefinition: a definition generated for the declaration at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditGeneratedefinition(const char*, Ptr<CIDEEditorTab>)
{
	PrintDefinitionsDone(mpcContent->GetDefinitions()->GenerateDefinition());
}


//////////////////////////////////////////////////////////////////////////
//
// generatedeclaration: a declaration generated for the definition at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditGeneratedeclaration(const char*, Ptr<CIDEEditorTab>)
{
	PrintDefinitionsDone(mpcContent->GetDefinitions()->GenerateDeclaration());
}


//////////////////////////////////////////////////////////////////////////
//
// movedefinitionout: the body of the function at the caret moved out of its class.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMovedefinitionout(const char*, Ptr<CIDEEditorTab>)
{
	PrintDefinitionsDone(mpcContent->GetDefinitions()->MoveDefinitionOut());
}


//////////////////////////////////////////////////////////////////////////
//
// movedefinitionin: the body of the function at the caret moved into its class.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMovedefinitionin(const char*, Ptr<CIDEEditorTab>)
{
	PrintDefinitionsDone(mpcContent->GetDefinitions()->MoveDefinitionIn());
}


//////////////////////////////////////////////////////////////////////////
//
// What Pull Members Up (bUp) or Push Members Down found for the class at the caret; with szSpec, the move made
// as "CVessel|Fill(int, int);miLevel|Vent()" asks (CIDEMoveMembers::ParseSpec: the class to, the members, those
// to be abstract), if nothing stands in the way: what does is printed, a line each, and bAnyway moves all the
// same, as Continue does in Problems Detected.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::MoveMembersStep(bool bUp, const char* szSpec, bool bAnyway)
{
	SIDEMembersMove	sMove;
	CArrayChars		aszConflicts;
	CChars			szPrinted;
	CChars			szProblem;
	size			uiConflict;

	sMove.Init();
	szPrinted.Init();
	if (!mpcContent->GetMoveMembers()->FindMove(bUp, &sMove))
	{
		printf("%s: no class\n", bUp ? "Pull Members Up" : "Push Members Down");
	}
	else if (!szSpec || !sMove.bMovable)
	{
		printf("%s", mpcContent->GetMoveMembers()->PrintMove(&sMove, &szPrinted));
	}
	else
	{
		szProblem.Init();
		if (!mpcContent->GetMoveMembers()->ParseSpec(&sMove, szSpec, &szProblem))
		{
			printf("Move members: %s\n", szProblem.Text());
		}
		else
		{
			aszConflicts.Init();
			mpcContent->GetMoveMembers()->FindConflicts(&sMove, &aszConflicts);
			for (uiConflict = 0; uiConflict < aszConflicts.NumElements(); uiConflict++)
			{
				printf("Conflict: %s\n", aszConflicts.GetText(uiConflict));
			}
			if ((aszConflicts.NumElements() == 0) || bAnyway)
			{
				printf("Move members: %s\n", mpcContent->GetMoveMembers()->Move(&sMove) ? "moved" : "nothing moved");
				SaveScriptedEdits();
			}
			else
			{
				printf("Move members: not moved\n");
			}
			aszConflicts.Kill();
		}
		szProblem.Kill();
	}
	szPrinted.Kill();
	sMove.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pullable: what Pull Members Up found for the class at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditPullable(const char*, Ptr<CIDEEditorTab>)
{
	MoveMembersStep(true, NULL, false);
}


//////////////////////////////////////////////////////////////////////////
//
// pushable: what Push Members Down found for the class at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditPushable(const char*, Ptr<CIDEEditorTab>)
{
	MoveMembersStep(false, NULL, false);
}


//////////////////////////////////////////////////////////////////////////
//
// pullup:<...>: members pulled up as "pullup:CVessel|Fill(int, int);miLevel|Vent()" asks, if nothing stands in
// the way.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditPullup(const char* szArgument, Ptr<CIDEEditorTab>)
{
	MoveMembersStep(true, szArgument, false);
}


//////////////////////////////////////////////////////////////////////////
//
// pullupanyway:<...>: members pulled up as the list asks, whatever stands in the way.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditPullupanyway(const char* szArgument, Ptr<CIDEEditorTab>)
{
	MoveMembersStep(true, szArgument, true);
}


//////////////////////////////////////////////////////////////////////////
//
// pushdown:<...>: members pushed down as "pushdown:CDrum|miVolume" asks ("*" for every class that derives), if
// nothing stands in the way.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditPushdown(const char* szArgument, Ptr<CIDEEditorTab>)
{
	MoveMembersStep(false, szArgument, false);
}


//////////////////////////////////////////////////////////////////////////
//
// pushdownanyway:<...>: members pushed down as the list asks, whatever stands in the way.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditPushdownanyway(const char* szArgument, Ptr<CIDEEditorTab>)
{
	MoveMembersStep(false, szArgument, true);
}


//////////////////////////////////////////////////////////////////////////
//
// What Move to File found for the function or variable at the caret; with szHeader, it moved to that header
// ("Gauge.h"), if it can go there.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::MoveFunctionStep(const char* szHeaderName)
{
	SIDEFunctionMove	sMove;
	CChars				szPrinted;
	CChars				szProblem;
	CChars				szHeader;
	CChars				szSource;
	CArrayChars			aszConflicts;
	size				i;
	bool				bAnyway;

	bAnyway = szHeaderName && FindIDEStepArgument(szHeaderName, "anyway:");
	szHeaderName = bAnyway ? FindIDEStepArgument(szHeaderName, "anyway:") : szHeaderName;
	sMove.Init();
	szPrinted.Init();
	if (!mpcContent->GetMoveClass()->FindFunctionMove(&sMove))
	{
		printf("Move to File: no function\n");
	}
	else if ((szHeaderName == NULL) || !sMove.bMovable)
	{
		printf("%s", mpcContent->GetMoveClass()->PrintFunctionMove(&sMove, &szPrinted));
	}
	else
	{
		szProblem.Init();
		szHeader.Init();
		szSource.Init();
		if (mpcContent->GetMoveClass()->FindFunctionProblem(&sMove, szHeaderName, &szHeader, &szSource, &szProblem))
		{
			printf("Move to File: %s\n", szProblem.Text());
		}
		else
		{
			aszConflicts.Init();
			mpcContent->GetMoveClass()->FindFunctionConflicts(&sMove, szHeader.Text(), szSource.Text(), &aszConflicts);
			for (i = 0; i < aszConflicts.NumElements(); i++)
			{
				printf("Conflict: %s\n", aszConflicts.GetText(i));
			}
			if ((aszConflicts.NumElements() == 0) || bAnyway)
			{
				printf("Move to File: %s\n", mpcContent->GetMoveClass()->MoveFunction(&sMove, szHeader.Text(), szSource.Text()) ? "moved" : "not moved");
				SaveScriptedEdits();
			}
			aszConflicts.Kill();
		}
		szSource.Kill();
		szHeader.Kill();
		szProblem.Kill();
	}
	szPrinted.Kill();
	sMove.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// movablefunction: what Move to File found for the function or variable at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMovablefunction(const char*, Ptr<CIDEEditorTab>)
{
	MoveFunctionStep(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// movefunction:<...>: the function or variable at the caret moved to a header ("movefunction:Gauge.h").  What stands
// in the way is printed and nothing done, but with "anyway:" before the header.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMovefunction(const char* szArgument, Ptr<CIDEEditorTab>)
{
	MoveFunctionStep(szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// A class of iKind extracted from the class at the caret, as szArgument asks: "CVessel|Fill(int);miLevel|Vent()"
// for a superclass (the members, and those only declared in it, pure virtual), "IFillable|Fill(int)" for an
// interface, "CGauge|mcGauge|miLevel;GetLevel()" for a class (the field too).  What stands in the way is printed
// and nothing done; with "anyway:" before the class's name it is done all the same.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ExtractClassStep(int iKind, const char* szArgument)
{
	SIDEMembersMove	sMove;
	CArrayChars		aszParts;
	CArrayChars		aszConflicts;
	CChars			szSpec;
	CChars			szProblem;
	const char*		szField;
	const char*		szMembers;
	const char*		szAbstract;
	size			uiConflict;
	bool			bAnyway;

	bAnyway = (FindIDEStepArgument(szArgument, "anyway:") != NULL);
	szSpec.Init(bAnyway ? FindIDEStepArgument(szArgument, "anyway:") : szArgument);
	aszParts.Init();
	szSpec.Split(&aszParts, '|');
	szField = ((iKind == IDE_EXTRACT_DELEGATE) && (aszParts.NumElements() > 1)) ? aszParts.GetText(1) : "";
	szMembers = (aszParts.NumElements() > ((iKind == IDE_EXTRACT_DELEGATE) ? (size)2 : (size)1)) ? aszParts.GetText((iKind == IDE_EXTRACT_DELEGATE) ? 2 : 1) : "";
	szAbstract = ((iKind == IDE_EXTRACT_SUPERCLASS) && (aszParts.NumElements() > 2)) ? aszParts.GetText(2) : "";
	sMove.Init();
	szProblem.Init();
	if (!mpcContent->GetExtractClass()->FindExtraction(&sMove))
	{
		printf("Extract Class: no class\n");
	}
	else if (!sMove.bMovable)
	{
		printf("Extract Class: can't be: %s\n", sMove.szWhyNot.Text());
	}
	else if (!mpcContent->GetExtractClass()->ParseMembers(&sMove, szMembers, szAbstract, &szProblem) ||
			 mpcContent->GetExtractClass()->FindProblem(&sMove, iKind, aszParts.GetText(0), szField, &szProblem))
	{
		printf("Extract Class: %s\n", szProblem.Text());
	}
	else
	{
		aszConflicts.Init();
		mpcContent->GetExtractClass()->FindConflicts(&sMove, iKind, aszParts.GetText(0), &aszConflicts);
		for (uiConflict = 0; uiConflict < aszConflicts.NumElements(); uiConflict++)
		{
			printf("Conflict: %s\n", aszConflicts.GetText(uiConflict));
		}
		if ((aszConflicts.NumElements() == 0) || bAnyway)
		{
			printf("Extract Class: %s\n", mpcContent->GetExtractClass()->Extract(&sMove, iKind, aszParts.GetText(0), szField) ? "extracted" : "not extracted");
		}
		else
		{
			printf("Extract Class: not extracted\n");
		}
		aszConflicts.Kill();
	}
	szProblem.Kill();
	sMove.Kill();
	aszParts.Kill();
	szSpec.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// extractsuperclass:<...>: a superclass extracted from the class at the caret
// ("extractsuperclass:CVessel|Fill(int);miLevel|Vent()").
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditExtractsuperclass(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ExtractClassStep(IDE_EXTRACT_SUPERCLASS, szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// extractinterface:<...>: an interface extracted from the class at the caret ("extractinterface:IFillable|Fill(int)").
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditExtractinterface(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ExtractClassStep(IDE_EXTRACT_INTERFACE, szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// extractclass:<...>: a class extracted from the class at the caret, with a field of it
// ("extractclass:CGauge|mcGauge|miLevel;GetLevel()").
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditExtractclass(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ExtractClassStep(IDE_EXTRACT_DELEGATE, szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// removetemplateparameter:
// Remove Template Parameter for the parameter at the caret, with what the status bar would say.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditRemovetemplateparameter(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szPrinted;

	szPrinted.Init();
	mpcContent->GetTemplateParameter()->RemoveParameter(&szPrinted);
	printf("Status: %s\n", szPrinted.Empty() ? "nothing at the caret" : szPrinted.Text());
	SaveScriptedEdits();
	szPrinted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What Extract Template Parameter found for the type at the caret: the type, its function and whether the
// calls' arguments say what it is, or its class; with szArgument, it done with the parameter named ("M";
// "M:CTankTemplate" for a class, with the template's name).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ExtractTemplateStep(const char* szArgument)
{
	SIDETemplateExtraction	sExtraction;
	CChars					szPrinted;
	CChars					szParameter;
	const char*				szColon;

	sExtraction.Init();
	szPrinted.Init();
	if (!mpcContent->GetTemplateParameter()->FindExtraction(&sExtraction))
	{
		printf("Extract Template Parameter: no type in a function\n");
	}
	else if (!sExtraction.bPossible)
	{
		printf("Extract Template Parameter: %s can't be: %s\n", sExtraction.szType.Text(), sExtraction.szWhyNot.Text());
	}
	else if (sExtraction.bClass && (szArgument == NULL))
	{
		printf("Extract Template Parameter: %s in the class %s, to be %s\n", sExtraction.szType.Text(), sExtraction.szClassKey.Text(), sExtraction.szSuggestedClass.Text());
	}
	else if (sExtraction.bClass)
	{
		szColon = strchr(szArgument, ':');
		szParameter.Init();
		szParameter.AppendSubString(szArgument, 0, szColon ? (size)(szColon - szArgument) : strlen(szArgument));
		if (mpcContent->GetTemplateParameter()->GetClassProblem(&sExtraction, szParameter.Text(), szColon ? szColon + 1 : ""))
		{
			printf("Extract Template Parameter: %s\n", mpcContent->GetTemplateParameter()->GetClassProblem(&sExtraction, szParameter.Text(), szColon ? szColon + 1 : ""));
		}
		else
		{
			mpcContent->GetTemplateParameter()->ExtractClass(&sExtraction, szParameter.Text(), szColon + 1, &szPrinted);
			printf("Status: %s\n", szPrinted.Text());
			SaveScriptedEdits();
		}
		szParameter.Kill();
	}
	else if (szArgument == NULL)
	{
		printf("Extract Template Parameter: %s in %s, %s\n", sExtraction.szType.Text(), sExtraction.sSignature.szName.Text(), sExtraction.bDeduced ? "the calls' arguments say it" : "the calls must name it");
	}
	else if (mpcContent->GetTemplateParameter()->GetProblem(&sExtraction, szArgument))
	{
		printf("Extract Template Parameter: %s\n", mpcContent->GetTemplateParameter()->GetProblem(&sExtraction, szArgument));
	}
	else
	{
		mpcContent->GetTemplateParameter()->Extract(&sExtraction, szArgument, &szPrinted);
		printf("Status: %s\n", szPrinted.Text());
		SaveScriptedEdits();
	}
	szPrinted.Kill();
	sExtraction.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// templateparameter: what Extract Template Parameter found for the type at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditTemplateparameter(const char*, Ptr<CIDEEditorTab>)
{
	ExtractTemplateStep(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// extracttemplate:<...>: the type at the caret made a template parameter with a name ("extracttemplate:M";
// "extracttemplate:M:CTankTemplate" for a class, with the template's name).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditExtracttemplate(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ExtractTemplateStep(szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// What Inline found for the constant at the caret; with bInline, it inlined, every use with the constant taken
// out or the use at the caret only (bThis).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::InlineConstantStep(bool bInline, bool bThis)
{
	SIDEConstantInlining	sInlining;
	CChars					szPrinted;

	sInlining.Init();
	if (!mpcContent->GetInlineVariable()->FindConstantInlining(&sInlining))
	{
		printf("Inline Constant: none at the caret\n");
	}
	else
	{
		szPrinted.Init();
		printf("%s", mpcContent->GetInlineVariable()->PrintConstantInlining(&sInlining, &szPrinted));
		szPrinted.Clear();
		if (bInline)
		{
			mpcContent->GetInlineVariable()->InlineConstant(&sInlining, bThis, &szPrinted);
			printf("Status: %s\n", szPrinted.Text());
			SaveScriptedEdits();
		}
		szPrinted.Kill();
	}
	sInlining.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// inlinableconstant: what Inline found for the constant at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditInlinableconstant(const char*, Ptr<CIDEEditorTab>)
{
	InlineConstantStep(false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// inlineconstant: the constant at the caret inlined at every use and taken out.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditInlineconstant(const char*, Ptr<CIDEEditorTab>)
{
	InlineConstantStep(true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// inlineconstant:this: the constant at the caret inlined at the use at the caret only.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditInlineconstantThis(const char*, Ptr<CIDEEditorTab>)
{
	InlineConstantStep(true, true);
}


//////////////////////////////////////////////////////////////////////////
//
// unifynames:
// Unify Parameter Names for the function at the caret, with what the status bar would say.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditUnifynames(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szPrinted;

	szPrinted.Init();
	mpcContent->GetChangeSignature()->UnifyNames(&szPrinted);
	printf("Status: %s\n", szPrinted.Text());
	SaveScriptedEdits();
	szPrinted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// contextactions:
// Show Context Actions' refactorings for what is at the caret, as "Context actions: Rename... | Inline...", or
// "Context actions: none".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditContextactions(const char*, Ptr<CIDEEditorTab>)
{
	SIDECaretContext	sContext;
	const char*			szCaption;
	size				uiAction;

	sContext.Init();
	mpcContent->GetContextActions()->FindActions(&sContext);
	printf("Context actions:%s", (sContext.aszCommands.NumElements() == 0) ? " none" : "");
	for (uiAction = 0; uiAction < sContext.aszCommands.NumElements(); uiAction++)
	{
		szCaption = sContext.GetCaption(uiAction, mpcContent->GetCommands());
		printf("%s %s", (uiAction > 0) ? " |" : "", szCaption ? szCaption : sContext.aszCommands.GetText(uiAction));
	}
	printf("\n");
	sContext.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The function at the caret made a member function of its first parameter's class (bToMember) or a member
// function a function, with what the status bar would say.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ConvertMemberStep(bool bToMember)
{
	CChars	szPrinted;

	szPrinted.Init();
	mpcContent->GetConvertMember()->Convert(bToMember, &szPrinted);
	printf("Status: %s\n", szPrinted.Empty() ? "nothing at the caret" : szPrinted.Text());
	SaveScriptedEdits();
	szPrinted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// functiontomember: the function at the caret made a member function of its first parameter's class.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditFunctiontomember(const char*, Ptr<CIDEEditorTab>)
{
	ConvertMemberStep(true);
}


//////////////////////////////////////////////////////////////////////////
//
// membertofunction: the member function at the caret made a function.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMembertofunction(const char*, Ptr<CIDEEditorTab>)
{
	ConvertMemberStep(false);
}


//////////////////////////////////////////////////////////////////////////
//
// The member function at the caret made const or static (bStatic), with what the status bar would say; with
// bAnyway whatever its bodies do that a const function can't, which is printed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ChangeQualifierStep(bool bStatic, bool bAnyway)
{
	SIDEQualifierChange	sChange;
	CChars				szPrinted;
	size				uiConflict;

	sChange.Init();
	szPrinted.Init();
	if (!mpcContent->GetMemberQualifier()->Find(bStatic, &sChange))
	{
		printf("Status: There is no member function at the caret.\n");
	}
	else if (!sChange.bPossible)
	{
		printf("Status: Can't make %s %s: %s.\n", sChange.sSignature.szName.Text(), bStatic ? "static" : "const", sChange.szWhyNot.Text());
	}
	else
	{
		for (uiConflict = 0; uiConflict < sChange.aszConflicts.NumElements(); uiConflict++)
		{
			printf("Conflict: %s\n", sChange.aszConflicts.GetText(uiConflict));
		}
		if ((sChange.aszConflicts.NumElements() == 0) || bAnyway)
		{
			mpcContent->GetMemberQualifier()->Change(&sChange, &szPrinted);
			printf("Status: %s\n", szPrinted.Text());
			SaveScriptedEdits();
		}
	}
	szPrinted.Kill();
	sChange.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// makeconst: the member function at the caret made const, if nothing stands in the way.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMakeconst(const char*, Ptr<CIDEEditorTab>)
{
	ChangeQualifierStep(false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// makeconst:<...>: the member function at the caret made const; "makeconst:a" whatever its bodies do that a
// const function can't.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMakeconstArg(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ChangeQualifierStep(false, StringCompare(szArgument, "a") == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// makestatic: the member function at the caret made static.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMakestatic(const char*, Ptr<CIDEEditorTab>)
{
	ChangeQualifierStep(true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// What the template the caret is in needs of its parameters; with bWrite, that written as iKind (a comment over
// it, or an abstract class named szName; bDerive: the classes it is used with made to derive from it).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::TemplateInterfaceStep(bool bWrite, int iKind, const char* szName, bool bDerive)
{
	SIDETemplateInterface	sInterface;
	CChars					szPrinted;

	sInterface.Init();
	szPrinted.Init();
	if (!mpcContent->GetTemplateInterface()->FindInterface(&sInterface))
	{
		printf("Template Interface: the caret isn't in a template\n");
	}
	else
	{
		printf("%s", mpcContent->GetTemplateInterface()->PrintInterface(&sInterface, &szPrinted));
		if (bWrite)
		{
			szPrinted.Clear();
			mpcContent->GetTemplateInterface()->Write(&sInterface, iKind, szName, &szPrinted, bDerive);
			printf("Status: %s\n", szPrinted.Text());
			SaveScriptedEdits();
		}
	}
	szPrinted.Kill();
	sInterface.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// templateinterface: what the template the caret is in needs of its parameters.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditTemplateinterface(const char*, Ptr<CIDEEditorTab>)
{
	TemplateInterfaceStep(false, IDE_INTERFACE_COMMENT, "", false);
}


//////////////////////////////////////////////////////////////////////////
//
// templateinterface:comment: what the template the caret is in needs of its parameters, written as a comment
// over it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditTemplateinterfaceComment(const char*, Ptr<CIDEEditorTab>)
{
	TemplateInterfaceStep(true, IDE_INTERFACE_COMMENT, "", false);
}


//////////////////////////////////////////////////////////////////////////
//
// templateinterface:class:<...>: what the template the caret is in needs of its parameters, written as an
// abstract class with a name.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditTemplateinterfaceClass(const char* szArgument, Ptr<CIDEEditorTab>)
{
	TemplateInterfaceStep(true, IDE_INTERFACE_CLASS, szArgument, false);
}


//////////////////////////////////////////////////////////////////////////
//
// templateinterface:derive:<...>: what the template the caret is in needs of its parameters, written as an
// abstract class with a name, the classes it is used with made to derive from it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditTemplateinterfaceDerive(const char* szArgument, Ptr<CIDEEditorTab>)
{
	TemplateInterfaceStep(true, IDE_INTERFACE_CLASS, szArgument, true);
}


//////////////////////////////////////////////////////////////////////////
//
// enumtoclass:nocasts:
// Convert Enum to Enum Class with its dialog's tick off: an enum whose values are used as integers is refused.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditEnumtoclassNocasts(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szPrinted;

	szPrinted.Init();
	mpcContent->GetConvertEnum()->ConvertAtCaret(&szPrinted, false);
	printf("Status: %s\n", szPrinted.Text());
	szPrinted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What Convert Enum to Enum Class found for the enum at the caret; with bConvert, it converted, with what the
// status bar would say.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ConvertEnumStep(bool bConvert)
{
	SIDEEnumConversion	sConversion;
	CChars				szPrinted;

	sConversion.Init();
	szPrinted.Init();
	if (!mpcContent->GetConvertEnum()->FindConversion(&sConversion))
	{
		printf("Convert Enum: no enum at the caret\n");
	}
	else
	{
		mpcContent->GetConvertEnum()->FindCasts(&sConversion);
		printf("%s", mpcContent->GetConvertEnum()->PrintConversion(&sConversion, &szPrinted));
		if (bConvert)
		{
			szPrinted.Clear();
			mpcContent->GetConvertEnum()->Convert(&sConversion, &szPrinted);
			printf("Status: %s\n", szPrinted.Text());
			SaveScriptedEdits();
		}
	}
	szPrinted.Kill();
	sConversion.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// convertableenum: what Convert Enum to Enum Class found for the enum at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditConvertableenum(const char*, Ptr<CIDEEditorTab>)
{
	ConvertEnumStep(false);
}


//////////////////////////////////////////////////////////////////////////
//
// enumtoclass: the enum at the caret converted to an enum class.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditEnumtoclass(const char*, Ptr<CIDEEditorTab>)
{
	ConvertEnumStep(true);
}


//////////////////////////////////////////////////////////////////////////
//
// The parameter or local variable at the caret made a reference (bToReference) or a pointer, with what the
// status bar would say: what was changed, or why nothing was.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ConvertPointerStep(bool bToReference)
{
	CChars	szPrinted;

	szPrinted.Init();
	if (!mpcContent->GetConvertPointer()->Convert(bToReference, &szPrinted) && szPrinted.Empty())
	{
		szPrinted.Set("nothing at the caret");
	}
	printf("Status: %s\n", szPrinted.Text());
	SaveScriptedEdits();
	szPrinted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pointertoreference: the parameter or local variable at the caret made a reference.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditPointertoreference(const char*, Ptr<CIDEEditorTab>)
{
	ConvertPointerStep(true);
}


//////////////////////////////////////////////////////////////////////////
//
// referencetopointer: the parameter or local variable at the caret made a pointer.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditReferencetopointer(const char*, Ptr<CIDEEditorTab>)
{
	ConvertPointerStep(false);
}


//////////////////////////////////////////////////////////////////////////
//
// The field or local at the caret removed as its command removes it, with what the status bar would say: its chooser
// is shown if its writes do something besides (printpopup prints it).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditRemovevariable(const char*, Ptr<CIDEEditorTab>)
{
	RemoveVariableStep(IRE_Ask, true);
}


//////////////////////////////////////////////////////////////////////////
//
// removevariable:extract, removevariable:delete: the field or local at the caret removed, its writes' side effects
// kept or deleted without the chooser; removevariable:fix: as Fix All makes it, Extract without asking anything.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditRemovevariableArg(const char* szArgument, Ptr<CIDEEditorTab>)
{
	if (StringCompare(szArgument, "extract") == 0)
	{
		RemoveVariableStep(IRE_Extract, true);
	}
	else if (StringCompare(szArgument, "delete") == 0)
	{
		RemoveVariableStep(IRE_Delete, true);
	}
	else if (StringCompare(szArgument, "fix") == 0)
	{
		RemoveVariableStep(IRE_Extract, false);
	}
	else
	{
		printf("Status: removevariable: takes extract, delete or fix, not %s\n", szArgument);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::RemoveVariableStep(EIDERemoveEffects eEffects, bool bAsk)
{
	CChars				szPrinted;
	Ptr<CMenuContainer>	pChooser;

	szPrinted.Init();
	pChooser = NULL;
	if (!mpcContent->GetRemoveVariable()->Remove(eEffects, bAsk, &szPrinted) && szPrinted.Empty())
	{
		pChooser = mpcContent->GetRemoveVariable()->GetChooser();
		szPrinted.Set((pChooser.IsNotNull() && pChooser->IsOpen()) ? "the chooser is shown" : "nothing changed");
	}
	printf("Status: %s\n", szPrinted.Text());
	SaveScriptedEdits();
	szPrinted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The macro at the caret, found for a macro step; "Macro: none" is printed if there isn't one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScript::FindScriptMacro(SIDEMacro* psMacro)
{
	if (!mpcContent->GetConvertMacro()->FindMacro(psMacro))
	{
		printf("Macro: none\n");
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// macro:
// The macro at the caret: its #define, its uses and what Convert Macro would make of it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMacro(const char*, Ptr<CIDEEditorTab>)
{
	SIDEMacro	sMacro;
	CChars		szPrinted;

	sMacro.Init();
	szPrinted.Init();
	if (FindScriptMacro(&sMacro))
	{
		mpcContent->GetConvertMacro()->FindConversion(&sMacro);
		printf("%s", mpcContent->GetConvertMacro()->PrintMacro(&sMacro, &szPrinted));
	}
	SaveScriptedEdits();
	szPrinted.Kill();
	sMacro.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// macroconvert:
// The macro at the caret converted, with what stands in the way and what the status bar would say.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMacroconvert(const char*, Ptr<CIDEEditorTab>)
{
	SIDEMacro	sMacro;
	CChars		szPrinted;
	size		uiConflict;

	sMacro.Init();
	szPrinted.Init();
	if (FindScriptMacro(&sMacro))
	{
		mpcContent->GetConvertMacro()->FindConversion(&sMacro);
		if (!sMacro.bPossible)
		{
			printf("Convert Macro: %s can't be: %s\n", sMacro.szName.Text(), sMacro.szWhyNot.Text());
		}
		else
		{
			for (uiConflict = 0; uiConflict < sMacro.aszConflicts.NumElements(); uiConflict++)
			{
				printf("Conflict: %s\n", sMacro.aszConflicts.GetText(uiConflict));
			}
			mpcContent->GetConvertMacro()->Convert(&sMacro, &szPrinted);
			printf("Status: %s\n", szPrinted.Text());
		}
	}
	SaveScriptedEdits();
	szPrinted.Kill();
	sMacro.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// macroenum:<...>:
// The #defines the macro at the caret stands among made an enum ("macroenum:EName", no name for an enum
// without one).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMacroenum(const char* szArgument, Ptr<CIDEEditorTab>)
{
	SIDEMacro	sMacro;
	CChars		szPrinted;

	sMacro.Init();
	szPrinted.Init();
	if (FindScriptMacro(&sMacro))
	{
		mpcContent->GetConvertMacro()->FindConversion(&sMacro);
		if (mpcContent->GetConvertMacro()->GetEnumProblem(&sMacro, szArgument))
		{
			printf("Convert Macro: %s\n", mpcContent->GetConvertMacro()->GetEnumProblem(&sMacro, szArgument));
		}
		else
		{
			mpcContent->GetConvertMacro()->ConvertToEnum(&sMacro, szArgument, &szPrinted);
			printf("Status: %s\n", szPrinted.Text());
		}
	}
	SaveScriptedEdits();
	szPrinted.Kill();
	sMacro.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// macroinline:<...>:
// The macro at the caret inlined ("macroinline:all" at every use, "macroinline:this" at the caret's).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMacroinline(const char* szArgument, Ptr<CIDEEditorTab>)
{
	SIDEMacro	sMacro;
	CChars		szPrinted;
	int			iMode;

	sMacro.Init();
	szPrinted.Init();
	if (FindScriptMacro(&sMacro))
	{
		iMode = (StringCompare(szArgument, "this") == 0) ? IDE_MACRO_INLINE_THIS : IDE_MACRO_INLINE_ALL;
		if (mpcContent->GetConvertMacro()->GetInlineProblem(&sMacro, iMode))
		{
			printf("Inline Macro: %s\n", mpcContent->GetConvertMacro()->GetInlineProblem(&sMacro, iMode));
		}
		else
		{
			mpcContent->GetConvertMacro()->Inline(&sMacro, iMode, &szPrinted);
			printf("Status: %s\n", szPrinted.Text());
		}
	}
	SaveScriptedEdits();
	szPrinted.Kill();
	sMacro.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What Optimise #includes found for the file in the editor: what becomes of each of its #includes and what it is
// given; with bOptimise, it done, with what the status bar would say.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OptimiseIncludesStep(bool bOptimise)
{
	SIDEIncludePlan	sPlan;
	CChars			szPrinted;

	szPrinted.Init();
	sPlan.Init();
	if (!mpcContent->GetIncludes()->FindPlan(&sPlan))
	{
		printf("Optimise #includes: no file\n");
	}
	else if (!bOptimise)
	{
		printf("%s", mpcContent->GetIncludes()->PrintPlan(&sPlan, &szPrinted));
	}
	else
	{
		mpcContent->GetIncludes()->Optimise(&sPlan, &szPrinted);
		printf("Status: %s\n", szPrinted.Text());
		szPrinted.Clear();
		printf("%s", mpcContent->GetIncludes()->PrintPlan(&sPlan, &szPrinted));
	}
	sPlan.Kill();
	SaveScriptedEdits();
	szPrinted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// includes: what Optimise #includes found for the file in the editor.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditIncludes(const char*, Ptr<CIDEEditorTab>)
{
	OptimiseIncludesStep(false);
}


//////////////////////////////////////////////////////////////////////////
//
// optimiseincludes: the file in the editor's #includes optimised.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditOptimiseincludes(const char*, Ptr<CIDEEditorTab>)
{
	OptimiseIncludesStep(true);
}


//////////////////////////////////////////////////////////////////////////
//
// printincludesettings: Optimise #includes' settings, as Settings'
// Refactoring page leaves them, and each open solution's, as its
// Solution page leaves them (its .hcp65solution).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditPrintincludesettings(const char*, Ptr<CIDEEditorTab>)
{
	SSolutionSettings	sSettings;
	CBuildWorkspace*	pcWorkspace;
	const char*			szSolutionFile;
	size				i;
	bool				bRead;

	printf("Optimise #includes settings: %u units checked\n", (unsigned)mpcContent->GetIncludes()->GetUnitsChecked());
	pcWorkspace = mpcContent->GetWorkspace();
	for (i = 0; pcWorkspace && (i < pcWorkspace->NumSolutions()); i++)
	{
		szSolutionFile = pcWorkspace->GetSolution(i)->mszFile.Text();
		sSettings.Init();
		bRead = sSettings.Read(szSolutionFile);
		printf("Solution %s: %s, test data [%s], exported [%s]\n", FindPathFileName(szSolutionFile), bRead ? "settings" : "no settings", sSettings.szTestData.Text(), sSettings.szExported.Text());
		if (!sSettings.szNeeded.Empty())
		{
			printf("  needed [%s]\n", sSettings.szNeeded.Text());
		}
		sSettings.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What Encapsulate Field found for the field at the caret: its names and every place it is used; or, with
// szLetters, it encapsulated as the letters ask ("gsp": a getter, a setter, protected; i: in the class's own
// functions too; a: all the same, whatever stands in the way), which is printed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EncapsulateFieldStep(const char* szLetters)
{
	SIDEEncapsulation	sEncapsulation;
	CArrayChars			aszConflicts;
	CChars				szPrinted;
	size				uiConflict;

	sEncapsulation.Init();
	szPrinted.Init();
	if (!mpcContent->GetEncapsulateField()->FindEncapsulation(&sEncapsulation))
	{
		printf("Encapsulate Field: no field\n");
	}
	else if ((szLetters == NULL) || !sEncapsulation.bPossible)
	{
		printf("%s", mpcContent->GetEncapsulateField()->PrintEncapsulation(&sEncapsulation, &szPrinted));
	}
	else
	{
		sEncapsulation.bGetter = (strchr(szLetters, 'g') != NULL);
		sEncapsulation.bSetter = (strchr(szLetters, 's') != NULL);
		sEncapsulation.bProtect = (strchr(szLetters, 'p') != NULL);
		sEncapsulation.bInside = (strchr(szLetters, 'i') != NULL);
		if (mpcContent->GetEncapsulateField()->GetProblem(&sEncapsulation))
		{
			printf("Encapsulate Field: %s\n", mpcContent->GetEncapsulateField()->GetProblem(&sEncapsulation));
		}
		else
		{
			aszConflicts.Init();
			mpcContent->GetEncapsulateField()->FindConflicts(&sEncapsulation, &aszConflicts);
			for (uiConflict = 0; uiConflict < aszConflicts.NumElements(); uiConflict++)
			{
				printf("Conflict: %s\n", aszConflicts.GetText(uiConflict));
			}
			if ((aszConflicts.NumElements() == 0) || (strchr(szLetters, 'a') != NULL))
			{
				mpcContent->GetEncapsulateField()->Encapsulate(&sEncapsulation);
				SaveScriptedEdits();
			}
			aszConflicts.Kill();
		}
	}
	szPrinted.Kill();
	sEncapsulation.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// encapsulable: what Encapsulate Field found for the field at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditEncapsulable(const char*, Ptr<CIDEEditorTab>)
{
	EncapsulateFieldStep(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// encapsulate:<...>: the field at the caret encapsulated as letters ask ("encapsulate:gsp").
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditEncapsulate(const char* szArgument, Ptr<CIDEEditorTab>)
{
	EncapsulateFieldStep(szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// What Inline Function found for the function at the caret; with szMode, it inlined: at every call and taken out
// ("all"), at every call and kept ("keep"), or at the call at the caret ("this"), if nothing stands in the way;
// what does is printed, and "all:anyway" inlines all the same.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::InlineFunctionStep(const char* szMode)
{
	SIDEFunctionInlining	sInlining;
	CArrayChars				aszConflicts;
	CChars					szPrinted;
	size					uiConflict;
	int						iMode;

	sInlining.Init();
	szPrinted.Init();
	if (!mpcContent->GetInlineFunction()->FindInlining(&sInlining))
	{
		printf("Inline Function: no function\n");
	}
	else
	{
		printf("%s", mpcContent->GetInlineFunction()->PrintInlining(&sInlining, &szPrinted));
		if (sInlining.bPossible && szMode)
		{
			iMode = (szMode[0] == 'a') ? IDE_INLINE_ALL_AND_DELETE : ((szMode[0] == 'k') ? IDE_INLINE_ALL : IDE_INLINE_THIS);
			aszConflicts.Init();
			mpcContent->GetInlineFunction()->FindConflicts(&sInlining, iMode, &aszConflicts);
			for (uiConflict = 0; uiConflict < aszConflicts.NumElements(); uiConflict++)
			{
				printf("Conflict: %s\n", aszConflicts.GetText(uiConflict));
			}
			if ((aszConflicts.NumElements() == 0) || (strstr(szMode, ":anyway") != NULL))
			{
				mpcContent->GetInlineFunction()->Inline(&sInlining, iMode);
				SaveScriptedEdits();
			}
			aszConflicts.Kill();
		}
	}
	szPrinted.Kill();
	sInlining.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// inlinablefunction: what Inline Function found for the function at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditInlinablefunction(const char*, Ptr<CIDEEditorTab>)
{
	InlineFunctionStep(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// inlinefunction:<...>: the function at the caret inlined ("inlinefunction:all", "keep", "this", "all:anyway").
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditInlinefunction(const char* szArgument, Ptr<CIDEEditorTab>)
{
	InlineFunctionStep(szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// What Merge Duplicates found for the function at the caret and those whose bodies are the same; with bMerge, they are
// merged into the one suggested, or into the uiKeep'th of them, from 1.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::MergeCopiesStep(bool bMerge, size uiKeep)
{
	SIDEMerging	sMerging;
	CArrayChars	aszKeys;
	CChars		szKey;
	CChars		szPrinted;
	uint8		uiKind;

	szKey.Init();
	szPrinted.Init();
	aszKeys.Init();
	if (!mpcContent->GetMergeDuplicates()->FindCaretSymbol(&szKey, &uiKind) || (mpcContent->GetCodeModel()->FindSameBodies(szKey.Text(), &aszKeys) == 0))
	{
		printf("Merge Duplicates: no function's body is the same\n");
	}
	else
	{
		sMerging.Init();
		mpcContent->GetMergeDuplicates()->FindMerging(&aszKeys, &sMerging);
		if ((uiKeep > 0) && (uiKeep <= sMerging.apsCopies.NumElements()))
		{
			sMerging.uiKept = uiKeep - 1;
		}
		printf("%s", mpcContent->GetMergeDuplicates()->PrintMerging(&sMerging, &szPrinted));
		if (bMerge && sMerging.bPossible)
		{
			szPrinted.Clear();
			mpcContent->GetMergeDuplicates()->Merge(&sMerging, &szPrinted);
			printf("Status: %s\n", szPrinted.Text());
			SaveScriptedEdits();
		}
		sMerging.Kill();
	}
	aszKeys.Kill();
	szPrinted.Kill();
	szKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// mergeable: what Merge Duplicates found for the function at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMergeable(const char*, Ptr<CIDEEditorTab>)
{
	MergeCopiesStep(false, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// mergecopies, mergecopies:<n>: the function at the caret and those whose bodies are the same made one, the one
// suggested or the n'th of those mergeable prints kept.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMergecopies(const char* szArgument, Ptr<CIDEEditorTab>)
{
	MergeCopiesStep(true, (size)atoi(szArgument));
}


//////////////////////////////////////////////////////////////////////////
//
// What Extract Method found for the selection: the function it would be and each variable's part in it; or,
// with szName, the method extracted with that name, with what it would be given by reference given by pointer
// (bPointers, the dialog's tick), or static (bStatic), or with the other places it is written made calls too
// (bDuplicates: "Duplicates: line 40 in CMix::Sum, ..."), those whose literals are others too (bLiterals).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ExtractMethodStep(const char* szName, bool bPointers, bool bStatic, bool bDuplicates, bool bLiterals)
{
	SIDEExtraction				sExtraction;
	CArrayIDEExtractDuplicates	apsDuplicates;
	CChars						szPrinted;
	size						uiDuplicate;
	bool						bGiven;

	sExtraction.Init();
	if (!mpcContent->GetExtractMethod()->FindExtraction(&sExtraction))
	{
		printf("Extract Method: nothing is selected\n");
	}
	else
	{
		szPrinted.Init();
		printf("%s", mpcContent->GetExtractMethod()->PrintExtraction(&sExtraction, &szPrinted));
		szPrinted.Kill();
		if (sExtraction.bPossible && szName)
		{
			sExtraction.bPointers = bPointers;
			sExtraction.bStatic = bStatic;
			apsDuplicates.Init();
			if (bDuplicates)
			{
				mpcContent->GetExtractMethod()->FindDuplicates(&sExtraction, &apsDuplicates);
				printf("Duplicates:%s", (apsDuplicates.NumElements() == 0) ? " none" : "");
				for (uiDuplicate = 0; uiDuplicate < apsDuplicates.NumElements(); uiDuplicate++)
				{
					szPrinted.Init();
					AppendIDELiteralsThere(&apsDuplicates.GetPtr(uiDuplicate)->asLiterals, &szPrinted);
					printf("%s line %d in %s%s%s", (uiDuplicate > 0) ? "," : "", (int)apsDuplicates.GetPtr(uiDuplicate)->iLine + 1, apsDuplicates.GetPtr(uiDuplicate)->sExtraction.szQualifier.Text(),
						   apsDuplicates.GetPtr(uiDuplicate)->sExtraction.sFunction.szOwnName.Text(), szPrinted.Text());
					szPrinted.Kill();
					apsDuplicates.GetPtr(uiDuplicate)->bChosen |= bLiterals;
				}
				printf("\n");
			}
			bGiven = mpcContent->GetExtractMethod()->GiveLiterals(&sExtraction, &apsDuplicates);
			szPrinted.Init(bGiven ? "" : "too many parameters");
			if (bGiven)
			{
				mpcContent->GetExtractMethod()->Extract(&sExtraction, szName, &szPrinted, &apsDuplicates);
			}
			printf("Status: %s\n", szPrinted.Text());
			szPrinted.Kill();
			mpcContent->GetExtractMethod()->KillDuplicates(&apsDuplicates);
			SaveScriptedEdits();
		}
	}
	sExtraction.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// extractable: what Extract Method found for the selection.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditExtractable(const char*, Ptr<CIDEEditorTab>)
{
	ExtractMethodStep(NULL, false, false, false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// extract:<...>: the selection extracted as a method with a name.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditExtract(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ExtractMethodStep(szArgument, false, false, false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// extractpointers:<...>: the selection extracted as a method with a name, what it would be given by reference
// given by pointer.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditExtractpointers(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ExtractMethodStep(szArgument, true, false, false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// extractstatic:<...>: the selection extracted as a static method with a name.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditExtractstatic(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ExtractMethodStep(szArgument, false, true, false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// extractduplicates:<...>: the selection extracted as a method with a name, the other places it is written made
// calls too.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditExtractduplicates(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ExtractMethodStep(szArgument, false, false, true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// extractliterals:<...>: the same, with the places whose literals are others too, a parameter in place of each.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditExtractliterals(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ExtractMethodStep(szArgument, false, false, true, true);
}


//////////////////////////////////////////////////////////////////////////
//
// What Introduce Typedef found for the selection; with szName, the typedef introduced with that name, for every
// place the type is written (bEvery) or the selected one; or, with bFiles, for every place in the file and in
// the files that #include it, which are printed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::IntroduceTypedefStep(const char* szName, bool bEvery, bool bFiles)
{
	SIDETypedef	sTypedef;
	CChars		szPrinted;

	sTypedef.Init();
	if (!mpcContent->GetIntroduceTypedef()->FindTypedef(&sTypedef))
	{
		printf("Introduce Typedef: nothing is selected\n");
	}
	else
	{
		szPrinted.Init();
		printf("%s", mpcContent->GetIntroduceTypedef()->PrintTypedef(&sTypedef, &szPrinted));
		szPrinted.Kill();
		if (szName)
		{
			if (sTypedef.bPossible && bFiles)
			{
				mpcContent->GetIntroduceTypedef()->FindIncluders(&sTypedef);
				szPrinted.Init();
				printf("%s", mpcContent->GetIntroduceTypedef()->PrintIncluders(&sTypedef, &szPrinted));
				szPrinted.Kill();
				mpcContent->GetIntroduceTypedef()->Introduce(&sTypedef, szName, true, true);
			}
			else if (sTypedef.bPossible)
			{
				mpcContent->GetIntroduceTypedef()->Introduce(&sTypedef, szName, bEvery);
			}
			SaveScriptedEdits();
		}
	}
	sTypedef.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// typedefable: what Introduce Typedef found for the selection.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditTypedefable(const char*, Ptr<CIDEEditorTab>)
{
	IntroduceTypedefStep(NULL, false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// typedef:<...>: a typedef introduced with a name for every place the selected type is written.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditTypedef(const char* szArgument, Ptr<CIDEEditorTab>)
{
	IntroduceTypedefStep(szArgument, true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// typedefone:<...>: a typedef introduced with a name for the selected place only.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditTypedefone(const char* szArgument, Ptr<CIDEEditorTab>)
{
	IntroduceTypedefStep(szArgument, false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// typedeffiles:<...>: a typedef introduced with a name for every place in the file and in the files that
// #include it, which are printed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditTypedeffiles(const char* szArgument, Ptr<CIDEEditorTab>)
{
	IntroduceTypedefStep(szArgument, true, true);
}


//////////////////////////////////////////////////////////////////////////
//
// What Inline Variable found for the variable at the caret; with bInline, it inlined if nothing stands in the
// way (what does is printed, and bAnyway inlines all the same, as Continue does).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::InlineVariableStep(bool bInline, bool bAnyway)
{
	SIDEInlining	sInlining;
	CChars			szPrinted;
	size			uiConflict;

	sInlining.Init();
	szPrinted.Init();
	if (!mpcContent->GetInlineVariable()->FindInlining(&sInlining))
	{
		printf("Inline Variable: no variable\n");
	}
	else
	{
		printf("%s", mpcContent->GetInlineVariable()->PrintInlining(&sInlining, &szPrinted));
		for (uiConflict = 0; uiConflict < sInlining.aszConflicts.NumElements(); uiConflict++)
		{
			printf("Conflict: %s\n", sInlining.aszConflicts.GetText(uiConflict));
		}
		if (sInlining.bPossible && bInline && ((sInlining.aszConflicts.NumElements() == 0) || bAnyway))
		{
			mpcContent->GetInlineVariable()->Inline(&sInlining);
			SaveScriptedEdits();
		}
	}
	szPrinted.Kill();
	sInlining.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// inlinable: what Inline Variable found for the variable at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditInlinable(const char*, Ptr<CIDEEditorTab>)
{
	InlineVariableStep(false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// inlinevariable: the variable at the caret inlined, if nothing stands in the way.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditInlinevariable(const char*, Ptr<CIDEEditorTab>)
{
	InlineVariableStep(true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// inlinevariable:anyway: the variable at the caret inlined, whatever stands in the way.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditInlinevariableAnyway(const char*, Ptr<CIDEEditorTab>)
{
	InlineVariableStep(true, true);
}


//////////////////////////////////////////////////////////////////////////
//
// What Move to Namespace finds at the caret; with szNamespace, it moved to that namespace ("A::B", empty for the
// global one; bUsings: with using-declarations), with the functions that take it as the dialog has them,
// ticked, or without them (bAlone).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::MoveNamespaceStep(const char* szNamespace, bool bUsings, bool bAlone)
{
	SIDENamespaceMove	sMove;
	CChars				szPrinted;
	CChars				szStatus;

	sMove.Init();
	szPrinted.Init();
	szStatus.Init();
	if (!mpcContent->GetMoveNamespace()->FindMove(&sMove))
	{
		printf("Move to Namespace: nothing\n");
	}
	else
	{
		printf("%s", mpcContent->GetMoveNamespace()->PrintMove(&sMove, &szPrinted));
		if (sMove.bMovable && szNamespace)
		{
			if (!bAlone)
			{
				mpcContent->GetMoveNamespace()->TakeAllWith(&sMove);
			}
			mpcContent->GetMoveNamespace()->Move(&sMove, szNamespace, bUsings, &szStatus);
			printf("Move to Namespace status: %s\n", szStatus.Text());
			SaveScriptedEdits();
		}
	}
	mpcContent->GetMoveNamespace()->KillUnits();
	szStatus.Kill();
	szPrinted.Kill();
	sMove.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// movablenamespace: what Move to Namespace finds at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMovablenamespace(const char*, Ptr<CIDEEditorTab>)
{
	MoveNamespaceStep(NULL, false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// movetonamespace:<...>: what is at the caret moved to a namespace ("movetonamespace:A::B", "movetonamespace:" for
// the global one), with the functions that take it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMovetonamespace(const char* szArgument, Ptr<CIDEEditorTab>)
{
	MoveNamespaceStep(szArgument, false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// movetonamespaceusings:<...>: what is at the caret moved to a namespace, with using-declarations.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMovetonamespaceusings(const char* szArgument, Ptr<CIDEEditorTab>)
{
	MoveNamespaceStep(szArgument, true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// movetonamespacealone:<...>: what is at the caret moved to a namespace, without the functions that take it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMovetonamespacealone(const char* szArgument, Ptr<CIDEEditorTab>)
{
	MoveNamespaceStep(szArgument, false, true);
}


//////////////////////////////////////////////////////////////////////////
//
// copyclass:<...>:
// The class at the caret copied under a name ("copyclass:CDrum"), if it can be.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditCopyclass(const char* szArgument, Ptr<CIDEEditorTab>)
{
	SIDEClassMove	sMove;
	CChars			szProblem;
	CChars			szStem;

	sMove.Init();
	szProblem.Init();
	szStem.Init();
	if (!mpcContent->GetMoveClass()->FindMove(&sMove, true))
	{
		printf("Copy Class: no class\n");
	}
	else if (!sMove.bMovable)
	{
		printf("Copy Class: can't be copied: %s\n", sMove.szWhyNot.Text());
	}
	else if (mpcContent->GetMoveClass()->FindCopyProblem(&sMove, szArgument, &szStem, &szProblem))
	{
		printf("Copy Class: %s\n", szProblem.Text());
	}
	else
	{
		printf("Copy Class: %s\n", mpcContent->GetMoveClass()->Move(&sMove, szStem.Text(), NULL, szArgument) ? "copied" : "not copied");
	}
	szStem.Kill();
	szProblem.Kill();
	sMove.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What Move Class to Its Own Files found for the class at the caret; with szStem, the class moved to files of
// that name (empty for the name suggested), if they can have it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::MoveClassStep(const char* szStem)
{
	SIDEClassMove	sMove;
	CChars			szPrinted;
	CChars			szProblem;

	sMove.Init();
	szPrinted.Init();
	if (!mpcContent->GetMoveClass()->FindMove(&sMove))
	{
		printf("Move Class: no class\n");
	}
	else if ((szStem == NULL) || !sMove.bMovable)
	{
		printf("%s", mpcContent->GetMoveClass()->PrintMove(&sMove, &szPrinted));
	}
	else
	{
		if (szStem[0] == '\0')
		{
			szStem = sMove.szStem.Text();
		}
		szProblem.Init();
		if (mpcContent->GetMoveClass()->FindProblem(&sMove, szStem, &szProblem))
		{
			printf("Move Class: %s\n", szProblem.Text());
		}
		else
		{
			printf("Move Class: %s\n", mpcContent->GetMoveClass()->Move(&sMove, szStem) ? "moved" : "not moved");
		}
		szProblem.Kill();
	}
	szPrinted.Kill();
	sMove.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// movableclass: what Move Class to Its Own Files found for the class at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMovableclass(const char*, Ptr<CIDEEditorTab>)
{
	MoveClassStep(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// moveclass:<...>: the class at the caret moved to files of a name ("moveclass:Drum"; "moveclass:" for the name
// suggested).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMoveclass(const char* szArgument, Ptr<CIDEEditorTab>)
{
	MoveClassStep(szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// printlabel:
// The label the compiler gives the function declared at the caret, for the build configuration's processor:
// "Label: _CBrush__Mix", or "Label: none".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditPrintlabel(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szLabel;

	szLabel.Init();
	printf("Label: %s\n", mpcContent->GetRenameAssembly()->AppendCaretLabel(&szLabel) ? szLabel.Text() : "none");
	szLabel.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What Change Signature found for the function at the caret; with szSpec, its signature changed to a list
// (CIDEChangeSignature::ParseChange: "1;0=iFirst;+int|iNew|5|;return=int;name=Start"), if nothing stands in the
// way or bAnyway: what stands in the way is printed, each as "Conflict: ...".  What is edited is saved if
// renamesearch's s is given.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ChangeSignatureStep(const char* szSpec, bool bAnyway)
{
	SIDESignature		sSignature;
	SIDESignatureChange	sChange;
	CArrayChars			aszConflicts;
	CChars				szPrinted;
	CChars				szProblem;
	size				uiConflict;

	sSignature.Init();
	if (!mpcContent->GetSignatures()->FindSignature(&sSignature))
	{
		printf("Change Signature: nothing at the caret\n");
	}
	else
	{
		szPrinted.Init();
		printf("%s", mpcContent->GetSignatures()->PrintSignature(&sSignature, &szPrinted));
		szPrinted.Kill();
		if (sSignature.bChangeable && szSpec)
		{
			sChange.Init();
			szProblem.Init();
			aszConflicts.Init();
			if (!mpcContent->GetChangeSignature()->ParseChange(&sSignature, szSpec, &sChange, &szProblem))
			{
				printf("Change Signature: %s\n", szProblem.Text());
			}
			else
			{
				szPrinted.Init();
				mpcContent->GetChangeSignature()->AppendNewSignature(&sSignature, &sChange, &szPrinted);
				printf("New signature: %s\n", szPrinted.Text());
				szPrinted.Kill();
				mpcContent->GetChangeSignature()->FindConflicts(&sSignature, &sChange, &aszConflicts);
				for (uiConflict = 0; uiConflict < aszConflicts.NumElements(); uiConflict++)
				{
					printf("Conflict: %s\n", aszConflicts.GetText(uiConflict));
				}
				if ((aszConflicts.NumElements() == 0) || bAnyway)
				{
					mpcContent->GetChangeSignature()->Change(&sSignature, &sChange);
					SaveScriptedEdits();
				}
				else
				{
					printf("Change Signature: not changed\n");
				}
			}
			aszConflicts.Kill();
			szProblem.Kill();
			sChange.Kill();
		}
	}
	sSignature.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// changeable: what Change Signature found for the function at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditChangeable(const char*, Ptr<CIDEEditorTab>)
{
	ChangeSignatureStep(NULL, false);
}


//////////////////////////////////////////////////////////////////////////
//
// changesignature:<...>: the function at the caret's signature changed to a list, if nothing stands in the way.
// The list is CIDEChangeSignature::ParseChange's: parameters kept by their index, new ones with +, "name=",
// "return="; one that names no parameter keeps them all, and "-" takes them all out.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditChangesignature(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ChangeSignatureStep(szArgument, false);
}


//////////////////////////////////////////////////////////////////////////
//
// changesignatureanyway:<...>: the function at the caret's signature changed to a list, whatever stands in the
// way.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditChangesignatureanyway(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ChangeSignatureStep(szArgument, true);
}


//////////////////////////////////////////////////////////////////////////
//
// introducecandidates:
// With nothing selected, the expressions at the caret that Introduce Variable offers, innermost first, as
// "Expressions: a | a + b | f(a + b)".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditIntroducecandidates(const char*, Ptr<CIDEEditorTab>)
{
	CArrayChars	aszCandidates;
	size		uiCandidates;
	size		uiCandidate;

	aszCandidates.Init();
	uiCandidates = mpcContent->GetIntroduceVariable()->FindCandidates(&aszCandidates);
	printf("Expressions:");
	for (uiCandidate = 0; uiCandidate < uiCandidates; uiCandidate++)
	{
		printf("%s %s", (uiCandidate > 0) ? " |" : "", aszCandidates.GetText(uiCandidate));
	}
	printf("\n");
	aszCandidates.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// introducechoose:<...>:
// With nothing selected, one of the expressions at the caret that Introduce Variable offers chosen, from 0,
// which selects it (introducechoose:<n>).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditIntroducechoose(const char* szArgument, Ptr<CIDEEditorTab>)
{
	CArrayChars	aszCandidates;

	aszCandidates.Init();
	mpcContent->GetIntroduceVariable()->FindCandidates(&aszCandidates);
	mpcContent->GetIntroduceVariable()->ChooseCandidate((size)atoi(szArgument));
	aszCandidates.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the selection can be introduced (as a variable, a field, a constant or a parameter); if it can't,
// why is printed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScript::FindPossibleIntroduction(SIDEIntroduction* psIntroduction)
{
	if (!mpcContent->GetIntroduceVariable()->FindIntroduction(psIntroduction))
	{
		printf("Introduce: nothing is selected\n");
		return false;
	}
	else if (!psIntroduction->bPossible)
	{
		printf("Introduce: can't be: %s\n", psIntroduction->szWhyNot.Text());
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The selection introduced as iKind (a field, a constant or a parameter) with a name, for every occurrence of it
// (szGiven; empty for the one suggested; bInInit: assigned in the class's Init; bRemoveParameters false: no
// parameter removed; bWholeFile: for every occurrence in the file, with how many the function and the file
// have).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::IntroduceStep(int iKind, const char* szGiven, bool bInInit, bool bRemoveParameters, bool bWholeFile)
{
	SIDEIntroduction	sIntroduction;
	CChars				szName;

	sIntroduction.Init();
	if (FindPossibleIntroduction(&sIntroduction))
	{
		sIntroduction.bInInit = bInInit;
		sIntroduction.bRemoveParameters = bRemoveParameters;
		if (bWholeFile)
		{
			sIntroduction.bWholeFile = true;
			printf("Introduce Constant: %d in the function, %d in the file\n", (int)sIntroduction.asOccurrences.NumElements(), (int)sIntroduction.asFileOccurrences.NumElements());
		}
		szName.Init(szGiven);
		if (szName.Empty())
		{
			mpcContent->GetIntroduceVariable()->AppendSuggestedName(&sIntroduction, iKind, &szName);
		}
		mpcContent->GetIntroduceVariable()->Introduce(&sIntroduction, szName.Text(), true, NULL, iKind);
		szName.Kill();
		SaveScriptedEdits();
	}
	sIntroduction.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// introducefield:<...>: the selection introduced as a field ("introducefield:miCount"; no name: the one
// suggested).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditIntroducefield(const char* szArgument, Ptr<CIDEEditorTab>)
{
	IntroduceStep(IDE_INTRODUCE_FIELD, szArgument, false, true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// introducefieldinit:<...>: the selection introduced as a field assigned in the class's Init.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditIntroducefieldinit(const char* szArgument, Ptr<CIDEEditorTab>)
{
	IntroduceStep(IDE_INTRODUCE_FIELD, szArgument, true, true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// introduceconstant:<...>: the selection introduced as a constant.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditIntroduceconstant(const char* szArgument, Ptr<CIDEEditorTab>)
{
	IntroduceStep(IDE_INTRODUCE_CONSTANT, szArgument, false, true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// introduceconstantfile:<...>: the selection introduced as a constant for every occurrence in the file, with how
// many the function and the file have.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditIntroduceconstantfile(const char* szArgument, Ptr<CIDEEditorTab>)
{
	IntroduceStep(IDE_INTRODUCE_CONSTANT, szArgument, false, true, true);
}


//////////////////////////////////////////////////////////////////////////
//
// introduceparameter:<...>: the selection introduced as a parameter.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditIntroduceparameter(const char* szArgument, Ptr<CIDEEditorTab>)
{
	IntroduceStep(IDE_INTRODUCE_PARAMETER, szArgument, false, true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// introduceparameterkeep:<...>: the selection introduced as a parameter, no parameter removed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditIntroduceparameterkeep(const char* szArgument, Ptr<CIDEEditorTab>)
{
	IntroduceStep(IDE_INTRODUCE_PARAMETER, szArgument, false, false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// introduciblekinds:
// What the selection would be called as each kind (a field, a constant, a parameter) and why it can't be one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditIntroduciblekinds(const char*, Ptr<CIDEEditorTab>)
{
	SIDEIntroduction	sIntroduction;
	CChars				szName;
	const char*			szProblem;
	int					iKind;

	static const char*	aszKinds[] = { "Variable", "Field", "Constant", "Parameter" };

	sIntroduction.Init();
	if (FindPossibleIntroduction(&sIntroduction))
	{
		for (iKind = IDE_INTRODUCE_FIELD; iKind <= IDE_INTRODUCE_PARAMETER; iKind++)
		{
			szName.Init();
			mpcContent->GetIntroduceVariable()->AppendSuggestedName(&sIntroduction, iKind, &szName);
			szProblem = mpcContent->GetIntroduceVariable()->GetKindProblem(&sIntroduction, iKind);
			printf("Introduce %s: %s%s%s\n", aszKinds[iKind], szName.Text(), szProblem ? ", can't be: " : "", szProblem ? szProblem : "");
			szName.Kill();
		}
	}
	sIntroduction.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What Introduce Variable would do for the selection; with szName, the variable introduced with that name, for
// every occurrence of the expression (bEvery) or the selected one.  What is edited is saved if renamesearch's s
// is given.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::IntroduceVariableStep(const char* szName, bool bEvery)
{
	SIDEIntroduction	sIntroduction;
	CChars				szPrinted;

	sIntroduction.Init();
	if (!mpcContent->GetIntroduceVariable()->FindIntroduction(&sIntroduction))
	{
		printf("Introduce Variable: nothing is selected\n");
	}
	else
	{
		szPrinted.Init();
		printf("%s", mpcContent->GetIntroduceVariable()->PrintIntroduction(&sIntroduction, &szPrinted));
		szPrinted.Kill();
		if (szName)
		{
			if (sIntroduction.bPossible)
			{
				mpcContent->GetIntroduceVariable()->Introduce(&sIntroduction, szName, bEvery);
			}
			SaveScriptedEdits();
		}
	}
	sIntroduction.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// introducible: what Introduce Variable would do for the selection.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditIntroducible(const char*, Ptr<CIDEEditorTab>)
{
	IntroduceVariableStep(NULL, false);
}


//////////////////////////////////////////////////////////////////////////
//
// introduce:<...>: a variable introduced with a name for every occurrence of the selected expression.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditIntroduce(const char* szArgument, Ptr<CIDEEditorTab>)
{
	IntroduceVariableStep(szArgument, true);
}


//////////////////////////////////////////////////////////////////////////
//
// introduceone:<...>: a variable introduced with a name for the selected expression only.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditIntroduceone(const char* szArgument, Ptr<CIDEEditorTab>)
{
	IntroduceVariableStep(szArgument, false);
}


//////////////////////////////////////////////////////////////////////////
//
// safedeletesearch:<...>:
// safedeletesearch:<c|-><t|->: Safe Delete's searches in comments and strings, and for text occurrences.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditSafedeletesearch(const char* szArgument, Ptr<CIDEEditorTab>)
{
	mpcContent->GetSafeDelete()->SetSearches(szArgument[0] == 'c', (szArgument[0] != '\0') && (szArgument[1] == 't'));
}


//////////////////////////////////////////////////////////////////////////
//
// What Safe Delete would take out for what is at the caret and what would be left using it; with bDelete, it
// deleted if nothing uses it, or whatever uses it (bAnyway).  What is edited is saved if renamesearch's s is
// given.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::SafeDeleteStep(bool bDelete, bool bAnyway)
{
	SIDESafeDeletion	sDeletion;
	CChars				szPrinted;

	sDeletion.Init();
	if (!mpcContent->GetSafeDelete()->FindDeletion(&sDeletion))
	{
		printf("Safe Delete: nothing at the caret\n");
	}
	else
	{
		szPrinted.Init();
		printf("%s", mpcContent->GetSafeDelete()->PrintDeletion(&sDeletion, &szPrinted));
		szPrinted.Kill();
		if (sDeletion.bDeletable && bDelete && ((sDeletion.NumUsages() == 0) || bAnyway))
		{
			mpcContent->GetSafeDelete()->Delete(&sDeletion);
			SaveScriptedEdits();
		}
		else if (sDeletion.bDeletable && bDelete)
		{
			printf("Safe Delete: not deleted, it is used\n");
		}
	}
	sDeletion.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// safedeletable: what Safe Delete would take out for what is at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditSafedeletable(const char*, Ptr<CIDEEditorTab>)
{
	SafeDeleteStep(false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// fixfinding:<text>: the fix of the last Analyse Solution's first finding
// with <text> in it ("[UnusedFunction] Sum(") applied, without its
// refactoring's dialogs: "Fix: Safe Delete Sum(int*, int)", then "Fixed"
// or "Not fixed" (printstatus has why).  A finding of several symbols
// goes on being fixed after the step: the fixed step waits for it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditFixfinding(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEFindingFixes>	pFixes;
	CChars					szName;
	int32					iFix;

	pFixes = mpcContent->GetBuilding()->GetFixes();
	iFix = pFixes->FindFixWith(szArgument);
	if (iFix == -1)
	{
		printf("Fix: no finding with a fix has %s\n", szArgument);
		return;
	}
	szName.Init();
	printf("Fix: %s\n", pFixes->AppendFixName((size)iFix, &szName));
	szName.Kill();
	printf("%s\n", pFixes->Apply((size)iFix, false) ? "Fixed" : "Not fixed");
	SaveScriptedEdits();
}


//////////////////////////////////////////////////////////////////////////
//
// printfixes: the fixes the last Analyse Solution's findings have that
// haven't been applied, a line each, as "Fixes: 2" then their names.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditPrintfixes(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEFindingFixes>	pFixes;
	CChars					szName;
	size					i;

	pFixes = mpcContent->GetBuilding()->GetFixes();
	printf("Fixes: %u\n", (unsigned)pFixes->NumFixes());
	for (i = 0; i < pFixes->NumFixes(); i++)
	{
		szName.Init();
		printf("  %s\n", pFixes->AppendFixName(i, &szName));
		szName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// fixall:<check>: Fix All of the check's findings of the last Analyse
// Solution, one after another (the fixed step waits for the last).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditFixall(const char* szArgument, Ptr<CIDEEditorTab>)
{
	mpcContent->GetBuilding()->GetFixes()->ApplyAll(szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// printnotfixed: the edits saved (as renamesearch's s says), then the
// fixes the last Fix All couldn't make, as "Not fixed: 1" then each
// one's name and why.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditPrintnotfixed(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEFindingFixes>	pFixes;
	size					i;

	SaveScriptedEdits();
	pFixes = mpcContent->GetBuilding()->GetFixes();
	printf("Not fixed: %u\n", (unsigned)pFixes->NumNotFixed());
	for (i = 0; i < pFixes->NumNotFixed(); i++)
	{
		printf("  %s\n", pFixes->GetNotFixed(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// safedelete: what is at the caret deleted, if nothing uses it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditSafedelete(const char*, Ptr<CIDEEditorTab>)
{
	SafeDeleteStep(true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// safedelete:anyway: what is at the caret deleted, whatever uses it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditSafedeleteAnyway(const char*, Ptr<CIDEEditorTab>)
{
	SafeDeleteStep(true, true);
}


//////////////////////////////////////////////////////////////////////////
//
// What Rename would rename at the caret; with szNewName, it renamed to that.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::RenameAtCaret(const char* szNewName)
{
	SIDERenameTarget	sTarget;

	sTarget.Init();
	if (!mpcContent->GetRename()->FindRenameTarget(&sTarget))
	{
		printf("Rename: nothing at the caret\n");
	}
	else if (!sTarget.bRenamable)
	{
		printf("Rename: %s [%s] can't be renamed: %s\n", sTarget.szName.Text(), sTarget.szKey.Text(), sTarget.szWhyNot.Text());
	}
	else if (szNewName && mpcContent->GetRename()->FindNameProblem(&sTarget, szNewName))
	{
		//As the dialog refuses it.
		printf("Rename: %s [%s] can't be %s: %s\n", sTarget.szName.Text(), sTarget.szKey.Text(), szNewName, mpcContent->GetRename()->FindNameProblem(&sTarget, szNewName));
	}
	else if (szNewName)
	{
		mpcContent->GetRename()->RenameClass(&sTarget, szNewName, gbIDEScriptClassFiles);
		SaveScriptedEdits();
		printf("Rename: %s [%s] to %s\n", sTarget.szName.Text(), sTarget.szKey.Text(), szNewName);
	}
	else
	{
		printf("Rename: %s [%s] at %d places, %d overrides\n", sTarget.szName.Text(), sTarget.szKey.Text(), (int)sTarget.asLocations.NumElements(), (int)sTarget.uiOverrides);
		if (sTarget.uiFamily > 0)
		{
			printf("Rename family: %s in %s\n", sTarget.szFamily.Text(), sTarget.szFamilyWhere.Text());
		}
	}
	sTarget.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// renamable: what Rename would rename at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditRenamable(const char*, Ptr<CIDEEditorTab>)
{
	RenameAtCaret(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// rename:<...>: what is at the caret renamed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditRename(const char* szArgument, Ptr<CIDEEditorTab>)
{
	RenameAtCaret(szArgument);
}
