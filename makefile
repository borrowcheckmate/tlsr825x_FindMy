# FindMy firmware for TLSR825x (TB-03F). Build: make  (or: make docker)
PROJECT := FindMy
OUT     := out
SDK     := SDK/components

CFLAGS := -DCHIP_TYPE=CHIP_TYPE_8258 -O2 -Wall -std=gnu99 \
	-ffunction-sections -fdata-sections -fpack-struct -fshort-enums \
	-finline-small-functions -fshort-wchar -fms-extensions \
	-I$(SDK) -I.

SRCS := $(SDK)/boot/8258/cstartup_8258_RET_16K.S $(SDK)/boot/div_mod.S \
	$(addprefix $(SDK)/drivers/8258/, adc.c analog.c bsp.c clock.c flash.c gpio_8258.c rf_pa.c timer.c) \
	$(addprefix $(SDK)/common/, string.c utility.c) \
	$(SDK)/vendor/common/blt_common.c \
	app.c main.c

OBJS := $(patsubst %,$(OUT)/%.o,$(basename $(SRCS)))

all: $(OUT)/$(PROJECT).bin

$(OUT)/%.o: %.c
	@mkdir -p $(@D)
	tc32-elf-gcc $(CFLAGS) -c -o $@ $<

$(OUT)/%.o: %.S
	@mkdir -p $(@D)
	tc32-elf-gcc -DMCU_STARTUP_8258_RET_16K -c -o $@ $<

$(OUT)/$(PROJECT).elf: $(OBJS)
	tc32-elf-ld --gc-sections -L$(SDK)/proj_lib -T $(SDK)/boot/boot_16k_retn_8251_8253_8258.link -o $@ $^ -llt_8258
	tc32-elf-size $@

$(OUT)/$(PROJECT).bin: $(OUT)/$(PROJECT).elf
	tc32-elf-objcopy -O binary $< $@
	python3 -c "import sys,zlib,struct; f=open(sys.argv[1],'r+b'); d=f.read(); f.write(struct.pack('>I',zlib.crc32(d)))" $@

docker:
	docker build -q -t tc32 . >/dev/null
	docker run --rm -v "$(CURDIR)":/src tc32 make

clean:
	rm -rf $(OUT)

.PHONY: all docker clean
