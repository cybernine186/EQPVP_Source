
static inline void simple_decrypt(unsigned char* s, unsigned int size)
{
	for (unsigned int m = 0; m < size; ++m)
	{
		unsigned char c = s[m];
		c ^= 0x9e;
		c = ~c;
		c -= m;
		c ^= 0x14;
		c += m;
		c ^= 0xe3;
		c += m;
		c ^= 0x50;
		c += m;
		c = ~c;
		c += 0x17;
		c = ~c;
		c -= m;
		c = ~c;
		c ^= m;
		s[m] = c;
	}
}
