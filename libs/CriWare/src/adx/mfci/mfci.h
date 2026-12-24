#ifndef CRI_MFCI_H
#define CRI_MFCI_H

#include <types.h>

/* Memory device for cvFs: the file name gives the address and the size */
struct CVFS_IF;

struct CVFS_IF* mfCiGetInterface(void);

#endif
