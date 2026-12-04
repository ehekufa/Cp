# Libraries shipped with Singularity

Install the SDK once. Ran libraries shipped with the SDK can be imported
from any project without a package manager, copies under `include/`, or
network access. For example:

```ran
import "std:vec2";

fn main() {
    let point = Vec2::new(3, 4);
    print(Vec2::length_squared(point)); // 25
}
```

The SDK includes these Ran modules:

| Import | Contents |
| --- | --- |
| `std:cli` | Classify command-line arguments and split long options into name and value. |
| `std:map` | Fixed-capacity `i64` dictionary with explicit storage. |
| `std:text_map` | Fixed-capacity dictionary from byte-string keys to `i64`. |
| `std:base64` | Preview: padded Base64 encoding and decoding. |
| `std:csv` | Preview: read CSV fields, including quoted fields. |
| `std:ini` | Preview: split INI lines into sections and key/value pairs. |
| `std:path` | Preview: join path fragments and find names or extensions. |
| `std:text` | Text spans, delimiter splitting, buffer append, and checked decimal parsing. |
| `std:file` | Recoverable reads and writes, streaming lines, and directory iteration. |
| `std:pcall` | `PcallResult` and `PcallUnitResult` for protected calls. |
| `std:vec2` | Small integer vector value type and operations. |
| `std:arena` | Explicit bump allocation in a caller-owned `[i64]` buffer, with generation checks after reset. |
| `std:color` | RGB value, range checks, and integer packing. |
| `std:canvas` | Software RGB canvas and clipped rectangle filling; imports `std:color` internally through a relative source import. |

`std:name` is resolved under the installed SDK and is never shadowed by a
file in the project. The SDK can be moved as a directory. Ordinary `import
"foo.rnc";` and `import "include/foo.rh";` still load project sources.

These libraries build on the existing native runtime modules: [`fs`, `text`,
and `process`](stdlib-text.md), plus [`math` and `time`](stdlib-math-time.md).
They require no extra C sources or graphics SDKs. `singularity check` needs
only the installed Ran compiler; native `build` and `run` still use a system
C11 compiler or an Android NDK. Vulkan, Metal and other platform APIs are
[optional](graphics.md), not bundled dependencies.

## Text in caller-owned buffers

`import "std:text";` provides `TextSpan { start, end }`, a half-open range
of byte offsets in a `[i64]` buffer. A span is just two numbers: it neither
owns memory nor holds a reference to the buffer. The library does not allocate
or grow buffers or require a trailing NUL.

| Function | Behavior |
| --- | --- |
| `text_append(buffer, offset, fragment)` | Append the bytes of a `str` and return `TextAppend::Appended(next_offset)`. `NoSpace` or `Invalid` leaves the buffer unchanged. Use the returned offset to append the next fragment. |
| `text_find(buffer, span, byte)` | First matching byte offset, or `-1` if missing or invalid. |
| `text_find_span(haystack, span, needle, pattern)` | First absolute byte offset of the pattern, or `-1` if missing or invalid. An empty pattern matches at `span.start`. |
| `text_split_once(buffer, span, delimiter)` | `TextSplit::Split(start, at, end)` represents `[start, at)` and `[at + 1, end)`. Also returns `Missing` or `Invalid`. |
| `text_trim_ascii(buffer, span)` | Return a narrower span excluding leading/trailing ASCII whitespace; an invalid span is returned unchanged. |
| `text_equal(left, a, right, b)` | Byte-for-byte comparison; invalid spans compare false. |
| `text_parse_i64(buffer, span)` | Parse a signed ASCII decimal into `TextInteger::Parsed(value)`, `Invalid`, or `Overflow`. Does not trim automatically. |

Offsets are bytes, not Unicode code points. Comparisons are case-sensitive;
trimming is ASCII-only. See [`examples/settings.rn`](../examples/settings.rn)
for a `key=value` reader that uses `std:file` and `std:text` together. With an
installed SDK, run this from a scratch directory:

```sh
printf 'port = 8080\n' > settings.txt
singularity run /path/to/ranlang/examples/settings.rn
```

## Recoverable file reads

`import "std:file";` exposes `read_file_into(path, buffer) -> FileRead`. The
result is `FileRead::Read(count)`, including `Read(0)` for an empty file, or
`NotFound`, `TooLarge`, `InvalidPath`, `IoError`, or `NoMemory`. These cases
return normally and can be handled with `match`. Failures leave the caller's
buffer unchanged; success writes only the prefix of `count` bytes, including
any NUL bytes. A closed/freed buffer is still programmer error, not an I/O
status. The implementation uses a temporary byte buffer bounded by the
caller's capacity plus one byte. It does not allocate an owned string or
auto-grow the supplied buffer. `InvalidPath` covers the empty path; other OS errors are reported as
`IoError` unless classified as missing or memory exhaustion.

See [`examples/file_read.rn`](../examples/file_read.rn). The existing
`read_bytes_into` retains its fail-fast behavior. The small OS boundary is C;
the result enum and conversion to it are implemented in Ran.

### Recoverable writes

`write_file_from(path, buffer, length) -> FileWrite` writes the first
`length` bytes and returns `Written` only after the stream closes successfully.
Zero length is allowed and produces an empty file. The call checks the length
and byte values before opening the destination, so `InvalidLength` or
`InvalidByte` leaves an existing file untouched. It also reports `InvalidPath`
(for an empty path), `NoMemory`, `IoError`, and `NoSpace` when the OS reports
that no space is left on the device.

This call **creates or truncates** a file: I/O errors can leave partial data.
It is not an atomic replace operation. The original `write_bytes` still fails
fast.

For publishing a complete replacement, use
`replace_file_from(path, buffer, length) -> FileWrite`. It writes and closes an
exclusively created temporary file in the same directory, then publishes it
with a single `rename` on POSIX or `MoveFileExW` on Windows, without a copy
fallback. Errors before publication do not truncate the original. It rejects
existing directories and links (including Windows reparse points) at the
final path component. Use a trusted parent directory: the operation is not a
sandbox or a lock against other writers. Temporary-file cleanup on failure is
best effort.

This creates a new file rather than preserving file metadata; POSIX mode is
owner-only (subject to the process umask). It is not a backup or a guarantee
of durability after power loss. See [`examples/file_write.rn`](../examples/file_write.rn),
which replaces `settings.generated.txt` in the current directory.

### Streaming lines

Open a file with `open_line_file(path) -> LineOpen`. On `Opened(handle)`, use
`read_line_into(handle, buffer) -> LineRead` repeatedly. Close the handle with
`close_line_file(handle)`, preferably in `defer`. Close returns `false` for
an invalid handle or a close error, and invalidates a live handle even when
closing fails. Handles are opaque tokens; a closed token cannot refer to a
newly opened file. At most 32 line streams may be open at once; `LineOpen::Limit`
reports exhaustion of the stream table.

- `Line(size)` gives the byte count, excluding the LF delimiter. An empty
  line is `Line(0)`, and a final line without LF still counts as a line.
- `End` means no more lines. An empty file gives `End` on its first read.
- `TooLong` means the line exceeded the buffer. The buffer contains its
  prefix, the rest is discarded, and the next call starts on the next line.
- `InvalidHandle` means the token is not live. On `IoError`, the buffer
  might contain a partial line; close the stream instead of retrying it.

Line reads are byte-oriented: CR in CRLF, NUL and other bytes are preserved.
Use `text_trim_ascii` if an application wants to trim whitespace. The reader
uses the supplied buffer and the native stream's buffering, not memory
proportional to the file or line length. See
[`examples/file_lines.rn`](../examples/file_lines.rn).

Use `open_line_file_bytes(buffer, length)` when the path is already in a
byte buffer, for example after `cli_read`. Only the first `length` slots
are used; embedded NUL, non-byte values, and invalid lengths return
`InvalidPath`. The stream does not retain the buffer. The runtime uses a
temporary NUL-terminated path for the OS call. Path bytes are passed through
on POSIX and interpreted as UTF-8 on Windows.

[`examples/find_text.rn`](../examples/find_text.rn) combines this API with
`std:cli` and `std:text`. It prints one-based matching line numbers; the
comparison is literal and case-sensitive, not a regular expression. Its
line buffer is limited to 8192 bytes and it reports if that limit stops a search.

```sh
singularity run examples/find_text.rn -- 'connection refused' 'server log.txt'
```


### Directory entries

`open_directory(path) -> DirectoryOpen` opens a directory for nonrecursive
iteration. On `Opened(handle)`, call `read_directory_into(handle, buffer)`
repeatedly and put `close_directory(handle)` in `defer`. Open distinguishes
`NotFound`, `NotDirectory`, invalid paths, I/O errors and resource limits.
Up to 32 directory handles can be live independently of the line readers.
Each closes once; old handles cannot be reused for a new stream.

`DirectoryRead::Entry(size)` copies one name (not a path) into the first
`size` slots of the supplied buffer, without a trailing NUL. `End` marks
exhaustion. `TooLong` skips that entry, leaves the buffer unchanged, and
allows the next read to continue. After `IoError`, close the iterator.
Names are copied as filesystem bytes on POSIX and converted to UTF-8 on
Windows. Entries are not sorted or classified by type; `.` and `..` are
omitted. The iterator does not open subdirectories or follow links in the
returned entries.

[`examples/directory_logs.rn`](../examples/directory_logs.rn) counts names
ending in `.log` in the current directory. It deliberately does not assume
that an entry with that suffix is a regular file.

## Working with paths (preview)

`import "std:path";` works on `TextSpan` byte ranges. Set `windows` to
`false` for POSIX separators (`/`), or `true` to accept both `/` and `\`.
This flag is independent of the host OS. No filesystem calls are made.

- `path_name(buffer, span, windows)` returns the final component, ignoring
  trailing separators. In Windows mode a drive prefix such as `C:` is not part
  of the name. A separator-only path has an empty name.
- `path_extension(buffer, span, windows)` returns the suffix after the last
  dot in the name. `.env` and `file.` have an empty extension. Both helpers
  return `[-1, -1)` for an invalid input span.
- `path_join_into(output, left, a, right, b, windows)` copies two fragments
  into a **separate** caller-owned buffer. It inserts one separator if needed
  and returns `PathJoin::Joined(size)` without a NUL terminator. A rooted or
  drive-prefixed right fragment, an invalid span, or a NUL byte returns
  `InvalidPath`. `NoSpace` and `InvalidPath` leave the output unchanged.

These functions do not normalize `.`, `..`, repeated separators, or UNC
roots, nor check whether a path stays inside a directory. See
[`examples/path.rn`](../examples/path.rn).

## INI configuration (preview)

`import "std:ini";` provides `ini_parse_line(buffer, span) -> IniLine`.
Pass it one line at a time, for example from `std:file`:

- `Skip`: blank line or a whole-line comment starting with `;` or `#`.
- `Section(start, end)`: the name in `[section]`.
- `Entry(key_start, key_end, value_start, value_end)`: a nonempty key and a
  possibly empty value. Only the first `=` separates them.
- `Invalid`: malformed input, such as an empty key or section, an unterminated
  section, or an invalid span.

All offsets are half-open byte ranges in the original buffer. ASCII whitespace
is trimmed, including CR from CRLF. The parser does not allocate memory or
remember the current section; consume ranges before reusing the line buffer.
Quotes and inline `;` or `#` are literal in values. There is no escaping,
multiline syntax, or duplicate-key policy.

[`examples/ini_settings.rn`](../examples/ini_settings.rn) reads `settings.ini`
and prints integer `port` entries under `[server]`.

## CSV fields (preview)

`import "std:csv";` provides `csv_read_field(input, rest, output)`. Start with
`rest` covering a single row. `CsvField::Field(size, next)` writes a decoded
field into the first `size` slots of a separate caller-owned buffer. To read
another field, keep the same `rest.end` and set `rest.start` to `next`. A
`next` of `-1` marks the last field. Empty fields, including a field after a
trailing comma, return size zero. An empty row contains one empty field.

Quoted fields may contain commas and doubled quotes (`""` decodes to a
single `"`). Spaces are literal; a closing quote must be followed by a comma
or end of row. A trailing CR is ignored for CRLF input from `std:file`.
The parser handles one physical line at a time; multiline fields are not
supported. `Invalid` or `NoSpace` leaves the output unchanged.

[`examples/csv_prices.rn`](../examples/csv_prices.rn) reads a headerless
`prices.csv` with two columns (name and integer price) and prints the prices.
For example:

```text
"tea, green",120
"cup ""large""",250
```

## Base64 (preview)

`import "std:base64";` provides `base64_encode_into(input, span, output)`
and `base64_decode_into(input, span, output)`. The input span is a half-open
byte range. A separate caller-owned output buffer receives `Written(size)`
bytes, with no trailing NUL. `Invalid` and `NoSpace` leave it unchanged.
The encoder needs `((size + 2) / 3) * 4` output slots; the decoder needs at
most `(size / 4) * 3`.

This implements the standard RFC 4648 alphabet with `=` padding. The
strict decoder rejects whitespace, Base64URL characters, missing padding,
and nonzero unused bits. Empty input succeeds with zero bytes. Base64 is
encoding, not encryption. [`examples/base64.rn`](../examples/base64.rn)
writes a Base64 representation of four binary bytes to `sample.b64`.

## Command-line arguments

`import "std:cli";` provides `cli_read(index, buffer, options) -> CliArg`.
Start at index `0` (the first argument after the executable) and pass a
caller-owned `[i64]` buffer. Each read handles exactly one argument. The
returned offsets refer to the bytes just written into that buffer, so use
them before reusing it for the next argument.

- `Word(size)` is a positional argument in `[0, size)`, including an empty one.
- `Option(name_end, value_start, size)` gives the name in `[2, name_end)`.
  For `--name=value`, the value occupies `[value_start, size)` and may be
  empty. For `--name`, `value_start` is `-1`: decide whether this is a flag or
  whether to read the next argument as its value.
- `EndOptions` is `--`. Pass `options = false` on subsequent reads to treat
  all remaining arguments as words.
- `End` means no more arguments. `TooLarge` means the buffer could not hold
  the argument; `Invalid` means a negative index or an empty option name
  such as `--=text`.

Short options are not interpreted. The library does not allocate argument
storage or define application-specific option rules. On Windows it uses the
existing UTF-8 argument reader in the native runtime.

```sh
singularity run examples/cli_port.rn -- --port=8080 --port 9090 -- --literal
```

## Integer dictionary

`import "std:map";` provides a fixed-capacity `i64`-to-`i64` dictionary.
Allocate `3 * capacity` words with `alloc_array` (which zero-initializes
storage), or call `map_clear` before using a reused buffer. The library does
not allocate or resize it. Do not mutate the storage directly while it holds
entries. Every `i64` is a valid key or value, including zero and `INT64_MIN`.

- `map_put(storage, key, value)` returns `Inserted`, `Updated`, `Full`, or
  `InvalidStorage`. An existing key can still be updated when full.
- `map_get(storage, key)` returns `Value(value)`, `Missing`, or `InvalidStorage`.
- `map_remove(storage, key)` returns whether an entry was removed.
- `map_clear(storage)` empties the map without freeing it and returns whether
  the storage size was valid. Invalid sizes are zero or not divisible by three.

The map uses linear probing with reusable deleted slots. Crowded maps or keys
with the same remainder can require a full scan. It is intended for small
in-memory tables, not hostile keys or persistent storage. See
[`examples/map_count.rn`](../examples/map_count.rn).

## Text-key dictionary

`import "std:text_map";` stores byte-string keys with `i64` values. For
`capacity` entries with at most `width` bytes per key, allocate
`1 + capacity * (width + 3)` words and call `text_map_init(storage, width)`.
Initializing again clears the entries. There is no allocation, resizing, or
key borrowing inside the library. Storage is reserved for the map; do not
modify it directly or use it as the input key buffer.

`text_map_put(storage, key, span, value)` copies a new key and returns
`Inserted`, `Updated`, `Full`, `KeyTooLong`, `InvalidKey`, or `InvalidStorage`.
You can reuse the input key buffer immediately. `text_map_get(storage, key,
span)` returns `Value(value)`, `Missing`, or the corresponding input error.
`text_map_remove(storage, key, span)` reports whether a key was removed and
makes its slot reusable. Keys match byte-for-byte, including zero bytes and
empty keys. There is no Unicode normalization or case folding. This small
linear-probing map is not designed for hostile collision workloads.

[`examples/word_count.rn`](../examples/word_count.rn) reads `words.txt` one
line at a time, counts words separated by ASCII whitespace, and prints the
number of occurrences of `ran`.

## Protected calls

Import `"std:pcall"` and mark a named function `fn work(...) -> i64 throws`.
A normal `return` gives a success value; `raise "message";` gives an error.
At the boundary, `pcall(work(...))` is an ordinary `PcallResult` expression:
`PcallResult::Ok(value)` or `PcallResult::Err(message)`. A throwing function
can propagate a call's error with `let value = try work(...);`, or use
`try work(...);` to ignore its success value. Errors propagate only where
`try` is explicit. Each exiting scope runs its deferred cleanup in reverse
order, just as it does for `return`.

If a function has no success value, declare it `fn validate(...) throws`.
A bare `return;` or reaching the end returns `PcallUnitResult::Ok`;
`raise` returns `PcallUnitResult::Err(message)`. Use `try validate(...);`
without a binding. Errors can propagate in either direction between these
functions and `i64` functions; the original message is preserved.

Protected calls support `i64` or no success value and `str` errors, direct
calls to named Ran functions, and `try` as a statement or whole local initializer.
`raise` and `try` cannot exit from within a `defer`. Runtime faults (including
integer overflow and invalid array access), C/FFI failures, Amber and spawn
workers are outside this mechanism. It lowers to ordinary C11 returns, with
no `longjmp`, exception runtime, GC, or shared error state.

See [`examples/pcall.rn`](../examples/pcall.rn) and the
[void/`i64` interoperability test](../tests/pcall_unit.rn).

## Where the SDK is still small

Ran has self-hosting and relocatable SDKs, but does not yet have Zig's bundled
native build/cross-compilation toolchain or Lua's mature embedding interface.
Byte-buffer file I/O exists; an ergonomic owned string API, general-purpose collections, JSON,
networking, and a multi-target project build description are not yet a complete
standard library. Keep those capabilities in libraries when possible; keep
FFI as the bridge to existing platform APIs.
