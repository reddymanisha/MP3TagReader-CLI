#ifndef TYPES_H
#define TYPES_H


/* ================================================================
 *  Status
 *  ------
 *  Return type for MP3 tag-related functions.
 *
 *      e_success  → operation completed successfully
 *      e_failure  → operation failed (read/write error, bad data, etc.)
 * ================================================================ */
typedef enum
{
    e_success,
    e_failure
} Status;

/* ================================================================
 *  OperationType
 *  --------------
 *  Used by main() to decide which functionality to execute.
 *
 *      e_help        → show help/usage menu
 *      e_view        → view MP3 tag metadata
 *      e_edit        → edit MP3 tag metadata
 *      e_unsupported → invalid/unknown option
 * ================================================================ */
typedef enum
{
    e_help,
    e_view,
    e_edit,
    e_unsupported
} OperationType;

#endif /* TYPES_H */