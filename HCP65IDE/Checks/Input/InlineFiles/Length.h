#ifndef __LENGTH_H__
#define __LENGTH_H__


#define LENGTH_MOST	4


//Holds as many as the macro says.
class CLengths
{
public:
	int		maiLengths[LENGTH_MOST];
};


int LengthOf(const char* sz);


#endif // __LENGTH_H__

