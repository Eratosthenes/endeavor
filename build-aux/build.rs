#![allow(clippy::needless_return)]

extern crate cbindgen;

use std::{env, path::PathBuf};

fn main() {
    let crate_dir = env::var("CARGO_MANIFEST_DIR").unwrap();
    // The headers should only be built if BINDINGS_DIR is set (this confirms that
    // we're running under Meson and should build headers)
    match env::var("BINDINGS_DIR") {
        Ok(working_dir) => {
            // We have to use this workaround otherwise ParseSyntax gets in the way of the
            // Rust compiler
            match cbindgen::generate(crate_dir) {
                Ok(bindings) => bindings.write_to_file(
                    [working_dir, "bindings.h".to_string()]
                        .iter()
                        .collect::<PathBuf>(),
                ),
                Err(cbindgen::Error::ParseSyntaxError { .. }) => return,
                Err(err) => panic!("{err:?}"),
            };
        }
        Err(_) => return,
    };
}
