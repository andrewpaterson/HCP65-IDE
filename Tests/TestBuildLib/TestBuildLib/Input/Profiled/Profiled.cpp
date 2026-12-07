//Sum and Cold both loop, so without a profile each gets its frame on a page; a profile that measured Cold called once
//with few accesses leaves its frame where it is.  Called through pointers, so neither is inlined.
int Sum(int* p, int n, int k) { int s = 0; for (int i = 0; i < n; i++) { s += p[i] * k; } return s; }
int Cold(int* p, int n) { int s = 0; for (int i = 0; i < n; i++) { s += p[i] * p[i] - i; } return s; }
int (*volatile gpSum)(int*, int, int) = Sum;
int (*volatile gpCold)(int*, int) = Cold;


int main()
{
	int v[100];
	int r = 0;
	for (int i = 0; i < 100; i++) { v[i] = i; }
	for (int i = 0; i < 5; i++) { r += gpSum(v, 100, 1); }
	return r + gpCold(v, 3);
}
