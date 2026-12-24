#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "GitLib/GitCommand.h"
#include "GitLib/GitRepository.h"
#include "TestLib/Assert.h"
#include "TestGitFixture.h"


//////////////////////////////////////////////////////////////////////////
//
// Runs git in szRepository with the arguments that follow, up to a NULL.
// The commit's author is given, and it isn't signed, whatever the user's
// settings are.
//
//////////////////////////////////////////////////////////////////////////
static bool RunTestGitArguments(CChars* pszOutput, const char* szRepository, va_list vaArguments)
{
	const char*	szArgument;
	CArrayChars	aszArguments;
	CGitCommand	cCommand;
	bool		bResult;

	aszArguments.Init();
	aszArguments.Add("-c");
	aszArguments.Add("user.name=Test");
	aszArguments.Add("-c");
	aszArguments.Add("user.email=test@example.com");
	aszArguments.Add("-c");
	aszArguments.Add("commit.gpgsign=false");
	for (szArgument = va_arg(vaArguments, const char*); szArgument != NULL; szArgument = va_arg(vaArguments, const char*))
	{
		aszArguments.Add(szArgument);
	}

	cCommand.Init();
	bResult = cCommand.Run(szRepository, &aszArguments);
	if (!bResult)
	{
		printf("git failed: %s\n", cCommand.GetErrors()->Text());
	}
	if (pszOutput)
	{
		pszOutput->Clear();
		pszOutput->Append(cCommand.GetOutput()->Text(), cCommand.GetOutput()->Length());
	}
	cCommand.Kill();
	aszArguments.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool RunTestGit(const char* szRepository, ...)
{
	va_list	vaArguments;
	bool	bResult;

	va_start(vaArguments, szRepository);
	bResult = RunTestGitArguments(NULL, szRepository, vaArguments);
	va_end(vaArguments);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// As RunTestGit, replacing pszDest with what git wrote.
//
//////////////////////////////////////////////////////////////////////////
bool ReadTestGit(CChars* pszDest, const char* szRepository, ...)
{
	va_list	vaArguments;
	bool	bResult;

	va_start(vaArguments, szRepository);
	bResult = RunTestGitArguments(pszDest, szRepository, vaArguments);
	va_end(vaArguments);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes szText, as it is, to szName in szFolder.
//
//////////////////////////////////////////////////////////////////////////
void WriteTestGitFile(const char* szFolder, const char* szName, const char* szText)
{
	CChars	szFileName;
	FILE*	pFile;

	szFileName.Init(szFolder);
	szFileName.Append('/');
	szFileName.Append(szName);
	pFile = fopen(szFileName.Text(), "wb");
	AssertNotNull(pFile);
	if (pFile)
	{
		fwrite(szText, 1, strlen(szText), pFile);
		fclose(pFile);
	}
	szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// szName in szFolder holds szExpected; NULL if it isn't there.
//
//////////////////////////////////////////////////////////////////////////
void AssertTestGitFile(const char* szExpected, const char* szFolder, const char* szName)
{
	CChars		szFileName;
	CTextFile	cFile;
	CFileUtil	cFileUtil;

	szFileName.Init();
	TestGitPath(&szFileName, szFolder, szName);
	if (szExpected == NULL)
	{
		AssertFalse(cFileUtil.Exists(szFileName.Text()));
	}
	else
	{
		cFile.Init();
		AssertTrue(cFile.Read(szFileName.Text()));
		AssertString(szExpected, cFile.Text());
		cFile.Kill();
	}
	szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pszDest is szName's full path in szFolder.
//
//////////////////////////////////////////////////////////////////////////
char* TestGitPath(CChars* pszDest, const char* szFolder, const char* szName)
{
	pszDest->Clear();
	pszDest->Append(szFolder);
	pszDest->Append('/');
	pszDest->Append(szName);
	return pszDest->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// An empty folder, Output/<szName>, its full path in pszRoot (Init'd).
//
//////////////////////////////////////////////////////////////////////////
void MakeTestGitFolder(CChars* pszRoot, const char* szName)
{
	CFileUtil	cFileUtil;

	pszRoot->Set("Output" _FS_);
	pszRoot->Append(szName);
	cFileUtil.FullPath(pszRoot);
	NormaliseGitPath(pszRoot);
	cFileUtil.RemoveDir(pszRoot->Text());
	AssertTrue(cFileUtil.MakeDirs(false, pszRoot->Text(), NULL));
}


//////////////////////////////////////////////////////////////////////////
//
// A repository with no commit in a folder of its own, its branch master.
// Its author is its own setting, so GitLib's commands commit as it too.
//
//////////////////////////////////////////////////////////////////////////
void MakeTestGitRepository(CChars* pszRoot, const char* szName)
{
	MakeTestGitFolder(pszRoot, szName);
	AssertTrue(RunTestGit(pszRoot->Text(), "init", "-q", "--initial-branch=master", NULL));
	AssertTrue(RunTestGit(pszRoot->Text(), "config", "user.name", "Test", NULL));
	AssertTrue(RunTestGit(pszRoot->Text(), "config", "user.email", "test@example.com", NULL));
	AssertTrue(RunTestGit(pszRoot->Text(), "config", "commit.gpgsign", "false", NULL));
	AssertTrue(RunTestGit(pszRoot->Text(), "config", "core.autocrlf", "false", NULL));
}


//////////////////////////////////////////////////////////////////////////
//
// A repository with a remote, origin, named by its path so nothing needs
// a network or an account: <szName>Remote.git, with a commit of Main.cpp
// that the repository's master is at and follows.  pszOther (NULL for
// none) is another clone of it, <szName>Other, for someone else's pushes.
//
//////////////////////////////////////////////////////////////////////////
void MakeTestGitRemote(CChars* pszRoot, CChars* pszOther, const char* szName)
{
	CChars	szRemote;
	CChars	szName2;

	szName2.Init(szName);
	szName2.Append("Remote.git");
	szRemote.Init();
	MakeTestGitFolder(&szRemote, szName2.Text());
	AssertTrue(RunTestGit(szRemote.Text(), "init", "-q", "--bare", "--initial-branch=master", NULL));

	MakeTestGitRepository(pszRoot, szName);
	AssertTrue(RunTestGit(pszRoot->Text(), "remote", "add", "origin", szRemote.Text(), NULL));
	CommitTestGitFile(pszRoot->Text(), "Main.cpp", "a\nb\nc\n", "First");
	AssertTrue(RunTestGit(pszRoot->Text(), "push", "-q", "-u", "origin", "master", NULL));

	if (pszOther)
	{
		szName2.Set(szName);
		szName2.Append("Other");
		MakeTestGitRepository(pszOther, szName2.Text());
		AssertTrue(RunTestGit(pszOther->Text(), "remote", "add", "origin", szRemote.Text(), NULL));
		AssertTrue(RunTestGit(pszOther->Text(), "pull", "-q", "origin", "master", NULL));
		AssertTrue(RunTestGit(pszOther->Text(), "branch", "-q", "-u", "origin/master", NULL));
	}
	szRemote.Kill();
	szName2.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The folder of a repository gone, with its remote and the other clone if
// it has them; pszRoot is killed.
//
//////////////////////////////////////////////////////////////////////////
void RemoveTestGitFolder(CChars* pszRoot)
{
	CFileUtil	cFileUtil;
	CChars		szFolder;

	cFileUtil.RemoveDir(pszRoot->Text());
	szFolder.Init(*pszRoot);
	szFolder.Append("Remote.git");
	cFileUtil.RemoveDir(szFolder.Text());
	szFolder.Set(pszRoot->Text());
	szFolder.Append("Other");
	cFileUtil.RemoveDir(szFolder.Text());
	szFolder.Kill();
	pszRoot->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// szName written with szText, and committed with everything else changed.
//
//////////////////////////////////////////////////////////////////////////
void CommitTestGitFile(const char* szRepository, const char* szName, const char* szText, const char* szMessage)
{
	WriteTestGitFile(szRepository, szName, szText);
	AssertTrue(RunTestGit(szRepository, "add", "-A", NULL));
	AssertTrue(RunTestGit(szRepository, "commit", "-q", "-m", szMessage, NULL));
}


//////////////////////////////////////////////////////////////////////////
//
// Two branches of a repository with no commit that change the same line
// of Main.cpp, so joining them stops with a conflict: other changed it to
// "theirs", and master, checked out, to "ours".
//
//////////////////////////////////////////////////////////////////////////
void MakeTestGitConflict(const char* szRepository)
{
	CommitTestGitFile(szRepository, "Main.cpp", "a\nb\nc\n", "First");
	AssertTrue(RunTestGit(szRepository, "checkout", "-q", "-b", "other", NULL));
	CommitTestGitFile(szRepository, "Main.cpp", "a\ntheirs\nc\n", "Theirs");
	AssertTrue(RunTestGit(szRepository, "checkout", "-q", "master", NULL));
	CommitTestGitFile(szRepository, "Main.cpp", "a\nours\nc\n", "Ours");
}

