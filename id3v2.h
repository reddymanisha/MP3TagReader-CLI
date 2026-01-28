#ifndef ID3V2_H
#define ID3V2_H

#include "common.h"
#include "types.h"
#include <stdio.h>
#include <stdint.h>


typedef struct _ID3V2INFO
{
    /* ID3v2 TAG HEADER */
    char signature[SIGNATURE_SIZE + 1];   /* "ID3" */

    /* FRAME HEADER */
    char frame_id[FRAME_ID_SIZE + 1];    /* 4-byte ID like "TIT2" */
    int frame_size;                      /* Frame size (parsed) */

    /* FILE HANDLING */
    FILE *mp3_file;                      /* Input MP3 file pointer */
    char mp3_filename[256];              /* Input filename */

    /* generic data buffer (used by view/edit code) */
    char data[256];

    /* Edit Data (fixed buffer, no malloc/DMA) */
    int new_data_size;                   /* actual bytes used in new_data */
    char new_data[MAX_NEW_DATA + 1];     /* capacity for edited text + NUL */
    char sub_tag[5];                     /* tag id, e.g. "TIT2" */
    FILE *mp3_new_file;                  /* temp output file pointer */
    char mp3_new_filename[256];          /* temp output filename */

} ID3V2INFO;

/* ----------------------------------------------------------
 * FUNCTION PROTOTYPES (View + Edit Operations)
 * ---------------------------------------------------------- */

/* Identify operation type: -v, -e, or --help */
OperationType check_operation_type(int argc, char *argv[]);

/* Validate arguments for view (-v <file>) */
Status read_validate_view_arg(ID3V2INFO *info, int argc, char *argv[]);

/* Validate arguments for edit (-e <subtag> new_data file.mp3) */
Status read_validate_edit_arg(ID3V2INFO *info, int argc, char *argv[]);

/* Common view/edit file operations */
Status open_mp3_file(ID3V2INFO *info);
Status read_signature(ID3V2INFO *info);
Status skip_header(ID3V2INFO *info);

Status frame_id(ID3V2INFO *info);
Status frame_field_size(ID3V2INFO *info);

/* Converts 4 bytes big-endian to uint32 */
uint32_t big_little_endian(const unsigned char *num);

Status skip_frame_flags(ID3V2INFO *info);

/* Read frame text data */
Status tag_frame_data(ID3V2INFO *info);

/* Main view() function */
Status view(ID3V2INFO *info);

/* EDIT MODE OPERATIONS */
Status open_edit_files(ID3V2INFO *info);
Status copy_header(ID3V2INFO *info);
Status edited_data(ID3V2INFO *info);
Status copy_remaining_data(ID3V2INFO *info);
Status edit(ID3V2INFO *info);

#endif /* ID3V2_H */