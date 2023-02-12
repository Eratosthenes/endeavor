use gtk::{
    glib::{self, Object},
    prelude::*,
    subclass::prelude::*,
};

use crate::provider::prelude::*;

mod imp {
    use gtk::gio::ThemedIcon;

    use super::*;

    #[derive(Default)]
    pub struct LocalProvider {}

    #[glib::object_subclass]
    impl ObjectSubclass for LocalProvider {
        const NAME: &'static str = "GtdLocalProvider";
        type Type = super::LocalProvider;
        type ParentType = Provider;
    }

    impl ObjectImpl for LocalProvider {
        fn constructed(&self) {
            let _self: Provider = self.obj().clone().upcast();

            _self.set_id("local");
            _self.set_name("On This Computer");
            _self.set_description("Local");
            _self.set_icon(ThemedIcon::new("computer-symbolic"));
        }
    }
    impl ProviderImpl for LocalProvider {}
}

glib::wrapper! {
    pub struct LocalProvider(ObjectSubclass<imp::LocalProvider>)
        @extends Provider;
}

impl Default for LocalProvider {
    fn default() -> Self {
        Object::new::<Self>()
    }
}
