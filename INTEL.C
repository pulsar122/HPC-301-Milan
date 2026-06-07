unsigned int bswap16 (unsigned int  x)
{
	unsigned int  r;
	
	r  = (x << 8) & 0xff00;
	r |= (x >> 8) & 0x00ff;
	
	return r;
}

unsigned long bswap32 ( unsigned long x)
{
	unsigned long r;
	
	r  = (x << 24) & 0xff000000L;
	r |= (x <<  8) & 0x00ff0000L;
	r |= (x >>  8) & 0x0000ff00L;
	r |= (x >> 24) & 0x000000ffL;
	
	return r;
}
