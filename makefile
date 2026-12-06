# ----------------------------
# CE Toolchain Options
# ----------------------------

NAME = ZDOOM84
DESCRIPTION = "zDoom84 CE bring-up"
COMPRESSED = NO
ARCHIVED = NO
# CEdev's default comment contains the current time. Keep the 8xp header stable.
COMMENT = zDoom84 CE build

CFLAGS = -Wall -Wextra -Oz
CXXFLAGS = -Wall -Wextra -Oz

# Set DEBUG_FRAME_TIME=1 to draw the previous frame's ms/tick counters.
DEBUG_FRAME_TIME ?= 0
ifeq ($(DEBUG_FRAME_TIME),1)
CFLAGS += -DZDOOM84_DEBUG_FRAME_TIME=1
endif

# ----------------------------

include $(shell cedev-config --makefile)

.PHONY: generate-math-tables
generate-math-tables:
	python3 tools/generate_math_tables.py --output src/math/generated/math_tables.h
