EEPROM_DRIVER = transient
CUSTOM_MATRIX = lite
SRC += matrix.c

# Preserve the Kiibohd loader by default.
ifeq ($(strip $(KIRA_STANDALONE)),yes)
    OPT_DEFS += -DKIRA_STANDALONE
    BOOTMAGIC_ENABLE = no
else
    BOOTMAGIC_ENABLE = yes
    LDFLAGS += -Wl,--defsym=__kiibohd__=1
endif
