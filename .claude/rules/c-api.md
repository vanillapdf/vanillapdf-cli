# Using the vanillapdf C API

The headers are in `include/vanillapdf/` of the library, in a build with vcpkg under
`<build>/_deps/vanillapdf-src/`. Include only `<vanillapdf/c_vanillapdf_api.h>`.

The CLI uses the public C API only. When something is missing there, open an issue in the library and label the
one here `needs-native-api`, rather than working around it at length.

## Handles

- The caller owns every handle that a function returns, from `Create`, `Open` and `Get` functions as well as from
  conversions (`ToUnknown`, `FromObject`, ...). Parameters stay with the caller.
- Always use a guard from `handle_guard.h`. Pass `guard.out()` to receive a handle and the guard itself to use it.
  Add a missing alias there instead of calling `Release`.
- `out()` releases what the guard already has, so it can be used again in a loop.
- A class that keeps a handle owns it: it takes the guard by value and stores it with `std::move`. A raw pointer as
  a member can outlive its handle.
- A function that only uses a handle during the call takes a pointer. It does not need a null check, as the library
  reports null as an error.
- Null is allowed for some optional parameters and means the defaults, so check there if a value is required.

## Text

- `string_type` is `const char*`. Data from a buffer is not terminated: use the size.
- The data of an empty buffer is a null pointer. The `Buffer_*` functions accept it with size 0, but
  `TextStringEncoding_Detect` does not.
- File names and passwords are passed on as they are.
- Text strings in a document are in PDFDocEncoding, UTF-16BE or UTF-8. Read them with `to_string_utf8`, write
  them with `TextStringUtils`. The library has functions to read these encodings, but none to write them.

## Known Traps

- **Missing entries have two codes.** Depending on the function, an absent entry gives
  `VANILLAPDF_ERROR_OBJECT_MISSING` or `VANILLAPDF_ERROR_OPTIONAL_ENTRY_MISSING`. Test for both.
- **Documents are read while they are saved.** Never write to a file that is also an input: it destroys it.
- **References are not resolved** by `DictionaryObject_Find` and `ArrayObject_GetValue`. The functions of
  `ObjectUtils` do that.
- **`Document_Create` adds a blank page.** Start from an existing document and remove pages instead, as `split`
  and `merge` do.
- **A password is set after opening:** `File_Open`, `Document_OpenFile`, then `File_SetEncryptionPassword`.
  `InputDocument` does this.
- **`VANILLAPDF_ERROR_GENERAL` is printed as 4294967295.** Prefer a more specific code for errors of the CLI.
- **`DocumentEncryptionSettings` allow nothing by default.** Without `SetUserAccessPermissions` the user cannot
  even print. Without an owner password the permissions have no effect.
- **Page getters are strict.** `PageObject_GetRotate` and the boxes include inherited values, but fail when an entry
  has the wrong type. `extract-text` reads them with `ObjectUtils` for this reason.
- **Ed25519 keys sign with SHA-512 only.** The digest is chosen by the caller, so the CLI does not change it.
