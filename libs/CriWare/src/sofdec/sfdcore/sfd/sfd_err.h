#pragma once

/* Status returned by the SFD API: SFD_ERR_OK or a 0xFF000nnn code reported
 * through SFLIB_SetErr(). */
typedef enum SfdErr {
    SFD_ERR_OK = 0
} SfdErr;
