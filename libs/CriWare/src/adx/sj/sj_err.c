#include "libs/CriWare/src/adx/sj/sj.h"
#include "libs/CriWare/src/adx/svm/svm.h"

void SJERR_CallErr(const char* msg) {
    SVM_CallErr1(msg);
}
