/* Shared launcher version: About, Workbench version tag and startup panel. */
#include "../version.h"
#ifdef ZZ_UI_PREVIEW
#define ZZ_LAUNCHER_VERSION "1.0.7-dev"
#define ZZ_LAUNCHER_DATE "15.12.2026"
#else
#define ZZ_LAUNCHER_VERSION ZZ_DOSBOX_VERSION
#define ZZ_LAUNCHER_DATE ZZ_DOSBOX_DATE
#endif
