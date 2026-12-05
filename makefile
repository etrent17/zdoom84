# ----------------------------
# CE Toolchain Options
# ----------------------------

NAME = ZDOOM84
DESCRIPTION = "zDoom84 CE bring-up"
COMPRESSED = NO
ARCHIVED = NO

CFLAGS = -Wall -Wextra -Oz
CXXFLAGS = -Wall -Wextra -Oz

# ----------------------------

include $(shell cedev-config --makefile)
