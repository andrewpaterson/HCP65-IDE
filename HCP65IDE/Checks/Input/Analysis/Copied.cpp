//The Analyse Solution checks' input: DuplicatedCode finds Sum's body written again as Total's, its locals renamed.
int Sum(int* aiValues, int iCount)
{
	int	iSum;
	int	i;

	iSum = 0;
	for (i = 0; i < iCount; i++)
	{
		iSum += aiValues[i] * 2;
	}
	return iSum;
}


int Total(int* aiData, int iNumber)
{
	int	iTotal;
	int	j;

	iTotal = 0;
	for (j = 0; j < iNumber; j++)
	{
		iTotal += aiData[j] * 2;
	}
	return iTotal;
}
