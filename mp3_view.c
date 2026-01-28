#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "id3v2.h"
#include "common.h"
#include "types.h"



/*----------------------------------------------------------------------
 *  Function : open_mp3_file
 *  Purpose  : Open the MP3 file in "rb" mode for reading.
 *----------------------------------------------------------------------*/
Status open_mp3_file(ID3V2INFO *info)
{
    info->mp3_file = fopen(info->mp3_filename, "rb");

    if (info->mp3_file == NULL)
    {
        printf("ERROR : No such MP3 file found!\n");
        perror("fopen");
        return e_failure;
    }
    return e_success;
}



/*----------------------------------------------------------------------
 *  Function : read_signature
 *  Purpose  : Read and validate the 3-byte "ID3" signature.
 *             Ensures the file is a valid ID3v2 MP3 file.
 *----------------------------------------------------------------------*/
Status read_signature(ID3V2INFO *info)
{
    /* Move to the very beginning */
    if (fseek(info->mp3_file, 0, SEEK_SET) != 0)
        return e_failure;

    char buffer[4];

    /* Read first 3 bytes */
    if (fread(buffer, 1, SIGNATURE_SIZE, info->mp3_file) != SIGNATURE_SIZE)
        return e_failure;

    buffer[3] = '\0';   // null terminate for comparison

    /* Validate */
    if (strcmp(buffer, "ID3") != 0)
        return e_failure;

    /* Store signature into structure */
    strncpy(info->signature, buffer, 3);
    info->signature[3] = '\0';

    return e_success;
}



/*----------------------------------------------------------------------
 *  Function : skip_header
 *  Purpose  : Skip fixed 10-byte ID3v2 header.
 *----------------------------------------------------------------------*/
Status skip_header(ID3V2INFO *info)
{
    if (fseek(info->mp3_file, TOTAL_ID3V2_HEADER, SEEK_SET) != 0)
        return e_failure;

    return e_success;
}



/*----------------------------------------------------------------------
 *  Function : frame_id
 *  Purpose  : Read 4-byte frame identifier (e.g., "TIT2").
 *----------------------------------------------------------------------*/
Status frame_id(ID3V2INFO *info)
{
    if (fread(info->frame_id, 1, FRAME_ID_SIZE, info->mp3_file) != FRAME_ID_SIZE)
        return e_failure;

    info->frame_id[FRAME_ID_SIZE] = '\0';
    return e_success;
}



/*----------------------------------------------------------------------
 *  Function : frame_field_size
 *  Purpose  : Read 4-byte frame size (big-endian) and store into struct.
 *----------------------------------------------------------------------*/
Status frame_field_size(ID3V2INFO *info)
{
    unsigned char buffer[4];

    if (fread(buffer, 1, FRAME_FIELD_SIZE, info->mp3_file) != FRAME_FIELD_SIZE)
        return e_failure;

    info->frame_size = big_little_endian(buffer);
    return e_success;
}



/*----------------------------------------------------------------------
 *  Function : big_little_endian
 *  Purpose  : Convert 4 big-endian bytes into uint32_t.
 *----------------------------------------------------------------------*/
uint32_t big_little_endian(const unsigned char *num)
{
    return  ((uint32_t)num[0] << 24) |
            ((uint32_t)num[1] << 16) |
            ((uint32_t)num[2] << 8)  |
            ((uint32_t)num[3]);
}



/*----------------------------------------------------------------------
 *  Function : skip_frame_flags
 *  Purpose  : Skip 2-byte frame flags.
 *----------------------------------------------------------------------*/
Status skip_frame_flags(ID3V2INFO *info)
{
    if (fseek(info->mp3_file, FRAME_FLAG_SIZE, SEEK_CUR) != 0)
        return e_failure;

    return e_success;
}



/*----------------------------------------------------------------------
 *  Function : tag_frame_data
 *  Purpose  : Read the frame payload.
 *
 *  NOTE:
 *      Text frames contain:
 *          Byte 0 : Encoding byte (we skip it)
 *          Byte 1..N : Text content
 *----------------------------------------------------------------------*/
Status tag_frame_data(ID3V2INFO *info)
{
    /* Allocate temp buffer (frame_size bytes) */
    char buf[info->frame_size + 1];

    if (fread(buf, 1, info->frame_size, info->mp3_file) != info->frame_size)
        return e_failure;

    buf[info->frame_size] = '\0';

    /* Skip encoding byte → copy from buf+1 */
    strcpy(info->data, buf + 1);

    return e_success;
}



/*----------------------------------------------------------------------
 *  Function : view
 *  Purpose  : Main function to print MP3 metadata.
 *
 *  Process:
 *      1. Open MP3
 *      2. Validate "ID3"
 *      3. Skip header
 *      4. Read and decode 6 frames
 *      5. Print appropriate metadata
 *----------------------------------------------------------------------*/
Status view(ID3V2INFO *info)
{
    if (open_mp3_file(info) != e_success)
        return e_failure;

    if (read_signature(info) != e_success)
        return e_failure;

    if (skip_header(info) != e_success)
        return e_failure;

    printf("--------------------------------------------------------\n");
    printf("\t\t   MP3 TAG INFORMATION\n");
    printf("--------------------------------------------------------\n\n");

    /* Process fixed 6 frames */
    for (int i = 0; i < 6; i++)
    {
        /* Read frame id */
        if (frame_id(info) != e_success)
            break;

        /* If empty → end of valid frames */
        if (info->frame_id[0] == '\0')
            break;

        /* Read frame size */
        if (frame_field_size(info) != e_success)
            break;

        /* Skip 2-byte frame flags */
        if (skip_frame_flags(info) != e_success)
            break;

        /* Read frame payload */
        if (tag_frame_data(info) != e_success)
            break;


        /*------------------ PRINT BASED ON FRAME ID ------------------*/
        if      (strcmp(info->frame_id, "TIT2") == 0)
            printf("Title   : %s\n", info->data);
        else if (strcmp(info->frame_id, "TPE1") == 0)
            printf("Artist  : %s\n", info->data);
        else if (strcmp(info->frame_id, "TALB") == 0)
            printf("Album   : %s\n", info->data);
        else if (strcmp(info->frame_id, "TYER") == 0)
            printf("Year    : %s\n", info->data);
        else if (strcmp(info->frame_id, "TCON") == 0)
            printf("Genre   : %s\n", info->data);
        else if (strcmp(info->frame_id, "COMM") == 0)
            printf("Comment : %s\n\n", info->data);

        /* Clear buffers for next iteration */
        memset(info->frame_id, 0, sizeof(info->frame_id));
        memset(info->data, 0, sizeof(info->data));
    }

    return e_success;
}

