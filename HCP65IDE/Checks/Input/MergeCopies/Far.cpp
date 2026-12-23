//It #includes nothing: what calls Sum here needs its header.
typedef int	(*FAdd)(int* aiValues, int iCount);


//Its address is taken, so it stays and calls Sum.
static int AddUp(int* aiList, int iLength)
{
	int	iAll;
	int	n;

	iAll = 0;
	for (n = 0; n < iLength; n++)
	{
		iAll += aiList[n] * 2;
	}
	return iAll;
}


int FarSum(int* aiValues, int iCount)
{
	FAdd	fAdd;

	fAdd = AddUp;
	return fAdd(aiValues, iCount);
}


//Each file's own: neither can call the other.
static int Mixed(int iFirst, int iSecond)
{
	int	iMixed;

	iMixed = iFirst ^ (iSecond << 1);
	return iMixed + iFirst;
}


int FarMixed(int iFirst)
{
	return Mixed(iFirst, 3);
}

