// the emulator's app (qemu.sh): nothing but ErrorLink
#include <ErrorLink.h>
void setup() { ErrorLink::begin("SIM APP"); }
void loop() { delay(100); }
