//Merge Duplicates' copies whose literals differ: each pair is for its own reason.
#ifndef __SCALES_H__
#define __SCALES_H__


//One literal, and nothing given: both are called.
int	Ones(void);
int	Tens(void);

//Two that are the same as each other in both, and one with its -.
int	Score(int iHits,
		  int iMisses);
int	ScoreHard(int iShots, int iWide);

//ShareTwice and ShareThrice can both be Share, which FarShare would make take three more.
int	Share(int iWhole);
int	ShareTwice(int iWhole);
int	ShareThrice(int iWhole);
int	FarShare(int iWhole);

//Text, and one whose address is taken.
const char*	Answer(bool bYes);
const char*	AnswerLoud(bool bYes);

//Three that differ.
int	Mixture(int iPart);
int	MixtureToo(int iPart);

//A case's value, and an int and an unsigned int.
int	Chosen(int iWhich);
int	ChosenToo(int iWhich);
int	Level(int iFrom);
int	LevelToo(int iFrom);

//Its default value is last.
int	Stepped(int iFrom, int iTimes = 1);
int	SteppedFar(int iFrom, int iTimes);


#endif // __SCALES_H__

