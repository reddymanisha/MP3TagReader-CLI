#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "common.h"
#include "types.h"
#include "id3v2.h"

/* ================================================================
 *  open_edit_files()
 *  ------------------
 *  Opens:
 *      1) Original MP3 file for reading in binary mode ("rb")
 *      2) Temporary MP3 output file "temp.mp3" for writing ("wb")
 *
 *  These two files are used to:
 *      - read frames from the original file
 *      - write modified frames into the new file
 *
 *  After editing completes, temp.mp3 will replace the original file.
 * ================================================================ */
Status open_edit_files(ID3V2INFO *info)
{
    info -> mp3_file = fopen(info -> mp3_filename, "rb");
    if(info -> mp3_file == NULL)
    {
        printf("ERROR : No such mp3 file Found!!\n");
        perror("fopen");
        return e_failure;
    }

    strcpy(info -> mp3_new_filename, "temp.mp3");

    info -> mp3_new_file = fopen(info -> mp3_new_filename, "wb");
    if(info -> mp3_new_file == NULL)
    {
        printf("ERROR : Unable to create temporary file!!\n");
        perror("fopen");
        return e_failure;
    }

    return e_success;
}

/* ================================================================
 *  copy_header()
 *  -------------
 *  Copies the first 10 bytes of the MP3 file → ID3v2 header.
 *  HEADER FORMAT:
 *      0-2 : "ID3"
 *      3-4 : Version
 *      5   : Flags
 *      6-9 : Tag Size (synchsafe)
 *
 *  This simply copies the header as-is to the new file.
 * ================================================================ */
Status copy_header(ID3V2INFO *info)
{
    char buff[TOTAL_ID3V2_HEADER];

    if(fread(buff, 1, TOTAL_ID3V2_HEADER, info->mp3_file) != TOTAL_ID3V2_HEADER)
        return e_failure;

    if(fwrite(buff, 1, TOTAL_ID3V2_HEADER, info->mp3_new_file) != TOTAL_ID3V2_HEADER)
        return e_failure;

    return e_success;    
}

/* ================================================================
 *  little_big_endian()
 *  -------------------
 *  Converts 4 bytes from BIG-ENDIAN (ID3 standard) to host uint32_t.
 *
 *  Example:
 *      b[0] b[1] b[2] b[3] = 00 00 02 10  → 0x00000210
 * ================================================================ */
static uint32_t little_big_endian(const unsigned char *b)
{
    return ((uint32_t)b[0] << 24) |
           ((uint32_t)b[1] << 16) |
           ((uint32_t)b[2] << 8)  |
           ((uint32_t)b[3]);
}

/* ================================================================
 *  int_to_big_endian()
 *  -------------------
 *  Converts uint32_t → Big-endian 4-byte format for writing.
 * ================================================================ */
static void int_to_big_endian(unsigned char *dest, uint32_t v)
{
    dest[0] = (unsigned char)((v >> 24) & 0xFF);
    dest[1] = (unsigned char)((v >> 16) & 0xFF);
    dest[2] = (unsigned char)((v >> 8)  & 0xFF);
    dest[3] = (unsigned char)(v & 0xFF);
}

/* ================================================================
 *  edit()
 *  ------
 *  Processes the first 6 ID3v2 frames:
 *      - Reads each frame ID (TIT2, TPE1, TALB, ...)
 *      - If frame matches 'sub_tag', it writes modified data.
 *      - Otherwise, copies the frame as-is.
 *
 *  Logic:
 *      1. Read 4-byte frame ID
 *      2. If 00 00 00 00 → padding → stop scanning
 *      3. If ID matches info->sub_tag:
 *          - write new size
 *          - write encoding byte (0)
 *          - write new frame data
 *          - skip old frame’s remaining payload
 *      4. Else copy entire frame unchanged
 *
 *  Note: Only first 6 frames are considered because program 
 *  requires editing of only standard text frames.
 * ================================================================ */
Status edit(ID3V2INFO *info)
{
    for (int i = 0; i < 6; i++)
    {
        char buf[5];

        /* Read 4-byte frame ID */
        if (fread(buf, 1, FRAME_ID_SIZE, info->mp3_file) != FRAME_ID_SIZE)
            return e_failure;
        buf[4] = '\0';

        /* Detect padding: ID3v2 ends frames with 0x00 padding */
        if ((unsigned char)buf[0] == 0 && (unsigned char)buf[1] == 0 &&
            (unsigned char)buf[2] == 0 && (unsigned char)buf[3] == 0)
        {
            /* Move back 4 bytes for remaining data copying */
            fseek(info->mp3_file, -FRAME_ID_SIZE, SEEK_CUR);
            break;
        }

        /* ========== Frame matched, modify it ========== */
        if (strcmp(buf, info->sub_tag) == 0)
        {
            /* Write frame ID */
            fwrite(buf, 1, FRAME_ID_SIZE, info->mp3_new_file);

            /* Old size */
            unsigned char size_bytes[4];
            fread(size_bytes, 1, 4, info->mp3_file);
            uint32_t old_size = little_big_endian(size_bytes);

            /* Write new size */
            unsigned char new_size_be[4];
            int_to_big_endian(new_size_be, info->frame_size);
            fwrite(new_size_be, 1, 4, info->mp3_new_file);

            /* Copy frame flags (2 bytes) */
            unsigned char flags[FRAME_FLAG_SIZE];
            fread(flags, 1, FRAME_FLAG_SIZE, info->mp3_file);
            fwrite(flags, 1, FRAME_FLAG_SIZE, info->mp3_new_file);

            /* Skip old encoding byte */
            if(old_size > 0)
                fseek(info->mp3_file, 1, SEEK_CUR);

            /* Write new encoding byte (0 = ISO-8859-1) */
            unsigned char enc = 0;
            fwrite(&enc, 1, 1, info->mp3_new_file);

            /* Write new payload */
            if(info->new_data_size > 0)
                fwrite(info->new_data, 1, info->new_data_size, info->mp3_new_file);

            /* Skip remaining old data */
            uint32_t remaining_old = old_size - 1;
            unsigned char tmpbuf[1024];
            while(remaining_old > 0)
            {
                size_t chunk = remaining_old > 1024 ? 1024 : remaining_old;
                fread(tmpbuf, 1, chunk, info->mp3_file);
                remaining_old -= chunk;
            }
        }
        /* ========== Frame NOT matched, copy as-is ========== */
        else
        {
            fwrite(buf, 1, FRAME_ID_SIZE, info->mp3_new_file);

            /* read size(4) + flags(2) */
            unsigned char header[6];
            fread(header, 1, 6, info->mp3_file);
            fwrite(header, 1, 6, info->mp3_new_file);

            uint32_t frame_size = little_big_endian(header);

            /* Copy frame payload */
            unsigned char buffer[1024];
            uint32_t bytes_left = frame_size;

            while (bytes_left > 0)
            {
                size_t chunk = bytes_left > 1024 ? 1024 : bytes_left;
                fread(buffer, 1, chunk, info->mp3_file);
                fwrite(buffer, 1, chunk, info->mp3_new_file);
                bytes_left -= chunk;
            }
        }
    }

    return e_success;
}

/* ================================================================
 *  copy_remaining_data()
 *  ---------------------
 *  After finishing frame editing, this copies:
 *      - Padding area
 *      - MP3 audio frames (MPEG audio stream)
 *
 *  This must preserve audio data without corruption.
 * ================================================================ */
Status copy_remaining_data(ID3V2INFO *info)
{
    unsigned char buffer[1024];
    size_t bytes;

    while((bytes = fread(buffer, 1, sizeof(buffer), info->mp3_file)) > 0)
        fwrite(buffer, 1, bytes, info->mp3_new_file);

    return e_success;
}

/* ================================================================
 *  edited_data()
 *  -------------
 *  Main function that orchestrates editing:
 *
 *      1. Open old + new files
 *      2. Copy ID3 header
 *      3. Edit first 6 frames
 *      4. Copy remaining MP3 content
 *      5. Replace original file with temp
 *      6. Re-open updated file and call view()
 *
 * ================================================================ */
Status edited_data(ID3V2INFO *info)
{
    if(open_edit_files(info) != e_success) return e_failure;
    if(copy_header(info) != e_success) return e_failure;
    if(edit(info) != e_success) return e_failure;
    if(copy_remaining_data(info) != e_success) return e_failure;

    fclose(info->mp3_file);
    fclose(info->mp3_new_file);

    /* Replace original file with edited version */
    if(rename(info->mp3_new_filename, info->mp3_filename) != 0)
    {
        perror("rename");
        return e_failure;
    }

    /* Re-open updated MP3 for view() */
    info->mp3_file = fopen(info->mp3_filename, "rb");
    if(info->mp3_file == NULL)
    {
        perror("fopen");
        return e_failure;
    }

    if(view(info) != e_success)
        return e_failure;

    fclose(info->mp3_file);
    return e_success;
}
