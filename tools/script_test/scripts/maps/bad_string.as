// expect: a string is longer than 16384 characters
void Lever() { string s = "x"; while (true) s += s; }
