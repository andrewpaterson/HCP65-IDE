#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/NativeThread.h"
#include "GitLib/GitRepositories.h"
#include "TestLib/Assert.h"
#include "TestGitFixture.h"


#define TEST_GIT_REPOSITORY		"Output" _FS_ "GitRepository"


//////////////////////////////////////////////////////////////////////////
//
// Paths are normalised to '/'s without one at the end, and a path is in a
// folder only at a separator.
//
//////////////////////////////////////////////////////////////////////////
void TestGitRepositoryPaths(void)
{
	CChars	sz;

	sz.Init("C:\\Code\\Project\\");
	NormaliseGitPath(&sz);
	AssertString("C:/Code/Project", sz.Text());
	sz.Clear();
	sz.Append("C:\\");
	NormaliseGitPath(&sz);
	AssertString("C:/", sz.Text());
	sz.Clear();
	sz.Append("/");
	NormaliseGitPath(&sz);
	AssertString("/", sz.Text());
	sz.Kill();

	AssertTrue(IsGitPathIn("/a/b/c.cpp", "/a/b"));
	AssertTrue(IsGitPathIn("/a/b", "/a/b"));
	AssertFalse(IsGitPathIn("/a/bc/d.cpp", "/a/b"));
	AssertFalse(IsGitPathIn("/a", "/a/b"));
	AssertTrue(IsGitPathIn("/x.cpp", "/"));
	AssertTrue(IsGitPathIn("C:/x.cpp", "C:/"));
}


//////////////////////////////////////////////////////////////////////////
//
// A repository with a commit is found from a file in it, its files are
// named relative to it, and its status says what has changed since:
// modified, added to the index, untracked, ignored (in an ignored folder)
// and unmodified.  The last commit's text is read as it would be checked
// out, with the line ends its attributes ask for.
//
//////////////////////////////////////////////////////////////////////////
void TestGitRepositoryStatus(void)
{
	CFileUtil			cFileUtil;
	CChars				szRoot;
	CChars				szFound;
	CChars				szPath;
	CChars				szText;
	CGitRepository		cRepository;
	CGitStatus*			pcStatus;
	CArrayChars			aszBranches;

	szRoot.Init(TEST_GIT_REPOSITORY);
	cFileUtil.FullPath(&szRoot);
	NormaliseGitPath(&szRoot);
	cFileUtil.RemoveDir(szRoot.Text());
	AssertTrue(cFileUtil.MakeDirs(false, szRoot.Text(), NULL));
	szPath.Init();
	AssertTrue(cFileUtil.MakeDir(TestGitPath(&szPath, szRoot.Text(), "Sub")));

	AssertTrue(RunTestGit(szRoot.Text(), "init", "-q", "--initial-branch=master", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "config", "core.autocrlf", "false", NULL));
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\nb\nc\n");
	WriteTestGitFile(szRoot.Text(), "Sub/Util.h", "x\n");
	WriteTestGitFile(szRoot.Text(), "Windows.crlf", "p\r\nq\r\n");
	WriteTestGitFile(szRoot.Text(), ".gitignore", "Build/\n");
	WriteTestGitFile(szRoot.Text(), ".gitattributes", "*.crlf text eol=crlf\n");
	AssertTrue(RunTestGit(szRoot.Text(), "add", "-A", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "commit", "-q", "-m", "First", NULL));

	//Found from a file in a folder of it.
	szFound.Init();
	AssertTrue(FindGitRoot(TestGitPath(&szPath, szRoot.Text(), "Sub/Util.h"), &szFound));
	AssertString(szRoot.Text(), szFound.Text());
	szFound.Clear();
	AssertTrue(FindGitRoot(szRoot.Text(), &szFound));
	AssertString(szRoot.Text(), szFound.Text());
	AssertFalse(FindGitRoot("/no-such-folder-for-git/Main.cpp", &szFound));

	//Relative to the current folder, through "..".
	szFound.Clear();
	AssertTrue(FindGitRoot("Output/GitRepository/Sub/../Main.cpp", &szFound));
	AssertString(szRoot.Text(), szFound.Text());
	szFound.Clear();
	szFound.Append("Output/GitRepository/Sub/../Main.cpp");
	MakeFullGitPath(&szFound);
	AssertString(TestGitPath(&szPath, szRoot.Text(), "Main.cpp"), szFound.Text());
	szFound.Kill();

	cRepository.Init(szRoot.Text());
	AssertString(szRoot.Text(), cRepository.GetRoot());
	szText.Init();
	AssertTrue(cRepository.GetRelativePath(TestGitPath(&szPath, szRoot.Text(), "Sub/Util.h"), &szText));
	AssertString("Sub/Util.h", szText.Text());
	szText.Clear();
	AssertTrue(cRepository.GetRelativePath(szRoot.Text(), &szText));
	AssertString("", szText.Text());
	AssertFalse(cRepository.GetRelativePath("/no-such-folder-for-git/Main.cpp", &szText));
	szText.Clear();
	AssertTrue(cRepository.GetRelativePath("Output/GitRepository/Sub/../Sub/Util.h", &szText));
	AssertString("Sub/Util.h", szText.Text());

	//Changes since the commit.
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\nB\nc\nd\n");
	WriteTestGitFile(szRoot.Text(), "New.txt", "new\n");
	WriteTestGitFile(szRoot.Text(), "Added.h", "added\n");
	AssertTrue(cFileUtil.MakeDir(TestGitPath(&szPath, szRoot.Text(), "Build")));
	WriteTestGitFile(szRoot.Text(), "Build/Main.o", "object\n");
	AssertTrue(RunTestGit(szRoot.Text(), "add", "Added.h", NULL));

	AssertSize(0, cRepository.GetStatusVersion());
	AssertTrue(cRepository.ReadStatus());
	AssertSize(1, cRepository.GetStatusVersion());
	pcStatus = cRepository.GetStatus();
	AssertString("master", pcStatus->GetBranch());
	AssertSize(40, strlen(pcStatus->GetHead()));
	AssertInt(GFS_Modified, cRepository.GetFileState(TestGitPath(&szPath, szRoot.Text(), "Main.cpp")));
	AssertInt(GFS_Untracked, cRepository.GetFileState(TestGitPath(&szPath, szRoot.Text(), "New.txt")));
	AssertInt(GFS_Added, cRepository.GetFileState(TestGitPath(&szPath, szRoot.Text(), "Added.h")));
	AssertInt(GFS_Ignored, cRepository.GetFileState(TestGitPath(&szPath, szRoot.Text(), "Build/Main.o")));
	AssertInt(GFS_Unmodified, cRepository.GetFileState(TestGitPath(&szPath, szRoot.Text(), "Sub/Util.h")));
	AssertInt(GFS_Unmodified, cRepository.GetFileState(TestGitPath(&szPath, szRoot.Text(), "Windows.crlf")));
	AssertInt(GFS_Unmodified, cRepository.GetFileState("/no-such-folder-for-git/Main.cpp"));

	//Output that was cut short doesn't take its place.
	AssertFalse(cRepository.SetStatus("1 .M N...", 9));
	AssertSize(1, cRepository.GetStatusVersion());
	AssertString("master", pcStatus->GetBranch());
	AssertInt(GFS_Modified, cRepository.GetFileState(TestGitPath(&szPath, szRoot.Text(), "Main.cpp")));

	//The last commit's text, not the file's.
	szText.Clear();
	AssertTrue(cRepository.ReadHeadText(TestGitPath(&szPath, szRoot.Text(), "Main.cpp"), &szText));
	AssertString("a\nb\nc\n", szText.Text());
	AssertTrue(cRepository.ReadHeadText(TestGitPath(&szPath, szRoot.Text(), "Windows.crlf"), &szText));
	AssertString("p\r\nq\r\n", szText.Text());
	AssertFalse(cRepository.ReadHeadText(TestGitPath(&szPath, szRoot.Text(), "New.txt"), &szText));
	AssertFalse(cRepository.ReadHeadText(TestGitPath(&szPath, szRoot.Text(), "Added.h"), &szText));
	AssertFalse(cRepository.ReadHeadText("/no-such-folder-for-git/Main.cpp", &szText));

	//Any revision: a branch, or the first commit's parent, which there isn't.
	szText.Clear();
	AssertTrue(cRepository.ReadRevisionText(TestGitPath(&szPath, szRoot.Text(), "Main.cpp"), "master", &szText));
	AssertString("a\nb\nc\n", szText.Text());
	AssertFalse(cRepository.ReadRevisionText(TestGitPath(&szPath, szRoot.Text(), "Main.cpp"), "HEAD~1", &szText));

	//The branches, sorted.
	AssertTrue(RunTestGit(szRoot.Text(), "branch", "feature", NULL));
	aszBranches.Init();
	AssertTrue(cRepository.ReadBranches(&aszBranches));
	AssertSize(2, aszBranches.NumElements());
	AssertString("feature", aszBranches.GetText(0));
	AssertString("master", aszBranches.GetText(1));
	aszBranches.Kill();

	//Read without waiting.
	AssertTrue(cRepository.StartStatus());
	AssertTrue(cRepository.IsReadingStatus());
	AssertFalse(cRepository.StartStatus());
	while (cRepository.PollStatus())
	{
		ThreadSleep(2);
	}
	AssertFalse(cRepository.IsReadingStatus());
	AssertSize(2, cRepository.GetStatusVersion());
	AssertInt(GFS_Modified, cRepository.GetFileState(TestGitPath(&szPath, szRoot.Text(), "Main.cpp")));

	//A file changed while the status is read: it is read again after.
	AssertTrue(cRepository.StartStatus());
	WriteTestGitFile(szRoot.Text(), "Sub/Util.h", "y\n");
	cRepository.RefreshStatus();
	while (cRepository.PollStatus())
	{
		ThreadSleep(2);
	}
	AssertSize(4, cRepository.GetStatusVersion());
	AssertInt(GFS_Modified, cRepository.GetFileState(TestGitPath(&szPath, szRoot.Text(), "Sub/Util.h")));

	//Not being read, it is read at once.
	WriteTestGitFile(szRoot.Text(), "Sub/Util.h", "x\n");
	cRepository.RefreshStatus();
	AssertTrue(cRepository.IsReadingStatus());
	while (cRepository.PollStatus())
	{
		ThreadSleep(2);
	}
	AssertSize(5, cRepository.GetStatusVersion());
	AssertInt(GFS_Unmodified, cRepository.GetFileState(TestGitPath(&szPath, szRoot.Text(), "Sub/Util.h")));

	cRepository.Kill();
	szText.Kill();
	szPath.Kill();
	cFileUtil.RemoveDir(szRoot.Text());
	szRoot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A repository is added the first time a file in it is asked about, once.
// A file in no repository has none.  The statuses are read together.
//
//////////////////////////////////////////////////////////////////////////
void TestGitRepositories(void)
{
	CFileUtil			cFileUtil;
	CChars				szRoot;
	CChars				szPath;
	CGitRepositories	cRepositories;
	CGitRepository*		pcRepository;
	size				uiVersion;

	szRoot.Init(TEST_GIT_REPOSITORY);
	cFileUtil.FullPath(&szRoot);
	NormaliseGitPath(&szRoot);
	cFileUtil.RemoveDir(szRoot.Text());
	AssertTrue(cFileUtil.MakeDirs(false, szRoot.Text(), NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "init", "-q", "--initial-branch=master", NULL));
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\n");
	AssertTrue(RunTestGit(szRoot.Text(), "add", "-A", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "commit", "-q", "-m", "First", NULL));
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "b\n");
	szPath.Init();

	cRepositories.Init();
	AssertSize(0, cRepositories.GetStatusVersion());
	pcRepository = cRepositories.FindRepository(TestGitPath(&szPath, szRoot.Text(), "Main.cpp"));
	AssertNotNull(pcRepository);
	AssertString(szRoot.Text(), pcRepository->GetRoot());
	AssertTrue(pcRepository == cRepositories.FindRepository(TestGitPath(&szPath, szRoot.Text(), "Other.cpp")));
	AssertSize(1, cRepositories.NumRepositories());
	AssertTrue(pcRepository == cRepositories.GetRepository(0));
	AssertNull(cRepositories.GetRepository(1));
	AssertNull(cRepositories.FindRepository("/no-such-folder-for-git/Main.cpp"));
	AssertNull(cRepositories.FindRepository("/no-such-folder-for-git/Other.cpp"));
	AssertSize(1, cRepositories.NumRepositories());

	uiVersion = cRepositories.GetStatusVersion();
	cRepositories.StartStatus();
	AssertTrue(cRepositories.IsReadingStatus());
	while (cRepositories.PollStatus())
	{
		ThreadSleep(2);
	}
	AssertFalse(cRepositories.IsReadingStatus());
	AssertTrue(cRepositories.GetStatusVersion() != uiVersion);
	AssertInt(GFS_Modified, cRepositories.GetFileState(TestGitPath(&szPath, szRoot.Text(), "Main.cpp")));
	AssertInt(GFS_Unmodified, cRepositories.GetFileState("/no-such-folder-for-git/Main.cpp"));

	//Saving a file reads its repository's status again.
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\n");
	AssertTrue(cRepositories.RefreshStatus(TestGitPath(&szPath, szRoot.Text(), "Main.cpp")));
	AssertFalse(cRepositories.RefreshStatus("/no-such-folder-for-git/Main.cpp"));
	while (cRepositories.PollStatus())
	{
		ThreadSleep(2);
	}
	AssertInt(GFS_Unmodified, cRepositories.GetFileState(TestGitPath(&szPath, szRoot.Text(), "Main.cpp")));

	cRepositories.RemoveAll();
	AssertSize(0, cRepositories.NumRepositories());
	cRepositories.Kill();

	szPath.Kill();
	cFileUtil.RemoveDir(szRoot.Text());
	szRoot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// git's output is kept byte for byte and its errors apart; a command that
// fails says so.
//
//////////////////////////////////////////////////////////////////////////
void TestGitCommand(void)
{
	CGitCommand	cCommand;
	CArrayChars	aszArguments;
	CChars		szProgress;
	int			iMajor;
	int			iMinor;

	aszArguments.Init();
	aszArguments.Add("--version");
	cCommand.Init();
	AssertFalse(cCommand.Succeeded());
	AssertTrue(cCommand.Run(".", &aszArguments));
	AssertTrue(cCommand.Succeeded());
	AssertInt(0, cCommand.GetExitCode());
	AssertTrue(cCommand.GetOutput()->StartsWith("git version "));
	AssertString("", cCommand.GetErrors()->Text());

	aszArguments.ReInit();
	aszArguments.Add("no-such-command-for-git");
	AssertFalse(cCommand.Run(".", &aszArguments));
	AssertFalse(cCommand.Succeeded());
	AssertTrue(cCommand.GetExitCode() != 0);
	AssertString("", cCommand.GetOutput()->Text());
	AssertTrue(cCommand.GetErrors()->Length() > 0);
	cCommand.Kill();
	aszArguments.Kill();

	//What git says of how far it is: the last thing written, over the ones before.
	szProgress.Init();
	cCommand.Init();
	cCommand.GetProgress(&szProgress);
	AssertString("", szProgress.Text());
	cCommand.GetErrors()->Set("Receiving objects:  45% (9/20)\rReceiving objects: 100% (20/20)\r");
	cCommand.GetProgress(&szProgress);
	AssertString("Receiving objects: 100% (20/20)", szProgress.Text());
	cCommand.GetErrors()->Set("one\nReceiving objects: 100% (20/20), done.\n");
	cCommand.GetProgress(&szProgress);
	AssertString("Receiving objects: 100% (20/20), done.", szProgress.Text());
	cCommand.Kill();
	szProgress.Kill();

	AssertTrue(ReadGitVersion(&iMajor, &iMinor));
	AssertTrue(iMajor >= 2);

	AssertString("git", GetGitExecutable());
	SetGitExecutable("no-such-git-for-test");
	AssertString("no-such-git-for-test", GetGitExecutable());
	SetGitExecutable("git");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file is tracked, and a tracked file renamed with git mv: the
// rename staged, the file moved.  An untracked file, or a name taken,
// isn't moved, and what git said of why is kept.  A new file staged, and
// unstaged.
//
//////////////////////////////////////////////////////////////////////////
void TestGitRepositoryMove(void)
{
	CFileUtil		cFileUtil;
	CChars			szRoot;
	CChars			szPath;
	CChars			szNew;
	CGitRepository	cRepository;
	CGitCommand		cCommand;
	CArrayChars		aszArguments;

	szRoot.Init(TEST_GIT_REPOSITORY "Move");
	cFileUtil.FullPath(&szRoot);
	NormaliseGitPath(&szRoot);
	cFileUtil.RemoveDir(szRoot.Text());
	AssertTrue(cFileUtil.MakeDirs(false, szRoot.Text(), NULL));
	szPath.Init();
	szNew.Init();
	AssertTrue(cFileUtil.MakeDir(TestGitPath(&szPath, szRoot.Text(), "Sub")));
	AssertTrue(RunTestGit(szRoot.Text(), "init", "-q", "--initial-branch=master", NULL));
	WriteTestGitFile(szRoot.Text(), "Engine.h", "e\n");
	WriteTestGitFile(szRoot.Text(), "Sub/Util.h", "u\n");
	AssertTrue(RunTestGit(szRoot.Text(), "add", "-A", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "commit", "-q", "-m", "First", NULL));
	WriteTestGitFile(szRoot.Text(), "New.h", "n\n");

	cRepository.Init(szRoot.Text());
	AssertTrue(cRepository.IsTracked(TestGitPath(&szPath, szRoot.Text(), "Engine.h")));
	AssertTrue(cRepository.IsTracked(TestGitPath(&szPath, szRoot.Text(), "Sub/Util.h")));
	AssertFalse(cRepository.IsTracked(TestGitPath(&szPath, szRoot.Text(), "New.h")));
	AssertFalse(cRepository.IsTracked(TestGitPath(&szPath, szRoot.Text(), "Missing.h")));
	AssertFalse(cRepository.IsTracked("/no-such-folder-for-git/Engine.h"));

	//Tracked: moved, and staged as a rename.
	AssertTrue(cRepository.Move(TestGitPath(&szPath, szRoot.Text(), "Engine.h"), TestGitPath(&szNew, szRoot.Text(), "CPPEngine.h")));
	AssertFalse(cFileUtil.Exists(TestGitPath(&szPath, szRoot.Text(), "Engine.h")));
	AssertTrue(cFileUtil.Exists(TestGitPath(&szPath, szRoot.Text(), "CPPEngine.h")));
	AssertTrue(cRepository.Move(TestGitPath(&szPath, szRoot.Text(), "Sub/Util.h"), TestGitPath(&szNew, szRoot.Text(), "Sub/Utility.h")));
	aszArguments.Init();
	aszArguments.Add("status");
	aszArguments.Add("--porcelain");
	aszArguments.Add("--untracked-files=no");
	cCommand.Init();
	AssertTrue(cCommand.Run(szRoot.Text(), &aszArguments));
	AssertString("R  Engine.h -> CPPEngine.h\nR  Sub/Util.h -> Sub/Utility.h\n", cCommand.GetOutput()->Text());
	cCommand.Kill();
	aszArguments.Kill();

	//A new file staged, and taken out of the index again: it is as it was on the disk.
	AssertTrue(cRepository.Add(TestGitPath(&szPath, szRoot.Text(), "New.h")));
	AssertTrue(cRepository.IsTracked(TestGitPath(&szPath, szRoot.Text(), "New.h")));
	AssertTrue(cRepository.Unstage(TestGitPath(&szPath, szRoot.Text(), "New.h")));
	AssertFalse(cRepository.IsTracked(TestGitPath(&szPath, szRoot.Text(), "New.h")));
	AssertTrue(cFileUtil.Exists(TestGitPath(&szPath, szRoot.Text(), "New.h")));
	AssertFalse(cRepository.Add(TestGitPath(&szPath, szRoot.Text(), "Missing.h")));
	AssertFalse(cRepository.Unstage(TestGitPath(&szPath, szRoot.Text(), "New.h")));
	AssertFalse(cRepository.Add("/no-such-folder-for-git/Engine.h"));

	//Untracked, or onto a file that is there: nothing moves.
	AssertFalse(cRepository.Move(TestGitPath(&szPath, szRoot.Text(), "New.h"), TestGitPath(&szNew, szRoot.Text(), "Newer.h")));
	AssertTrue(cFileUtil.Exists(TestGitPath(&szPath, szRoot.Text(), "New.h")));
	AssertFalse(cRepository.Move(TestGitPath(&szPath, szRoot.Text(), "CPPEngine.h"), TestGitPath(&szNew, szRoot.Text(), "Sub/Utility.h")));
	AssertTrue(cFileUtil.Exists(TestGitPath(&szPath, szRoot.Text(), "CPPEngine.h")));

	//What git said of why is kept until the next command, and a file outside the repository says so.
	AssertTrue(strstr(cRepository.GetErrors(), "destination exists") != NULL);
	AssertTrue(cRepository.IsTracked(TestGitPath(&szPath, szRoot.Text(), "CPPEngine.h")));
	AssertString("", cRepository.GetErrors());
	AssertFalse(cRepository.Add("/no-such-folder-for-git/Engine.h"));
	AssertTrue(strstr(cRepository.GetErrors(), "/no-such-folder-for-git/Engine.h isn't in the repository") != NULL);

	cRepository.Kill();
	szNew.Kill();
	szPath.Kill();
	cFileUtil.RemoveDir(szRoot.Text());
	szRoot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A repository made in a folder of files, as New Project's "Create Git
// repository" makes one (the user's ruling): the folder is its root, and
// staging it all stages every file but what .gitignore names.  A folder
// that isn't there makes none.
//
//////////////////////////////////////////////////////////////////////////
void TestGitRepositoryInit(void)
{
	CFileUtil		cFileUtil;
	CChars			szRoot;
	CChars			szPath;
	CChars			szFound;
	CChars			szErrors;
	CGitRepository	cRepository;

	szRoot.Init(TEST_GIT_REPOSITORY "Init");
	cFileUtil.FullPath(&szRoot);
	NormaliseGitPath(&szRoot);
	cFileUtil.RemoveDir(szRoot.Text());
	AssertTrue(cFileUtil.MakeDirs(false, szRoot.Text(), NULL));
	szPath.Init();
	AssertTrue(cFileUtil.MakeDir(TestGitPath(&szPath, szRoot.Text(), "Sub")));
	AssertTrue(cFileUtil.MakeDir(TestGitPath(&szPath, szRoot.Text(), "Output")));
	WriteTestGitFile(szRoot.Text(), ".gitignore", "Output/\n*.user\n");
	WriteTestGitFile(szRoot.Text(), "Mandel.cpp", "m\n");
	WriteTestGitFile(szRoot.Text(), "Sub/Mandel.h", "h\n");
	WriteTestGitFile(szRoot.Text(), "Output/mandel.exe", "x\n");
	WriteTestGitFile(szRoot.Text(), "Mandel.user", "u\n");

	szErrors.Init();
	AssertTrue(InitGitRepository(szRoot.Text(), &szErrors));
	AssertString("", szErrors.Text());
	szFound.Init();
	AssertTrue(FindGitRoot(TestGitPath(&szPath, szRoot.Text(), "Sub/Mandel.h"), &szFound));
	AssertString(szRoot.Text(), szFound.Text());

	cRepository.Init(szRoot.Text());
	AssertFalse(cRepository.IsTracked(TestGitPath(&szPath, szRoot.Text(), "Mandel.cpp")));
	AssertTrue(cRepository.AddAll());
	AssertTrue(cRepository.IsTracked(TestGitPath(&szPath, szRoot.Text(), ".gitignore")));
	AssertTrue(cRepository.IsTracked(TestGitPath(&szPath, szRoot.Text(), "Mandel.cpp")));
	AssertTrue(cRepository.IsTracked(TestGitPath(&szPath, szRoot.Text(), "Sub/Mandel.h")));
	AssertFalse(cRepository.IsTracked(TestGitPath(&szPath, szRoot.Text(), "Output/mandel.exe")));
	AssertFalse(cRepository.IsTracked(TestGitPath(&szPath, szRoot.Text(), "Mandel.user")));
	cRepository.Kill();

	AssertFalse(InitGitRepository(TestGitPath(&szPath, szRoot.Text(), "Missing"), &szErrors));
	AssertTrue(szErrors.Contains("isn't a folder"));
	AssertFalse(cFileUtil.Exists(TestGitPath(&szPath, szRoot.Text(), "Missing")));

	szErrors.Kill();
	szFound.Kill();
	szPath.Kill();
	cFileUtil.RemoveDir(szRoot.Text());
	szRoot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a repository is in the middle of is read with its status: a merge,
// a rebase (of a branch, named, though its head is detached), a
// cherry-pick and a revert, each stopped by its conflict, and nothing once
// it is aborted.  Continuing opens no editor and asks nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestGitRepositoryOperation(void)
{
	CChars			szRoot;
	CChars			szText;
	CGitRepository	cRepository;

	szRoot.Init();
	MakeTestGitRepository(&szRoot, "GitOperation");
	MakeTestGitConflict(szRoot.Text());
	cRepository.Init(szRoot.Text());
	AssertTrue(cRepository.ReadStatus());
	AssertInt(GOP_None, cRepository.GetOperation());

	AssertFalse(RunTestGit(szRoot.Text(), "merge", "-q", "other", NULL));
	AssertTrue(cRepository.ReadStatus());
	AssertInt(GOP_Merge, cRepository.GetOperation());
	AssertString("", cRepository.GetOperationBranch());
	AssertInt(GFS_Conflicted, cRepository.GetStatus()->GetFileState("Main.cpp"));
	AssertTrue(RunTestGit(szRoot.Text(), "merge", "--abort", NULL));
	AssertTrue(cRepository.ReadStatus());
	AssertInt(GOP_None, cRepository.GetOperation());

	AssertFalse(RunTestGit(szRoot.Text(), "cherry-pick", "other", NULL));
	AssertTrue(cRepository.ReadStatus());
	AssertInt(GOP_CherryPick, cRepository.GetOperation());
	AssertTrue(RunTestGit(szRoot.Text(), "cherry-pick", "--abort", NULL));

	AssertFalse(RunTestGit(szRoot.Text(), "revert", "HEAD~1", NULL));
	AssertTrue(cRepository.ReadStatus());
	AssertInt(GOP_Revert, cRepository.GetOperation());
	AssertTrue(RunTestGit(szRoot.Text(), "revert", "--abort", NULL));

	AssertFalse(RunTestGit(szRoot.Text(), "rebase", "-q", "other", NULL));
	AssertTrue(cRepository.ReadStatus());
	AssertInt(GOP_Rebase, cRepository.GetOperation());
	AssertString("master", cRepository.GetOperationBranch());
	AssertTrue(cRepository.GetStatus()->IsDetached());
	WriteTestGitFile(szRoot.Text(), "Main.cpp", "a\nboth\nc\n");
	AssertTrue(RunTestGit(szRoot.Text(), "add", "Main.cpp", NULL));
	AssertTrue(RunTestGit(szRoot.Text(), "rebase", "--continue", NULL));
	AssertTrue(cRepository.ReadStatus());
	AssertInt(GOP_None, cRepository.GetOperation());
	AssertString("", cRepository.GetOperationBranch());
	AssertString("master", cRepository.GetStatus()->GetBranch());
	szText.Init();
	AssertTrue(ReadTestGit(&szText, szRoot.Text(), "log", "-1", "--format=%s", NULL));
	AssertString("Ours\n", szText.Text());

	AssertString("Rebasing", GetGitOperationName(GOP_Rebase));
	AssertString("", GetGitOperationName(GOP_None));
	szText.Kill();
	cRepository.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// A work tree's .git is a file that names the folder git keeps what it
// knows of it in, where its merge is.
//
//////////////////////////////////////////////////////////////////////////
void TestGitRepositoryWorkTree(void)
{
	CChars			szRoot;
	CChars			szTree;
	CChars			szFolder;
	CChars			szExpected;
	CGitRepository	cRepository;

	szRoot.Init();
	MakeTestGitRepository(&szRoot, "GitWorkTree");
	MakeTestGitConflict(szRoot.Text());
	szFolder.Init();
	AssertTrue(FindGitFolder(szRoot.Text(), &szFolder));
	szExpected.Init(szRoot);
	szExpected.Append("/.git");
	AssertString(szExpected.Text(), szFolder.Text());

	szTree.Init(szRoot);
	szTree.Append("Other");
	AssertTrue(RunTestGit(szRoot.Text(), "worktree", "add", "-q", szTree.Text(), "other", NULL));
	AssertTrue(FindGitFolder(szTree.Text(), &szFolder));
	szExpected.Append("/worktrees/GitWorkTreeOther");
	AssertString(szExpected.Text(), szFolder.Text());
	AssertFalse(RunTestGit(szTree.Text(), "merge", "-q", "master", NULL));
	cRepository.Init(szTree.Text());
	AssertTrue(cRepository.ReadStatus());
	AssertInt(GOP_Merge, cRepository.GetOperation());
	cRepository.Kill();
	cRepository.Init(szRoot.Text());
	AssertTrue(cRepository.ReadStatus());
	AssertInt(GOP_None, cRepository.GetOperation());
	cRepository.Kill();

	AssertFalse(FindGitFolder("/no-such-folder-for-git", &szFolder));
	szTree.Kill();
	szExpected.Kill();
	szFolder.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// A repository and another clone share a remote: what the other pushes is
// behind once it is fetched, and what is committed here ahead.
//
//////////////////////////////////////////////////////////////////////////
void TestGitRepositoryRemote(void)
{
	CChars			szRoot;
	CChars			szOther;
	CGitRepository	cRepository;

	szRoot.Init();
	szOther.Init();
	MakeTestGitRemote(&szRoot, &szOther, "GitRemote");
	CommitTestGitFile(szOther.Text(), "Other.cpp", "x\n", "Second");
	AssertTrue(RunTestGit(szOther.Text(), "push", "-q", "origin", "master", NULL));
	CommitTestGitFile(szRoot.Text(), "Mine.cpp", "y\n", "Mine");

	cRepository.Init(szRoot.Text());
	AssertTrue(cRepository.ReadStatus());
	AssertString("origin/master", cRepository.GetStatus()->GetUpstream());
	AssertInt(1, cRepository.GetStatus()->GetAhead());
	AssertInt(0, cRepository.GetStatus()->GetBehind());
	AssertTrue(RunTestGit(szRoot.Text(), "fetch", "-q", NULL));
	AssertTrue(cRepository.ReadStatus());
	AssertInt(1, cRepository.GetStatus()->GetAhead());
	AssertInt(1, cRepository.GetStatus()->GetBehind());
	cRepository.Kill();
	szOther.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGitRepository(void)
{
	BeginTests();

	TestGitCommand();
	TestGitRepositoryPaths();
	TestGitRepositoryStatus();
	TestGitRepositories();
	TestGitRepositoryMove();
	TestGitRepositoryInit();
	TestGitRepositoryOperation();
	TestGitRepositoryWorkTree();
	TestGitRepositoryRemote();

	TestStatistics();
}

