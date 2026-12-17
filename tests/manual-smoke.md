# Manual Smoke Tests

These cases cover Windows UI and installer paths that cannot be exercised
reliably from the command-line test suite.

## Smart Extract UI

- [ ] Extract an archive whose target directory already exists. Verify
      Rename, Overwrite, and Cancel each produce the documented result.
- [ ] Use Smart Extract to Desktop and verify the archive root is created
      directly under the Desktop.
- [ ] Smart extract an archive with no files and verify one warning is shown.

## File Manager

- [ ] Open a ZIP containing exactly one root-level `.tar` file. Verify the
      File Manager shows the tar contents instead of the outer ZIP entry.
- [ ] Open a ZIP containing a `.tar` file inside a subdirectory. Verify the
      tar is not expanded automatically.
- [ ] Open a ZIP containing a root-level `.tar` and another root file. Verify
      the tar is not expanded automatically.
- [ ] Open `.tar.zst`, `.tar.br`, `.tar.gz`, `.tar.lz4`, `.tar.lz5`,
      `.tar.liz`, and `.tar.7z` files directly in the File Manager. Verify the
      tar contents open without a memory-allocation error, including archives
      with only one root-level tar member.
- [ ] Press Esc in the File Manager main window when no edit control has
      focus, and verify it closes normally.
- [ ] Press Esc while editing the path bar and while renaming a list item
      inline; verify the window stays open and the edit is cancelled.
      Inside a modal dialog, verify Esc still cancels only that dialog.

## Explorer Context Menu

- [ ] For each format in `CompressFormats.h`, enable only that item in
      Settings, use it from the context menu, and verify the expected
      extension and a successful round trip.
- [ ] Configure a non-default level, dictionary, thread count, and memory
      limit, then create an archive through the direct context menu. Verify
      the resulting archive method properties with `7z l -slt`.
- [ ] Verify single-stream direct context-menu entries keep the original
      extension for one regular file and use the short TAR alias (for example
      `.zst` → `.tzst`) for multiple files or a folder.
- [ ] Verify Smart Extract and Smart Extract to Desktop are present according
      to the configured flag defaults.
- [ ] Start with a fresh settings key and with a pre-existing
      `ContextMenu` value. Verify the intended defaults for both cases.
- [ ] With fresh format settings, open "Add to Archive" for each format and
      verify the default compression level is the entry labeled "Normal".
- [ ] Save non-default compression parameters for a format, then reopen the
      dialog and use the context menu; verify the saved level is used instead
      of the "Normal" default.

## Archive Names

- [ ] With one non-TAR source that has a single extension (for example
      `payload.txt`), verify the Add to Archive dialog uses the stripped source
      base (`payload.7z`, `payload.zst`) and keeps that base while switching
      formats. Verify the direct context-menu format entries use the same base.
- [ ] With one `.tar` source, verify container and single-stream targets keep
      `.tar` in the base (for example `payload.tar.zst`), and collision numbers
      are inserted before `.tar`.
- [ ] When target files already exist, switch formats in the Add to Archive
      dialog and verify `_2`/`_3` numbering is recalculated for the current
      target only and is not inherited from the previous format. Toggle SFX
      on and off and verify it uses the same target-name check.
- [ ] Verify SHA-256 generation uses the same target collision check while
      keeping the source filename as its base, and that the Far plugin uses
      the same base, format-switch, and collision behavior for one file.
- [ ] Manually edit the archive name, switch formats, and verify the manual
      base is retained while the old target extension is replaced. Confirm OK
      with an existing manual name still follows the update mode.
- [ ] With multiple files or a folder and a single-stream format selected,
      verify the automatic target extension uses the short TAR alias. With a
      single regular file it remains the original single-stream extension.

## Add to Archive File List

- [ ] Open "Add to Archive" for one or more selected files and verify the
      initial entries show their name, size, and folder path.
- [ ] Use "Add..." multiple times to add files from different folders, then
      create the archive and verify every listed file is present.
- [ ] Select one or more rows and use "Remove"; verify only those rows are
      removed and the remaining entries still compress.
- [ ] Drag files and folders from Explorer onto the dialog, including when the
      list already contains entries; verify each dropped item is appended once.
- [ ] Remove all rows and verify OK is rejected instead of creating an empty
      archive.
- [ ] Add a second item while a single-stream format such as gzip is selected,
      verify the target extension changes from `.gz` to `.tgz`; remove it again
      and verify it changes back to `.gz`. Create the archive with multiple
      items and verify the result is a gzip-compressed TAR.
- [ ] Open "Add to Archive" with multiple files selected and verify all
      update-enabled formats, including single-stream formats, are available.
- [ ] Cancel after adding or removing rows and verify no archive is created and
      the original selection is unchanged.
- [ ] Use a work area or display scaling where the full dialog is taller than
      the screen. Verify the dialog fits within the work area, shows a vertical
      scrollbar, and allows reaching the bottom controls with the scrollbar and
      mouse wheel.
- [ ] On a sufficiently large work area, verify no vertical scrollbar appears
      and the dialog layout is unchanged.

## Restart-Safe Installer

- [ ] Upgrade while no installed file is locked. Verify files are replaced
      immediately and no restart prompt is shown.
- [ ] Hold the installed shell DLL open, accept the Restart Manager prompt,
      and verify Explorer is restarted and the upgrade completes.
- [ ] Repeat the locked-file scenario and choose Cancel. Verify replacement is
      deferred until reboot and the installed version still reports success.
- [ ] Lock a file used by a non-restartable application. Verify the prompt
      lists the application name and PID, then verify Retry and Cancel paths.
- [ ] Include one restartable and one non-restartable application in the lock
      set. Close the non-restartable application, click Retry, and verify Setup
      offers automatic close/restart for the remaining restartable application.
- [ ] End the listed application while the prompt is open, click Retry, and
      verify the exited PID disappears and installation continues.
- [ ] Install to a new directory while an older installation exists. Verify
      the migration prompt, shell registration, and old-directory cleanup.
- [ ] Run the above installer checks on a system without Restart Manager to
      verify the delayed-replacement fallback.

## Low-Memory And Error Paths

- [ ] In a debug build, force failure of the Restart Manager resource-array
      allocation. Verify Setup does not crash and either schedules reboot or
      exits with an error.
- [ ] Verify an unresolved language insertion point makes the language patch
      script fail instead of silently producing a partial file.
