#
# NVM3, the Silicon Labs object store in internal flash (Simplicity SDK 2026.6.2: nvm3_lib, nvm3_default,
# nvm3_default_flash_backend). The default instance holds the Bluetooth built-in bonding database and
# PSA Internal Trusted Storage, and embedded:storage/key-value. Its region is linker_nvm_begin in the
# linker scripts; its configuration is nvm3/nvm3_default_config.h here, in its own directory so that adding
# it to the include path does not also expose this directory's Bluetooth component catalog.
# Included when an image uses PSA Crypto (make.gecko2.mk) or sets GECKO2_NVM3 (the key-value manifest).
# Objects build into NVM3_LIB_DIR, once per target, and compile against no PSA or Bluetooth configuration.
#

NVM3_LIB_DIR = $(LIB_DIR)/nvm3

NVM3_SRC = \
	nvm3.c \
	nvm3_cache.c \
	nvm3_hal_flash.c \
	nvm3_lock.c \
	nvm3_object.c \
	nvm3_page.c \
	nvm3_utils.c \
	nvm3_default_common_linker.c

NVM3_OBJ = $(addprefix $(NVM3_LIB_DIR)/,$(NVM3_SRC:.c=.o))

NVM3_INCLUDES = \
	-I$(GECKO2_LIB)/sisdk/nvm3 \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/emdrv/nvm3/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/emdrv/nvm3/config \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/emdrv/common/inc

NVM3_CFG = \
	$(GECKO2_LIB)/sisdk/nvm3.mk \
	$(GECKO2_LIB)/sisdk/nvm3/nvm3_default_config.h

$(NVM3_LIB_DIR):
	mkdir -p $(NVM3_LIB_DIR)

$(NVM3_LIB_DIR)/%.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/emdrv/nvm3/src/%.c $(NVM3_CFG) | $(NVM3_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(NVM3_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@
