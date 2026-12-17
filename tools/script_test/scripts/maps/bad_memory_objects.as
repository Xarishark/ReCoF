// expect: stopped, it has too many objects
class Node { Node@ next; }
Node@ g;
void Lever() { for (int i = 0; true; i++) { Node n; @n.next = g; @g = n; } }
