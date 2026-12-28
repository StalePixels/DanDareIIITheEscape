# banks.mk: written by sp.py. Do not edit it by hand; run sp.py to change it.

# The bank rules use the file list code of the Makefile that sp.py new writes.
ifndef sp_lst_srcs
$(error banks.mk needs the Makefile of framework 0.2.0 or later. Run tools/sp_upgrade.py of the framework in this folder)
endif

SP_TYPE := nex
SP_LIB := lib/gitinit2gameshit
SP_BANK_NAMES := spacebank spacebank2 spacebank3 panelbank packed rules view flow
SP_BANK_spacebank := 33
SP_BANK_spacebank2 := 34
SP_BANK_spacebank3 := 35
SP_BANK_panelbank := 36
SP_BANK_packed := 22
SP_BANK_rules := 16
SP_BANK_view := 17
SP_BANK_flow := 18
SP_PAGE_NAMES := boot disk audio
SP_PAGE_boot := 40
SP_PAGE_disk := 41
SP_PAGE_audio := 38

# Each page is linked at 0xC000, where sp_far8 runs it.
SP_PRAGMAS := -pragma-define:CRT_ORG_BANK_19_L=0xC000 -pragma-define:CRT_ORG_BANK_20_L=0xC000 -pragma-define:CRT_ORG_BANK_20_H=0xC000

# Output settings for the bank rules; the Makefile sets them (make V=1 prints full commands).
Q ?= @
SAY ?= @echo

# Data files placed by sp.py asset add: a change to one compiles its list again.
SP_ASSETS_main := 
SP_ASSETS_spacebank := data/space1.bin
SP_ASSETS_spacebank2 := data/space2.bin
SP_ASSETS_spacebank3 := data/space3.bin
SP_ASSETS_panelbank := data/panel.msk
SP_ASSETS_packed := data/packed.msk
SP_ASSETS_rules := 
SP_ASSETS_view := 
SP_ASSETS_flow := 
SP_ASSETS_boot := 
SP_ASSETS_disk := 
SP_ASSETS_audio := 

# A bank is compiled only when its list has a file that main memory does not.
# SP_SRCS_NAME is set in the Makefile, after it includes banks.mk.
SP_BANK_OBJS =

# Bank spacebank: 16K bank 33, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_spacebank)),$(TMP_DIR)/bank_spacebank.o)
$(TMP_DIR)/bank_spacebank.o: $(call sp_lst_files,src/spacebank/spacebank.lst) $(SP_ASSETS_spacebank) $(DEPS) | dirs
	$(SAY) "  CC    bank spacebank (src/spacebank/spacebank.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_33 --constsegBANK_33 \
		--datasegBANK_33 --bsssegBANK_33 \
		$(SP_SRCS_spacebank) -o$@

# Bank spacebank2: 16K bank 34, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_spacebank2)),$(TMP_DIR)/bank_spacebank2.o)
$(TMP_DIR)/bank_spacebank2.o: $(call sp_lst_files,src/spacebank2/spacebank2.lst) $(SP_ASSETS_spacebank2) $(DEPS) | dirs
	$(SAY) "  CC    bank spacebank2 (src/spacebank2/spacebank2.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_34 --constsegBANK_34 \
		--datasegBANK_34 --bsssegBANK_34 \
		$(SP_SRCS_spacebank2) -o$@

# Bank spacebank3: 16K bank 35, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_spacebank3)),$(TMP_DIR)/bank_spacebank3.o)
$(TMP_DIR)/bank_spacebank3.o: $(call sp_lst_files,src/spacebank3/spacebank3.lst) $(SP_ASSETS_spacebank3) $(DEPS) | dirs
	$(SAY) "  CC    bank spacebank3 (src/spacebank3/spacebank3.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_35 --constsegBANK_35 \
		--datasegBANK_35 --bsssegBANK_35 \
		$(SP_SRCS_spacebank3) -o$@

# Bank panelbank: 16K bank 36, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_panelbank)),$(TMP_DIR)/bank_panelbank.o)
$(TMP_DIR)/bank_panelbank.o: $(call sp_lst_files,src/panelbank/panelbank.lst) $(SP_ASSETS_panelbank) $(DEPS) | dirs
	$(SAY) "  CC    bank panelbank (src/panelbank/panelbank.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_36 --constsegBANK_36 \
		--datasegBANK_36 --bsssegBANK_36 \
		$(SP_SRCS_panelbank) -o$@

# Bank packed: 16K bank 22, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_packed)),$(TMP_DIR)/bank_packed.o)
$(TMP_DIR)/bank_packed.o: $(call sp_lst_files,src/packed/packed.lst) $(SP_ASSETS_packed) $(DEPS) | dirs
	$(SAY) "  CC    bank packed (src/packed/packed.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_22 --constsegBANK_22 \
		--datasegBANK_22 --bsssegBANK_22 \
		$(SP_SRCS_packed) -o$@

# Bank rules: 16K bank 16, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_rules)),$(TMP_DIR)/bank_rules.o)
$(TMP_DIR)/bank_rules.o: $(call sp_lst_files,src/rules/rules.lst) $(SP_ASSETS_rules) $(DEPS) | dirs
	$(SAY) "  CC    bank rules (src/rules/rules.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_16 --constsegBANK_16 \
		--datasegBANK_16 --bsssegBANK_16 \
		$(SP_SRCS_rules) -o$@

# Bank view: 16K bank 17, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_view)),$(TMP_DIR)/bank_view.o)
$(TMP_DIR)/bank_view.o: $(call sp_lst_files,src/view/view.lst) $(SP_ASSETS_view) $(DEPS) | dirs
	$(SAY) "  CC    bank view (src/view/view.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_17 --constsegBANK_17 \
		--datasegBANK_17 --bsssegBANK_17 \
		$(SP_SRCS_view) -o$@

# Bank flow: 16K bank 18, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_flow)),$(TMP_DIR)/bank_flow.o)
$(TMP_DIR)/bank_flow.o: $(call sp_lst_files,src/flow/flow.lst) $(SP_ASSETS_flow) $(DEPS) | dirs
	$(SAY) "  CC    bank flow (src/flow/flow.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_18 --constsegBANK_18 \
		--datasegBANK_18 --bsssegBANK_18 \
		$(SP_SRCS_flow) -o$@

# Page boot: 8K page 40 (first half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_boot)),$(TMP_DIR)/page_boot.o)
$(TMP_DIR)/page_boot.o: $(call sp_lst_files,src/boot/boot.lst) $(SP_ASSETS_boot) $(DEPS) | dirs
	$(SAY) "  CC    page boot (src/boot/boot.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_L --constsegBANK_20_L \
		--datasegBANK_20_L --bsssegBANK_20_L \
		$(SP_SRCS_boot) -o$@

# Page disk: 8K page 41 (second half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_disk)),$(TMP_DIR)/page_disk.o)
$(TMP_DIR)/page_disk.o: $(call sp_lst_files,src/disk/disk.lst) $(SP_ASSETS_disk) $(DEPS) | dirs
	$(SAY) "  CC    page disk (src/disk/disk.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_H --constsegBANK_20_H \
		--datasegBANK_20_H --bsssegBANK_20_H \
		$(SP_SRCS_disk) -o$@

# Page audio: 8K page 38 (first half of 16K bank 19), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_audio)),$(TMP_DIR)/page_audio.o)
$(TMP_DIR)/page_audio.o: $(call sp_lst_files,src/audio/audio.lst) $(SP_ASSETS_audio) $(DEPS) | dirs
	$(SAY) "  CC    page audio (src/audio/audio.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_19_L --constsegBANK_19_L \
		--datasegBANK_19_L --bsssegBANK_19_L \
		$(SP_SRCS_audio) -o$@
