#ifndef CRI_MFCI_H
#define CRI_MFCI_H

#include <types.h>
#include "libs/CriWare/src/adx/cvfs/cri_cvfs.h"

/* Memory device for cvFs: the file name gives the address and the size */
CVFS_IF* mfCiGetInterface(void);

#endif
