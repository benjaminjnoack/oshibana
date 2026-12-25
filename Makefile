# oshibana: a pedal on flowerbox (the flowerbox/ submodule).
# TARGET names build/sram/<TARGET>.bin and is what the "id" remote command
# reports.
TARGET = oshibana

# No DaisySP LGPL modules: the compressor is comp.cpp, the detector
# high-pass is Svf (MIT). flowerbox/docs/daisysp.md "LGPL modules".
USE_DAISYSP_LGPL = 0

# More source files of the pedal's own, besides effect.cpp. Their names must
# differ from flowerbox core's (main, remote_commands, remote_serial,
# version).
CPP_SOURCES += comp.cpp

include flowerbox/pedal.mk
