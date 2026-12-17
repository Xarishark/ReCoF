// expect: Stack overflow
int F(int a) { return F(a + 1) + 1; }
void Lever() { F(0); }
