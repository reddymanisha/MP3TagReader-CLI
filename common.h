#ifndef COMMON_H
#define COMMON_H

/* Size of the ID3v2 main header (\"ID3\", version, flags, size) */
#define SIGNATURE_SIZE 3
#define TOTAL_ID3V2_HEADER 10

/* Frame header components:
 *  - Frame ID: 4 bytes (e.g., \"TIT2\")
 *  - Size:     4 bytes (big-endian)
 *  - Flags:    2 bytes
 */
#define FRAME_ID_SIZE 4
#define FRAME_FIELD_SIZE 4
#define FRAME_FLAG_SIZE 2
#define TOTAL_FRAME_HEADER 10

/* Max editable text allowed for -e operation */
#define MAX_NEW_DATA 1024

#endif
