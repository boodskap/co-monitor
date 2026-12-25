// Lets two tasks share the analog-to-digital converter.
#pragma once
#include <Arduino.h>

// Runs read() while no other task can be using the converter, which has only one channel at work at
// a time. The converter is switched on only while somebody reads it.
template <typename Read>
auto withConverter(Read read) -> decltype(read()) {
  for (;;) {
    vTaskSuspendAll();
    if (!NRF_SAADC->ENABLE) break;
    xTaskResumeAll();
    delay(1);
  }
  const auto value = read();
  xTaskResumeAll();
  return value;
}
