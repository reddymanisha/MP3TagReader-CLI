/* 
    File Name       : mp3_main.c
    Author          : GADDAM MANISHA
 
    Description     : 
    This project implements MP3 metadata viewing and editing using ID3v2 tags.
    It supports:
        • Help option using          : --help
        • Viewing metadata using     : -v <mp3_file>
        • Editing metadata using     : -e <mp3_file> <tag> <new_value>

    The program uses helper functions to validate input, extract the operation
    type, and perform view/edit operations on the MP3 ID3v2 header.
*/


#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "id3v2.h"
#include "types.h"

/*
 ---------------------------------------------------------
                    MAIN FUNCTION
 ---------------------------------------------------------
 Handles:
   - View operation    :  ./a.out -v file.mp3
   - Edit operation    :  ./a.out -e <subtag> new_data file.mp3
   - Help menu         :  ./a.out --help
 ---------------------------------------------------------
*/
int main(int argc, char *argv[])
{
    ID3V2INFO info;

    /* Clear the structure to avoid garbage values */
    memset(&info, 0, sizeof(info));

    /* At least one argument (-v, -e, --help) is required */
    if (argc < 2)
    {
        fprintf(stderr, "ERROR: Missing arguments.\n");
        printf("Usage:\n  ./a.out -v <mp3_file.mp3>\n  ./a.out -e <sub-tag options> new_data <mp3_file.mp3>\n");
        return 1;
    }

    /* Identify which operation user wants */
    int res = check_operation_type(argc, argv);

    /* ---------------- HELP MENU ---------------- */
    if (res == e_help)
    {
        printf("--------------------------------------------------------\n");
        printf("\t\t   AVAILABLE OPERATIONS\n");
        printf("--------------------------------------------------------\n\n");

        printf("View Options:\n");
        printf("  -v                     View all ID3 tags\n\n");

        printf("Edit Options:\n");
        printf("  -e                     Edit ID3 tags\n\n");

        printf("  Sub-tag options (use with -e):\n");
        printf("      -t <title>         Edit Title\n");
        printf("      -a <artist>        Edit Artist\n");
        printf("      -A <album>         Edit Album\n");
        printf("      -y <year>          Edit Year\n");
        printf("      -g <genre>         Edit Genre\n");
        printf("      -c <comment>       Edit Comment\n\n");

        printf("Usage:\n");
        printf("  ./a.out -v <mp3_file.mp3>\n");
        printf("  ./a.out -e <sub-tag options> new_data <mp3_file.mp3>\n\n");
        printf("--------------------------------------------------------\n\n");
    }
    /* ---------------- VIEW OPERATION ---------------- */
    else if (res == e_view)
    {
        /* Validate and store filename */
        if (read_validate_view_arg(&info, argc, argv) == e_success)
        {
            Status s = view(&info);
            if (s != e_success)
            {
                perror("view failed");
                fprintf(stderr, "view failed : status = %d\n", s);
            }
        }
        else
        {
            /* Error messages for incorrect view command */
            if (argc < 3)
            {
                fprintf(stderr, "ERROR : Missing Filename.\n");
                fprintf(stderr, "Usage : %s -v <mp3_file.mp3>\n", argv[0]);
            }
            else
            {
                fprintf(stderr, "ERROR : Invalid Filename : %s\n", argv[2]);
                fprintf(stderr, "Expected an .mp3 file\n");
            }
        }
    }
    /* ---------------- EDIT OPERATION ---------------- */
    else if (res == e_edit)
    {
        /* Validate -e arguments and prepare info struct */
        if (read_validate_edit_arg(&info, argc, argv) == e_success)
        {
            Status s = edited_data(&info);
            if (s != e_success)
            {
                perror("edit failed");
                fprintf(stderr, "edit failed : status = %d\n", s);
            }
        }
        else
        {
            if (argc < 5)
            {
                fprintf(stderr, "ERROR : Missing Arguments.\n");
                fprintf(stderr, "Usage : %s -e <sub-tag> new_data <mp3_file.mp3>\n", argv[0]);
            }
            else
            {
                fprintf(stderr, "ERROR : Invalid Filename : %s\n", argv[4]);
                fprintf(stderr, "Expected an .mp3 file\n");
            }
        }
    }
    /* ---------------- INVALID OPERATION ---------------- */
    else
    {
        printf("Give Valid Command Line Arguments!!!\n");
        printf("  ./a.out -v <mp3_file.mp3>\n");
        printf("  ./a.out -e <sub-tag options> new_data <mp3_file.mp3>\n\n");
    }

    return 0;
}


/*
 ---------------------------------------------------------
    CHECK USER REQUEST: view, edit, help or unsupported
 ---------------------------------------------------------
*/
OperationType check_operation_type(int argc, char *argv[])
{
    char *help = strstr(argv[1], "--help");

    if (help != NULL)
        return e_help;
    else if (strcmp(argv[1], "-v") == 0)
        return e_view;
    else if (strcmp(argv[1], "-e") == 0)
        return e_edit;
    else
        return e_unsupported;
}


/*
 ---------------------------------------------------------
     VALIDATE ARGUMENTS FOR VIEW OPERATION
     Expected: ./a.out -v file.mp3
 ---------------------------------------------------------
*/
Status read_validate_view_arg(ID3V2INFO *info, int argc, char *argv[])
{
    if (argc != 3)
        return e_failure;

    if (strstr(argv[2], ".mp3") != NULL)
    {
        strcpy(info->mp3_filename, argv[2]);
        return e_success;
    }

    return e_failure;
}


/*
 ---------------------------------------------------------
     VALIDATE ARGUMENTS FOR EDIT OPERATION
     Expected: ./a.out -e <subtag> new_data file.mp3
 ---------------------------------------------------------
*/
Status read_validate_edit_arg(ID3V2INFO *info, int argc, char *argv[])
{
    /* Must contain 5 arguments */
    if (argc != 5)
        return e_failure;

    /* Validate file extension */
    if (strstr(argv[4], ".mp3") == NULL)
        return e_failure;

    /* Store filename */
    strcpy(info->mp3_filename, argv[4]);

    /* Determine which frame to edit (sub_tag) */
    if (strcmp(argv[2], "-t") == 0)
        strcpy(info->sub_tag, "TIT2");
    else if (strcmp(argv[2], "-a") == 0)
        strcpy(info->sub_tag, "TPE1");
    else if (strcmp(argv[2], "-A") == 0)
        strcpy(info->sub_tag, "TALB");
    else if (strcmp(argv[2], "-y") == 0)
        strcpy(info->sub_tag, "TYER");
    else if (strcmp(argv[2], "-g") == 0)
        strcpy(info->sub_tag, "TCON");
    else if (strcmp(argv[2], "-c") == 0)
        strcpy(info->sub_tag, "COMM");
    else
        return e_failure;

    /* Copy new_data */
    size_t ndlen = strlen(argv[3]);

    if (ndlen > MAX_NEW_DATA)
    {
        fprintf(stderr, "Warning: new_data too long, truncating to %d bytes\n", MAX_NEW_DATA);
        ndlen = MAX_NEW_DATA;
    }

    memcpy(info->new_data, argv[3], ndlen);
    info->new_data[ndlen] = '\0';
    info->new_data_size = (int)ndlen;

    /* Frame size = encoding byte(1) + text length */
    info->frame_size = info->new_data_size + 1;

    return e_success;
}

