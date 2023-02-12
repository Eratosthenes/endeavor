use async_trait::async_trait;
use gtk::{gio::Icon, glib, prelude::*, subclass::prelude::*};

use crate::task::Task;

pub mod prelude {
    pub use super::{Provider, ProviderImpl};
}

/// Provider-specific functions
#[async_trait]
pub trait ProviderImpl: ObjectImpl {
    /// Create a new task and save it to the provider's task storage.
    /// Returns a new GtdTask.
    async fn create_task(&self, title: &str) -> anyhow::Result<Task>;

    /// Updates an existing GtdTask
    /// This function handles updating the `last_modified` and
    /// `modification_count` properties, those properties should never be
    /// modified outside of this function.
    async fn update_task(&self, task: &Task) -> anyhow::Result<bool>;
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
    }

    impl Default for Provider {
        fn default() -> Self {
            Self {
                id: RefCell::new(String::new()),
                name: RefCell::new(String::new()),
                description: RefCell::new(String::new()),
                // TODO check this is appropriate
                icon: RefCell::new(ThemedIcon::new("applications-internet").upcast::<Icon>()),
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

impl Provider {}

unsafe impl<T: ProviderImpl> IsSubclassable<T> for Provider {}
