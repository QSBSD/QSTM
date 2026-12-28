CC ?= cc
PKGS = xcb xcb-image xcb-keysyms xcb-cursor freetype2 fontconfig
CFLAGS ?= -O2
CFLAGS += -std=gnu11 -Wall -Wextra -Wno-format-truncation -MMD -MP -Isrc $(shell pkg-config --cflags $(PKGS))
LDLIBS = $(shell pkg-config --libs $(PKGS)) -lpthread -lm

UNAME_S := $(shell uname -s)

SRC = \
	src/app.c \
	src/config.c \
	src/main.c \
	src/x11.c \
	src/ui/font.c \
	src/ui/gfx.c \
	src/ui/keyboard.c \
	src/ui/mouse.c \
	src/ui/theme.c \
	src/ui/ti_view.c \
	src/ui/ui.c \
	src/ui/view.c \
	src/util/fmt.c \
	src/util/keysym.c \
	src/util/textinput.c \
	src/util/utf8.c

ifeq ($(UNAME_S),Linux)
SRC += src/proc/proc_linux.c src/proc/sysinfo_linux.c
else ifeq ($(UNAME_S),FreeBSD)
SRC += src/proc/proc_freebsd.c src/proc/sysinfo_freebsd.c
LDLIBS += -lkvm
else
$(error Неподдерживаемая ОС: $(UNAME_S) (нужен Linux или FreeBSD))
endif

OBJ = $(SRC:.c=.o)

QSTM: $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $(OBJ) $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f QSTM $(OBJ) $(OBJ:.o=.d)

install: QSTM
	install -d $(DESTDIR)$(PREFIX)/bin $(DESTDIR)$(PREFIX)/share/applications $(DESTDIR)$(PREFIX)/share/doc/qstm
	install -m755 QSTM $(DESTDIR)$(PREFIX)/bin/qstm
	install -m644 packaging/qstm.desktop $(DESTDIR)$(PREFIX)/share/applications/qstm.desktop
	install -m644 LICENSE $(DESTDIR)$(PREFIX)/share/doc/qstm/LICENSE

-include $(OBJ:.o=.d)

.PHONY: clean install
PREFIX ?= /usr/local
