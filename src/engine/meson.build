##########
# Config #
##########

config_rs = configuration_data()
config_rs.set('DATADIR', endeavour_datadir)

configure_file(
  input: 'config.rs.in',
  output: 'config.rs',
  configuration: config_rs
)

# Copy the config.rs output to the source directory.
run_command(
  'cp',
  meson.current_build_dir() / 'config.rs',
  meson.current_source_dir() / 'config.rs',
  check: true
)

##############
# Endeavour  #
##############

rust_target = 'debug'
rust_library = 'libendeavour.a'

cargo_options = [ '--manifest-path', meson.project_source_root() / 'Cargo.toml' ]
cargo_options += [ '--target-dir', meson.project_build_root() ]
cargo_env = [ 'CARGO_HOME=' + meson.project_build_root() / 'cargo-home' ]
cargo_env += [ 'BINDINGS_DIR=' + meson.current_build_dir() ]

cargo_build = custom_target(
  'cargo-build',
  build_by_default: true,
  build_always_stale: true,
  output: [rust_library, 'bindings.h'],
  console: true,
  command: [
    'env',
    cargo_env,
    cargo, 'build',
    cargo_options,
    '&&',
    'cp', rust_target / rust_library, '@OUTDIR@'
  ]
)

bindings_h = declare_dependency(sources: cargo_build[1])
endeavour_deps += bindings_h
