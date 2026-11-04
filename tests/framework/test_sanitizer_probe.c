#include "framework/test_sanitizer_probe.h"
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include "core/core_defs.h"
#include "framework/test_sanitizer_probe_defs.h"

static int probe_trigger_ubsan_overflow(void)
{
    volatile int32_t val_a = INT32_MAX;
    volatile int32_t val_b = INT32_MAX;
    return (int)(val_a + val_b);
}

static int probe_trigger_asan_uaf(void)
{
    void *buf = malloc(TEST_SANITIZER_PROBE_BUFFER_SIZE);
    if (buf == NULL) {
        return EXIT_CODE_FAILURE;
    }
    uintptr_t addr = (uintptr_t)buf;
    free(buf);
    volatile char *stale = (volatile char *)addr;
    return (int)*stale;
}

bool test_sanitizer_probe_execute(const char *probe_name)
{
    if (probe_name == NULL) {
        return false;
    }
    if (strcmp(probe_name, TEST_SANITIZER_PROBE_UBSAN_FLAG) == 0) {
        (void)probe_trigger_ubsan_overflow();
        return true;
    }
    if (strcmp(probe_name, TEST_SANITIZER_PROBE_ASAN_FLAG) == 0) {
        (void)probe_trigger_asan_uaf();
        return true;
    }
    return false;
}
