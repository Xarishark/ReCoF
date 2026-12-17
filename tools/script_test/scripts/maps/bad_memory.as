// expect: it uses too much memory
// never: FAIL
array<array<int>> g;
void Lever() { while (true) g.insertLast(array<int>(200000)); Print("FAIL"); }
