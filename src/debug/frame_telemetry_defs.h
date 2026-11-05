#ifndef DEBUG_FRAME_TELEMETRY_DEFS_H
#define DEBUG_FRAME_TELEMETRY_DEFS_H

#define FRAME_TELEMETRY_HEADER "frame,interval_ms,work_ms,sim_ms,anim_ms,vfx_ms,ui_ms,draw_calls,upload_bytes,alloc_bytes\n"
#define FRAME_TELEMETRY_ROW "%zu,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%u,%u,%llu\n"
#define FRAME_TELEMETRY_ROW_CAPACITY 256U

#endif
