// See project_version.h. Its own file so that a new version recompiles one source.
#include "project_version.h"

#if !defined(CW_PROJECT_VERSION) || !defined(CW_PROJECT_BUILD)
#error "CMakeLists.txt defines CW_PROJECT_VERSION and CW_PROJECT_BUILD for this file"
#endif

const char* ProjectName()    { return "Case West Recomp Forward"; }
const char* ProjectVersion() { return CW_PROJECT_VERSION; }
const char* ProjectBuild()   { return CW_PROJECT_BUILD; }
