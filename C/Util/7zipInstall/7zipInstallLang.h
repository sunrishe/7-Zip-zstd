/* 7zipInstallLang.h - localized strings for the standalone installer */

#ifndef ZIP7_INC_7ZIP_INSTALL_LANG_H
#define ZIP7_INC_7ZIP_INSTALL_LANG_H

#include <windows.h>

#define kInstallerLang_SetupTitleFormat             50000
#define kInstallerLang_DestinationFolder            50001
#define kInstallerLang_InstallButton                50002
#define kInstallerLang_CancelButton                 50003
#define kInstallerLang_CloseButton                  50004
#define kInstallerLang_BrowseTitle                  50005
#define kInstallerLang_CancelQuestionFormat         50006
#define kInstallerLang_ErrorTitle                   50007
#define kInstallerLang_ErrorPrefix                  50008
#define kInstallerLang_UnsupportedCommand           50009
#define kInstallerLang_RequiresWindowsFormat        50010
#define kInstallerLang_IncorrectPath                50011
#define kInstallerLang_AlreadyInstalledPrefix       50012
#define kInstallerLang_NewVersionLocationPrefix     50013
#define kInstallerLang_MigratePromptSuffix          50014
#define kInstallerLang_OpenFilePrefix               50015
#define kInstallerLang_WriteOutputFailed            50016
#define kInstallerLang_UpdatingShell                50017
#define kInstallerLang_AllocationFailedForReplace   50018
#define kInstallerLang_ReplaceOrScheduleFailed      50019
#define kInstallerLang_CloseAppsOrScheduleFailed    50020
#define kInstallerLang_RemovePreviousFailed         50021
#define kInstallerLang_RestartToComplete            50022
#define kInstallerLang_InstalledFormat              50023
#define kInstallerLang_PendingRestartNotice         50024
#define kInstallerLang_DecoderUnsupported           50025
#define kInstallerLang_AllocateMemoryFailed         50026
#define kInstallerLang_CrcError                     50027
#define kInstallerLang_DataError                    50028
#define kInstallerLang_UnknownError                 50029
#define kInstallerLang_ArchiveNotFound              50030
#define kInstallerLang_RestartExplorerPrompt        50031
#define kInstallerLang_FilesInUseHeader             50032
#define kInstallerLang_ManualCloseMessage           50033
#define kInstallerLang_AutoCloseMessage             50034
#define kInstallerLang_UnknownApplication           50035
#define kInstallerLang_SetupFallback                 50036

void InstallerLang_Init(HINSTANCE instance);
LPCWSTR InstallerLang_Get(UINT id);
LPCWSTR InstallerLang_Format(UINT id, LPCWSTR argument);

#endif
