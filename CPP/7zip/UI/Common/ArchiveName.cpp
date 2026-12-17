// ArchiveName.cpp

#include "StdAfx.h"

#include "../../../Common/Wildcard.h"

#include "../../../Windows/FileDir.h"
#include "../../../Windows/FileName.h"

#include "ArchiveName.h"
#include "ExtractingFilePath.h"

using namespace NWindows;
using namespace NFile;


static bool ArchiveFileNameExists(const UString &dirPrefix, const UString &name)
{
  FString fullPath;
  if (dirPrefix.IsEmpty())
  {
    if (!NName::GetFullPath(us2fs(name), fullPath))
      return false;
  }
  else if (!NName::GetFullPath(us2fs(dirPrefix), us2fs(name), fullPath))
    return false;
  return NFind::DoesFileOrDirExist(fullPath);
}

UString GetUniqueArchiveName(
    const UString &dirPrefix,
    const UString &baseName,
    const UString &extension)
{
  UString stem = baseName;
  UString tarSuffix;
  // Keep numbering before a preserved .tar suffix:
  // update_projects.tar + .7z -> update_projects_2.tar.7z
  if (stem.Len() > 4 && StringsAreEqualNoCase_Ascii(stem.RightPtr(4), ".tar"))
  {
    tarSuffix = stem.RightPtr(4);
    stem.DeleteFrom(stem.Len() - 4);
  }

  for (UInt32 index = 1;; index++)
  {
    UString name = stem;
    if (index > 1)
    {
      name.Add_Char('_');
      name.Add_UInt32(index);
    }
    name += tarSuffix;
    if (!extension.IsEmpty())
    {
      name.Add_Dot();
      name += extension;
    }
    if (!ArchiveFileNameExists(dirPrefix, name))
      return name;
  }
}


UString CreateArchiveName(
    const UStringVector &paths,
    bool isHash,
    const NFind::CFileInfo *fi,
    UString &baseName)
{
  bool keepName = isHash;
  // Recompressing a single TAR file keeps its .tar extension in the archive name.
  if (paths.Size() == 1)
  {
    const UString &name = paths[0];
    if (name.Len() > 4)
      if (CompareFileNames(name.RightPtr(4), L".tar") == 0)
        keepName = true;
  }

  UString name ("Archive");
  NFind::CFileInfo fi3;
  if (paths.Size() > 1)
    fi = NULL;
  if (!fi && paths.Size() != 0)
  {
    const UString &path = paths.Front();
    if (paths.Size() == 1)
    {
      if (fi3.Find(us2fs(path)))
        fi = &fi3;
    }
    else
    {
      // we try to use name of parent folder
      FString dirPrefix;
      if (NDir::GetOnlyDirPrefix(us2fs(path), dirPrefix))
      {
        if (!dirPrefix.IsEmpty() && IsPathSepar(dirPrefix.Back()))
        {
         #if defined(_WIN32) && !defined(UNDER_CE)
          if (NName::IsDriveRootPath_SuperAllowed(dirPrefix))
          {
            if (path != fs2us(dirPrefix))
              name = dirPrefix[dirPrefix.Len() - 3]; // only letter
          }
          else
         #endif
          {
            dirPrefix.DeleteBack();
            if (!dirPrefix.IsEmpty())
            {
              const int slash = dirPrefix.ReverseFind_PathSepar();
              if (slash >= 0 && slash != (int)dirPrefix.Len() - 1)
                name = dirPrefix.Ptr(slash + 1);
              else if (fi3.Find(dirPrefix))
                name = fs2us(fi3.Name);
            }
          }
        }
      }
    }
  }

  if (fi)
  {
    name = fs2us(fi->Name);
    if (!fi->IsDir() && !keepName)
    {
      const int dotPos = name.Find(L'.');
      if (dotPos > 0 && name.Find(L'.', (unsigned)dotPos + 1) < 0)
        name.DeleteFrom((unsigned)dotPos);
    }
  }
  name = Get_Correct_FsFile_Name(name);
  baseName = name;
  return name;
}
