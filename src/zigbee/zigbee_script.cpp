#include "./zigbee_script.h"

#include "../const/features.h"

#if VUESP_ZIGBEE && VUESP_SCRIPT

#include <math.h>

#include "../runner/bytecode/BytecodeService.h"
#include "../runner/runnerTypes.h"
#include "./zigbee_service.h"

namespace {

bool valueToInt(const Value& value, int32_t& out) {
  switch (value.type) {
    case VAL_INT:
      out = value.intVal;
      return true;
    case VAL_UINT:
      if (value.uintVal > 0x7FFFFFFFu) return false;
      out = (int32_t)value.uintVal;
      return true;
    case VAL_FLOAT: {
      const float number = value.floatVal;
      if (isnan(number) || isinf(number)) return false;
      if ((double)number < -2147483648.0 || (double)number > 2147483647.0) {
        return false;
      }
      out = (int32_t)number;
      return true;
    }
    default:
      return false;
  }
}

bool zigbeeOnHandler(uint8_t paramCount, const Value* params, Value& result,
                     void*) {
  (void)params;
  result.type = VAL_INT;
  result.intVal = 0;
  if (paramCount != 0) return true;
  result.intVal = zigbeeSetOnOff(true, ZIGBEE_SOURCE_API) ? 1 : 0;
  return true;
}

bool zigbeeOffHandler(uint8_t paramCount, const Value* params, Value& result,
                      void*) {
  (void)params;
  result.type = VAL_INT;
  result.intVal = 0;
  if (paramCount != 0) return true;
  result.intVal = zigbeeSetOnOff(false, ZIGBEE_SOURCE_API) ? 1 : 0;
  return true;
}

bool zigbeeToggleHandler(uint8_t paramCount, const Value* params,
                         Value& result, void*) {
  (void)params;
  result.type = VAL_INT;
  result.intVal = 0;
  if (paramCount != 0) return true;
  result.intVal = zigbeeToggle(ZIGBEE_SOURCE_API) ? 1 : 0;
  return true;
}

bool zigbeeRejoinHandler(uint8_t paramCount, const Value* params,
                         Value& result, void*) {
  (void)params;
  result.type = VAL_INT;
  result.intVal = 0;
  if (paramCount != 0) return true;
  result.intVal = zigbeeRejoin() ? 1 : 0;
  return true;
}

bool zigbeeResetHandler(uint8_t paramCount, const Value* params,
                        Value& result, void*) {
  (void)params;
  result.type = VAL_INT;
  result.intVal = 0;
  if (paramCount != 0) return true;
  result.intVal = zigbeeReset() ? 1 : 0;
  return true;
}

bool zigbeeConnectedHandler(uint8_t paramCount, const Value* params,
                            Value& result, void*) {
  (void)params;
  result.type = VAL_INT;
  result.intVal = 0;
  if (paramCount != 0) return true;
  result.intVal = zigbeeIsConnected() ? 1 : 0;
  return true;
}

bool zigbeeLevelHandler(uint8_t paramCount, const Value* params, Value& result,
                        void*) {
  result.type = VAL_INT;
  result.intVal = 0;
  if (paramCount != 1) return true;
  int32_t level = 0;
  if (!valueToInt(params[0], level) || level < 0 || level > 254) return true;
  result.intVal = zigbeeSetLevel((uint8_t)level, ZIGBEE_SOURCE_API) ? 1 : 0;
  return true;
}

bool zigbeeColorHandler(uint8_t paramCount, const Value* params, Value& result,
                        void*) {
  result.type = VAL_INT;
  result.intVal = 0;
  if (paramCount != 3) return true;
  int32_t red = 0;
  int32_t green = 0;
  int32_t blue = 0;
  if (!valueToInt(params[0], red) || red < 0 || red > 255 ||
      !valueToInt(params[1], green) || green < 0 || green > 255 ||
      !valueToInt(params[2], blue) || blue < 0 || blue > 255) {
    return true;
  }
  result.intVal = zigbeeSetColor((uint8_t)red, (uint8_t)green, (uint8_t)blue,
                                 ZIGBEE_SOURCE_API)
                      ? 1
                      : 0;
  return true;
}

bool zigbeeAdcHandler(uint8_t paramCount, const Value* params, Value& result,
                      void*) {
  (void)params;
  result.type = VAL_INT;
  result.intVal = 0;
  if (paramCount != 0) return true;
  result.intVal = (int32_t)zigbeeAdcRaw();
  return true;
}

}  // namespace

void setupZigbeeScript() {
  bytecodeService.vm().registerFunction(26, zigbeeOnHandler);
  bytecodeService.vm().registerFunction(27, zigbeeOffHandler);
  bytecodeService.vm().registerFunction(28, zigbeeToggleHandler);
  bytecodeService.vm().registerFunction(29, zigbeeRejoinHandler);
  bytecodeService.vm().registerFunction(30, zigbeeResetHandler);
  bytecodeService.vm().registerFunction(31, zigbeeConnectedHandler);
  bytecodeService.vm().registerFunction(32, zigbeeLevelHandler);
  bytecodeService.vm().registerFunction(33, zigbeeColorHandler);
  bytecodeService.vm().registerFunction(34, zigbeeAdcHandler);
}

#endif
