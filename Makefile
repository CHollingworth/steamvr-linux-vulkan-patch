.PHONY: all clean check
CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra
all: libroomfix.so
libroomfix.so: src/layer.c
	$(CC) $(CFLAGS) -std=c11 -fPIC -fvisibility=hidden -shared -pthread -Wl,-z,relro,-z,now,-z,noexecstack -o $@ $<
clean:
	rm -f libroomfix.so smoke
smoke: tests/smoke.c
	$(CC) $(CFLAGS) -std=c11 -o $@ $< -lvulkan
check: libroomfix.so smoke
	NODEVICE_SELECT=1 VK_ICD_FILENAMES="$${VK_ICD_FILENAMES:-/usr/share/vulkan/icd.d/nvidia_icd.json}" VK_LAYER_PATH="$(CURDIR)" VK_INSTANCE_LAYERS=VK_LAYER_LOCAL_roomfix ./smoke
.PHONY: test-scripts
test-scripts:
	bash tests/test-scripts.sh
