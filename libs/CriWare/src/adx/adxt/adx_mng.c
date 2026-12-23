// How the application runs the servers of the library.
// libs/CriWare/src/adx/adxt/adx_mng.c

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/adxt/adxm.h"
#include "libs/CriWare/src/adx/svm/svm.h"

s32 adxm_framework = -1;

void ADXMNG_SetFramework(s32 framework) { adxm_framework = framework; }

s32 ADXMNG_CallMainServerFunctions(void) {
    s32 mode;

    if (adxm_framework == -1) {
        s32 setup = ADXM_IsSetupThrd();
        mode = 1;
        if (setup == 1)
            mode = 2;
    } else {
        mode = adxm_framework;
    }
    switch (mode) {
    case 1:
        SVM_ExecSvrVint();
        SVM_ExecSvrUsrVsync();
        SVM_ExecSvrVsync();
        SVM_ExecSvrUhigh();
        SVM_ExecSvrMain();
        SVM_ExecSvrMwIdle();
        SVM_ExecSvrUsrIdle();
        SVM_ExecSvrFs();
        break;
    case 2:
        SVM_ExecSvrMain();
        break;
    case 3:
        SVM_ExecSvrMwIdle();
        SVM_ExecSvrUsrIdle();
        break;
    }
    return 0;
}
