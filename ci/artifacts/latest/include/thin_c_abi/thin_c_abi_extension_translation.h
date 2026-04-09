#ifndef THIN_C_ABI_EXTENSION_TRANSLATION_H
#define THIN_C_ABI_EXTENSION_TRANSLATION_H

#include "thin_c_abi_extension_results.h"

static inline thin_c_abi_result thin_c_abi_make_result(thin_c_abi_result_code code)
{
    thin_c_abi_result r;
    r.code = (uint32_t)code;
    return r;
}

static inline thin_c_abi_result thin_c_abi_extension_insufficient_space(void)
{
    return thin_c_abi_make_result(THIN_C_ABI_RESULT_INSUFFICIENT_SPACE);
}

static inline thin_c_abi_result thin_c_abi_extension_duplicate_membership(void)
{
    return thin_c_abi_make_result(THIN_C_ABI_RESULT_DUPLICATE_MEMBERSHIP);
}

static inline thin_c_abi_result thin_c_abi_extension_absent_detach(void)
{
    return thin_c_abi_make_result(THIN_C_ABI_RESULT_NOT_FOUND);
}

#endif