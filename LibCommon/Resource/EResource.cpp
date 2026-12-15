// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EResource.h"

EResource EResource::fromPath(const EString& p)
{
    EResource res;
    res.source = EResource::Path;
    res.path = p;
    return res;
}

EResource EResource::fromMemory(const unsigned char* bytes, size_t len, const EString& fmt)
{
    EResource res;
    res.source = EResource::Memory;
    res.format = fmt;
    if (bytes != nullptr && len > 0)
    {
        res.data.assign(bytes, bytes + len);
    }
    return res;
}

bool EResource::isValid() const
{
    if (source == EResource::Memory)
    {
        return !data.empty();
    }
    return !path.empty();
}
