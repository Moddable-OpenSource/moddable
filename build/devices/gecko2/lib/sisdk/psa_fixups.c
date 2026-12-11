/*
 * Copyright (c) 2026  Moddable Tech, Inc.
 *
 *   This file is part of the Moddable SDK Runtime.
 *
 *   The Moddable SDK Runtime is free software: you can redistribute it and/or modify
 *   it under the terms of the GNU Lesser General Public License as published by
 *   the Free Software Foundation, either version 3 of the License, or
 *   (at your option) any later version.
 *
 *   The Moddable SDK Runtime is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU Lesser General Public License for more details.
 *
 *   You should have received a copy of the GNU Lesser General Public License
 *   along with the Moddable SDK Runtime.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

/*
	The Secure Engine signature driver (sli_se_driver_signature.c) is offered every
	transparent key, but signs and verifies ECC keys only. For an RSA key it fails with
	PSA_ERROR_INVALID_ARGUMENT (the key buffer is not the size of the modulus) instead of
	PSA_ERROR_NOT_SUPPORTED, so the driver wrappers never fall back to mbedTLS's RSA.
	These wrap the driver's entry points (linked with --wrap) to decline non-ECC keys.
*/

#include "psa/crypto.h"

psa_status_t __real_sli_se_transparent_sign_hash(const psa_key_attributes_t *attributes, const uint8_t *key_buffer, size_t key_buffer_size,
		psa_algorithm_t alg, const uint8_t *hash, size_t hash_length, uint8_t *signature, size_t signature_size, size_t *signature_length);
psa_status_t __real_sli_se_transparent_verify_hash(const psa_key_attributes_t *attributes, const uint8_t *key_buffer, size_t key_buffer_size,
		psa_algorithm_t alg, const uint8_t *hash, size_t hash_length, const uint8_t *signature, size_t signature_length);

psa_status_t __wrap_sli_se_transparent_sign_hash(const psa_key_attributes_t *attributes, const uint8_t *key_buffer, size_t key_buffer_size,
		psa_algorithm_t alg, const uint8_t *hash, size_t hash_length, uint8_t *signature, size_t signature_size, size_t *signature_length)
{
	if (!PSA_KEY_TYPE_IS_ECC(psa_get_key_type(attributes)))
		return PSA_ERROR_NOT_SUPPORTED;
	return __real_sli_se_transparent_sign_hash(attributes, key_buffer, key_buffer_size, alg, hash, hash_length, signature, signature_size, signature_length);
}

psa_status_t __wrap_sli_se_transparent_verify_hash(const psa_key_attributes_t *attributes, const uint8_t *key_buffer, size_t key_buffer_size,
		psa_algorithm_t alg, const uint8_t *hash, size_t hash_length, const uint8_t *signature, size_t signature_length)
{
	if (!PSA_KEY_TYPE_IS_ECC(psa_get_key_type(attributes)))
		return PSA_ERROR_NOT_SUPPORTED;
	return __real_sli_se_transparent_verify_hash(attributes, key_buffer, key_buffer_size, alg, hash, hash_length, signature, signature_length);
}
