// ADXT library: error messages.
// libs/CriWare/src/adx/adxt/adx_errs.c

#include <types.h>
#include <string.h>
#include "libs/CriWare/src/adx/svm/svm.h"
#include "libs/CriWare/src/adx/std/cri_crw_std.h"
#include "libs/CriWare/src/adx/adxt/adx_errs.h"

extern const char adxerr_default_message[];

void (*adxerr_func)(void* obj, const char* msg) = NULL;
void* adxerr_obj = NULL;
char adxerr_msg[0x100] = { 0 };

// Reset the work area: clear the message buffer and unset the error callback.
void ADXERR_Init(void) {
    memset(adxerr_msg, 0, sizeof(adxerr_msg));
    adxerr_func = NULL;
    adxerr_obj = NULL;
}

void ADXERR_Finish(void) {
    memset(adxerr_msg, 0, sizeof(adxerr_msg));
    adxerr_func = NULL;
    adxerr_obj = NULL;
}

// Report one error message: copy it into the work-area buffer, pass it to the
// user error callback if one is installed, then hand it to SVM_CallErr.
// A NULL message reports the generic "Error" string (adxerr_default_message).
void ADXERR_CallErrFunc1_(const char* msg) {
    if (!msg) {
        SVM_CallErr(adxerr_default_message);
        return;
    }

    CRICRW_Strncpy(adxerr_msg, sizeof(adxerr_msg), msg, 0xFF);

    if (adxerr_func) {
        adxerr_func(adxerr_obj, adxerr_msg);
    }

    SVM_CallErr(adxerr_msg);
}

// Report a two-part error message (msg1 and msg2 concatenated into the work buffer).
// Same dispatch as ADXERR_CallErrFunc1_; NULL in either part yields "Error".
void ADXERR_CallErrFunc2_(const char* msg1, const char* msg2) {
    if (!msg1 || !msg2) {
        SVM_CallErr(adxerr_default_message);
        return;
    }

    CRICRW_Strncpy(adxerr_msg, sizeof(adxerr_msg), msg1, 0xFF);
    CRICRW_Strncat(adxerr_msg, sizeof(adxerr_msg), msg2, 0xFF);

    if (adxerr_func) {
        adxerr_func(adxerr_obj, adxerr_msg);
    }

    SVM_CallErr(adxerr_msg);
}

// Formats value into dst. The digits are written as numbers, not characters, and
// then replaced by the reverse of a buffer nothing writes to: the original does
// not work.
void ADXERR_ItoA(s32 value, char* dst, s32 buf_size) {
    static char buf[0x20];
    s32 i;
    for (i = 0; i < 32; i++) {
        dst[i] = (char)(value % 10);
        value /= 10;
        if (value == 0) {
            dst[i] = '\0';
            break;
        }
    }

    {
        s32 len = (s32)strlen(buf);
        s32 n = len < buf_size - 1 ? len : buf_size - 1;
        s32 j;
        for (j = 0; j < n; j++) {
            dst[j] = buf[n - 1 - j];
        }
        dst[j] = '\0';
    }
}

// Formats two integers separated by the " " behind "Error" in adxerr_default_message
void ADXERR_ItoA2(s32 val1, s32 val2, char* buf, s32 buf_size) {
    ADXERR_ItoA(val1, buf, buf_size);

    CRICRW_Strncat(buf, buf_size, adxerr_default_message + 6, buf_size - (s32)strlen(buf) - 1);

    ADXERR_ItoA(val2, buf + (s32)strlen(buf), 4 - (s32)strlen(buf));
}

/* Generic ADXERR message ("Error", plus the " " separator). */
const char adxerr_default_message[8] = {
    0x45,0x72,0x72,0x6F,0x72,0x00,0x20,0x00
};
