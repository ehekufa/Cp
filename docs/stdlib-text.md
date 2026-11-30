# Text and byte buffers for compiler bootstrapping

These operations are available in the interpreter and in compiled programs through the C11 runtime. `rn build` selects its C fallback when Singularity does not support an operation. They do not require `unsafe` or consume the C FFI surface.

| Import | Function | Contract |
| --- | --- | --- |
| `text` | `text_byte_len(str) -> i64` | Size in UTF-8 bytes, not Unicode characters. |
| `text` | `text_copy_bytes(buffer: [i64], offset: i64, text: str) -> i64` | Copy UTF-8 bytes into the buffer at `offset`; return the next byte offset. Work is linear in the fragment, independent of the text already stored in the buffer. |
| `fs` | `read_bytes_into(path: str, buffer: [i64]) -> i64` | Read an entire file into the supplied buffer and return its byte count. An empty file returns zero. A file larger than the buffer is an error, not a truncated read. |
| `fs` | `write_bytes(path: str, buffer: [i64], length: i64) -> bool` | Write exactly the first `length` bytes, returning `true` on success. Check the length and all byte values before opening the destination. |

The buffer is ordinary `[i64]` storage; each slot stores a byte in `0..255`. Capacities are explicit and `alloc_array` is still capped at 1,000,000 slots. Use `defer free(buffer);` for manually allocated buffers. Offsets are zero-based. The functions check bounds and freed arrays; they do not resize the buffer. Text arguments must not contain an interior NUL; raw byte files can contain NUL, invalid UTF-8, or any other byte. The byte reader does not validate UTF-8. Paths follow the current process's filesystem permissions. Use separate statements when sequencing writes or other side effects, as generated C expressions do not guarantee argument evaluation order.

To lex input, read it once with `read_bytes_into` and index `buffer[i]`; decode UTF-8 separately when a Unicode scalar or source column is needed. To emit code, keep `used` beside the buffer and append each fragment with `used = text_copy_bytes(buffer, used, fragment);`. `write_bytes` can save that prefix directly, without first constructing another string. This is a fixed-capacity builder, not yet a dynamically growing `StringBuilder`.

[`examples/bootstrap_text.rn`](../examples/bootstrap_text.rn) demonstrates emitting a small valid C translation unit. Run it from a scratch directory: it writes `bootstrap-demo.c` to the current working directory. CI compares the files emitted by the interpreter and the compiled emitter byte for byte. The example proves the output path, not that the compiler can generate C from arbitrary Ran source or rebuild itself.

`read_file`, `write_file`, `file_exists` and JSON retain their [separate interpreter-only contract](stdlib-json-fs.md).

### Project source I/O

`import "fs";` also exposes `read_source_into(path_bytes: [i64], length: i64, buffer: [i64], offset: i64) -> i64` for the standalone compiler. It reads a regular file relative to the current directory without accepting absolute paths, dot components, or links. The path uses slash-separated ASCII components (letters, digits, `_`, `-`, and interior `.`), with a maximum of 240 bytes. The return is the number of bytes copied starting at `offset`, `-1` for an invalid or unreadable path, or `-2` if the file does not fit at that offset. Failure leaves the destination unchanged. This is a project-loader primitive, not a filesystem sandbox.

`read_project_into(entry_bytes, entry_length, relative_bytes, relative_length, buffer, offset)` uses the same return codes and buffer rules. With a zero relative length it reads the explicit entry path, otherwise it resolves a restricted project-relative path below the entry's parent. `source_parent_length(entry_bytes, entry_length)` returns the byte length of that parent prefix (including the final separator, if present).

`import "text";` also makes `unicode_class(scalar: i64) -> i64` available: 1 for alphabetic characters, 2 for other numeric characters, 3 for whitespace, 0 otherwise. The standalone C runtime uses the checked-in Unicode 16 table; `tools/gen-unicode-class.rs` regenerates it with a Rust toolchain using that Unicode version.

`import "process";` exposes `argument_into(index: i64, buffer: [i64]) -> i64`. Index zero is the first argument after the executable name. It copies argument bytes and returns their length, `-1` for missing arguments, or `-2` if the argument does not fit. Use `rn run program.rn -- arguments...` to pass arguments to the interpreter. Source evaluation through the embedding API has no program arguments.
