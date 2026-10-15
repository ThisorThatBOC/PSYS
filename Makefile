USER := $(shell whoami)
TIMESTAMP := $(shell date +%d%m%y_%H%M%S)
FILENAME := $(USER).$(TIMESTAMP).txt
FILENAME2 := $(strip $(shell cat data.txt 2>/dev/null))

ifeq ($(FILENAME2),)
FILENAME2 := domyslny_plik.txt
endif

.PHONY: All Clean

All:
	echo "$(TIMESTAMP)" > "$(FILENAME2)"
	touch data.txt
	cat data.txt >> "$(FILENAME)"

Clean:
	rm -f $(USER).*.txt
