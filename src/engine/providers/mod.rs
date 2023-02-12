pub mod local;

use self::local::LocalProvider;
use crate::provider::prelude::*;

pub fn providers() -> Vec<Provider> {
    vec![LocalProvider::default().into()]
}
