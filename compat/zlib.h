#pragma once

#include "zlib-ng.h"

typedef zng_stream z_stream;

#define inflateInit zng_inflateInit
#define inflateInit2 zng_inflateInit2
#define inflate zng_inflate
#define inflateEnd zng_inflateEnd
#define deflateInit zng_deflateInit
#define deflateInit2 zng_deflateInit2
#define deflate zng_deflate
#define deflateEnd zng_deflateEnd
#define deflateBound zng_deflateBound

static inline int compress(Bytef *p_dest, uLongf *p_dest_len, const Bytef *p_source, uLong p_source_len)
{
    size_t l_dest_len = p_dest_len ? (size_t)*p_dest_len : 0;
    int l_result = zng_compress(p_dest, &l_dest_len, p_source, (size_t)p_source_len);
    if (p_dest_len)
        *p_dest_len = (uLongf)l_dest_len;
    return l_result;
}

static inline int compress2(Bytef *p_dest, uLongf *p_dest_len, const Bytef *p_source, uLong p_source_len, int p_level)
{
    size_t l_dest_len = p_dest_len ? (size_t)*p_dest_len : 0;
    int l_result = zng_compress2(p_dest, &l_dest_len, p_source, (size_t)p_source_len, p_level);
    if (p_dest_len)
        *p_dest_len = (uLongf)l_dest_len;
    return l_result;
}

static inline uLong compressBound(uLong p_source_len)
{
    return (uLong)zng_compressBound((size_t)p_source_len);
}

static inline int uncompress(Bytef *p_dest, uLongf *p_dest_len, const Bytef *p_source, uLong p_source_len)
{
    size_t l_dest_len = p_dest_len ? (size_t)*p_dest_len : 0;
    int l_result = zng_uncompress(p_dest, &l_dest_len, p_source, (size_t)p_source_len);
    if (p_dest_len)
        *p_dest_len = (uLongf)l_dest_len;
    return l_result;
}
