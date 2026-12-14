# Changelog

## Version 0.1.6

- `MillisTimer` stores the start time and an `int32_t` delay (negative = inactive) and compares the elapsed time. The end time version missed a timeout that was checked after the `millis()` overflow and waited another 49.7 days
- Scheduler: the runtime limit of a run and `DebugContext::pause()` use the elapsed time instead of `millis()` + limit

- KFCWebBuilder rewritten in Python (`kfc_webbuilder`, YAML config, tools auto-installed, zopfli compression), the PHP version was removed
- Updated OpenWeatherMap API to OneCall API 3.0
- Fixed memory leak in KFCConfiguration
- Improved NVS support for KFCConfiguration
- Generic API to access IRAM and DRAM (requires `PIO_FRAMEWORK_ARDUINO_MMU_CACHE16_IRAM48_SECHEAP_SHARED` for the ESP8266)
- Rendering forms uses IRAM if available
- Fixed form validation: only the first validator of a field was checked, `_validatorFindNext()` always returned `nullptr`

## Version 0.1.5

- Removed EEPROM support from configuration. A single flash sector can be used instead of NVS, but the code is not maintained anymore
- Fixed issue with storing strings in the configuration
- Added NVS support to KFCConfiguration for ESP8266
- Added namespace KFCJson to avoid conflicts with ArduinoJson
- Fixed ConfigStringArray class

## Version 0.1.4

- Separate repo for KFCLibrary
- Changes prior to 0.1.4 can be found at [https://github.com/sascha432/esp8266-kfc-fw](https://github.com/sascha432/esp8266-kfc-fw) / commit [419dacb](https://github.com/sascha432/esp8266-kfc-fw/commit/419dacb3902fcd4d30c3536d1a20d32b22a1c6b8)
