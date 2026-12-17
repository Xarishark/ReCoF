// expect: switched off until the next map: it took too long
int g = Forever();
int Forever() { int i = 0; while (true) i++; return i; }
