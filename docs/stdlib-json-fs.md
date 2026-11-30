# Ran standard modules: JSON and filesystem (interpreter)

The first data-oriented standard modules are deliberately small and explicit. Add these lines to the source:

```rn
import "json";
import "fs";
```

They are compiler-recognized built-in modules; they do not download dependencies. The JSON and string-based filesystem calls below currently execute in the IR interpreter. For byte-buffer I/O available in both the interpreter and C11, see [`stdlib-text.md`](stdlib-text.md). Programs using them are not yet promised to compile through the C or Singularity backends; backend parity is a separate acceptance target and must not be inferred from interpreter support.

## JSON

- `json_get_raw(document, key) -> str` validates the whole JSON document and returns the exact raw JSON value for a top-level object key. Nested values are preserved, so the result can be passed to another JSON helper.
- `json_get_string(document, key) -> str`, `json_get_i64(document, key) -> i64`, and `json_get_bool(document, key) -> bool` read a top-level scalar field with type checking.
- `json_has(document, key) -> bool` checks a top-level key while still validating the complete document.
- `json_quote(value) -> str` returns a JSON string literal; `json_number(i64) -> str` and `json_boolean(bool) -> str` encode scalar values for building JSON through Ran string concatenation.

The parser validates strings/escapes (including UTF-16 surrogate pairs), numbers, arrays, objects, literals, trailing data, and nesting up to 128 levels. Object lookup is by top-level key; use `json_get_raw` to descend manually. A missing key, malformed document, or scalar type mismatch is a runtime error. The current scalar accessor does not coerce floats to `i64`.

## Filesystem

- `read_file(path) -> str` reads a UTF-8 text file.
- `write_file(path, contents) -> bool` writes UTF-8 text and returns `true` on success.
- `file_exists(path) -> bool` checks whether the path exists.

Read and write payloads are capped at 16 MiB. Paths are interpreted by the host process and follow its normal filesystem permissions; do not use untrusted user-provided paths without application-level validation. I/O failures are runtime errors with path and operating-system context.

## Example

Run `cargo run -- run examples/json_fs.rn`. It reads fields from a JSON API-like response, composes a JSON save file, writes it, and reads it back.
