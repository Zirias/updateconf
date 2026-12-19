TARGET=		updateconf
SOURCE=		updateconf.c

BUILD?=		release
CFLAGS_release=	-g0 -O2
CFLAGS_debug=	-g -O0 -Werror
CFLAGS+=	$(CFLAGS_$(BUILD)) -Wall -Wextra -pedantic
CC?=		cc

ALL_release=	strip
ALL_debug=	$(TARGET)
ALL=		$(ALL_$(BUILD))

all:		$(ALL)
strip:		.stripped

.stripped:	$(TARGET)
	strip $(TARGET)
	touch .stripped

clean:
	rm -f $(TARGET)
	rm -f .stripped

$(TARGET):	$(SOURCE)
	$(CC) -o$(TARGET) $(CFLAGS) $(SOURCE)

.PHONY:		all strip clean
