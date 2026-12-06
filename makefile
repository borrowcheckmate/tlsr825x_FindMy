# FindMy firmware for TLSR825x (TB-03F). Build: make  (or: make docker)
PROJECT := FindMy
OUT     := out
# git submodule, pinned: github.com/telink-semi/tc_ble_single_sdk
SDK     := SDK/tc_ble_single_sdk

# -include app_config.h: project config without editing the SDK's user_config.h
CFLAGS := -DCHIP_TYPE=CHIP_TYPE_825x -O2 -Wall -std=gnu99 \
	-ffunction-sections -fdata-sections -fpack-struct -fshort-enums \
	-finline-small-functions -fshort-wchar -fms-extensions \
	-I$(SDK) -I$(SDK)/drivers/B85 -I$(SDK)/vendor/common -I$(SDK)/common -I. \
	-include app_config.h

SRCS := $(SDK)/boot/B85/cstartup_825x.S $(SDK)/common/div_mod.S \
	$(addprefix $(SDK)/common/, sdk_version.c string.c) \
	$(addprefix $(SDK)/drivers/B85/, adc.c analog.c clock.c flash.c gpio.c timer.c) \
	$(addprefix $(SDK)/drivers/B85/driver_ext/, ext_calibration.c rf_pa.c) \
	$(addprefix $(SDK)/vendor/common/, app_common.c battery_check.c ble_flash.c tlkapi_debug.c user_config.c) \
	app.c main.c

OBJS := $(patsubst %,$(OUT)/%.o,$(basename $(SRCS)))

all: $(OUT)/$(PROJECT).bin

$(OUT)/%.o: %.c
	@mkdir -p $(@D)
	tc32-elf-gcc $(CFLAGS) -c -o $@ $<

$(OUT)/%.o: %.S
	@mkdir -p $(@D)
	tc32-elf-gcc -DMCU_STARTUP_8253 -c -o $@ $<

$(OUT)/$(PROJECT).elf: $(OBJS)
	tc32-elf-ld --gc-sections -L$(SDK)/proj_lib -T $(SDK)/project/tlsr_tc32/B85/boot.link -o $@ $^ -llt_825x -llt_general_stack
	tc32-elf-size $@

$(OUT)/$(PROJECT).bin: $(OUT)/$(PROJECT).elf
	tc32-elf-objcopy -O binary $< $@
	python3 -c "import sys,zlib,struct; f=open(sys.argv[1],'r+b'); d=f.read(); f.write(struct.pack('>I',zlib.crc32(d)))" $@

docker:
	git submodule update --init
	docker build -q -t tc32 - < Dockerfile >/dev/null
	docker run --rm -v "$(CURDIR)":/src tc32 make

clean:
	rm -rf $(OUT)

.PHONY: all docker clean
