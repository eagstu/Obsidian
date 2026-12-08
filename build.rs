fn main() {
    let mut build = cc::Build::new();
    build
        .file("src/lexer.c")
        .file("src/parser.c")
        .file("src/interp.c")
        .include("src")
        .flag_if_supported("-O2")
        .warnings(false);
    build.compile("obsidiancore");
}
