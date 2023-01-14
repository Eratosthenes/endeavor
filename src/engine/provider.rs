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
        glib::{ParamSpec, ParamSpecObject, ParamSpecString, Value},
    };
    use once_cell::sync::Lazy;

    use super::*;

    pub struct Provider {
        pub id: RefCell<String>,
        pub name: RefCell<String>,
        pub description: RefCell<String>,
        pub icon: RefCell<Icon>,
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
            static PROPS: Lazy<Vec<ParamSpec>> = Lazy::new(|| {
                vec![
                    ParamSpecString::builder("id").build(),
                    ParamSpecString::builder("name").build(),
                    ParamSpecString::builder("description").build(),
                    ParamSpecObject::builder::<Icon>("icon").build(),
                ]
            });
            PROPS.as_ref()
        }

        fn set_property(&self, _id: usize, value: &Value, pspec: &ParamSpec) {
            match pspec.name() {
                "id" => {
                    let id = value
                        .get()
                        .expect("The value needs to be of type `String`.");
                    self.id.replace(id);
                }
                "name" => {
                    let name = value
                        .get()
                        .expect("The value needs to be of type `String`.");
                    self.name.replace(name);
                }
                "description" => {
                    let desc = value
                        .get()
                        .expect("The value needs to be of type `String`.");
                    self.description.replace(desc);
                }
                "icon" => {
                    let icon = value.get().expect("The value needs to be of type `GIcon`.");
                    self.icon.replace(icon);
                }
                _ => unimplemented!(),
            }
        }

        fn property(&self, _id: usize, pspec: &ParamSpec) -> Value {
            match pspec.name() {
                "id" => self.id.borrow().to_value(),
                "name" => self.name.borrow().to_value(),
                "description" => self.description.borrow().to_value(),
                "icon" => self.icon.borrow().to_value(),
                _ => unimplemented!(),
            }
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
        Object::new::<Self>(&[])
    }
}
