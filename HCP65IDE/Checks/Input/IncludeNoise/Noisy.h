#ifndef __NOISY_H__
#define __NOISY_H__


int NoisyValue(void);

//Code the IDE's check refuses (integers wider than 64 bits) and g++ compiles: errors a file that #includes this one
//has in its check that aren't its own.
inline int NoisyLow(__int128 iWide) { return (int)iWide; }
inline int NoisyHigh(__int128 iWide) { return (int)(iWide >> 64); }


#endif // __NOISY_H__
