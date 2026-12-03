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


//HCP65_IDE_EDIT's steps for the editor and the refactorings (CIDEScript::RunEditStep), the first of FindEditStep's
//tables in IDEScript.cpp.


//////////////////////////////////////////////////////////////////////////
//
// open:<...>.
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
// renamefile:<...>, renamefilerelated:<...> (with a file open):
// Rename File on the active tab's file (Rename File's core, without its dialog), with its related files for
// renamefilerelated.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditRenamefile(const char* szStep, Ptr<CIDEEditorTab> pTab)
{
	CArrayIDEFileRenames	asRenames;
	CChars					szFileName;
	bool					bRelated;

	bRelated = (szStep[10] != ':');
	szFileName.Init(pTab->GetFileName());
	asRenames.Init();
	mpcContent->GetFileRename()->AddRenames(szFileName.Text(), strchr(szStep, ':') + 1, bRelated, &asRenames);
	mpcContent->GetFileRename()->RenameFiles(&asRenames, gbIDEScriptFileComments, gbIDEScriptFileText);
	KillIDEFileRenames(&asRenames);
	szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// printcheckerrors (with a file open):
// The active file's unit checked as a refactoring checks it (with its build configuration's compile options), and
// the check's errors in it printed: its line and message.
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
// generatedefinition, generatedeclaration, movedefinitionout, movedefinitionin:
// What a declaration and its definition are to each other, for the function at the caret (CIDEDefinitions):
// "Definitions: done" or "Definitions: refused", after the status line's "Status: ...".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditGeneratedefinition(const char* szStep, Ptr<CIDEEditorTab>)
{
	bool	bDone;

	if (strcmp(szStep, "generatedefinition") == 0)
	{
		bDone = mpcContent->GetDefinitions()->GenerateDefinition();
	}
	else if (strcmp(szStep, "generatedeclaration") == 0)
	{
		bDone = mpcContent->GetDefinitions()->GenerateDeclaration();
	}
	else if (strcmp(szStep, "movedefinitionout") == 0)
	{
		bDone = mpcContent->GetDefinitions()->MoveDefinitionOut();
	}
	else
	{
		bDone = mpcContent->GetDefinitions()->MoveDefinitionIn();
	}
	printf("Definitions: %s\n", bDone ? "done" : "refused");
	if (bDone && gbIDEScriptRenameSaves)
	{
		mpcContent->GetDocuments()->SaveAllFiles();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pullable..., pushable..., pullup..., pushdown...:
// What Pull Members Up or Push Members Down found for the class at the caret (pullable, pushable); or the move
// made as "pullup:CVessel|Fill(int, int);miLevel|Vent()" asks (CIDEMoveMembers::ParseSpec: the class to, the
// members, those to be abstract), if nothing stands in the way: what does is printed, a line each, and
// "pullupanyway:" moves all the same, as Continue does in Problems Detected.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditPullable(const char* szStep, Ptr<CIDEEditorTab>)
{
	SIDEMembersMove	sMove;
	CArrayChars		aszConflicts;
	CChars			szPrinted;
	CChars			szProblem;
	const char*		szSpec;
	size			uiConflict;
	bool			bUp;
	bool			bAnyway;

	bUp = (strncmp(szStep, "pull", 4) == 0);
	szSpec = strchr(szStep, ':');
	bAnyway = (strstr(szStep, "anyway:") != NULL) && (strstr(szStep, "anyway:") < szSpec + 1);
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
		if (!mpcContent->GetMoveMembers()->ParseSpec(&sMove, szSpec + 1, &szProblem))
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
				if (gbIDEScriptRenameSaves)
				{
					mpcContent->GetDocuments()->SaveAllFiles();
				}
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
// movablefunction, movefunction:<...>:
// What Move to File found for the function or variable at the caret (movablefunction); or it moved to a
// header ("movefunction:Gauge.h"), if it can go there.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMovablefunction(const char* szStep, Ptr<CIDEEditorTab>)
{
	SIDEFunctionMove	sMove;
	CChars				szPrinted;
	CChars				szProblem;
	CChars				szHeader;
	CChars				szSource;

	sMove.Init();
	szPrinted.Init();
	if (!mpcContent->GetMoveClass()->FindFunctionMove(&sMove))
	{
		printf("Move to File: no function\n");
	}
	else if ((strcmp(szStep, "movablefunction") == 0) || !sMove.bMovable)
	{
		printf("%s", mpcContent->GetMoveClass()->PrintFunctionMove(&sMove, &szPrinted));
	}
	else
	{
		szProblem.Init();
		szHeader.Init();
		szSource.Init();
		if (mpcContent->GetMoveClass()->FindFunctionProblem(&sMove, &szStep[13], &szHeader, &szSource, &szProblem))
		{
			printf("Move to File: %s\n", szProblem.Text());
		}
		else
		{
			printf("Move to File: %s\n", mpcContent->GetMoveClass()->MoveFunction(&sMove, szHeader.Text(), szSource.Text()) ? "moved" : "not moved");
			if (gbIDEScriptRenameSaves)
			{
				mpcContent->GetDocuments()->SaveAllFiles();
			}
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
// extractsuperclass:<...>, extractinterface:<...>, extractclass:<...>:
// A class extracted from the class at the caret: "extractsuperclass:CVessel|Fill(int);miLevel|Vent()" (the
// members, and those only declared in it, pure virtual), "extractinterface:IFillable|Fill(int)",
// "extractclass:CGauge|mcGauge|miLevel;GetLevel()" (the field too).  What stands in the way is printed and
// nothing done; with ":anyway" after the step's name it is done all the same.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditExtractsuperclass(const char* szStep, Ptr<CIDEEditorTab>)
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
	int				iKind;
	bool			bAnyway;

	iKind = (szStep[7] == 's') ? IDE_EXTRACT_SUPERCLASS : ((szStep[7] == 'i') ? IDE_EXTRACT_INTERFACE : IDE_EXTRACT_DELEGATE);
	bAnyway = (strstr(szStep, ":anyway:") != NULL);
	szSpec.Init(bAnyway ? strstr(szStep, ":anyway:") + 8 : strchr(szStep, ':') + 1);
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
	if (gbIDEScriptRenameSaves)
	{
		mpcContent->GetDocuments()->SaveAllFiles();
	}
	szPrinted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// templateparameter, extracttemplate:<...>:
// What Extract Template Parameter found for the type at the caret (templateparameter): the type, its function
// and whether the calls' arguments say what it is, or its class; or it done with the parameter named
// ("extracttemplate:M"; "extracttemplate:M:CTankTemplate" for a class, with the template's name).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditTemplateparameter(const char* szStep, Ptr<CIDEEditorTab>)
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
	else if (sExtraction.bClass && (strcmp(szStep, "templateparameter") == 0))
	{
		printf("Extract Template Parameter: %s in the class %s, to be %s\n", sExtraction.szType.Text(), sExtraction.szClassKey.Text(), sExtraction.szSuggestedClass.Text());
	}
	else if (sExtraction.bClass)
	{
		szColon = strchr(&szStep[16], ':');
		szParameter.Init();
		szParameter.AppendSubString(szStep, 16, szColon ? (size)(szColon - szStep) : strlen(szStep));
		if (mpcContent->GetTemplateParameter()->GetClassProblem(&sExtraction, szParameter.Text(), szColon ? szColon + 1 : ""))
		{
			printf("Extract Template Parameter: %s\n", mpcContent->GetTemplateParameter()->GetClassProblem(&sExtraction, szParameter.Text(), szColon ? szColon + 1 : ""));
		}
		else
		{
			mpcContent->GetTemplateParameter()->ExtractClass(&sExtraction, szParameter.Text(), szColon + 1, &szPrinted);
			printf("Status: %s\n", szPrinted.Text());
			if (gbIDEScriptRenameSaves)
			{
				mpcContent->GetDocuments()->SaveAllFiles();
			}
		}
		szParameter.Kill();
	}
	else if (strcmp(szStep, "templateparameter") == 0)
	{
		printf("Extract Template Parameter: %s in %s, %s\n", sExtraction.szType.Text(), sExtraction.sSignature.szName.Text(), sExtraction.bDeduced ? "the calls' arguments say it" : "the calls must name it");
	}
	else if (mpcContent->GetTemplateParameter()->GetProblem(&sExtraction, &szStep[16]))
	{
		printf("Extract Template Parameter: %s\n", mpcContent->GetTemplateParameter()->GetProblem(&sExtraction, &szStep[16]));
	}
	else
	{
		mpcContent->GetTemplateParameter()->Extract(&sExtraction, &szStep[16], &szPrinted);
		printf("Status: %s\n", szPrinted.Text());
		if (gbIDEScriptRenameSaves)
		{
			mpcContent->GetDocuments()->SaveAllFiles();
		}
	}
	szPrinted.Kill();
	sExtraction.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// inlinableconstant, inlineconstant, inlineconstant:this:
// What Inline found for the constant at the caret (inlinableconstant); or it inlined, every use with the
// constant taken out (inlineconstant) or the use at the caret only (inlineconstant:this).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditInlinableconstant(const char* szStep, Ptr<CIDEEditorTab>)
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
		if (strcmp(szStep, "inlinableconstant") != 0)
		{
			mpcContent->GetInlineVariable()->InlineConstant(&sInlining, strcmp(szStep, "inlineconstant:this") == 0, &szPrinted);
			printf("Status: %s\n", szPrinted.Text());
			if (gbIDEScriptRenameSaves)
			{
				mpcContent->GetDocuments()->SaveAllFiles();
			}
		}
		szPrinted.Kill();
	}
	sInlining.Kill();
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
	if (gbIDEScriptRenameSaves)
	{
		mpcContent->GetDocuments()->SaveAllFiles();
	}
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
	Ptr<CCommand>		pCommand;
	size				uiAction;

	sContext.Init();
	mpcContent->GetContextActions()->FindActions(&sContext);
	printf("Context actions:%s", (sContext.aszCommands.NumElements() == 0) ? " none" : "");
	for (uiAction = 0; uiAction < sContext.aszCommands.NumElements(); uiAction++)
	{
		pCommand = mpcContent->GetCommands()->Find(sContext.aszCommands.GetText(uiAction));
		printf("%s %s", (uiAction > 0) ? " |" : "", pCommand.IsNotNull() ? pCommand->GetCaption() : sContext.aszCommands.GetText(uiAction));
	}
	printf("\n");
	sContext.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// functiontomember, membertofunction:
// The function at the caret made a member function of its first parameter's class (or a member function a
// function), with what the status bar would say.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditFunctiontomember(const char* szStep, Ptr<CIDEEditorTab>)
{
	CChars	szPrinted;

	szPrinted.Init();
	mpcContent->GetConvertMember()->Convert(strcmp(szStep, "functiontomember") == 0, &szPrinted);
	printf("Status: %s\n", szPrinted.Empty() ? "nothing at the caret" : szPrinted.Text());
	if (gbIDEScriptRenameSaves)
	{
		mpcContent->GetDocuments()->SaveAllFiles();
	}
	szPrinted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// makeconst..., makestatic:
// The member function at the caret made const (makeconst; "makeconst:a" whatever its bodies do that a const
// function can't, which is printed) or static (makestatic), with what the status bar would say.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMakeconst(const char* szStep, Ptr<CIDEEditorTab>)
{
	SIDEQualifierChange	sChange;
	CChars				szPrinted;
	size				uiConflict;
	bool				bStatic;

	bStatic = (strcmp(szStep, "makestatic") == 0);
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
		if ((sChange.aszConflicts.NumElements() == 0) || (strcmp(szStep, "makeconst:a") == 0))
		{
			mpcContent->GetMemberQualifier()->Change(&sChange, &szPrinted);
			printf("Status: %s\n", szPrinted.Text());
			if (gbIDEScriptRenameSaves)
			{
				mpcContent->GetDocuments()->SaveAllFiles();
			}
		}
	}
	szPrinted.Kill();
	sChange.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// templateinterface, templateinterface:comment, templateinterface:class:<...>, templateinterface:derive:<...>:
// What the template the caret is in needs of its parameters (templateinterface); or that written as a comment
// over it, or as an abstract class with a name.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditTemplateinterface(const char* szStep, Ptr<CIDEEditorTab>)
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
		if (szStep[17] == ':')
		{
			szPrinted.Clear();
			if (szStep[18] == 'd')
			{
				//templateinterface:derive:<Name>: as a class, the classes it is used with made to derive from it.
				mpcContent->GetTemplateInterface()->Write(&sInterface, IDE_INTERFACE_CLASS, &szStep[25], &szPrinted, true);
			}
			else
			{
				mpcContent->GetTemplateInterface()->Write(&sInterface, (szStep[19] == 'l') ? IDE_INTERFACE_CLASS : IDE_INTERFACE_COMMENT, (szStep[19] == 'l') ? &szStep[24] : "", &szPrinted);
			}
			printf("Status: %s\n", szPrinted.Text());
			if (gbIDEScriptRenameSaves)
			{
				mpcContent->GetDocuments()->SaveAllFiles();
			}
		}
	}
	szPrinted.Kill();
	sInterface.Kill();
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
// convertableenum, enumtoclass:
// What Convert Enum to Enum Class found for the enum at the caret (convertableenum); or it converted, with what
// the status bar would say.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditConvertableenum(const char* szStep, Ptr<CIDEEditorTab>)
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
		if (strcmp(szStep, "enumtoclass") == 0)
		{
			szPrinted.Clear();
			mpcContent->GetConvertEnum()->Convert(&sConversion, &szPrinted);
			printf("Status: %s\n", szPrinted.Text());
			if (gbIDEScriptRenameSaves)
			{
				mpcContent->GetDocuments()->SaveAllFiles();
			}
		}
	}
	szPrinted.Kill();
	sConversion.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pointertoreference, referencetopointer:
// The parameter or local variable at the caret made a reference (or a pointer), with what the status bar
// would say: what was changed, or why nothing was.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditPointertoreference(const char* szStep, Ptr<CIDEEditorTab>)
{
	CChars	szPrinted;

	szPrinted.Init();
	if (!mpcContent->GetConvertPointer()->Convert(strcmp(szStep, "pointertoreference") == 0, &szPrinted) && szPrinted.Empty())
	{
		szPrinted.Set("nothing at the caret");
	}
	printf("Status: %s\n", szPrinted.Text());
	if (gbIDEScriptRenameSaves)
	{
		mpcContent->GetDocuments()->SaveAllFiles();
	}
	szPrinted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// macro, macroconvert, macroenum:<...>, macroinline:<...>:
// The macro at the caret: its #define, its uses and what Convert Macro would make of it (macro); or it
// converted (macroconvert), the #defines it stands among made an enum ("macroenum:EName", no name for an
// enum without one), or it inlined ("macroinline:all" at every use, "macroinline:this" at the caret's).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMacro(const char* szStep, Ptr<CIDEEditorTab>)
{
	SIDEMacro	sMacro;
	CChars		szPrinted;
	size		uiConflict;
	int			iMode;

	sMacro.Init();
	szPrinted.Init();
	if (!mpcContent->GetConvertMacro()->FindMacro(&sMacro))
	{
		printf("Macro: none\n");
	}
	else if (strncmp(szStep, "macroinline:", 12) == 0)
	{
		iMode = (strcmp(&szStep[12], "this") == 0) ? IDE_MACRO_INLINE_THIS : IDE_MACRO_INLINE_ALL;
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
	else
	{
		mpcContent->GetConvertMacro()->FindConversion(&sMacro);
		if (strcmp(szStep, "macro") == 0)
		{
			printf("%s", mpcContent->GetConvertMacro()->PrintMacro(&sMacro, &szPrinted));
		}
		else if (strncmp(szStep, "macroenum:", 10) == 0)
		{
			if (mpcContent->GetConvertMacro()->GetEnumProblem(&sMacro, &szStep[10]))
			{
				printf("Convert Macro: %s\n", mpcContent->GetConvertMacro()->GetEnumProblem(&sMacro, &szStep[10]));
			}
			else
			{
				mpcContent->GetConvertMacro()->ConvertToEnum(&sMacro, &szStep[10], &szPrinted);
				printf("Status: %s\n", szPrinted.Text());
			}
		}
		else if (!sMacro.bPossible)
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
	if (gbIDEScriptRenameSaves)
	{
		mpcContent->GetDocuments()->SaveAllFiles();
	}
	szPrinted.Kill();
	sMacro.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// includes, optimiseincludes:
// What Optimise #includes found for the file in the editor (includes): what becomes of each of its #includes
// and what it is given; or it done (optimiseincludes), with what the status bar would say.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditIncludes(const char* szStep, Ptr<CIDEEditorTab>)
{
	SIDEIncludePlan	sPlan;
	CChars			szPrinted;

	szPrinted.Init();
	sPlan.Init();
	if (!mpcContent->GetIncludes()->FindPlan(&sPlan))
	{
		printf("Optimise #includes: no file\n");
	}
	else if (strcmp(szStep, "includes") == 0)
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
	if (gbIDEScriptRenameSaves)
	{
		mpcContent->GetDocuments()->SaveAllFiles();
	}
	szPrinted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// encapsulable, encapsulate:<...>:
// What Encapsulate Field found for the field at the caret (encapsulable): its names and every place it is
// used; or it encapsulated as letters ask ("encapsulate:gsp": a getter, a setter, protected; i: in the class's
// own functions too; a: all the same, whatever stands in the way), which is printed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditEncapsulable(const char* szStep, Ptr<CIDEEditorTab>)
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
	else if ((szStep[11] != ':') || !sEncapsulation.bPossible)
	{
		printf("%s", mpcContent->GetEncapsulateField()->PrintEncapsulation(&sEncapsulation, &szPrinted));
	}
	else
	{
		sEncapsulation.bGetter = (strchr(&szStep[12], 'g') != NULL);
		sEncapsulation.bSetter = (strchr(&szStep[12], 's') != NULL);
		sEncapsulation.bProtect = (strchr(&szStep[12], 'p') != NULL);
		sEncapsulation.bInside = (strchr(&szStep[12], 'i') != NULL);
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
			if ((aszConflicts.NumElements() == 0) || (strchr(&szStep[12], 'a') != NULL))
			{
				mpcContent->GetEncapsulateField()->Encapsulate(&sEncapsulation);
				if (gbIDEScriptRenameSaves)
				{
					mpcContent->GetDocuments()->SaveAllFiles();
				}
			}
			aszConflicts.Kill();
		}
	}
	szPrinted.Kill();
	sEncapsulation.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// inlinablefunction, inlinefunction:<...>:
// What Inline Function found for the function at the caret (inlinablefunction); or it inlined: at every call
// and taken out ("inlinefunction:all"), at every call and kept ("keep"), or at the call at the caret
// ("this"), if nothing stands in the way; what does is printed, and "all:anyway" inlines all the same.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditInlinablefunction(const char* szStep, Ptr<CIDEEditorTab>)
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
		if (sInlining.bPossible && (szStep[14] == ':'))
		{
			iMode = (szStep[15] == 'a') ? IDE_INLINE_ALL_AND_DELETE : ((szStep[15] == 'k') ? IDE_INLINE_ALL : IDE_INLINE_THIS);
			aszConflicts.Init();
			mpcContent->GetInlineFunction()->FindConflicts(&sInlining, iMode, &aszConflicts);
			for (uiConflict = 0; uiConflict < aszConflicts.NumElements(); uiConflict++)
			{
				printf("Conflict: %s\n", aszConflicts.GetText(uiConflict));
			}
			if ((aszConflicts.NumElements() == 0) || (strstr(szStep, ":anyway") != NULL))
			{
				mpcContent->GetInlineFunction()->Inline(&sInlining, iMode);
				if (gbIDEScriptRenameSaves)
				{
					mpcContent->GetDocuments()->SaveAllFiles();
				}
			}
			aszConflicts.Kill();
		}
	}
	szPrinted.Kill();
	sInlining.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// extractable, extract:<...>, extractpointers:<...>, extractstatic:<...>, extractduplicates:<...>:
// What Extract Method found for the selection (extractable): the function it would be and each variable's part
// in it; or the method extracted with a name (extract:<name>), with what it would be given by reference given
// by pointer (extractpointers:<name>, the dialog's tick), or static (extractstatic:<name>), or with the other
// places it is written made calls too (extractduplicates:<name>: "Duplicates: line 40 in CMix::Sum, ...").
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditExtractable(const char* szStep, Ptr<CIDEEditorTab>)
{
	SIDEExtraction	sExtraction;
	CChars			szPrinted;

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
		if (sExtraction.bPossible && strchr(szStep, ':'))
		{
			sExtraction.bPointers = (strncmp(szStep, "extractpointers:", 16) == 0);
			sExtraction.bStatic = (strncmp(szStep, "extractstatic:", 14) == 0);
			CArrayIDEExtractDuplicates	apsDuplicates;
			size						uiDuplicate;

			apsDuplicates.Init();
			if (strncmp(szStep, "extractduplicates:", 18) == 0)
			{
				mpcContent->GetExtractMethod()->FindDuplicates(&sExtraction, &apsDuplicates);
				printf("Duplicates:%s", (apsDuplicates.NumElements() == 0) ? " none" : "");
				for (uiDuplicate = 0; uiDuplicate < apsDuplicates.NumElements(); uiDuplicate++)
				{
					printf("%s line %d in %s%s", (uiDuplicate > 0) ? "," : "", (int)apsDuplicates.GetPtr(uiDuplicate)->iLine + 1, apsDuplicates.GetPtr(uiDuplicate)->sExtraction.szQualifier.Text(),
						   apsDuplicates.GetPtr(uiDuplicate)->sExtraction.sFunction.szOwnName.Text());
				}
				printf("\n");
			}
			szPrinted.Init();
			mpcContent->GetExtractMethod()->Extract(&sExtraction, strchr(szStep, ':') + 1, &szPrinted, &apsDuplicates);
			printf("Status: %s\n", szPrinted.Text());
			szPrinted.Kill();
			mpcContent->GetExtractMethod()->KillDuplicates(&apsDuplicates);
			if (gbIDEScriptRenameSaves)
			{
				mpcContent->GetDocuments()->SaveAllFiles();
			}
		}
	}
	sExtraction.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// typedefable, typedef:<...>, typedefone:<...>, typedeffiles:<...>:
// What Introduce Typedef found for the selection (typedefable); or the typedef introduced with a name, for
// every place the type is written (typedef:<name>) or the selected one (typedefone:<name>); or for every place
// in the file and in the files that #include it, which are printed (typedeffiles:<name>).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditTypedefable(const char* szStep, Ptr<CIDEEditorTab>)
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
		if (sTypedef.bPossible && (szStep[7] == ':'))
		{
			mpcContent->GetIntroduceTypedef()->Introduce(&sTypedef, &szStep[8], true);
		}
		else if (sTypedef.bPossible && (szStep[7] == 'o'))
		{
			mpcContent->GetIntroduceTypedef()->Introduce(&sTypedef, &szStep[11], false);
		}
		else if (sTypedef.bPossible && (szStep[7] == 'f'))
		{
			mpcContent->GetIntroduceTypedef()->FindIncluders(&sTypedef);
			szPrinted.Init();
			printf("%s", mpcContent->GetIntroduceTypedef()->PrintIncluders(&sTypedef, &szPrinted));
			szPrinted.Kill();
			mpcContent->GetIntroduceTypedef()->Introduce(&sTypedef, &szStep[13], true, true);
		}
		if (gbIDEScriptRenameSaves && (szStep[7] != 'a'))
		{
			mpcContent->GetDocuments()->SaveAllFiles();
		}
	}
	sTypedef.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// inlinable, inlinevariable, inlinevariable:anyway:
// What Inline Variable found for the variable at the caret (inlinable); or it inlined, if nothing stands in
// the way (what does is printed, and ":anyway" inlines all the same, as Continue does).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditInlinable(const char* szStep, Ptr<CIDEEditorTab>)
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
		if (sInlining.bPossible && (strcmp(szStep, "inlinable") != 0) && ((sInlining.aszConflicts.NumElements() == 0) || (strcmp(szStep, "inlinevariable:anyway") == 0)))
		{
			mpcContent->GetInlineVariable()->Inline(&sInlining);
			if (gbIDEScriptRenameSaves)
			{
				mpcContent->GetDocuments()->SaveAllFiles();
			}
		}
	}
	szPrinted.Kill();
	sInlining.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// movablenamespace, movetonamespace:<...>, movetonamespaceusings:<...>, movetonamespacealone:<...>:
// What Move to Namespace finds at the caret (movablenamespace), or it moved to a namespace ("movetonamespace:A::B",
// "movetonamespace:" for the global one; movetonamespaceusings: with using-declarations), with the functions
// that take it as the dialog has them, ticked, or without them (movetonamespacealone:).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMovablenamespace(const char* szStep, Ptr<CIDEEditorTab>)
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
		if (sMove.bMovable && (strcmp(szStep, "movablenamespace") != 0))
		{
			if (strncmp(szStep, "movetonamespacealone:", 21) != 0)
			{
				mpcContent->GetMoveNamespace()->TakeAllWith(&sMove);
			}
			mpcContent->GetMoveNamespace()->Move(&sMove, strchr(szStep, ':') + 1, strncmp(szStep, "movetonamespaceusings:", 22) == 0, &szStatus);
			printf("Move to Namespace status: %s\n", szStatus.Text());
			if (gbIDEScriptRenameSaves)
			{
				mpcContent->GetDocuments()->SaveAllFiles();
			}
		}
	}
	mpcContent->GetMoveNamespace()->KillUnits();
	szStatus.Kill();
	szPrinted.Kill();
	sMove.Kill();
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
// movableclass, moveclass:<...>:
// What Move Class to Its Own Files found for the class at the caret (movableclass); or the class moved to
// files of a name ("moveclass:Drum"; "moveclass:" for the name suggested), if they can have it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditMovableclass(const char* szStep, Ptr<CIDEEditorTab>)
{
	SIDEClassMove	sMove;
	CChars			szPrinted;
	CChars			szProblem;
	const char*		szStem;

	sMove.Init();
	szPrinted.Init();
	if (!mpcContent->GetMoveClass()->FindMove(&sMove))
	{
		printf("Move Class: no class\n");
	}
	else if ((strcmp(szStep, "movableclass") == 0) || !sMove.bMovable)
	{
		printf("%s", mpcContent->GetMoveClass()->PrintMove(&sMove, &szPrinted));
	}
	else
	{
		szStem = (szStep[10] != '\0') ? &szStep[10] : sMove.szStem.Text();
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
// changeable, changesignature:<...>, changesignatureanyway:<...>:
// What Change Signature found for the function at the caret (changeable); or its signature changed to a list
// (CIDEChangeSignature::ParseChange: "1;0=iFirst;+int|iNew|5|;return=int;name=Start"), if nothing stands in the way
// (changesignature:<list>) or whatever does (changesignatureanyway:<list>): what stands in the way is printed,
// each as "Conflict: ...".  What is edited is saved if renamesearch's s is given.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditChangeable(const char* szStep, Ptr<CIDEEditorTab>)
{
	SIDESignature		sSignature;
	SIDESignatureChange	sChange;
	CArrayChars			aszConflicts;
	CChars				szPrinted;
	CChars				szProblem;
	const char*			szSpec;
	size				uiConflict;
	bool				bAnyway;

	bAnyway = (strncmp(szStep, "changesignatureanyway:", 22) == 0);
	szSpec = bAnyway ? &szStep[22] : ((szStep[15] == ':') ? &szStep[16] : NULL);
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
					if (gbIDEScriptRenameSaves)
					{
						mpcContent->GetDocuments()->SaveAllFiles();
					}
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
// introducecandidates, introducechoose:<...>:
// With nothing selected, the expressions at the caret that Introduce Variable offers, innermost first, as
// "Expressions: a | a + b | f(a + b)" (introducecandidates); or one of them chosen, from 0, which selects it
// (introducechoose:<n>).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditIntroducecandidates(const char* szStep, Ptr<CIDEEditorTab>)
{
	CArrayChars	aszCandidates;
	size		uiCandidates;
	size		uiCandidate;

	aszCandidates.Init();
	uiCandidates = mpcContent->GetIntroduceVariable()->FindCandidates(&aszCandidates);
	if (szStep[15] == ':')
	{
		mpcContent->GetIntroduceVariable()->ChooseCandidate((size)atoi(&szStep[16]));
	}
	else
	{
		printf("Expressions:");
		for (uiCandidate = 0; uiCandidate < uiCandidates; uiCandidate++)
		{
			printf("%s %s", (uiCandidate > 0) ? " |" : "", aszCandidates.GetText(uiCandidate));
		}
		printf("\n");
	}
	aszCandidates.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// introducefield:<...>, introducefieldinit:<...>, introduceconstant:<...>, introduceconstantfile:<...>, introduceparameter:<...>, introduceparameterkeep:<...>, introduciblekinds:
// The selection introduced as a field, a constant or a parameter with a name, for every occurrence of it
// ("introducefield:miCount"; introducefieldinit: assigned in the class's Init; introduceparameterkeep: no parameter removed; no name: the one suggested; introduceconstantfile: for every occurrence in the
// file, with how many the function and the file have); or what each kind would be called and why it
// can't be one (introduciblekinds).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditIntroducefield(const char* szStep, Ptr<CIDEEditorTab>)
{
	SIDEIntroduction	sIntroduction;
	CChars				szName;
	const char*			szGiven;
	const char*			szProblem;
	int					iKind;

	static const char*	aszKinds[] = { "Variable", "Field", "Constant", "Parameter" };

	sIntroduction.Init();
	if (!mpcContent->GetIntroduceVariable()->FindIntroduction(&sIntroduction))
	{
		printf("Introduce: nothing is selected\n");
	}
	else if (!sIntroduction.bPossible)
	{
		printf("Introduce: can't be: %s\n", sIntroduction.szWhyNot.Text());
	}
	else if (strcmp(szStep, "introduciblekinds") == 0)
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
	else
	{
		iKind = (szStep[9] == 'f') ? IDE_INTRODUCE_FIELD : ((szStep[9] == 'c') ? IDE_INTRODUCE_CONSTANT : IDE_INTRODUCE_PARAMETER);
		szGiven = strchr(szStep, ':') + 1;
		sIntroduction.bInInit = (strncmp(szStep, "introducefieldinit:", 19) == 0);
		sIntroduction.bRemoveParameters = (strncmp(szStep, "introduceparameterkeep:", 23) != 0);
		if (strncmp(szStep, "introduceconstantfile:", 22) == 0)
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
		if (gbIDEScriptRenameSaves)
		{
			mpcContent->GetDocuments()->SaveAllFiles();
		}
	}
	sIntroduction.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// introducible, introduce:<...>, introduceone:<...>:
// What Introduce Variable would do for the selection (introducible); or the variable introduced with a name, for
// every occurrence of the expression (introduce:<name>) or the selected one (introduceone:<name>).  What is
// edited is saved if renamesearch's s is given.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditIntroducible(const char* szStep, Ptr<CIDEEditorTab>)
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
		if (sIntroduction.bPossible && (szStep[9] == ':'))
		{
			mpcContent->GetIntroduceVariable()->Introduce(&sIntroduction, &szStep[10], true);
		}
		else if (sIntroduction.bPossible && (szStep[9] == 'o'))
		{
			mpcContent->GetIntroduceVariable()->Introduce(&sIntroduction, &szStep[13], false);
		}
		if (gbIDEScriptRenameSaves && (szStep[9] != 'b'))
		{
			mpcContent->GetDocuments()->SaveAllFiles();
		}
	}
	sIntroduction.Kill();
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
// safedeletable, safedelete, safedelete:anyway:
// What Safe Delete would take out for what is at the caret and what would be left using it (safedeletable); or
// it deleted if nothing uses it (safedelete), or whatever uses it (safedelete:anyway).  What is edited is saved
// if renamesearch's s is given.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditSafedeletable(const char* szStep, Ptr<CIDEEditorTab>)
{
	SIDESafeDeletion	sDeletion;
	CChars				szPrinted;
	bool				bOnlyFind;
	bool				bAnyway;

	bOnlyFind = (strcmp(szStep, "safedeletable") == 0);
	bAnyway = (strcmp(szStep, "safedelete:anyway") == 0);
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
		if (sDeletion.bDeletable && !bOnlyFind && ((sDeletion.NumUsages() == 0) || bAnyway))
		{
			mpcContent->GetSafeDelete()->Delete(&sDeletion);
			if (gbIDEScriptRenameSaves)
			{
				mpcContent->GetDocuments()->SaveAllFiles();
			}
		}
		else if (sDeletion.bDeletable && !bOnlyFind)
		{
			printf("Safe Delete: not deleted, it is used\n");
		}
	}
	sDeletion.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// renamable, rename:<...>:
// What Rename would rename at the caret, or renames it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::EditRenamable(const char* szStep, Ptr<CIDEEditorTab>)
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
	else if (szStep[6] == ':')
	{
		mpcContent->GetRename()->RenameClass(&sTarget, &szStep[7], gbIDEScriptClassFiles);
		if (gbIDEScriptRenameSaves)
		{
			mpcContent->GetDocuments()->SaveAllFiles();
		}
		printf("Rename: %s [%s] to %s\n", sTarget.szName.Text(), sTarget.szKey.Text(), &szStep[7]);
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
