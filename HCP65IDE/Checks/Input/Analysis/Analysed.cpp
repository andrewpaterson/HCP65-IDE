//The Analyse Solution checks' input: UnusedStaticFunction finds Unused and Dead, and a comment suppresses Kept.
static int Unused(void)
{
	return 1;
}


//noinspection UnusedStaticFunction
static int Kept(void)
{
	return 2;
}


static int Dead(void)
{
	return 3;
}


static int Used(void)
{
	return 4;
}


int main(void)
{
	return Used();
}
