#include "fw/platform/stm32f4/common/adc.h"

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <utility>

#include "fw/log/check.h"
#include "fw/os/time.h"
#include "fw/platform/stm32f4/common/ll_helpers.h"
#include "lib/status.h"
#include "lib/status_helpers.h"
#include "stm32f4xx_ll_adc.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"

namespace fw::platform {

namespace {

// Arbitrary timeout for a single conversion, which takes at most ~1ms at the
// slowest allowed ADC clock.
constexpr size_t kTimeoutMillis = 2;

// The largest value of a 12 bit conversion, read when the input is at VDDA.
constexpr float kMaxCount = 4095.0F;

constexpr float kMillivoltsPerVolt = 1000.0F;

// The number of internal reference samples averaged for a VDDA measurement.
// Noise in the result scales every read until the next measurement.
constexpr size_t kVrefSamples = 16;

// Powers on the ADC for single, software triggered, 12 bit conversions. Does
// nothing if the ADC is already on. The ADC mutex must be held.
void EnableAdc(pins::Adc adc) {
  LL_APB2_GRP1_EnableClock(internal::GetLLAdcClock(adc));

  ADC_TypeDef* ll_adc = internal::GetLLAdc(adc);
  if (LL_ADC_IsEnabled(ll_adc)) {
    return;
  }

  // A divider of 4 keeps the ADC clock below its 36MHz limit at the fastest
  // PCLK2 of the F411 (100MHz) and the F446 (90MHz).
  ADC_Common_TypeDef* ll_common = __LL_ADC_COMMON_INSTANCE(ll_adc);
  LL_ADC_SetCommonClock(ll_common, LL_ADC_CLOCK_SYNC_PCLK_DIV4);
  LL_ADC_SetCommonPathInternalCh(ll_common, LL_ADC_PATH_INTERNAL_VREFINT);

  LL_ADC_SetResolution(ll_adc, LL_ADC_RESOLUTION_12B);
  LL_ADC_SetDataAlignment(ll_adc, LL_ADC_DATA_ALIGN_RIGHT);
  LL_ADC_SetSequencersScanMode(ll_adc, LL_ADC_SEQ_SCAN_DISABLE);
  LL_ADC_REG_SetTriggerSource(ll_adc, LL_ADC_REG_TRIG_SOFTWARE);
  LL_ADC_REG_SetContinuousMode(ll_adc, LL_ADC_REG_CONV_SINGLE);
  LL_ADC_REG_SetSequencerLength(ll_adc, LL_ADC_REG_SEQ_SCAN_DISABLE);
  LL_ADC_Enable(ll_adc);

  // The ADC and the internal reference both take microseconds to stabilize. The
  // current tick may be about to end, so 2ms guarantees at least 1ms.
  os::Delay(2);
}

// Runs a single conversion on `ll_channel`, returning the raw count. The ADC
// must be enabled, and the ADC mutex must be held.
lib::StatusOr<uint16_t> Convert(ADC_TypeDef* ll_adc, uint32_t ll_channel,
                                uint32_t ll_sampling_time) {
  LL_ADC_REG_SetSequencerRanks(ll_adc, LL_ADC_REG_RANK_1, ll_channel);
  LL_ADC_SetChannelSamplingTime(ll_adc, ll_channel, ll_sampling_time);

  // A conversion that previously timed out may have since completed.
  LL_ADC_ClearFlag_EOCS(ll_adc);
  LL_ADC_REG_StartConversionSWStart(ll_adc);

  const size_t start = os::Millis();
  while (!LL_ADC_IsActiveFlag_EOCS(ll_adc)) {
    // Check the flag again after a timeout, in case this thread was preempted.
    if (os::Millis() - start > kTimeoutMillis &&
        !LL_ADC_IsActiveFlag_EOCS(ll_adc)) {
      return lib::InternalError(Adc::Error::kTimeout);
    }
  }

  // Reading the data clears the end of conversion flag.
  return LL_ADC_REG_ReadConversionData12(ll_adc);
}

// Measures VDDA in volts. The ADC mutex must be held.
lib::StatusOr<float> MeasureVdda() {
  EnableAdc(pins::Adc::kADC1);

  // The internal reference needs to be sampled for at least 10us. The longest
  // sampling time meets this at every allowed ADC clock.
  uint32_t sum = 0;
  for (size_t i = 0; i < kVrefSamples; i++) {
    ASSIGN_OR_RETURN(
        const uint16_t count,
        Convert(ADC1, LL_ADC_CHANNEL_VREFINT, LL_ADC_SAMPLINGTIME_480CYCLES));
    sum += count;
  }
  CHECK(sum > 0);

  // ST stores the count they read for the internal reference at a known VDDA.
  // The reference is a fixed voltage, so its count scales inversely with VDDA.
  const float calibration_volts =
      static_cast<float>(VREFINT_CAL_VREF) / kMillivoltsPerVolt;
  const float calibration_count = static_cast<float>(*VREFINT_CAL_ADDR);
  const float count = static_cast<float>(sum) / kVrefSamples;

  return calibration_volts * calibration_count / count;
}

}  // namespace

Adc::Adc(pins::Pin pin, pins::Adc adc) : pin_(pin), adc_(adc), lock_(pin) {
  const auto maybe_channel = pins::GetAdcChannel(adc, pin);
  CHECK(maybe_channel.has_value());
  channel_ = maybe_channel.value();

  const pins::Port port = pins::GetPort(pin);
  LL_AHB1_GRP1_EnableClock(internal::GetLLPortClock(port));

  LL_GPIO_InitTypeDef gpio_init = {
      .Pin = internal::GetLLPin(pins::GetPinIndex(pin)),
      .Mode = LL_GPIO_MODE_ANALOG,
      .Speed = LL_GPIO_SPEED_FREQ_LOW,
      .Pull = LL_GPIO_PULL_NO,
  };
  LL_GPIO_Init(internal::GetLLPort(port), &gpio_init);

  const std::lock_guard lock(mutex_);
  // Every object also uses ADC1, to measure VDDA.
  GetUsage(adc_)++;
  GetUsage(pins::Adc::kADC1)++;
}

Adc::~Adc() {
  internal::ResetPin(pin_);

  const std::lock_guard lock(mutex_);
  for (const pins::Adc adc : {adc_, pins::Adc::kADC1}) {
    if (--GetUsage(adc) == 0) {
      LL_ADC_Disable(internal::GetLLAdc(adc));
    }
  }
}

lib::StatusOr<float> Adc::Read() {
  const std::lock_guard lock(mutex_);
  ASSIGN_OR_RETURN(const float vdda, GetVddaLocked());

  EnableAdc(adc_);
  ASSIGN_OR_RETURN(const uint16_t count,
                   Convert(internal::GetLLAdc(adc_),
                           __LL_ADC_DECIMAL_NB_TO_CHANNEL(channel_),
                           LL_ADC_SAMPLINGTIME_84CYCLES));
  return static_cast<float>(count) * vdda / kMaxCount;
}

lib::StatusOr<float> Adc::GetSharedVdda() {
  const std::lock_guard lock(mutex_);
  return GetVddaLocked();
}

lib::Status Adc::RefreshSharedVdda() {
  const std::lock_guard lock(mutex_);
  return RefreshVddaLocked();
}

lib::StatusOr<float> Adc::GetVddaLocked() {
  if (!vdda_.has_value()) {
    RETURN_IF_ERROR(RefreshVddaLocked());
  }
  return vdda_.value();
}

lib::Status Adc::RefreshVddaLocked() {
  lib::StatusOr<float> vdda = MeasureVdda();
  // Without any Adc objects, nothing else would turn ADC1 back off.
  if (GetUsage(pins::Adc::kADC1) == 0) {
    LL_ADC_Disable(internal::GetLLAdc(pins::Adc::kADC1));
  }
  ASSIGN_OR_RETURN(vdda_, std::move(vdda));
  return lib::OkStatus();
}

}  // namespace fw::platform
