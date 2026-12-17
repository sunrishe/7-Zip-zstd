// CompressFormats.h

#ifndef ZIP7_INC_COMPRESS_FORMATS_H
#define ZIP7_INC_COMPRESS_FORMATS_H

#include "../../../Common/MyTypes.h"

#include "ContextMenuFlags.h"

namespace NCompressFormats
{
  struct CFormat
  {
    UInt32 Flag;
    const char *ArcType;
    const char *Extension;
    const char *TarExtension;
  };

  static const CFormat kFormats[] =
  {
    { NContextMenuFlags::kCompressToBr,     "brotli", "br",  "tbr"  },
    { NContextMenuFlags::kCompressToBz2,    "bzip2",  "bz2", "tbz2" },
    { NContextMenuFlags::kCompressToGz,     "gzip",   "gz",  "tgz"  },
    { NContextMenuFlags::kCompressToLz4,    "lz4",    "lz4", "tlz4" },
    { NContextMenuFlags::kCompressToLz5,    "lz5",    "lz5", "tlz5" },
    { NContextMenuFlags::kCompressToLizard, "lizard", "liz", "tliz" },
    { NContextMenuFlags::kCompressToTar,    "tar",    "tar", NULL   },
    { NContextMenuFlags::kCompressToWim,    "wim",    "wim", NULL   },
    { NContextMenuFlags::kCompressToXz,     "xz",     "xz",  "txz"  },
    { NContextMenuFlags::kCompressToZst,    "zstd",   "zst", "tzst" }
  };

  inline const CFormat *FindByFlag(UInt32 flag)
  {
    for (unsigned i = 0; i < Z7_ARRAY_SIZE(kFormats); i++)
      if (kFormats[i].Flag == flag)
        return &kFormats[i];
    return NULL;
  }
}

#endif
