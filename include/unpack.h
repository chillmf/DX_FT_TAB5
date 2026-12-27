#pragma once

#include <stdint.h>

// field1 - at least 19 bytes (telemetry is 18 hex chars + NUL)
// field2 - at least 14 bytes
// field3 - at least 7 bytes
int unpack77_fields(const uint8_t *a77, char *field1, char *field2,
                    char *field3);

// message should have at least 35 bytes allocated (34 characters + zero terminator)
int unpack77(const uint8_t *a77, char *message);
