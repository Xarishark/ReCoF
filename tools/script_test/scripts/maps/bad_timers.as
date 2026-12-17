// expect: more than 256 timers
void T() {}
void Lever() { while (true) Timer::Every(1, @T); }
