#ifndef MODBUS_BOARD_H
#define MODBUS_BOARD_H

#include <stdint.h>

// Optional board hooks. The template returns "no board data"; a device
// project can override them in its own .cpp to expose PCF8574/relay inputs
// and outputs without forking modbus.cpp.
bool modbusBoardReadInput(uint16_t index);
bool modbusBoardReadOutput(uint16_t index);
bool modbusBoardWriteOutput(uint16_t index, bool on);

#endif
