EEPROM_DRIVER = wear_leveling
WEAR_LEVELING_DRIVER = sam4s_flash
CUSTOM_MATRIX = lite
SRC += matrix.c rgb_driver.c

# Preserve the Kiibohd loader by default.
ifeq ($(strip $(KIRA_STANDALONE)),yes)
    OPT_DEFS += -DKIRA_STANDALONE
    BOOTMAGIC_ENABLE = no
else
    BOOTMAGIC_ENABLE = yes
    LDFLAGS += -Wl,--defsym=__kiibohd__=1
endif
