#include "fw/os/main.h"

#include "FreeRTOS.h"
#include "task.h"

namespace fw::board {
// Forward declared board Init() function. Must be defined in each apps linked
// `board.h` file.
void Init();
}  // namespace fw::board

namespace {
// Arbitrarily sized, increase or decrease as needed. Sized to fit LOG_FATAL
// error messages.
constexpr size_t kStackDepth = configMINIMAL_STACK_SIZE * 5;

void AppMainTask(void*) {
  fw::os::AppMain();
  vTaskDelete(nullptr);
}
}  // namespace

int main() {
  fw::board::Init();

  // Use priority 1 so the main task never arbitrates with the idle task unless
  // an explicit delay is specified. This is needed since the Idle task can
  // invoke a CPU sleep.
  configASSERT(xTaskCreate(&AppMainTask, "", kStackDepth, nullptr, 1,
                           nullptr) == pdPASS);
  vTaskStartScheduler();
  configASSERT(false);
}
