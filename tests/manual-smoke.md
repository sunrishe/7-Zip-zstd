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

## Explorer Context Menu

- [ ] For each format in `CompressFormats.h`, enable only that item in
      Settings, use it from the context menu, and verify the expected
      extension and a successful round trip.
- [ ] Configure a non-default level, dictionary, thread count, and memory
      limit, then create an archive through the direct context menu. Verify
      the resulting archive method properties with `7z l -slt`.
- [ ] Verify Smart Extract and Smart Extract to Desktop are present according
      to the configured flag defaults.
- [ ] Start with a fresh settings key and with a pre-existing
      `ContextMenu` value. Verify the intended defaults for both cases.

## Low-Memory And Error Paths

- [ ] Verify an unresolved language insertion point makes the language patch
      script fail instead of silently producing a partial file.
