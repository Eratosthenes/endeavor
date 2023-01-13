extern crate cbindgen;

use std::env;
use std::path::PathBuf;

fn main() {
    let crate_dir = env::var("CARGO_MANIFEST_DIR").unwrap();
    let working_dir = env::var("BINDINGS_DIR").unwrap();

    // We have to use this workaround otherwise ParseSyntax gets in the way of the Rust compiler
    match cbindgen::generate(crate_dir) {
        Ok(bindings) => bindings.write_to_file([working_dir, "bindings.h".to_string()]
                                .iter()
                                .collect::<PathBuf>()),
        Err(cbindgen::Error::ParseSyntaxError { .. }) => return,
        Err(err) => panic!("{:?}", err)
    };
}

