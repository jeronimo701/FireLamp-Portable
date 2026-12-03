"""Complete FastLED 3.7.8's ESP32-S2 RMT operations for ESP-IDF 5.

Keep this patch reproducible after PlatformIO reinstalls dependencies. The
register operations use Espressif's S2 HAL rather than the older register names.
"""

from pathlib import Path
import json
import os

Import("env")

libdeps = Path(os.environ.get("FIRELAMP_VENDOR_DIR") or (
    Path(env.subst("$PROJECT_LIBDEPS_DIR")) / env.subst("$PIOENV")
))

# LedFB forces C++17 while Arduino Core 3.3.8 uses C++23. Sharing std::variant
# objects between those translation units produces an ODR violation under LTO.
manifest_path = libdeps / "LedFB/library.json"
manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
flags = manifest["build"]["flags"]
if "-std=gnu++17" in flags:
    manifest["build"]["flags"] = flags.replace("-std=gnu++17", "-std=gnu++23")
    manifest_path.write_text(json.dumps(manifest, indent=4) + "\n", encoding="utf-8")
elif "-std=gnu++23" not in flags:
    raise RuntimeError("Unexpected LedFB language flags; review C++ compatibility")

source = (
    libdeps
    / "FastLED/src/platforms/esp/32/idf4_rmt_impl.cpp"
)
text = source.read_text(encoding="utf-8")
patches = (
    (
        '#include "clock_cycles.h"',
        '#include "clock_cycles.h"\n'
        '#if CONFIG_IDF_TARGET_ESP32S2 && ESP_IDF_VERSION_MAJOR >= 5\n'
        '#include "hal/rmt_ll.h"\n'
        '#endif',
    ),
    (
        '    FASTLED_DEBUG(false, "tx_start Not yet implemented for ESP32-S2 in idf 5.x");',
        '    rmt_ll_tx_reset_pointer(&RMT, mRMT_channel);\n'
        '    rmt_ll_clear_interrupt_status(&RMT, RMT_LL_EVENT_TX_DONE(mRMT_channel));\n'
        '    rmt_ll_enable_interrupt(&RMT, RMT_LL_EVENT_TX_DONE(mRMT_channel), true);\n'
        '    rmt_ll_tx_start(&RMT, mRMT_channel);',
    ),
    (
        '    FASTLED_ASSERT(false, "doneOnChannel not yet implemented for ESP32-S2 in idf 5.x");',
        '    rmt_ll_enable_interrupt(&RMT, RMT_LL_EVENT_TX_DONE(channel), false);\n'
        '    rmt_ll_tx_stop(&RMT, channel);\n'
        '    rmt_ll_tx_reset_pointer(&RMT, channel);',
    ),
)
for old, new in patches:
    if new in text:
        continue
    if text.count(old) != 1:
        raise RuntimeError("Unexpected FastLED source; review the ESP32-S2 patch")
    text = text.replace(old, new)
if source.read_text(encoding="utf-8") != text:
    source.write_text(text, encoding="utf-8")
print("Applied FastLED ESP32-S2 / ESP-IDF 5 RMT compatibility patch")
