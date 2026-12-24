#ifndef __TEST_GIT_FIXTURE_H__
#define __TEST_GIT_FIXTURE_H__
#include "BaseLib/Chars.h"


//Repositories for GitLib's tests, made by git itself in folders under Output, and what is done to them.

bool RunTestGit(const char* szRepository, ...);
bool ReadTestGit(CChars* pszDest, const char* szRepository, ...);
void WriteTestGitFile(const char* szFolder, const char* szName, const char* szText);
void AssertTestGitFile(const char* szExpected, const char* szFolder, const char* szName);
char* TestGitPath(CChars* pszDest, const char* szFolder, const char* szName);

void MakeTestGitFolder(CChars* pszRoot, const char* szName);
void MakeTestGitRepository(CChars* pszRoot, const char* szName);
void MakeTestGitRemote(CChars* pszRoot, CChars* pszOther, const char* szName);
void RemoveTestGitFolder(CChars* pszRoot);
void CommitTestGitFile(const char* szRepository, const char* szName, const char* szText, const char* szMessage);
void MakeTestGitConflict(const char* szRepository);

//In TestGitConflicts.cpp: two branches that did different things to the same files, and the uncommitted changes put
//aside as a task puts them, and put back.
class CGitRepository;
void MakeTestGitSides(CChars* pszRoot, const char* szName);
bool StashTestGit(CGitRepository* pcRepository);
bool UnstashTestGit(CGitRepository* pcRepository, bool bConflicts);


#endif // __TEST_GIT_FIXTURE_H__

