use std::os::raw::{c_char, c_int};

extern "C" {
    fn obsidian_run_file(path: *const c_char) -> c_int;
    fn obsidian_run_string(src: *const c_char) -> c_int;
    fn obsidian_repl() -> c_int;
}

pub fn run_file(path: &str) -> c_int {
    let cpath = match std::ffi::CString::new(path) {
        Ok(s) => s,
        Err(_) => return 1,
    };
    unsafe { obsidian_run_file(cpath.as_ptr()) }
}

pub fn run_string(src: &str) -> c_int {
    let csrc = match std::ffi::CString::new(src) {
        Ok(s) => s,
        Err(_) => return 1,
    };
    unsafe { obsidian_run_string(csrc.as_ptr()) }
}

pub fn repl() -> c_int {
    unsafe { obsidian_repl() }
}
