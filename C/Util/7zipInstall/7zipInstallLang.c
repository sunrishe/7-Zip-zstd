/* 7zipInstallLang.c - localized strings for the standalone installer */

#include "Precomp.h"

#include <stdlib.h>

#include "7zipInstallLang.h"
#include "resource.h"

typedef struct
{
  UINT Id;
  const WCHAR *Text;
} CInstallerLangEntry;

#define kNumLangEntries 128
#define kNumFormatBuffers 8
#define kFormatBufferSize 1024

static WCHAR *g_LangBuffer;
static CInstallerLangEntry g_LangEntries[kNumLangEntries];
static unsigned g_NumLangEntries;
static WCHAR g_FormatBuffers[kNumFormatBuffers][kFormatBufferSize];
static unsigned g_FormatBufferIndex;

static void SkipLine(WCHAR **p)
{
  while (**p != 0 && **p != L'\r' && **p != L'\n')
    (*p)++;
}

void InstallerLang_Init(HINSTANCE instance)
{
  LANGID langId = GetUserDefaultUILanguage();
  UINT resourceId = IDR_INSTALLER_LANG_EN;
  HRSRC resource;
  HGLOBAL loaded;
  const char *data;
  DWORD size;
  int numChars;
  WCHAR *p;

  if (g_LangBuffer)
    return;

  if (PRIMARYLANGID(langId) == LANG_CHINESE)
  {
    switch (SUBLANGID(langId))
    {
      case SUBLANG_CHINESE_SIMPLIFIED:
      case SUBLANG_CHINESE_SINGAPORE:
        resourceId = IDR_INSTALLER_LANG_ZH_CN;
        break;
      case SUBLANG_CHINESE_TRADITIONAL:
      case SUBLANG_CHINESE_HONGKONG:
      case SUBLANG_CHINESE_MACAU:
        resourceId = IDR_INSTALLER_LANG_ZH_TW;
        break;
      default:
        break;
    }
  }

  resource = FindResourceW(instance, MAKEINTRESOURCEW(resourceId), RT_RCDATA);
  if (!resource)
    return;
  loaded = LoadResource(instance, resource);
  if (!loaded)
    return;
  data = (const char *)LockResource(loaded);
  size = SizeofResource(instance, resource);
  if (!data || size == 0 || size > 0x7fffffff)
    return;

  numChars = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, data, (int)size,
      NULL, 0);
  if (numChars <= 0)
    return;
  g_LangBuffer = (WCHAR *)malloc(((size_t)numChars + 1) * sizeof(WCHAR));
  if (!g_LangBuffer)
    return;
  if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, data, (int)size,
      g_LangBuffer, numChars) != numChars)
  {
    free(g_LangBuffer);
    g_LangBuffer = NULL;
    return;
  }
  g_LangBuffer[numChars] = 0;

  p = g_LangBuffer;
  if (*p == 0xFEFF)
    p++;

  while (*p)
  {
    UINT id = 0;
    BOOL hasDigit = FALSE;
    WCHAR *start;
    WCHAR *end;
    WCHAR *read;
    WCHAR *write;

    while (*p == L'\r' || *p == L'\n')
      p++;
    if (!*p)
      break;
    if (*p == L';')
    {
      SkipLine(&p);
      continue;
    }

    while (*p >= L'0' && *p <= L'9')
    {
      hasDigit = TRUE;
      id = id * 10 + (UINT)(*p - L'0');
      p++;
    }
    if (!hasDigit)
    {
      SkipLine(&p);
      continue;
    }
    while (*p == L' ' || *p == L'\t')
      p++;
    if (*p != L'\r' && *p != L'\n' && *p != 0)
    {
      SkipLine(&p);
      continue;
    }
    while (*p == L'\r' || *p == L'\n')
      p++;
    if (!*p)
      break;

    start = p;
    end = p;
    while (*end && *end != L'\r' && *end != L'\n')
      end++;
    p = end;
    while (*p == L'\r' || *p == L'\n')
    {
      *p = 0;
      p++;
    }

    read = start;
    write = start;
    while (read < end)
    {
      if (*read == L'\\' && read + 1 < end)
      {
        const WCHAR escaped = read[1];
        if (escaped == L'n')
        {
          *write++ = L'\n';
          read += 2;
          continue;
        }
        if (escaped == L't')
        {
          *write++ = L'\t';
          read += 2;
          continue;
        }
        if (escaped == L'\\')
        {
          *write++ = L'\\';
          read += 2;
          continue;
        }
      }
      *write++ = *read++;
    }
    *write = 0;

    if (g_NumLangEntries < kNumLangEntries)
    {
      g_LangEntries[g_NumLangEntries].Id = id;
      g_LangEntries[g_NumLangEntries].Text = start;
      g_NumLangEntries++;
    }
  }
}

LPCWSTR InstallerLang_Get(UINT id)
{
  unsigned i;
  for (i = 0; i < g_NumLangEntries; i++)
    if (g_LangEntries[i].Id == id)
      return g_LangEntries[i].Text;
  return NULL;
}

LPCWSTR InstallerLang_Format(UINT id, LPCWSTR argument)
{
  const WCHAR *format = InstallerLang_Get(id);
  WCHAR *result;
  if (!format)
    return NULL;
  if (g_FormatBufferIndex >= kNumFormatBuffers)
    g_FormatBufferIndex = 0;
  result = g_FormatBuffers[g_FormatBufferIndex++];
  wsprintfW(result, format, argument);
  return result;
}
