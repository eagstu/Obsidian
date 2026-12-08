use std::process::exit;

fn main() {
    let args: Vec<String> = std::env::args().collect();
    let code = match args.get(1).map(|s| s.as_str()) {
        None => obsidian::repl(),
        Some("--version") => {
            println!("Obsidian 0.1.0-beta (CLI Rust + core C)");
            0
        }
        Some("--repl") => obsidian::repl(),
        Some("-e") => match args.get(2) {
            Some(src) => obsidian::run_string(src),
            None => {
                eprintln!("uso: obsidian -e '<codigo>'");
                1
            }
        },
        Some(path) => obsidian::run_file(path),
    };
    exit(code);
}
