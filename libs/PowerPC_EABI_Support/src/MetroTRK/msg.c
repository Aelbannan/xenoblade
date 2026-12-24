#include "PowerPC_EABI_Support/MetroTRK/msg.h"

ui16 gPacketSeq; //sequence number of the next packet

DSError TRK_MessageSend(MessageBuffer* msg) {
    ui32 write_val;
    ui16 val = gPacketSeq;
    if(val == 0) val = 1;
    *(ui16*)(msg->fData + 6) = val;
    gPacketSeq = (val & 0xFFFF) + 1;

    write_val = TRK_WriteUARTN(&msg->fData, msg->fLength);
    if(write_val != 0) OSReport("MetroTRK - TRK_WriteUARTN returned %ld\n", write_val);
    return kNoError;
}
