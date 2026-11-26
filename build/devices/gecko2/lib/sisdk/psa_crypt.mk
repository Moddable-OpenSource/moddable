#
# Generated from the Simplicity SDK 2026.6.2 .slcc closure of the PSA Crypto components, for EFR32MG24 and
# EFR32MG26 (device_security_vault; the closures match).
# Roots: psa_crypto, psa_crypto_trng, psa_crypto_md5, psa_crypto_sha1, psa_crypto_sha224, psa_crypto_sha256, psa_crypto_sha384, psa_crypto_sha512, psa_crypto_aes, psa_crypto_cipher_ecb, psa_crypto_cipher_cbc, psa_crypto_cipher_ctr, psa_crypto_gcm, psa_crypto_cipher_chacha20, psa_crypto_chachapoly, psa_crypto_cmac, psa_crypto_hmac, psa_crypto_hkdf, psa_crypto_pbkdf2, psa_crypto_ecdsa, psa_crypto_ecdh, psa_crypto_ecc_secp256r1, psa_crypto_ecc_secp384r1, psa_crypto_ecc_curve25519, psa_crypto_rsa_4096, psa_crypto_rsa_crypt_oaep, psa_crypto_rsa_crypt_legacy, psa_crypto_rsa_sign_pss, psa_crypto_rsa_sign_legacy.
# The configuration of the psa backend of embedded:crypt (GECKO2_PSA), with or without Bluetooth: digests, ciphers,
# MACs, key derivation, ECDSA, ECDH, RSA. Additions no component provides (HKDF-Extract/-Expand, a dynamic key store)
# are marked in the headers. No deterministic ECDSA: no Silicon Labs driver accelerates it, and it would bring the
# software ECC. psa_fixups.c (see make.gecko2.mk) lets mbedTLS sign with RSA keys.
# Allocation is mbedTLS's runtime-settable calloc/free (left as libc's, which Bluetooth wraps).
#
# Objects build into PSA_LIB_DIR, one directory per configuration, as do the Bluetooth objects that
# compile against it (ble.mk). PSA_SUPPORT_OBJ are platform services that ble.mk also builds; an
# image without Bluetooth links these.
#

PSA_LIB_DIR = $(LIB_DIR)/psa_crypt

PSA_CFG = \
	$(GECKO2_LIB)/sisdk/psa_crypt.mk \
	$(GECKO2_LIB)/sisdk/psa_crypt/sli_psa_config_autogen.h \
	$(GECKO2_LIB)/sisdk/psa_crypt/sli_psa_builtin_config_autogen.h \
	$(GECKO2_LIB)/sisdk/psa_crypt/sli_mbedtls_config_autogen.h

PSA_OBJ = \
	$(PSA_LIB_DIR)/aes.o \
	$(PSA_LIB_DIR)/asn1parse.o \
	$(PSA_LIB_DIR)/asn1write.o \
	$(PSA_LIB_DIR)/base64.o \
	$(PSA_LIB_DIR)/bignum.o \
	$(PSA_LIB_DIR)/bignum_core.o \
	$(PSA_LIB_DIR)/bignum_mod.o \
	$(PSA_LIB_DIR)/bignum_mod_raw.o \
	$(PSA_LIB_DIR)/block_cipher.o \
	$(PSA_LIB_DIR)/chacha20.o \
	$(PSA_LIB_DIR)/cipher.o \
	$(PSA_LIB_DIR)/cipher_wrap.o \
	$(PSA_LIB_DIR)/constant_time.o \
	$(PSA_LIB_DIR)/ecdsa.o \
	$(PSA_LIB_DIR)/ecp.o \
	$(PSA_LIB_DIR)/ecp_curves.o \
	$(PSA_LIB_DIR)/md.o \
	$(PSA_LIB_DIR)/md5.o \
	$(PSA_LIB_DIR)/memory_buffer_alloc.o \
	$(PSA_LIB_DIR)/oid.o \
	$(PSA_LIB_DIR)/pem.o \
	$(PSA_LIB_DIR)/pk.o \
	$(PSA_LIB_DIR)/pk_ecc.o \
	$(PSA_LIB_DIR)/pk_wrap.o \
	$(PSA_LIB_DIR)/pkparse.o \
	$(PSA_LIB_DIR)/pkwrite.o \
	$(PSA_LIB_DIR)/platform.o \
	$(PSA_LIB_DIR)/platform_util.o \
	$(PSA_LIB_DIR)/psa_crypto.o \
	$(PSA_LIB_DIR)/psa_crypto_aead.o \
	$(PSA_LIB_DIR)/psa_crypto_cipher.o \
	$(PSA_LIB_DIR)/psa_crypto_client.o \
	$(PSA_LIB_DIR)/psa_crypto_driver_wrappers_no_static.o \
	$(PSA_LIB_DIR)/psa_crypto_ecp.o \
	$(PSA_LIB_DIR)/psa_crypto_ffdh.o \
	$(PSA_LIB_DIR)/psa_crypto_hash.o \
	$(PSA_LIB_DIR)/psa_crypto_mac.o \
	$(PSA_LIB_DIR)/psa_crypto_pake.o \
	$(PSA_LIB_DIR)/psa_crypto_rsa.o \
	$(PSA_LIB_DIR)/psa_crypto_se.o \
	$(PSA_LIB_DIR)/psa_crypto_slot_management.o \
	$(PSA_LIB_DIR)/psa_crypto_storage.o \
	$(PSA_LIB_DIR)/sl_psa_its_nvm3.o \
	$(PSA_LIB_DIR)/psa_util.o \
	$(PSA_LIB_DIR)/rsa.o \
	$(PSA_LIB_DIR)/rsa_alt_helpers.o \
	$(PSA_LIB_DIR)/sha3.o \
	$(PSA_LIB_DIR)/threading.o \
	$(PSA_LIB_DIR)/x509.o \
	$(PSA_LIB_DIR)/x509_create.o \
	$(PSA_LIB_DIR)/x509_crl.o \
	$(PSA_LIB_DIR)/x509_crt.o \
	$(PSA_LIB_DIR)/x509_csr.o \
	$(PSA_LIB_DIR)/x509write.o \
	$(PSA_LIB_DIR)/x509write_crt.o \
	$(PSA_LIB_DIR)/x509write_csr.o \
	$(PSA_LIB_DIR)/sl_se_manager.o \
	$(PSA_LIB_DIR)/sl_se_manager_attestation.o \
	$(PSA_LIB_DIR)/sl_se_manager_cipher.o \
	$(PSA_LIB_DIR)/sl_se_manager_entropy.o \
	$(PSA_LIB_DIR)/sl_se_manager_hash.o \
	$(PSA_LIB_DIR)/sl_se_manager_key_derivation.o \
	$(PSA_LIB_DIR)/sl_se_manager_key_handling.o \
	$(PSA_LIB_DIR)/sl_se_manager_signature.o \
	$(PSA_LIB_DIR)/sl_se_manager_util.o \
	$(PSA_LIB_DIR)/sli_se_manager_mailbox.o \
	$(PSA_LIB_DIR)/se_aes.o \
	$(PSA_LIB_DIR)/sl_mbedtls.o \
	$(PSA_LIB_DIR)/sl_psa_crypto.o \
	$(PSA_LIB_DIR)/sli_psa_crypto.o \
	$(PSA_LIB_DIR)/sli_psa_driver_common.o \
	$(PSA_LIB_DIR)/sli_psa_driver_init.o \
	$(PSA_LIB_DIR)/sli_psa_trng.o \
	$(PSA_LIB_DIR)/sli_se_driver_aead.o \
	$(PSA_LIB_DIR)/sli_se_driver_builtin_keys.o \
	$(PSA_LIB_DIR)/sli_se_driver_cipher.o \
	$(PSA_LIB_DIR)/sli_se_driver_key_derivation.o \
	$(PSA_LIB_DIR)/sli_se_driver_key_management.o \
	$(PSA_LIB_DIR)/sli_se_driver_mac.o \
	$(PSA_LIB_DIR)/sli_se_driver_signature.o \
	$(PSA_LIB_DIR)/sli_se_opaque_driver_aead.o \
	$(PSA_LIB_DIR)/sli_se_opaque_driver_cipher.o \
	$(PSA_LIB_DIR)/sli_se_opaque_driver_mac.o \
	$(PSA_LIB_DIR)/sli_se_opaque_key_derivation.o \
	$(PSA_LIB_DIR)/sli_se_transparent_driver_aead.o \
	$(PSA_LIB_DIR)/sli_se_transparent_driver_cipher.o \
	$(PSA_LIB_DIR)/sli_se_transparent_driver_hash.o \
	$(PSA_LIB_DIR)/sli_se_transparent_driver_mac.o \
	$(PSA_LIB_DIR)/sli_se_transparent_key_derivation.o \
	$(PSA_LIB_DIR)/sli_se_version_dependencies.o \

PSA_SUPPORT_OBJ = \
	$(PSA_LIB_DIR)/sl_assert.o \
	$(PSA_LIB_DIR)/sl_clock_manager.o \
	$(PSA_LIB_DIR)/sl_clock_manager_hal_s2.o \
	$(PSA_LIB_DIR)/sl_device_clock_efr32$(GECKO2_RADIO).o \
	$(PSA_LIB_DIR)/sl_device_clock.o \

PSA_INCLUDES = \
	-I$(GECKO2_LIB)/sisdk/psa_crypt \
	-I$(GECKO2_LIB)/sisdk \
	-I$(SIMPLICITY_SDK_DIR)/cmsis/Core/Include \
	-I$(SIMPLICITY_SDK_DIR)/cmsis/Core/Include/a-profile \
	-I$(SIMPLICITY_SDK_DIR)/cmsis/Core/Include/m-profile \
	-I$(SIMPLICITY_SDK_DIR)/mbedtls/. \
	-I$(SIMPLICITY_SDK_DIR)/mbedtls/include \
	-I$(SIMPLICITY_SDK_DIR)/mbedtls/library \
	-I$(SIMPLICITY_SDK_DIR)/mbedtls/library/. \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/common/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/emlib/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_mbedtls_support/config \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_mbedtls_support/config/preset \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_mbedtls_support/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/../sl_mbedtls_support/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sli_psec_common/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sli_psec_osal/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/clock_manager/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/clock_manager/src \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/device_manager/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_mbedtls_support/config/template \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/common/config \
	$(NVM3_INCLUDES)

PSA_DEFINES = \
	-DMBEDTLS_PSA_CRYPTO_CONFIG_FILE='<psa_crypto_config.h>' \
	-DMBEDTLS_CONFIG_FILE='<sl_mbedtls_config.h>' \
	-DSL_CODE_COMPONENT_SE_MANAGER=se_manager \
	-DSL_CODE_COMPONENT_CORE=core \
	-DSL_CODE_COMPONENT_PSEC_OSAL=psec_osal \
	-DSL_CODE_COMPONENT_CLOCK_MANAGER=clock_manager \

$(PSA_LIB_DIR):
	mkdir -p $(PSA_LIB_DIR)

$(PSA_LIB_DIR)/aes.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/aes.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/asn1parse.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/asn1parse.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/asn1write.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/asn1write.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/base64.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/base64.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/bignum.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/bignum.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/bignum_core.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/bignum_core.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/bignum_mod.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/bignum_mod.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/bignum_mod_raw.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/bignum_mod_raw.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/block_cipher.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/block_cipher.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/chacha20.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/chacha20.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/cipher.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/cipher.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/cipher_wrap.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/cipher_wrap.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/constant_time.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/constant_time.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/ecdsa.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/ecdsa.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/ecp.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/ecp.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/ecp_curves.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/ecp_curves.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/md.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/md.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/md5.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/md5.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/memory_buffer_alloc.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/memory_buffer_alloc.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/oid.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/oid.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/pem.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/pem.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/pk.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/pk.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/pk_ecc.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/pk_ecc.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/pk_wrap.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/pk_wrap.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/pkparse.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/pkparse.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/pkwrite.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/pkwrite.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/platform.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/platform.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/platform_util.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/platform_util.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/psa_crypto.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/psa_crypto_aead.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_aead.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/psa_crypto_cipher.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_cipher.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/psa_crypto_client.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_client.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/psa_crypto_driver_wrappers_no_static.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_driver_wrappers_no_static.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/psa_crypto_ecp.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_ecp.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/psa_crypto_ffdh.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_ffdh.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/psa_crypto_hash.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_hash.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/psa_crypto_mac.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_mac.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/psa_crypto_pake.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_pake.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/psa_crypto_rsa.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_rsa.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/psa_crypto_se.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_se.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/psa_crypto_slot_management.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_slot_management.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/psa_crypto_storage.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_storage.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

# PSA Internal Trusted Storage on the default NVM3 instance: the built-in bonding database keeps keys there
$(PSA_LIB_DIR)/sl_psa_its_nvm3.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sl_psa_its_nvm3.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/psa_util.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_util.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/rsa.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/rsa.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/rsa_alt_helpers.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/rsa_alt_helpers.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sha3.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/sha3.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/threading.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/threading.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/x509.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/x509.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/x509_create.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/x509_create.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/x509_crl.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/x509_crl.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/x509_crt.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/x509_crt.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/x509_csr.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/x509_csr.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/x509write.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/x509write.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/x509write_crt.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/x509write_crt.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/x509write_csr.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/x509write_csr.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sl_se_manager.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sl_se_manager_attestation.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_attestation.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sl_se_manager_cipher.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_cipher.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sl_se_manager_entropy.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_entropy.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sl_se_manager_hash.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_hash.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sl_se_manager_key_derivation.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_key_derivation.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sl_se_manager_key_handling.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_key_handling.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sl_se_manager_signature.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_signature.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sl_se_manager_util.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_util.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_manager_mailbox.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sli_se_manager_mailbox.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/se_aes.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_mbedtls_support/src/se_aes.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sl_mbedtls.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_mbedtls_support/src/sl_mbedtls.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sl_psa_crypto.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_mbedtls_support/src/sl_psa_crypto.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_psa_crypto.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_mbedtls_support/src/sli_psa_crypto.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_psa_driver_common.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_common.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_psa_driver_init.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_init.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_psa_trng.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_psa_trng.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_driver_aead.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_aead.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_driver_builtin_keys.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_builtin_keys.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_driver_cipher.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_cipher.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_driver_key_derivation.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_derivation.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_driver_key_management.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_management.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_driver_mac.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_mac.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_driver_signature.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_signature.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_opaque_driver_aead.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_aead.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_opaque_driver_cipher.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_cipher.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_opaque_driver_mac.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_mac.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_opaque_key_derivation.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_key_derivation.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_transparent_driver_aead.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_aead.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_transparent_driver_cipher.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_cipher.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_transparent_driver_hash.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_hash.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_transparent_driver_mac.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_mac.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_transparent_key_derivation.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_key_derivation.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sli_se_version_dependencies.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_version_dependencies.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sl_assert.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/common/src/sl_assert.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sl_clock_manager.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/clock_manager/src/sl_clock_manager.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sl_clock_manager_hal_s2.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/clock_manager/src/sl_clock_manager_hal_s2.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sl_device_clock_efr32$(GECKO2_RADIO).o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/device_manager/clocks/sl_device_clock_efr32$(GECKO2_RADIO).c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(PSA_LIB_DIR)/sl_device_clock.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/device_manager/src/sl_device_clock.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@
