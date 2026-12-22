// Fixture for tools/symbol_deps.py (tests/symbol_deps/symbol_deps_test.py). Parsed, never linked.
int counter = 0;            // global, shadowed below
int g_shared = 0;           // written in one function, read in another

int area(int side) { return side * side; }
float area(float side) { return side * side; }

int useBothAreas() { return area(3) + (int)area(2.5f); }

int shadowing() {
  int counter = 5;          // shadows the global
  counter += 1;             // local only
  {
    int counter = 7;        // shadows the outer local
    counter = counter * 2;
  }
  return counter + ::counter;   // outer local and the global
}

void writeShared(int v) { g_shared = v; }
int readShared() { return g_shared; }

static int twice(int v) { return 2 * v; }
int callThroughPointer(int v) {
  int (*fn)(int) = twice;   // address taken
  return fn(v);             // indirect call: not resolved
}

int featureOn() { return 1; }
int featureOff() { return 0; }
int compileTimeSwitch() {
#if FEATURE_X
  return featureOn();
#else
  return featureOff();
#endif
}
