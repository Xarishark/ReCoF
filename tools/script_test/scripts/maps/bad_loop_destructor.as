// expect: main starts on bad_loop_destructor
class Trap { ~Trap() { while (true) {} } }
Trap g_Trap;
void Lever() { Trap t; }
