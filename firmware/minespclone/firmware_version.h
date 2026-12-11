#pragma once
// Firmware version, printed in the boot line, the "Ready!" line, every session log header and at gameplay start,
// so a capture or saved log can be matched to its build. Bump with every delivered version.
#ifndef MINESPCLONE_VERSION   // host UI tests pin their own value so goldens do not change per release
#define MINESPCLONE_VERSION "V63ek"
#endif
