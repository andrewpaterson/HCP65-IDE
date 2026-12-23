#include <stdio.h>
#include "Scales.h"
#include "Tally.h"


typedef const char*	(*FAnswer)(bool bYes);


void PrintScales(void)
{
	FAnswer	fAnswer;

	fAnswer = AnswerLoud;
	printf("%d %d %d\n", Ones(), Tens(), Tens() + Ones( ));
	printf("%d %d\n", Score(3, 4), ScoreHard(5,
		6));
	printf("%d %d %d\n", Share(9), ShareTwice(ShareThrice(8)), Share(ShareTwice(20)));
	printf("%d %d\n", ShareThrice(7), FarShare(6));
	printf("%s %s %s\n", Answer(true), Answer(false), fAnswer(true));
	printf("%d %d %d %d\n", Mixture(8), MixtureToo(8), Chosen(2), ChosenToo(3));
	printf("%d %d %d %d\n", Level(1), LevelToo(2), Stepped(1), SteppedFar(1, 2));
}

