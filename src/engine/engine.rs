use gtk::{
    glib::{self, Object},
    subclass::prelude::*,
};

use crate::provider::prelude::*;

mod imp {
    use super::*;
    use crate::providers::providers;

    pub struct Engine {
        _providers: Vec<Provider>,
        // TODO: Add SQLite and CalDAV
    }

    impl Default for Engine {
        fn default() -> Self {
            Self {
                _providers: providers(),
            }
        }
    }

    #[glib::object_subclass]
    impl ObjectSubclass for Engine {
        const NAME: &'static str = "GtdEngine";
        type Type = super::Engine;
        type ParentType = glib::Object;
    }

    impl ObjectImpl for Engine {}
}

glib::wrapper! {
    pub struct Engine(ObjectSubclass<imp::Engine>);
}

impl Default for Engine {
    fn default() -> Self {
        Object::new::<Self>()
    }
}
