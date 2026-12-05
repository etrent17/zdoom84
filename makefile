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

# ----------------------------

include $(shell cedev-config --makefile)
