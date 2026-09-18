#pragma once

#ifndef PROFILING_H
#define PROFILING_H

#ifdef USE_TRACY
#include <tracy/Tracy.hpp>
#define FRAME_MARK FrameMark
#define ZONE_SCOPED ZoneScoped
#define ZONE_NAMED(x) ZoneScopedN(x)
#define ZONE_NAME(x, s) ZoneName(x, s)
#else
#define FRAME_MARK
#define ZONE_SCOPED
#define ZONE_NAMED(x)
#define ZONE_NAME(x, s)
#endif

#endif
