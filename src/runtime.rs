use std::{cell::RefCell, collections::HashMap, ffi::CString, sync::{atomic::{AtomicU64, Ordering}, Arc, Mutex, OnceLock}, time::Instant};
use std::ffi::c_void;

use super::{compile, FfiFunction, FfiParam};

#[derive(Clone, Debug)]
enum RuntimeValue { Int(i64), F64(f64), Bool(bool), Str(String), IntArray(Arc<Mutex<ArrayStorage>>) }

#[derive(Debug)]
struct ArrayStorage { values: Vec<i64>, manual: bool, freed: bool }

#[derive(Default)]
struct UiState { labels: Vec<String>, buttons: Vec<(String, String)>, joysticks: Vec<(String, i64, i64, i64)>, media: Vec<String>, pixel_rects: Vec<(i64, i64, i64, i64, u32)>, scene3d: Option<(i64, i64, i64)>, camera3d: Option<(i64, i64, i64, i64)>, boxes3d: Vec<(i64, i64, i64, i64, i64, i64, u32)> }
impl UiState {
    fn add_media(&mut self, command: String) -> Result<(), String> {
        if self.media.len() >= 128 { return Err("за один запуск допускается не больше 128 команд с ресурсами".into()); }
        self.media.push(command);
        Ok(())
    }
    fn set_scene3d(&mut self, width: i64, height: i64, depth: i64) -> Result<(), String> {
        if !(1..=32).contains(&width) || !(1..=32).contains(&height) || !(1..=32).contains(&depth) || width * height * depth > 4096 {
            return Err("scene3d: размеры должны быть 1..32, объём — не больше 4096 ячеек".into());
        }
        self.scene3d = Some((width, height, depth));
        self.boxes3d.clear();
        self.camera3d = None;
        Ok(())
    }
    fn set_camera3d(&mut self, x: i64, y: i64, z: i64, yaw: i64) -> Result<(), String> {
        let (width, height, depth) = self.scene3d.ok_or_else(|| "camera3d требует предварительного scene3d(width, height, depth)".to_owned())?;
        if x < 0 || x >= width || y < 0 || y > height || z < 0 || z >= depth {
            return Err("camera3d: позиция должна находиться внутри сцены".into());
        }
        if !(-36000..=36000).contains(&yaw) { return Err("camera3d: yaw ограничен диапазоном ±36000 градусов".into()); }
        self.camera3d = Some((x, y, z, yaw.rem_euclid(360)));
        Ok(())
    }
    fn add_box3d(&mut self, x: i64, y: i64, z: i64, width: i64, height: i64, depth: i64, color: u32) -> Result<(), String> {
        if self.boxes3d.len() >= 1024 { return Err("за один запуск можно нарисовать не больше 1024 box3d".into()); }
        let (scene_width, scene_height, scene_depth) = self.scene3d.ok_or_else(|| "box3d требует предварительного scene3d(width, height, depth)".to_owned())?;
        let end_x = x.checked_add(width).ok_or_else(|| "box3d выходит за границы scene3d".to_owned())?;
        let end_y = y.checked_add(height).ok_or_else(|| "box3d выходит за границы scene3d".to_owned())?;
        let end_z = z.checked_add(depth).ok_or_else(|| "box3d выходит за границы scene3d".to_owned())?;
        if x < 0 || y < 0 || z < 0 || width <= 0 || height <= 0 || depth <= 0
            || end_x > scene_width || end_y > scene_height || end_z > scene_depth {
            return Err("box3d должен целиком находиться внутри сетки scene3d".into());
        }
        if color > 0x00ff_ffff { return Err("цвет box3d должен быть RGB 0x000000..0xffffff".into()); }
        self.boxes3d.push((x, y, z, width, height, depth, color));
        Ok(())
    }
    fn add_pixel_rect(&mut self, x: i64, y: i64, width: i64, height: i64, color: u32) -> Result<(), String> {
        if self.pixel_rects.len() >= 8192 { return Err("за один запуск можно нарисовать не больше 8192 pixel_rect".into()); }
        let min_x = self.pixel_rects.iter().map(|rect| rect.0).min().unwrap_or(x).min(x);
        let min_y = self.pixel_rects.iter().map(|rect| rect.1).min().unwrap_or(y).min(y);
        let max_x = self.pixel_rects.iter().map(|rect| rect.0 + rect.2).max().unwrap_or(x + width).max(x + width);
        let max_y = self.pixel_rects.iter().map(|rect| rect.1 + rect.3).max().unwrap_or(y + height).max(y + height);
        let bounds_width = max_x - min_x;
        let bounds_height = max_y - min_y;
        if bounds_width > 4096 || bounds_height > 4096 || bounds_width * bounds_height > 4 * 1024 * 1024 {
            return Err("пиксельный холст превышает 4096 dp по стороне или 4 млн пикселей".into());
        }
        self.pixel_rects.push((x, y, width, height, color));
        Ok(())
    }
    fn add_label(&mut self, label: String) -> Result<(), String> {
        if self.labels.len() >= 64 { return Err("UI позволяет не больше 64 надписей за один запуск".into()); }
        self.labels.push(label);
        Ok(())
    }
    fn add_button(&mut self, id: String, label: String) -> Result<(), String> {
        if let Some((_, existing_label)) = self.buttons.iter_mut().find(|(existing_id, _)| existing_id.as_str() == id.as_str()) {
            *existing_label = label;
            return Ok(());
        }
        if self.buttons.len() >= 64 { return Err("UI позволяет не больше 64 кнопок за один запуск".into()); }
        self.buttons.push((id, label));
        Ok(())
    }
    fn add_joystick(&mut self, id: String, x: i64, y: i64, size: i64) -> Result<(), String> {
        if self.joysticks.iter().any(|(existing, _, _, _)| existing == &id) { return Err(format!("Joystick purpose/id `{id}` объявлен больше одного раза")); }
        if self.joysticks.len() >= 8 { return Err("UI позволяет не больше 8 Joystick за один запуск".into()); }
        if !(0..=1000).contains(&x) || !(0..=1000).contains(&y) || !(24..=512).contains(&size) {
            return Err("Joystick: X и Y должны быть нормализованными координатами 0..1000, Size — 24..512 dp".into());
        }
        self.joysticks.push((id, x, y, size));
        Ok(())
    }
    fn append_protocol(&self, output: &mut String) {
        for label in &self.labels {
            output.push_str("\u{1e}LABEL\t");
            output.push_str(&super::hex(label.as_bytes()));
            output.push('\n');
        }
        for (id, x, y, size) in &self.joysticks {
            output.push_str(&format!("\u{1e}JOYSTICK\t{x}\t{y}\t{size}\t{}\n", super::hex(id.as_bytes())));
        }
        for (id, label) in &self.buttons {
            output.push_str("\u{1e}BUTTON\t");
            output.push_str(&super::hex(id.as_bytes()));
            output.push('\t');
            output.push_str(&super::hex(label.as_bytes()));
            output.push('\n');
        }
        for command in &self.media {
            output.push_str("\u{1e}");
            output.push_str(command);
            output.push('\n');
        }
        for (x, y, width, height, color) in &self.pixel_rects {
            output.push_str(&format!("\u{1e}PIXEL_RECT\t{x}\t{y}\t{width}\t{height}\t{color:06x}\n"));
        }
        if let Some((width, height, depth)) = self.scene3d {
            output.push_str(&format!("\u{1e}SCENE3D\t{width}\t{height}\t{depth}\n"));
        }
        if let Some((x, y, z, yaw)) = self.camera3d {
            output.push_str(&format!("\u{1e}CAMERA3D\t{x}\t{y}\t{z}\t{yaw}\n"));
        }
        for (x, y, z, width, height, depth, color) in &self.boxes3d {
            output.push_str(&format!("\u{1e}BOX3D\t{x}\t{y}\t{z}\t{width}\t{height}\t{depth}\t{color:06x}\n"));
        }
    }
}

#[cfg(any(target_os = "linux", target_os = "android"))]
#[link(name = "dl")]
extern "C" {
    fn dlsym(handle: *mut c_void, symbol: *const std::ffi::c_char) -> *mut c_void;
    fn dlopen(path: *const std::ffi::c_char, flags: i32) -> *mut c_void;
}

#[cfg(target_os = "macos")]
extern "C" {
    fn dlsym(handle: *mut c_void, symbol: *const std::ffi::c_char) -> *mut c_void;
    fn dlopen(path: *const std::ffi::c_char, flags: i32) -> *mut c_void;
}

#[cfg(target_os = "windows")]
#[link(name = "kernel32")]
extern "system" {
    fn GetModuleHandleA(name: *const u8) -> *mut c_void;
    fn LoadLibraryA(name: *const u8) -> *mut c_void;
    fn GetProcAddress(module: *mut c_void, name: *const u8) -> *mut c_void;
}

static FFI_LIBRARIES: OnceLock<Mutex<HashMap<String, usize>>> = OnceLock::new();

fn load_ffi_library(path: &str) -> Result<*mut c_void, String> {
    let libraries = FFI_LIBRARIES.get_or_init(|| Mutex::new(HashMap::new()));
    let mut libraries = libraries.lock().map_err(|_| "блокировка FFI-библиотек повреждена".to_owned())?;
    if let Some(handle) = libraries.get(path) { return Ok(*handle as *mut c_void); }
    let candidates: Vec<&str> = if path == "ran_physics" {
        #[cfg(target_os = "windows")]
        { vec!["ran_physics.dll", "libran_physics.dll"] }
        #[cfg(target_os = "macos")]
        { vec!["libran_physics.dylib"] }
        #[cfg(any(target_os = "linux", target_os = "android"))]
        { vec!["libran_physics.so"] }
        #[cfg(not(any(target_os = "windows", target_os = "macos", target_os = "linux", target_os = "android")))]
        { vec![path] }
    } else { vec![path] };
    let mut handle: *mut c_void = std::ptr::null_mut();
    for candidate in candidates {
        let Ok(path_c) = CString::new(candidate) else { continue; };
        #[cfg(any(target_os = "linux", target_os = "android", target_os = "macos"))]
        { handle = unsafe { dlopen(path_c.as_ptr(), 2) }; }
        #[cfg(target_os = "windows")]
        { handle = unsafe { LoadLibraryA(path_c.as_ptr() as *const u8) }; }
        #[cfg(not(any(target_os = "linux", target_os = "android", target_os = "macos", target_os = "windows")))]
        { let _ = path_c; }
        if !handle.is_null() { break; }
    }
    if handle.is_null() { return Err(format!("не удалось загрузить FFI-библиотеку `{path}`")); }
    libraries.insert(path.to_owned(), handle as usize);
    Ok(handle)
}

fn resolve_ffi_symbol(name: &str, library: Option<&str>) -> Result<*mut c_void, String> {
    let symbol = CString::new(name).map_err(|_| "имя FFI-функции содержит нулевой байт".to_owned())?;
    #[cfg(any(target_os = "linux", target_os = "android", target_os = "macos"))]
    let handle = if let Some(path) = library { load_ffi_library(path)? }
        else if cfg!(target_os = "macos") { (-2isize) as *mut c_void }
        else { std::ptr::null_mut() };
    #[cfg(target_os = "windows")]
    let handle = if let Some(path) = library { load_ffi_library(path)? } else {
        let mut module = unsafe { GetModuleHandleA(b"ucrtbase.dll\0".as_ptr()) };
        if module.is_null() { module = unsafe { LoadLibraryA(b"ucrtbase.dll\0".as_ptr()) }; }
        module
    };
    #[cfg(any(target_os = "linux", target_os = "android", target_os = "macos"))]
    let address = unsafe { dlsym(handle, symbol.as_ptr()) };
    #[cfg(target_os = "windows")]
    let address = unsafe { if handle.is_null() { std::ptr::null_mut() } else { GetProcAddress(handle, symbol.as_ptr() as *const u8) } };
    #[cfg(not(any(target_os = "linux", target_os = "android", target_os = "macos", target_os = "windows")))]
    let address: *mut c_void = std::ptr::null_mut();
    if address.is_null() {
        let source = library.map(|path| format!(" в `{path}`")).unwrap_or_else(|| " в системных библиотеках".to_owned());
        Err(format!("не удалось найти C ABI symbol `{name}`{source}"))
    } else { Ok(address) }
}

unsafe fn invoke_ffi_i64(address: *mut c_void, args: &[usize]) -> Result<i64, String> {
    let result = match args {
        [] => std::mem::transmute::<*mut c_void, unsafe extern "C" fn() -> i64>(address)(),
        [a] => std::mem::transmute::<*mut c_void, unsafe extern "C" fn(usize) -> i64>(address)(*a),
        [a, b] => std::mem::transmute::<*mut c_void, unsafe extern "C" fn(usize, usize) -> i64>(address)(*a, *b),
        [a, b, c] => std::mem::transmute::<*mut c_void, unsafe extern "C" fn(usize, usize, usize) -> i64>(address)(*a, *b, *c),
        [a, b, c, d] => std::mem::transmute::<*mut c_void, unsafe extern "C" fn(usize, usize, usize, usize) -> i64>(address)(*a, *b, *c, *d),
        [a, b, c, d, e] => std::mem::transmute::<*mut c_void, unsafe extern "C" fn(usize, usize, usize, usize, usize) -> i64>(address)(*a, *b, *c, *d, *e),
        [a, b, c, d, e, f] => std::mem::transmute::<*mut c_void, unsafe extern "C" fn(usize, usize, usize, usize, usize, usize) -> i64>(address)(*a, *b, *c, *d, *e, *f),
        _ => return Err("FFI поддерживает максимум шесть аргументов".into()),
    };
    Ok(result)
}

fn monotonic_millis() -> i64 {
    static START: OnceLock<Instant> = OnceLock::new();
    START.get_or_init(Instant::now).elapsed().as_millis().min(i64::MAX as u128) as i64
}

// Byte buffers reuse the checked [i64] storage and its existing ownership rules.
// A bulk copy/decode is linear and avoids scanning a whole string per byte.
fn call_byte_library(name: &str, args: &[RuntimeValue]) -> Result<RuntimeValue, String> {
    use RuntimeValue::{Bool, Int, IntArray, Str};
    use std::io::Read;
    let error = |reason: &str| format!("{name}: {reason}");
    let checked_path = |path: &str| {
        if path.is_empty() || path.contains('\0') { Err(error("путь пуст или содержит NUL")) } else { Ok(()) }
    };
    let checked_text = |text: &str| {
        if text.contains('\0') { Err(error("строка содержит NUL")) } else { Ok(text.len()) }
    };
    let source_path = |path: &Arc<Mutex<ArrayStorage>>, length: i64, max: i64| -> Result<Option<String>, String> {
        let path = path.lock().unwrap_or_else(|poisoned| poisoned.into_inner());
        if path.freed { return Err(error("буфер уже освобождён")); }
        if !(1..=max).contains(&length) { return Ok(None); }
        let Some(values) = path.values.get(..length as usize) else { return Ok(None); };
        let bytes = values.iter().map(|&c| u8::try_from(c)).collect::<Result<Vec<_>, _>>();
        Ok(bytes.ok().and_then(|bytes| String::from_utf8(bytes).ok()).filter(|path| !path.contains('\0')))
    };
    let source_parent = |entry: &str| -> usize {
        entry.bytes().enumerate().filter_map(|(i, c)| {
            (c == b'/' || (cfg!(windows) && (c == b'\\' || (c == b':' && i == 1)))).then_some(i + 1)
        }).last().unwrap_or(0)
    };
    let is_source = |path: &std::path::Path, directory: bool| {
        let Ok(info) = std::fs::symlink_metadata(path) else { return false; };
        #[cfg(windows)]
        {
            use std::os::windows::fs::MetadataExt;
            if info.file_attributes() & 0x400 != 0 { return false; }
        }
        if directory { info.is_dir() } else { info.is_file() }
    };
    let import_path = |mut root: std::path::PathBuf, path: &str| -> Option<std::path::PathBuf> {
        let mut parts = path.split('/').peekable();
        while let Some(part) = parts.next() {
            if part.is_empty() || part.starts_with('.') || part.ends_with('.') ||
                !part.bytes().all(|byte| byte.is_ascii_alphanumeric() || b"_.-".contains(&byte)) {
                return None;
            }
            root.push(part);
            if !is_source(&root, parts.peek().is_some()) { return None; }
        }
        Some(root)
    };
    let read_source = |file: Option<std::path::PathBuf>, buffer: &Arc<Mutex<ArrayStorage>>, offset: i64| {
        let mut buffer = buffer.lock().unwrap_or_else(|poisoned| poisoned.into_inner());
        if buffer.freed { return Err(error("буфер уже освобождён")); }
        let Some(file) = file else { return Ok(Int(-1)); };
        let Some(offset) = usize::try_from(offset).ok().filter(|&start| start <= buffer.values.len()) else { return Ok(Int(-2)); };
        let capacity = buffer.values.len() - offset;
        let mut bytes = Vec::new();
        if std::fs::File::open(file).and_then(|file| file.take(capacity as u64 + 1).read_to_end(&mut bytes)).is_err() {
            return Ok(Int(-1));
        }
        if bytes.len() > capacity { return Ok(Int(-2)); }
        for (slot, byte) in buffer.values[offset..].iter_mut().zip(bytes.iter().copied()) { *slot = i64::from(byte); }
        Ok(Int(bytes.len() as i64))
    };
    match (name, args) {
        ("unicode_class", [Int(scalar)]) => Ok(Int(match u32::try_from(*scalar).ok().and_then(char::from_u32) {
            Some(c) if c.is_whitespace() => 3,
            Some(c) if c.is_alphabetic() => 1,
            Some(c) if c.is_numeric() => 2,
            _ => 0,
        })),
        ("text_byte_len", [Str(text)]) => Ok(Int(checked_text(text)? as i64)),
        ("text_copy_bytes", [IntArray(buffer), Int(offset), Str(text)]) => {
            let size = checked_text(text)?;
            let mut buffer = buffer.lock().unwrap_or_else(|poisoned| poisoned.into_inner());
            if buffer.freed { return Err(error("буфер уже освобождён")); }
            let start = usize::try_from(*offset).map_err(|_| error("смещение вне буфера"))?;
            let end = start.checked_add(size).filter(|&end| end <= buffer.values.len())
                .ok_or_else(|| error("недостаточно места в буфере"))?;
            for (slot, byte) in buffer.values[start..end].iter_mut().zip(text.bytes()) { *slot = i64::from(byte); }
            Ok(Int(end as i64))
        }
        ("read_source_into", [IntArray(path), Int(length), IntArray(buffer), Int(offset)]) => {
            let path = source_path(path, *length, 240)?.and_then(|path| import_path(std::path::PathBuf::new(), &path));
            read_source(path, buffer, *offset)
        }
        ("source_parent_length", [IntArray(entry), Int(length)]) => {
            Ok(Int(source_path(entry, *length, 4096)?.map_or(0, |entry| source_parent(&entry)) as i64))
        }
        ("read_project_into", [IntArray(entry), Int(entry_length), IntArray(path), Int(length), IntArray(buffer), Int(offset)]) => {
            let Some(entry) = source_path(entry, *entry_length, 4096)? else { return Ok(Int(-1)); };
            let entry = std::path::PathBuf::from(entry);
            let file = if *length == 0 {
                is_source(&entry, false).then_some(entry)
            } else {
                let text = entry.to_str().expect("decoded UTF-8 entry");
                let root = std::path::PathBuf::from(&text[..source_parent(text)]);
                source_path(path, *length, 240)?.and_then(|path| import_path(root, &path))
            };
            read_source(file, buffer, *offset)
        }
        ("read_bytes_into", [Str(path), IntArray(buffer)]) => {
            checked_path(path)?;
            let mut buffer = buffer.lock().unwrap_or_else(|poisoned| poisoned.into_inner());
            if buffer.freed { return Err(error("буфер уже освобождён")); }
            let mut bytes = Vec::new();
            std::fs::File::open(path).and_then(|file| file.take(buffer.values.len() as u64 + 1).read_to_end(&mut bytes))
                .map_err(|cause| format!("{name} `{path}`: {cause}"))?;
            if bytes.len() > buffer.values.len() { return Err(error("недостаточно места в буфере")); }
            for (slot, byte) in buffer.values.iter_mut().zip(bytes.iter().copied()) { *slot = i64::from(byte); }
            Ok(Int(bytes.len() as i64))
        }
        ("write_bytes", [Str(path), IntArray(buffer), Int(length)]) => {
            checked_path(path)?;
            let buffer = buffer.lock().unwrap_or_else(|poisoned| poisoned.into_inner());
            if buffer.freed { return Err(error("буфер уже освобождён")); }
            let length = usize::try_from(*length).map_err(|_| error("длина вне буфера"))?;
            let values = buffer.values.get(..length).ok_or_else(|| error("длина вне буфера"))?;
            let bytes = values.iter().map(|&value| u8::try_from(value).map_err(|_| error("байт вне диапазона 0..255")))
                .collect::<Result<Vec<_>, _>>()?;
            drop(buffer);
            std::fs::write(path, bytes).map(|_| Bool(true)).map_err(|cause| format!("{name} `{path}`: {cause}"))
        }
        _ => Err(error("неверные аргументы")),
    }
}

fn call_standard_library(name: &str, args: &[RuntimeValue]) -> Option<Result<RuntimeValue, String>> {
    const MAX_FILE_BYTES: usize = 16 * 1024 * 1024;
    let fail = |message: String| -> Option<Result<RuntimeValue, String>> { Some(Err(message)) };
    let string_arg = |index: usize| -> Result<String, String> {
        match args.get(index) {
            Some(RuntimeValue::Str(value)) => Ok(value.clone()),
            _ => Err(format!("неверный тип аргумента {} функции {name}", index + 1)),
        }
    };
    let float_arg = |index: usize| -> Result<f64, String> {
        match args.get(index) {
            Some(RuntimeValue::F64(value)) => Ok(*value),
            _ => Err(format!("неверный тип аргумента {} функции {name}", index + 1)),
        }
    };
    let result = match name {
        "unicode_class" | "text_byte_len" | "text_copy_bytes" | "read_source_into" | "source_parent_length" | "read_project_into" | "read_bytes_into" | "write_bytes" => call_byte_library(name, args),
        "read_file" => {
            let path = match string_arg(0) { Ok(path) => path, Err(error) => return fail(error) };
            if path.is_empty() || path.contains('\0') { return fail("read_file: путь пуст или содержит NUL".into()); }
            let file_path = std::path::Path::new(&path);
            match std::fs::metadata(file_path) {
                Ok(metadata) if metadata.len() > MAX_FILE_BYTES as u64 => return fail("read_file: файл превышает лимит 16 МиБ".into()),
                Err(error) => return fail(format!("read_file `{path}`: {error}")),
                _ => {}
            }
            match std::fs::read(file_path) {
                Ok(bytes) if bytes.len() <= MAX_FILE_BYTES => String::from_utf8(bytes).map(RuntimeValue::Str)
                    .map_err(|error| format!("read_file `{path}`: файл не является UTF-8: {error}")),
                Ok(_) => Err("read_file: файл превышает лимит 16 МиБ".into()),
                Err(error) => Err(format!("read_file `{path}`: {error}")),
            }
        }
        "write_file" => {
            let path = match string_arg(0) { Ok(path) => path, Err(error) => return fail(error) };
            let contents = match string_arg(1) { Ok(contents) => contents, Err(error) => return fail(error) };
            if path.is_empty() || path.contains('\0') { return fail("write_file: путь пуст или содержит NUL".into()); }
            if contents.len() > MAX_FILE_BYTES { return fail("write_file: данные превышают лимит 16 МиБ".into()); }
            std::fs::write(&path, &contents).map(|_| RuntimeValue::Bool(true))
                .map_err(|error| format!("write_file `{path}`: {error}"))
        }
        "file_exists" => {
            let path = match string_arg(0) { Ok(path) => path, Err(error) => return fail(error) };
            if path.is_empty() || path.contains('\0') { return fail("file_exists: путь пуст или содержит NUL".into()); }
            std::path::Path::new(&path).try_exists().map(RuntimeValue::Bool)
                .map_err(|error| format!("file_exists `{path}`: {error}"))
        }
        "json_get_raw" | "json_get_string" | "json_get_i64" | "json_get_bool" | "json_has" => {
            let document = match string_arg(0) { Ok(document) => document, Err(error) => return fail(error) };
            let key = match string_arg(1) { Ok(key) => key, Err(error) => return fail(error) };
            let value = match name {
                "json_get_raw" => super::json::get_raw(&document, &key).map(|value| value.map(RuntimeValue::Str)),
                "json_get_string" => super::json::get_string(&document, &key).map(|value| value.map(RuntimeValue::Str)),
                "json_get_i64" => super::json::get_i64(&document, &key).map(|value| value.map(RuntimeValue::Int)),
                "json_get_bool" => super::json::get_bool(&document, &key).map(|value| value.map(RuntimeValue::Bool)),
                "json_has" => super::json::has(&document, &key).map(|value| Some(RuntimeValue::Bool(value))),
                _ => unreachable!(),
            };
            match value {
                Ok(Some(value)) => Ok(value),
                Ok(None) => Err(format!("{name}: ключ `{key}` отсутствует в JSON-объекте")),
                Err(error) => Err(error),
            }
        }
        "json_quote" => match string_arg(0) {
            Ok(value) => Ok(RuntimeValue::Str(super::json::quote(&value))),
            Err(error) => return fail(error),
        },
        "json_number" => match args {
            [RuntimeValue::Int(value)] => Ok(RuntimeValue::Str(value.to_string())),
            _ => Err(format!("неверный тип аргумента функции {name}")),
        },
        "json_boolean" => match args {
            [RuntimeValue::Bool(value)] => Ok(RuntimeValue::Str(value.to_string())),
            _ => Err(format!("неверный тип аргумента функции {name}")),
        },
        "sin" | "cos" | "sqrt" | "abs_f64" => match float_arg(0) {
            Ok(value) if args.len() == 1 => Ok(RuntimeValue::F64(match name { "sin" => value.sin(), "cos" => value.cos(), "sqrt" => value.sqrt(), _ => value.abs() })),
            Ok(_) => Err(format!("{name} ожидает один аргумент")),
            Err(error) => Err(error),
        },
        "atan2" => match (float_arg(0), float_arg(1)) {
            (Ok(y), Ok(x)) if args.len() == 2 => Ok(RuntimeValue::F64(y.atan2(x))),
            (Err(error), _) | (_, Err(error)) => Err(error),
            _ => Err("atan2 ожидает два аргумента f64".into()),
        },
        "rand" => {
            if !args.is_empty() { return fail("rand не принимает аргументы".into()); }
            static STATE: AtomicU64 = AtomicU64::new(0);
            let mut state = STATE.load(Ordering::Relaxed);
            loop {
                if state == 0 {
                    let seed = std::time::SystemTime::now().duration_since(std::time::UNIX_EPOCH)
                        .unwrap_or_default().as_nanos() as u64 | 1;
                    state = match STATE.compare_exchange(0, seed, Ordering::Relaxed, Ordering::Relaxed) {
                        Ok(_) => seed,
                        Err(actual) => actual,
                    };
                    continue;
                }
                let mut next = state;
                next ^= next << 13;
                next ^= next >> 7;
                next ^= next << 17;
                match STATE.compare_exchange_weak(state, next, Ordering::Relaxed, Ordering::Relaxed) {
                    Ok(_) => break Ok(RuntimeValue::F64((next >> 11) as f64 / ((1u64 << 53) as f64))),
                    Err(actual) => state = actual,
                }
            }
        }
        "now_ms" => {
            if !args.is_empty() { return fail("now_ms не принимает аргументы".into()); }
            Ok(RuntimeValue::Int(monotonic_millis()))
        }
        "elapsed_ms" => match args {
            [RuntimeValue::Int(start)] => Ok(RuntimeValue::Int(monotonic_millis().saturating_sub(*start))),
            _ => Err("elapsed_ms ожидает одну отметку времени i64".into()),
        },
        "delta_seconds" => match args {
            [RuntimeValue::Int(start)] => Ok(RuntimeValue::F64(monotonic_millis().saturating_sub(*start) as f64 / 1000.0)),
            _ => Err("delta_seconds ожидает одну отметку времени i64".into()),
        },
        _ => return None,
    };
    Some(result)
}

fn call_ffi(name: &str, args: Vec<RuntimeValue>, ffi_functions: &HashMap<String, FfiFunction>) -> Result<RuntimeValue, String> {
    let signature = ffi_functions.get(name).ok_or_else(|| format!("неизвестная внешняя функция в IR: {name}"))?;
    if args.len() != signature.params.len() { return Err(format!("неверное число аргументов FFI для {name}")); }
    let mut c_strings = Vec::new();
    let mut raw_args = Vec::with_capacity(args.len());
    for (arg, param) in args.into_iter().zip(&signature.params) {
        match (arg, param) {
            (RuntimeValue::Int(value), FfiParam::I64) => raw_args.push(value as usize),
            (RuntimeValue::Str(value), FfiParam::CStr) => {
                let value = CString::new(value).map_err(|_| format!("строка для FFI `{name}` содержит нулевой байт"))?;
                raw_args.push(value.as_ptr() as usize);
                c_strings.push(value);
            }
            _ => return Err(format!("тип аргумента не соответствует FFI-сигнатуре {name}")),
        }
    }
    let address = resolve_ffi_symbol(name, signature.library.as_deref())?;
    let result = unsafe { invoke_ffi_i64(address, &raw_args)? };
    drop(c_strings); // Keep temporary C strings alive through the foreign call.
    Ok(RuntimeValue::Int(result))
}

std::thread_local! {
    static JOYSTICK_VALUES: RefCell<HashMap<String, (i64, i64, bool)>> = RefCell::new(HashMap::new());
    static MANUAL_ARRAY_TRACKER: RefCell<Option<Vec<Arc<Mutex<ArrayStorage>>>>> = RefCell::new(None);
}

struct LeakTrackerGuard(bool);

impl LeakTrackerGuard {
    fn start(enabled: bool) -> Self {
        if enabled {
            MANUAL_ARRAY_TRACKER.with(|tracker| {
                *tracker.borrow_mut() = Some(Vec::new());
            });
        }
        Self(enabled)
    }

    fn leaked_count(&self) -> usize {
        if !self.0 { return 0; }
        MANUAL_ARRAY_TRACKER.with(|tracker| {
            tracker.borrow().as_ref().map(|items| {
                items.iter().filter(|item| {
                    let guard = item.lock().unwrap_or_else(|poisoned| poisoned.into_inner());
                    guard.manual && !guard.freed
                }).count()
            }).unwrap_or(0)
        })
    }
}

impl Drop for LeakTrackerGuard {
    fn drop(&mut self) {
        if self.0 {
            MANUAL_ARRAY_TRACKER.with(|tracker| {
                *tracker.borrow_mut() = None;
            });
        }
    }
}

fn track_manual_array(storage: &Arc<Mutex<ArrayStorage>>) {
    MANUAL_ARRAY_TRACKER.with(|tracker| {
        if let Some(items) = tracker.borrow_mut().as_mut() {
            items.push(Arc::clone(storage));
        }
    });
}

fn env_check_leaks() -> bool {
    std::env::var("RAN_CHECK_LEAKS").as_deref() == Ok("1")
}

fn clear_joystick_values() {
    JOYSTICK_VALUES.with(|values| values.borrow_mut().clear());
}

fn joystick_event(event: Option<&str>, id: &str) -> (i64, i64, bool) {
    JOYSTICK_VALUES.with(|state| {
        let mut values = state.borrow_mut();
        if let Some(rest) = event.and_then(|event| event.strip_prefix("__ran_joy__:")) {
            let expected_id = super::hex(id.as_bytes());
            let mut fields = rest.split(':');
            if fields.next() == Some(expected_id.as_str()) {
                let x = fields.next().and_then(|value| value.parse::<i64>().ok()).unwrap_or(0).clamp(-100, 100);
                let y = fields.next().and_then(|value| value.parse::<i64>().ok()).unwrap_or(0).clamp(-100, 100);
                let active = fields.next() == Some("1");
                values.insert(id.to_owned(), (x, y, active));
            }
        }
        values.get(id).copied().unwrap_or((0, 0, false))
    })
}

fn lookup_variable<'a>(
    name: &str,
    locals: &'a HashMap<String, RuntimeValue>,
    globals: &'a HashMap<String, RuntimeValue>,
) -> Option<&'a RuntimeValue> {
    locals.get(name).or_else(|| globals.get(name))
}

fn eval_postfix(
    postfix: &str,
    locals: &HashMap<String, RuntimeValue>,
    globals: &HashMap<String, RuntimeValue>,
    ffi_functions: &HashMap<String, FfiFunction>,
    ui: &mut UiState,
    clicked_id: Option<&str>,
) -> Result<RuntimeValue, String> {
    let mut stack = Vec::new();
    for token in postfix.split_whitespace() {
        if let Some(value) = token.strip_prefix('N') {
            stack.push(RuntimeValue::Int(value.parse().map_err(|_| format!("неверное целое в IR: {value}"))?));
        } else if let Some(value) = token.strip_prefix('D') {
            let bits = u64::from_str_radix(value, 16).map_err(|_| format!("неверный f64 в IR: {value}"))?;
            stack.push(RuntimeValue::F64(f64::from_bits(bits)));
        } else if let Some(value) = token.strip_prefix('A').filter(|value| !value.is_empty() && value.bytes().all(|byte| byte.is_ascii_digit())) {
            let count: usize = value.parse().map_err(|_| format!("неверный размер массива в IR: {value}"))?;
            if count > 4096 || stack.len() < count { return Err("недопустимый размер массива в IR".into()); }
            let start = stack.len() - count;
            let values = stack.drain(start..).map(|item| match item { RuntimeValue::Int(value) => Ok(value), _ => Err("массив Ran содержит только целые числа".to_owned()) }).collect::<Result<Vec<_>, _>>()?;
            stack.push(RuntimeValue::IntArray(Arc::new(Mutex::new(ArrayStorage { values, manual: false, freed: false }))));
        } else if let Some(name) = token.strip_prefix("IX") {
            let index = match stack.pop() { Some(RuntimeValue::Int(value)) if value >= 0 => value as usize, _ => return Err("индекс массива должен быть неотрицательным целым".into()) };
            let array = match lookup_variable(name, locals, globals) { Some(RuntimeValue::IntArray(values)) => values, _ => return Err(format!("{name} не является массивом чисел")) };
            let array = array.lock().unwrap_or_else(|poisoned| poisoned.into_inner());
            if array.freed { return Err(format!("обращение к освобождённому массиву {name}")); }
            stack.push(RuntimeValue::Int(*array.values.get(index).ok_or_else(|| format!("индекс {index} вне массива {name}"))?));
        } else if token == "ALLOC_ARRAY" {
            let length = match stack.pop() { Some(RuntimeValue::Int(value)) if (0..=1_000_000).contains(&value) => value as usize, Some(RuntimeValue::Int(_)) => return Err("alloc_array: длина должна быть в диапазоне 0..1000000".into()), _ => return Err("alloc_array ожидает целую длину".into()) };
            let mut values = Vec::new();
            values.try_reserve_exact(length).map_err(|_| "не удалось выделить память для массива".to_owned())?;
            values.resize(length, 0);
            let storage = Arc::new(Mutex::new(ArrayStorage { values, manual: true, freed: false }));
            track_manual_array(&storage);
            stack.push(RuntimeValue::IntArray(storage));
        } else if token == "ARRAY_LEN" {
            let array = match stack.pop() { Some(RuntimeValue::IntArray(values)) => values, _ => return Err("array_len ожидает массив [i64]".into()) };
            let array = array.lock().unwrap_or_else(|poisoned| poisoned.into_inner());
            if array.freed { return Err("array_len вызван для освобождённого массива".into()); }
            stack.push(RuntimeValue::Int(array.values.len() as i64));
        } else if token == "Btrue" {
            stack.push(RuntimeValue::Bool(true));
        } else if token == "Bfalse" {
            stack.push(RuntimeValue::Bool(false));
        } else if let Some(value) = token.strip_prefix('S') {
            if value.len() % 2 != 0 { return Err("неверная hex-строка в IR".into()); }
            let mut bytes = Vec::with_capacity(value.len() / 2);
            for pair in value.as_bytes().chunks_exact(2) {
                let pair = std::str::from_utf8(pair).map_err(|_| "неверная hex-строка в IR")?;
                bytes.push(u8::from_str_radix(pair, 16).map_err(|_| "неверная hex-строка в IR")?);
            }
            stack.push(RuntimeValue::Str(String::from_utf8(bytes).map_err(|_| "строка IR не является UTF-8")?));
        } else if let Some(name) = token.strip_prefix('V') {
            stack.push(lookup_variable(name, locals, globals).cloned().ok_or_else(|| format!("неизвестная переменная в IR: {name}"))?);
        } else if let Some(call) = token.strip_prefix('C') {
            let (name, count) = call.rsplit_once(':').ok_or_else(|| format!("неверный CALL в IR: {token}"))?;
            let count: usize = count.parse().map_err(|_| format!("неверное число аргументов в CALL: {token}"))?;
            if stack.len() < count { return Err(format!("не хватает аргументов для {name}")); }
            let first_arg = stack.len() - count;
            let args: Vec<RuntimeValue> = stack.drain(first_arg..).collect();
            if name == "argument_into" {
                let [RuntimeValue::Int(index), RuntimeValue::IntArray(buffer)] = args.as_slice() else {
                    return Err("argument_into: неверные аргументы".into());
                };
                let mut buffer = buffer.lock().unwrap_or_else(|poisoned| poisoned.into_inner());
                if buffer.freed { return Err("argument_into: буфер уже освобождён".into()); }
                let count = match globals.get(&format!("$arg:{index}")) {
                    Some(RuntimeValue::Str(arg)) if arg.len() <= buffer.values.len() => {
                        for (slot, byte) in buffer.values.iter_mut().zip(arg.bytes()) { *slot = i64::from(byte); }
                        arg.len() as i64
                    }
                    Some(RuntimeValue::Str(_)) => -2,
                    _ => -1,
                };
                stack.push(RuntimeValue::Int(count));
            } else if let Some(result) = call_standard_library(name, &args) {
                stack.push(result?);
            } else {
                stack.push(call_ffi(name, args, ffi_functions)?);
            }
        } else if let Some(button) = token.strip_prefix('Q') {
            let (id_hex, label_hex) = button.split_once(':').ok_or_else(|| format!("неверная кнопка в IR: {token}"))?;
            let id = super::decode_hex(id_hex)?;
            let label = super::decode_hex(label_hex)?;
            if id != "__ran_tick" { ui.add_button(id.clone(), label)?; }
            stack.push(RuntimeValue::Bool(clicked_id == Some(id.as_str())));
        } else if token.starts_with("JX") || token.starts_with("JY") || token.starts_with("JA") {
            let kind = &token[..2];
            let id = super::decode_hex(&token[2..])?;
            let (x, y, active) = joystick_event(clicked_id, &id);
            match kind {
                "JX" => stack.push(RuntimeValue::Int(x)),
                "JY" => stack.push(RuntimeValue::Int(y)),
                _ => stack.push(RuntimeValue::Bool(active)),
            }
        } else if token == "UNARY_NEG" || token == "LOGICAL_NOT" {
            let value = stack.pop().ok_or_else(|| "неполное унарное выражение в IR".to_owned())?;
            match (token, value) {
                ("UNARY_NEG", RuntimeValue::Int(value)) => stack.push(RuntimeValue::Int(value.checked_neg().ok_or_else(|| "переполнение унарного минуса".to_owned())?)),
                ("UNARY_NEG", RuntimeValue::F64(value)) => stack.push(RuntimeValue::F64(-value)),
                ("LOGICAL_NOT", RuntimeValue::Bool(value)) => stack.push(RuntimeValue::Bool(!value)),
                _ => return Err(format!("неверный тип для унарного оператора {token}")),
            }
        } else if matches!(token, "+" | "-" | "*" | "/") {
            let right = stack.pop().ok_or_else(|| "неполное арифметическое выражение в IR".to_owned())?;
            let left = stack.pop().ok_or_else(|| "неполное арифметическое выражение в IR".to_owned())?;
            match (token, left, right) {
                ("+", RuntimeValue::Str(left), RuntimeValue::Str(right)) =>
                    stack.push(RuntimeValue::Str(left + &right)),
                (operator, RuntimeValue::Int(left), RuntimeValue::Int(right)) => {
                    let value = match operator {
                        "+" => left.checked_add(right),
                        "-" => left.checked_sub(right),
                        "*" => left.checked_mul(right),
                        "/" => left.checked_div(right),
                        _ => unreachable!(),
                    }.ok_or_else(|| format!("ошибка целочисленной операции: {left} {operator} {right}"))?;
                    stack.push(RuntimeValue::Int(value));
                }
                ("+", RuntimeValue::F64(left), RuntimeValue::F64(right)) => stack.push(RuntimeValue::F64(left + right)),
                ("-", RuntimeValue::F64(left), RuntimeValue::F64(right)) => stack.push(RuntimeValue::F64(left - right)),
                ("*", RuntimeValue::F64(left), RuntimeValue::F64(right)) => stack.push(RuntimeValue::F64(left * right)),
                ("/", RuntimeValue::F64(left), RuntimeValue::F64(right)) => stack.push(RuntimeValue::F64(left / right)),
                _ => return Err("оператор + объединяет строки; арифметика требует двух чисел одного типа".into()),
            }
        } else if matches!(token, "==" | "!=" | "<" | "<=" | ">" | ">=" | "&&" | "||") {
            let right = stack.pop().ok_or_else(|| "неполное сравнение в IR".to_owned())?;
            let left = stack.pop().ok_or_else(|| "неполное сравнение в IR".to_owned())?;
            let result = match (token, left, right) {
                ("==", RuntimeValue::Int(a), RuntimeValue::Int(b)) => a == b,
                ("!=", RuntimeValue::Int(a), RuntimeValue::Int(b)) => a != b,
                ("==", RuntimeValue::F64(a), RuntimeValue::F64(b)) => a == b,
                ("!=", RuntimeValue::F64(a), RuntimeValue::F64(b)) => a != b,
                ("<", RuntimeValue::F64(a), RuntimeValue::F64(b)) => a < b,
                ("<=", RuntimeValue::F64(a), RuntimeValue::F64(b)) => a <= b,
                (">", RuntimeValue::F64(a), RuntimeValue::F64(b)) => a > b,
                (">=", RuntimeValue::F64(a), RuntimeValue::F64(b)) => a >= b,
                ("<", RuntimeValue::Int(a), RuntimeValue::Int(b)) => a < b,
                ("<=", RuntimeValue::Int(a), RuntimeValue::Int(b)) => a <= b,
                (">", RuntimeValue::Int(a), RuntimeValue::Int(b)) => a > b,
                (">=", RuntimeValue::Int(a), RuntimeValue::Int(b)) => a >= b,
                ("==", RuntimeValue::Bool(a), RuntimeValue::Bool(b)) => a == b,
                ("!=", RuntimeValue::Bool(a), RuntimeValue::Bool(b)) => a != b,
                ("&&", RuntimeValue::Bool(a), RuntimeValue::Bool(b)) => a && b,
                ("||", RuntimeValue::Bool(a), RuntimeValue::Bool(b)) => a || b,
                ("==", RuntimeValue::Str(a), RuntimeValue::Str(b)) => a == b,
                ("!=", RuntimeValue::Str(a), RuntimeValue::Str(b)) => a != b,
                _ => return Err(format!("несовместимые значения для оператора {token}")),
            };
            stack.push(RuntimeValue::Bool(result));
        } else {
            return Err(format!("неизвестный токен в IR: {token}"));
        }
    }
    if stack.len() != 1 { return Err("некорректное выражение в IR".into()); }
    Ok(stack.pop().unwrap())
}

fn bind_variable(name: &str, value: RuntimeValue, variables: &mut HashMap<String, RuntimeValue>, scopes: &mut [HashMap<String, Option<RuntimeValue>>]) {
    let scope = scopes.last_mut().expect("runtime always has a root scope");
    if !scope.contains_key(name) { scope.insert(name.to_owned(), variables.get(name).cloned()); }
    variables.insert(name.to_owned(), value);
}

fn leave_scope(variables: &mut HashMap<String, RuntimeValue>, scopes: &mut Vec<HashMap<String, Option<RuntimeValue>>>) -> Result<(), String> {
    if scopes.len() <= 1 { return Err("SCOPE_END без соответствующего SCOPE_BEGIN".into()); }
    for (name, previous) in scopes.pop().unwrap() {
        if let Some(value) = previous { variables.insert(name, value); }
        else { variables.remove(&name); }
    }
    Ok(())
}

struct FunctionDef {
    params: Vec<(String, String)>,
    body: Vec<String>,
    labels: HashMap<String, usize>,
}

struct CallFrame<'a> {
    lines: &'a [String],
    labels: &'a HashMap<String, usize>,
    pc: usize,
    locals: HashMap<String, RuntimeValue>,
    scopes: Vec<HashMap<String, Option<RuntimeValue>>>,
    return_target: Option<(String, &'static str)>,
    is_main: bool,
}

fn index_labels(lines: &[String]) -> Result<HashMap<String, usize>, String> {
    let mut labels = HashMap::new();
    for (index, line) in lines.iter().enumerate() {
        let fields: Vec<&str> = line.split('\t').collect();
        if fields.len() == 2 && fields[0] == "LABEL" {
            if labels.insert(fields[1].to_owned(), index).is_some() {
                return Err(format!("повторная метка в IR: {}", fields[1]));
            }
        }
    }
    Ok(labels)
}

fn value_matches_type(value: &RuntimeValue, expected: &str) -> bool {
    match expected {
        "i64" => matches!(value, RuntimeValue::Int(_)),
        "f64" => matches!(value, RuntimeValue::F64(_)),
        "bool" => matches!(value, RuntimeValue::Bool(_)),
        "str" => matches!(value, RuntimeValue::Str(_)),
        "i64[]" => matches!(value, RuntimeValue::IntArray(_)),
        _ => false,
    }
}

fn eval_integer_expr(
    expr: &str,
    locals: &HashMap<String, RuntimeValue>,
    globals: &HashMap<String, RuntimeValue>,
    ffi_functions: &HashMap<String, FfiFunction>,
    ui: &mut UiState,
    clicked_id: Option<&str>,
) -> Result<i64, String> {
    match eval_postfix(expr, locals, globals, ffi_functions, ui, clicked_id)? {
        RuntimeValue::Int(value) => Ok(value),
        _ => Err("ожидалось целое значение в API новогодней библиотеки".into()),
    }
}

fn execute_ir_lines(
    lines: &[String],
    functions: &HashMap<String, FunctionDef>,
    ffi_functions: &HashMap<String, FfiFunction>,
    ui: &mut UiState,
    clicked_id: Option<&str>,
    initial_globals: &HashMap<String, RuntimeValue>,
) -> Result<(String, HashMap<String, RuntimeValue>), String> {
    const STEP_LIMIT: usize = 10_000_000;
    const MAX_CALL_DEPTH: usize = 256;
    let mut globals = initial_globals.clone();
    let main_labels = index_labels(lines)?;
    let mut frames = vec![CallFrame {
        lines,
        labels: &main_labels,
        pc: 0,
        locals: HashMap::new(),
        scopes: vec![HashMap::new()],
        return_target: None,
        is_main: true,
    }];
    let mut output = String::new();
    let mut steps = 0usize;
    while let Some(top) = frames.len().checked_sub(1) {
        let pc = frames[top].pc;
        let frame_lines = frames[top].lines;
        let frame_labels = frames[top].labels;
        if pc >= frame_lines.len() {
            let popped = frames.pop().unwrap();
            if popped.is_main || frames.is_empty() { break; }
            if popped.return_target.is_some() { return Err("функция завершилась без return со значением".into()); }
            continue;
        }
        steps += 1;
        if steps > STEP_LIMIT { return Err("превышен лимит выполнения 10 миллионов инструкций".into()); }
        let line = frame_lines[pc].as_str();
        let fields: Vec<&str> = line.split('\t').collect();
        match fields.as_slice() {
            [opcode @ ("PERSIST_I" | "PERSIST_F" | "PERSIST_B" | "PERSIST_S" | "PERSIST_A"), name, expr] => {
                if !globals.contains_key(*name) {
                    let value = eval_postfix(expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                    let matches_opcode = match *opcode {
                        "PERSIST_I" => matches!(&value, RuntimeValue::Int(_)),
                        "PERSIST_F" => matches!(&value, RuntimeValue::F64(_)),
                        "PERSIST_B" => matches!(&value, RuntimeValue::Bool(_)),
                        "PERSIST_S" => matches!(&value, RuntimeValue::Str(_)),
                        "PERSIST_A" => matches!(&value, RuntimeValue::IntArray(_)),
                        _ => false,
                    };
                    if !matches_opcode { return Err(format!("неверный тип начального значения {name}")); }
                    globals.insert((*name).to_owned(), value);
                }
            }
            ["LET_I", name, expr] => match eval_postfix(expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)? {
                value @ RuntimeValue::Int(_) => { let frame = &mut frames[top]; bind_variable(name, value, &mut frame.locals, &mut frame.scopes); }
                _ => return Err(format!("ожидалось целое значение для {name}")),
            },
            ["LET_F", name, expr] => match eval_postfix(expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)? {
                value @ RuntimeValue::F64(_) => { let frame = &mut frames[top]; bind_variable(name, value, &mut frame.locals, &mut frame.scopes); }
                _ => return Err(format!("ожидалось значение f64 для {name}")),
            },
            ["LET_B", name, expr] => match eval_postfix(expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)? {
                value @ RuntimeValue::Bool(_) => { let frame = &mut frames[top]; bind_variable(name, value, &mut frame.locals, &mut frame.scopes); }
                _ => return Err(format!("ожидалось логическое значение для {name}")),
            },
            ["LET_S", name, expr] => match eval_postfix(expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)? {
                value @ RuntimeValue::Str(_) => { let frame = &mut frames[top]; bind_variable(name, value, &mut frame.locals, &mut frame.scopes); }
                _ => return Err(format!("ожидалась строка для {name}")),
            },
            ["LET_A", name, expr] => match eval_postfix(expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)? {
                value @ RuntimeValue::IntArray(_) => { let frame = &mut frames[top]; bind_variable(name, value, &mut frame.locals, &mut frame.scopes); }
                _ => return Err(format!("ожидался целочисленный массив для {name}")),
            },
            ["SET_I", name, expr] | ["SET_F", name, expr] | ["SET_B", name, expr] | ["SET_S", name, expr] | ["SET_A", name, expr] => {
                let value = eval_postfix(expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let target_map = if frames[top].locals.contains_key(*name) {
                    &mut frames[top].locals
                } else if globals.contains_key(*name) {
                    &mut globals
                } else {
                    return Err(format!("неизвестная переменная в IR: {name}"));
                };
                let old = target_map.get(*name).unwrap();
                let same_type = matches!((old, &value), (RuntimeValue::Int(_), RuntimeValue::Int(_)) | (RuntimeValue::F64(_), RuntimeValue::F64(_)) | (RuntimeValue::Bool(_), RuntimeValue::Bool(_)) | (RuntimeValue::Str(_), RuntimeValue::Str(_)) | (RuntimeValue::IntArray(_), RuntimeValue::IntArray(_)));
                if !same_type { return Err(format!("несовпадение типов при присваивании {name}")); }
                target_map.insert((*name).to_owned(), value);
            }
            ["ARRAY_SET", name, index_expr, value_expr] => {
                let index = match eval_postfix(index_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)? {
                    RuntimeValue::Int(value) if value >= 0 => value as usize,
                    _ => return Err("индекс массива должен быть неотрицательным целым".into()),
                };
                let value = match eval_postfix(value_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)? {
                    RuntimeValue::Int(value) => value,
                    _ => return Err("массив Ran содержит только целые числа".into()),
                };
                match lookup_variable(name, &frames[top].locals, &globals) {
                    Some(RuntimeValue::IntArray(values)) => {
                        let mut values = values.lock().unwrap_or_else(|poisoned| poisoned.into_inner());
                        if values.freed { return Err(format!("запись в освобождённый массив {name}")); }
                        let slot = values.values.get_mut(index).ok_or_else(|| format!("индекс {index} вне массива {name}"))?;
                        *slot = value;
                    }
                    _ => return Err(format!("{name} не является массивом чисел")),
                }
            }
            ["FREE_ARRAY", expr] => {
                let array = match eval_postfix(expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)? { RuntimeValue::IntArray(values) => values, _ => return Err("free ожидает массив [i64]".into()) };
                let mut array = array.lock().unwrap_or_else(|poisoned| poisoned.into_inner());
                if !array.manual { return Err("free принимает только массив, созданный через alloc_array".into()); }
                if array.freed { return Err("двойное освобождение массива".into()); }
                array.values = Vec::new();
                array.freed = true;
            }
            ["CALL", name, rest @ ..] => {
                let callee = functions.get(*name).ok_or_else(|| format!("неизвестная функция: {name}"))?;
                if frames.len() >= MAX_CALL_DEPTH { return Err("превышена максимальная глубина рекурсии (256)".into()); }
                if rest.len() != callee.params.len() { return Err(format!("неверное число аргументов вызова {name}")); }
                let mut callee_locals = HashMap::with_capacity(callee.params.len());
                for ((param_name, param_type), arg_expr) in callee.params.iter().zip(rest) {
                    let arg_val = eval_postfix(arg_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                    if !value_matches_type(&arg_val, param_type) {
                        return Err(format!("неверный тип аргумента {param_name} при вызове {name}"));
                    }
                    callee_locals.insert(param_name.clone(), arg_val);
                }
                frames[top].pc += 1;
                frames.push(CallFrame {
                    lines: &callee.body,
                    labels: &callee.labels,
                    pc: 0,
                    locals: callee_locals,
                    scopes: vec![HashMap::new()],
                    return_target: None,
                    is_main: false,
                });
                continue;
            }
            [opcode @ ("CALL_RET_I" | "CALL_RET_F" | "CALL_RET_B" | "CALL_RET_S"), name, target, rest @ ..] => {
                let args = if rest.last() == Some(&"") { &rest[..rest.len() - 1] } else { rest };
                let callee = functions.get(*name).ok_or_else(|| format!("неизвестная функция: {name}"))?;
                if frames.len() >= MAX_CALL_DEPTH { return Err("превышена максимальная глубина рекурсии (256)".into()); }
                if args.len() != callee.params.len() { return Err(format!("неверное число аргументов вызова {name}")); }
                let mut callee_locals = HashMap::with_capacity(callee.params.len());
                for ((param_name, param_type), arg_expr) in callee.params.iter().zip(args) {
                    let arg_val = eval_postfix(arg_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                    if !value_matches_type(&arg_val, param_type) {
                        return Err(format!("неверный тип аргумента {param_name} при вызове {name}"));
                    }
                    callee_locals.insert(param_name.clone(), arg_val);
                }
                let expected_kind = match *opcode {
                    "CALL_RET_I" => "I",
                    "CALL_RET_F" => "F",
                    "CALL_RET_B" => "B",
                    "CALL_RET_S" => "S",
                    _ => unreachable!(),
                };
                frames[top].pc += 1;
                frames.push(CallFrame {
                    lines: &callee.body,
                    labels: &callee.labels,
                    pc: 0,
                    locals: callee_locals,
                    scopes: vec![HashMap::new()],
                    return_target: Some(((*target).to_owned(), expected_kind)),
                    is_main: false,
                });
                continue;
            }
            [opcode @ ("RETURN_I" | "RETURN_F" | "RETURN_B" | "RETURN_S"), expr] => {
                let value = eval_postfix(expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let kind = match (*opcode, &value) {
                    ("RETURN_I", RuntimeValue::Int(_)) => "I",
                    ("RETURN_F", RuntimeValue::F64(_)) => "F",
                    ("RETURN_B", RuntimeValue::Bool(_)) => "B",
                    ("RETURN_S", RuntimeValue::Str(_)) => "S",
                    _ => return Err(format!("неверный тип возвращаемого значения для {opcode}")),
                };
                let popped = frames.pop().unwrap();
                if popped.is_main || frames.is_empty() { break; }
                if let Some((target_name, expected_kind)) = popped.return_target {
                    if expected_kind != kind { return Err("несовпадение типа возвращаемого значения функции".into()); }
                    let caller = frames.last_mut().unwrap();
                    if caller.locals.contains_key(&target_name) {
                        caller.locals.insert(target_name, value);
                    } else if globals.contains_key(&target_name) {
                        globals.insert(target_name, value);
                    } else {
                        return Err(format!("неизвестная переменная для результата вызова: {target_name}"));
                    }
                }
                continue;
            }
            ["PRINT_I", expr] => match eval_postfix(expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)? {
                RuntimeValue::Int(value) => { output.push_str(&value.to_string()); output.push('\n'); }
                _ => return Err("print ожидал целое значение".into()),
            },
            ["PRINT_F", expr] => match eval_postfix(expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)? {
                RuntimeValue::F64(value) => { output.push_str(&value.to_string()); output.push('\n'); }
                _ => return Err("print ожидал значение f64".into()),
            },
            ["PRINT_B", expr] => match eval_postfix(expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)? {
                RuntimeValue::Bool(value) => { output.push_str(if value { "true\n" } else { "false\n" }); }
                _ => return Err("print ожидал логическое значение".into()),
            },
            ["PRINT_S", expr] => match eval_postfix(expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)? {
                RuntimeValue::Str(value) => { output.push_str(&value); output.push('\n'); }
                _ => return Err("print ожидал строку".into()),
            },
            ["UI_LABEL", encoded] => ui.add_label(super::decode_hex(encoded)?)?,
            ["UI_IMAGE", encoded, x_expr, y_expr, width_expr, height_expr] => {
                super::decode_hex(encoded)?;
                let mut bounds = Vec::with_capacity(4);
                for expression in [x_expr, y_expr, width_expr, height_expr] {
                    match eval_postfix(expression, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)? {
                        RuntimeValue::Int(value) if (-100000..=100000).contains(&value) => bounds.push(value),
                        RuntimeValue::Int(_) => return Err("координаты image ограничены ±100000 dp".into()),
                        _ => return Err("координаты и размеры image должны быть целыми числами".into()),
                    }
                }
                if bounds[2] <= 0 || bounds[3] <= 0 { return Err("размер image должен быть положительным".into()); }
                ui.add_media(format!("IMAGE\t{encoded}\t{}\t{}\t{}\t{}", bounds[0], bounds[1], bounds[2], bounds[3]))?;
            }
            ["UI_JOYSTICK", x_expr, y_expr, size_expr, encoded_id] => {
                let x = eval_integer_expr(x_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let y = eval_integer_expr(y_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let size = eval_integer_expr(size_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let id = super::decode_hex(encoded_id)?;
                if id.is_empty() || id.len() > 64 { return Err("purpose/id Joystick должен содержать 1–64 байта".into()); }
                ui.add_joystick(id, x, y, size)?;
            }
            ["UI_SCENE3D", width_expr, height_expr, depth_expr] => {
                let width = eval_integer_expr(width_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let height = eval_integer_expr(height_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let depth = eval_integer_expr(depth_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                ui.set_scene3d(width, height, depth)?;
            }
            ["UI_CAMERA3D", x_expr, y_expr, z_expr, yaw_expr] => {
                let x = eval_integer_expr(x_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let y = eval_integer_expr(y_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let z = eval_integer_expr(z_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let yaw = eval_integer_expr(yaw_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                ui.set_camera3d(x, y, z, yaw)?;
            }
            ["UI_BOX3D", x_expr, y_expr, z_expr, width_expr, height_expr, depth_expr, color_expr] => {
                let x = eval_integer_expr(x_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let y = eval_integer_expr(y_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let z = eval_integer_expr(z_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let width = eval_integer_expr(width_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let height = eval_integer_expr(height_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let depth = eval_integer_expr(depth_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let color = eval_integer_expr(color_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                if !(0..=0x00ff_ffff).contains(&color) { return Err("цвет box3d должен быть RGB 0x000000..0xffffff".into()); }
                ui.add_box3d(x, y, z, width, height, depth, color as u32)?;
            }
            ["UI_PIXEL_RECT", x_expr, y_expr, width_expr, height_expr, color_expr] => {
                let x = eval_integer_expr(x_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let y = eval_integer_expr(y_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let width = eval_integer_expr(width_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let height = eval_integer_expr(height_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let color = eval_integer_expr(color_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                if !(-100000..=100000).contains(&x) || !(-100000..=100000).contains(&y) { return Err("координаты pixel_rect ограничены ±100000 dp".into()); }
                if !(1..=4096).contains(&width) || !(1..=4096).contains(&height) { return Err("размер pixel_rect должен быть в диапазоне 1..4096 dp".into()); }
                if !(0..=0x00ff_ffff).contains(&color) { return Err("цвет pixel_rect должен быть RGB 0x000000..0xffffff".into()); }
                ui.add_pixel_rect(x, y, width, height, color as u32)?;
            }
            ["UI_SOUND", encoded] | ["UI_MUSIC", encoded] => {
                super::decode_hex(encoded)?;
                let kind = if fields[0] == "UI_SOUND" { "SOUND" } else { "MUSIC" };
                ui.add_media(format!("{kind}\t{encoded}"))?;
            }
            ["UI_STOP_MUSIC"] => ui.add_media("STOP_MUSIC".to_owned())?,
            ["UI_SNAKE"] => ui.add_media("SNAKE".to_owned())?,
            ["NEW_YEAR_POS", x_expr, y_expr] => {
                let x = eval_integer_expr(x_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let y = eval_integer_expr(y_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                if !(-100000..=100000).contains(&x) || !(-100000..=100000).contains(&y) { return Err("координаты ёлки ограничены ±100000 dp".into()); }
                ui.add_media(format!("TREE_POS\t{x}\t{y}"))?;
            }
            ["NEW_YEAR_SIZE", width_expr, height_expr] => {
                let width = eval_integer_expr(width_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let height = eval_integer_expr(height_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                if !(1..=100000).contains(&width) || !(1..=100000).contains(&height) { return Err("размер ёлки должен быть в диапазоне 1..100000 dp".into()); }
                ui.add_media(format!("TREE_SIZE\t{width}\t{height}"))?;
            }
            ["NEW_YEAR_TIERS", count_expr] => {
                let count = eval_integer_expr(count_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                if !(1..=12).contains(&count) { return Err("число ярусов ёлки должно быть в диапазоне 1..12".into()); }
                ui.add_media(format!("TREE_TIERS\t{count}"))?;
            }
            ["NEW_YEAR_STYLE", snow_expr, star_expr] => {
                let snow = match eval_postfix(snow_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)? { RuntimeValue::Bool(value) => value, _ => return Err("tree_set_style: snow должен быть bool".into()) };
                let star = match eval_postfix(star_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)? { RuntimeValue::Bool(value) => value, _ => return Err("tree_set_style: has_star должен быть bool".into()) };
                ui.add_media(format!("TREE_STYLE\t{}\t{}", snow, star))?;
            }
            ["NEW_YEAR_LIGHTS", count_expr, mode_expr] => {
                let count = eval_integer_expr(count_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                if !(0..=512).contains(&count) { return Err("количество огоньков должно быть в диапазоне 0..512".into()); }
                let mode = match eval_postfix(mode_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)? { RuntimeValue::Str(value) if value == "static" || value == "blink" => value, _ => return Err("режим огоньков должен быть static или blink".into()) };
                ui.add_media(format!("TREE_LIGHTS\t{count}\t{mode}"))?;
            }
            ["NEW_YEAR_TREE_DRAW"] => ui.add_media("TREE_DRAW".to_owned())?,
            ["NEW_YEAR_SNOW_CONFIG", count_expr, speed_expr] => {
                let count = eval_integer_expr(count_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                let speed = eval_integer_expr(speed_expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)?;
                if !(0..=5000).contains(&count) || !(1..=1000).contains(&speed) { return Err("snow_config: count должен быть 0..5000, speed — 1..1000".into()); }
                ui.add_media(format!("SNOW_CONFIG\t{count}\t{speed}"))?;
            }
            ["NEW_YEAR_SNOW_DRAW"] => ui.add_media("SNOW_DRAW".to_owned())?,
            ["SCOPE_BEGIN"] => frames[top].scopes.push(HashMap::new()),
            ["SCOPE_END"] => {
                let frame = &mut frames[top];
                leave_scope(&mut frame.locals, &mut frame.scopes)?;
            }
            ["SCOPE_UNWIND", count] => {
                let count: usize = count.parse().map_err(|_| format!("неверный SCOPE_UNWIND: {count}"))?;
                let frame = &mut frames[top];
                for _ in 0..count {
                    leave_scope(&mut frame.locals, &mut frame.scopes)?;
                }
            }
            ["JUMP", label] => {
                frames[top].pc = *frame_labels.get(*label).ok_or_else(|| format!("неизвестная метка в IR: {label}"))?;
                continue;
            }
            ["JUMP_IF_FALSE", expr, label] => match eval_postfix(expr, &frames[top].locals, &globals, ffi_functions, ui, clicked_id)? {
                RuntimeValue::Bool(false) => {
                    frames[top].pc = *frame_labels.get(*label).ok_or_else(|| format!("неизвестная метка в IR: {label}"))?;
                    continue;
                }
                RuntimeValue::Bool(true) => {}
                _ => return Err("условие перехода должно быть bool".into()),
            },
            ["LABEL", _] => {}
            ["RETURN"] => {
                let popped = frames.pop().unwrap();
                if popped.is_main || frames.is_empty() { break; }
                if popped.return_target.is_some() { return Err("функция завершилась без return со значением".into()); }
                continue;
            }
            ["MISSING_RETURN"] => return Err("функция завершилась без return со значением".into()),
            _ => return Err(format!("неизвестная инструкция IR: {line}")),
        }
        if output.len() > 4 * 1024 * 1024 { return Err("вывод программы превысил лимит 4 МиБ".into()); }
        frames[top].pc += 1;
    }
    Ok((output, globals))
}

#[allow(dead_code)] // Used by the embedding API; the CLI executes precompiled IR.
pub fn run_source(src: &str) -> Result<String, String> {
    run_source_with_options(src, None, env_check_leaks())
}

#[allow(dead_code)] // Source-based entry point retained for embedding and tests.
pub fn run_source_checked(src: &str) -> Result<String, String> {
    run_source_with_options(src, None, true)
}

#[allow(dead_code)]
pub fn run_source_with_event(src: &str, clicked_id: Option<&str>) -> Result<String, String> {
    run_source_with_options(src, clicked_id, false)
}

fn run_source_with_options(src: &str, clicked_id: Option<&str>, check_leaks: bool) -> Result<String, String> {
    let ir = compile(src)?;
    execute_program(&ir, Some((src, clicked_id)), HashMap::new(), check_leaks)
}

pub(crate) fn run_compiled(ir: &str, src: &str, check_leaks: bool, args: &[String]) -> Result<String, String> {
    let globals = args.iter().enumerate().map(|(index, arg)| (format!("$arg:{index}"), RuntimeValue::Str(arg.clone()))).collect();
    execute_program(ir, Some((src, None)), globals, check_leaks || env_check_leaks())
}

// Private bootstrap bridge: only embedded compiler code receives these buffers.
pub(super) fn run_bootstrap_ir(
    ir: &str, input: Vec<i64>, output_size: usize, parameters: &[(&str, i64)],
) -> Result<Vec<i64>, String> {
    let array = |values| Arc::new(Mutex::new(ArrayStorage { values, manual: false, freed: false }));
    let records = array(vec![-1; output_size]);
    let mut globals = HashMap::from([
        ("source".to_owned(), RuntimeValue::IntArray(array(input))),
        ("records".to_owned(), RuntimeValue::IntArray(Arc::clone(&records))),
    ]);
    globals.extend(parameters.iter().map(|&(name, value)| (name.to_owned(), RuntimeValue::Int(value))));
    execute_program(ir, None, globals, false)?;
    let mut records = records.lock().map_err(|_| "stage 1: ошибка блокировки массива токенов")?;
    Ok(std::mem::take(&mut records.values))
}

fn execute_program(
    ir: &str,
    session: Option<(&str, Option<&str>)>,
    initial_globals: HashMap<String, RuntimeValue>,
    check_leaks: bool,
) -> Result<String, String> {
    let leak_guard = LeakTrackerGuard::start(check_leaks);
    enum Operation { Main(Vec<String>), Spawn(Vec<String>) }
    let clicked_id = session.and_then(|(_, clicked)| clicked);
    let mut ffi_functions = HashMap::new();
    for line in ir.lines().skip(1).filter(|line| line.starts_with("FFI_DECL\t")) {
        let fields: Vec<&str> = line.split('\t').collect();
        if !(fields.len() == 3 || fields.len() == 4) || fields[0] != "FFI_DECL" { return Err("поврежденное объявление FFI в IR".into()); }
        let params = if fields[2] == "-" { Vec::new() } else {
            fields[2].split(',').map(|param| match param {
                "i64" => Ok(FfiParam::I64),
                "cstr" => Ok(FfiParam::CStr),
                _ => Err(format!("неизвестный FFI тип в IR: {param}")),
            }).collect::<Result<Vec<_>, _>>()?
        };
        let library = if fields.len() == 4 && fields[3] != "-" { Some(super::decode_hex(fields[3])?) } else { None };
        if ffi_functions.insert(fields[1].to_owned(), FfiFunction { params, library }).is_some() {
            return Err(format!("повторное FFI имя в IR: {}", fields[1]));
        }
    }
    let mut functions: HashMap<String, FunctionDef> = HashMap::new();
    let mut global_lines = Vec::new();
    let mut main_lines = Vec::new();
    let mut active_function: Option<(String, Vec<(String, String)>, Vec<String>)> = None;
    let mut in_main = false;
    for line in ir.lines().skip(1) {
        if line.starts_with("FUNC_BEGIN\t") {
            if active_function.is_some() { return Err("вложенное объявление функции в IR".into()); }
            let fields: Vec<&str> = line.split('\t').collect();
            if fields.len() != 3 || fields[0] != "FUNC_BEGIN" { return Err("поврежденное объявление FUNC_BEGIN в IR".into()); }
            let name = fields[1].to_owned();
            let params = if fields[2].is_empty() || fields[2] == "-" { Vec::new() } else {
                fields[2].split(',').map(|spec| {
                    let (param_name, param_type) = spec.split_once(':').ok_or_else(|| format!("неверный параметр функции {name}: {spec}"))?;
                    if !matches!(param_type, "i64" | "f64" | "bool" | "str" | "i64[]") {
                        return Err(format!("неподдерживаемый тип параметра {param_type}"));
                    }
                    Ok((param_name.to_owned(), param_type.to_owned()))
                }).collect::<Result<Vec<_>, String>>()?
            };
            active_function = Some((name, params, Vec::new()));
        } else if let Some(name) = line.strip_prefix("FUNC_END\t") {
            let (active_name, params, body) = active_function.take().ok_or_else(|| "FUNC_END без FUNC_BEGIN".to_owned())?;
            let labels = index_labels(&body)?;
            if active_name != name || functions.insert(name.to_owned(), FunctionDef { params, body, labels }).is_some() {
                return Err(format!("повторная или несогласованная функция в IR: {name}"));
            }
        } else if line == "MAIN_BEGIN" {
            if in_main { return Err("повторный MAIN_BEGIN в IR".into()); }
            in_main = true;
        } else if line == "MAIN_END" {
            if !in_main { return Err("MAIN_END без MAIN_BEGIN в IR".into()); }
            in_main = false;
        } else if line.starts_with("FFI_DECL\t") {
            // Declaration metadata was consumed above.
        } else if !in_main && active_function.is_none() && line.starts_with("GLOBAL_") {
            global_lines.push(line.to_owned());
        } else if in_main {
            main_lines.push(line.to_owned());
        } else if let Some((_, _, body)) = active_function.as_mut() {
            body.push(line.to_owned());
        } else if line.starts_with("GAME\t") {
            // `game(...)` declarations are menu metadata, not runtime code.
        } else if !line.is_empty() {
            return Err(format!("инструкция вне main или функции в IR: {line}"));
        }
    }
    if active_function.is_some() || in_main { return Err("незакрытое объявление функции в IR".into()); }
    let global_names: Vec<String> = global_lines.iter().filter_map(|line| {
        line.split('\t').nth(1).map(str::to_owned)
    }).collect();
    let mut executable_lines: Vec<String> = global_lines.into_iter().map(|line| line.replacen("GLOBAL_", "PERSIST_", 1)).collect();
    executable_lines.extend(main_lines);
    let mut operations = Vec::new();
    let mut active_task: Option<Vec<String>> = None;
    let mut current_main = Vec::new();
    for line in executable_lines {
        if line.starts_with("TASK_BEGIN\t") {
            if active_task.is_some() { return Err("вложенные задачи в IR не поддерживаются".into()); }
            if !current_main.is_empty() { operations.push(Operation::Main(std::mem::take(&mut current_main))); }
            active_task = Some(Vec::new());
        } else if line.starts_with("TASK_END\t") {
            operations.push(Operation::Spawn(active_task.take().ok_or_else(|| "TASK_END без TASK_BEGIN".to_owned())?));
        } else if line.starts_with("GAME\t") {
            // Menu declaration only.
        } else if let Some(task) = active_task.as_mut() {
            task.push(line);
        } else {
            current_main.push(line);
        }
    }
    if active_task.is_some() { return Err("не завершённая задача в IR".into()); }
    if !current_main.is_empty() { operations.push(Operation::Main(current_main)); }
    static PROGRAM_STATES: OnceLock<Mutex<HashMap<String, HashMap<String, RuntimeValue>>>> = OnceLock::new();
    let states = PROGRAM_STATES.get_or_init(|| Mutex::new(HashMap::new()));
    let mut saved_globals = initial_globals;
    if let Some((src, clicked_id)) = session {
        if clicked_id.is_none() { clear_joystick_values(); }
        let mut sessions = states.lock().unwrap_or_else(|poisoned| poisoned.into_inner());
        if clicked_id.is_none() {
            sessions.remove(src);
        } else {
            saved_globals = sessions.get(src).cloned().unwrap_or_default();
        }
    }
    let mut output = String::new();
    let mut ui = UiState::default();
    let mut workers = Vec::new();
    for operation in operations {
        match operation {
            Operation::Main(lines) => {
                let (text, variables) = execute_ir_lines(&lines, &functions, &ffi_functions, &mut ui, clicked_id, &saved_globals)?;
                output.push_str(&text);
                saved_globals = variables.into_iter()
                    .filter(|(name, _)| global_names.iter().any(|global| global == name))
                    .collect();
            }
            Operation::Spawn(lines) => {
                let task_ffi = ffi_functions.clone();
                let worker = std::thread::Builder::new().name("ran-spawn".to_owned())
                    .spawn(move || {
                        let mut task_ui = UiState::default();
                        let empty_functions = HashMap::new();
                        execute_ir_lines(&lines, &empty_functions, &task_ffi, &mut task_ui, None, &HashMap::new()).map(|(text, _)| text)
                    })
                    .map_err(|error| format!("не удалось создать spawn-задачу: {error}"))?;
                workers.push(worker);
            }
        }
    }
    for worker in workers {
        let task_output = worker.join().map_err(|_| "задача Ran аварийно завершилась".to_owned())??;
        output.push_str(&task_output);
    }
    if let Some((src, _)) = session {
        let mut sessions = states.lock().unwrap_or_else(|poisoned| poisoned.into_inner());
        if sessions.len() >= 64 && !sessions.contains_key(src) {
            if let Some(oldest_key) = sessions.keys().next().cloned() { sessions.remove(&oldest_key); }
        }
        sessions.insert(src.to_owned(), saved_globals);
    }
    let leaked = leak_guard.leaked_count();
    if leaked > 0 {
        return Err(format!(
            "обнаружена утечка памяти: {leaked} массив(ов) alloc_array не освобождены через free(...) или defer free(...)"
        ));
    }
    ui.append_protocol(&mut output);
    Ok(output)
}

