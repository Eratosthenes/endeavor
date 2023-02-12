use gtk::{
    gio::Icon,
    glib::{self, Object},
    prelude::*,
    subclass::prelude::*,
};

/// Provider-specific functions
pub trait ProviderImpl {
    // TODO: Add actual functions here (stuff like modifying tasks and related)
}

mod imp {
    use std::cell::RefCell;

    use gtk::{
        gio::ThemedIcon,
        glib::{ParamSpec, Properties, Value},
    };

    use super::*;

    #[derive(Properties)]
    #[properties(wrapper_type = super::Provider)]
    pub struct Provider {
        #[property(get, set)]
        pub id: RefCell<String>,
        #[property(get, set)]
        pub name: RefCell<String>,
        #[property(get, set)]
        pub description: RefCell<String>,
        #[property(get, set)]
        pub icon: RefCell<Icon>,
        // Private handler for a Provider
        pub handler: Option<Box<dyn ProviderImpl>>,
    }

    impl Default for Provider {
        fn default() -> Self {
            Self {
                id: RefCell::new(String::new()),
                name: RefCell::new(String::new()),
                description: RefCell::new(String::new()),
                // TODO check this is appropriate
                icon: RefCell::new(ThemedIcon::new("applications-internet").upcast::<Icon>()),
                handler: None,
            }
        }
    }

    #[glib::object_subclass]
    impl ObjectSubclass for Provider {
        const NAME: &'static str = "GtdProvider";
        type Type = super::Provider;
        type ParentType = glib::Object;
    }

    impl ObjectImpl for Provider {
        fn properties() -> &'static [ParamSpec] {
            Self::derived_properties()
        }

        fn set_property(&self, id: usize, value: &Value, pspec: &ParamSpec) {
            Self::derived_set_property(self, id, value, pspec)
        }

        fn property(&self, id: usize, pspec: &ParamSpec) -> Value {
            Self::derived_property(self, id, pspec)
        }
    }
}

glib::wrapper! {
    pub struct Provider(ObjectSubclass<imp::Provider>);
}

impl Provider {
    #![allow(clippy::new_without_default)]

    /// Create a new Provider
    pub fn new() -> Self {
        Object::new::<Self>()
    }
}
