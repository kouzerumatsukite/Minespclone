// Run the host-only prototype's focused real-pool safety and R55 checks in CI.
#define main visibility_proto_cli
#include "../../tools/visibility_slab_proto.cpp"
#undef main
int main() {initTexturesAndPalette();visproto::checks();return 0;}
