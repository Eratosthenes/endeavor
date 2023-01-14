use gtk::{
    glib::{self, Object},
    subclass::prelude::*,
};

mod imp {
    use super::*;

    #[derive(Default)]
    pub struct Engine {
        // TODO: Add list of Providers
        // TODO: Add SQLite and CalDAV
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
        Object::new::<Self>(&[])
    }
}
