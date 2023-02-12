use gtk::{
    glib::{self, Object},
    prelude::*,
    subclass::prelude::*,
};

use crate::utils::Iso8601;

/// The task's priority.
/// For more details please view RFC 5545, section 3.8.1.9
#[derive(Default)]
pub enum TaskPriority {
    #[default]
    LOW = 9, // 6-9
    MEDIUM = 5, // 5
    HIGH = 1,   // 1-4
}

/// Converts an i32 to a TaskPriority.
/// This only works for values between 1-9.
impl From<i32> for TaskPriority {
    fn from(value: i32) -> Self {
        match value {
            1 | 2 | 3 | 4 => Self::HIGH,
            5 => Self::MEDIUM,
            6 | 7 | 8 | 9 => Self::LOW,
            _ => unimplemented!(),
        }
    }
}

mod imp {
    use std::cell::{Cell, RefCell};

    use chrono::NaiveDateTime;
    use gtk::glib::{ParamSpec, Properties, Value};

    use super::*;

    /// A representation of a Task.
    /// Tasks are based off the iCal VTODO component,
    /// defined in RFC 5545, section 3.6.2
    #[derive(Properties, Default)]
    #[properties(wrapper_type = super::Task)]
    pub struct Task {
        // summary, RFC 5545, 3.8.1.12
        #[property(get, set)]
        pub title: RefCell<String>,
        // description, RFC 5545, 3.8.1.5
        #[property(get, set)]
        pub description: RefCell<String>,
        // due, RFC 5545, 3.8.2.3
        #[property(get = Self::due_date, set = Self::set_due_date, type = String)]
        pub due_date: Cell<NaiveDateTime>,
        // completed, RFC 5545, 3.8.2.1
        #[property(get = Self::completed, set = Self::set_completed, type = String)]
        pub completed: Cell<NaiveDateTime>,
        // priority, RFC 5545, 3.8.1.9
        #[property(get, set)]
        pub priority: Cell<i32>,
        // created, RFC 5545, 3.8.7.1
        #[property(get = Self::created, set = Self::set_created, type = String)]
        pub created: Cell<NaiveDateTime>,
        // last-modified, RFC 5545, 3.8.7.3
        // dtstamp, RFC 5545, 3.8.7.2 (No METHOD Property)
        #[property(get = Self::last_modified, set = Self::set_last_modified, type = String)]
        pub last_modified: Cell<NaiveDateTime>,
        // sequence, RFC 5545, 3.8.7.4
        #[property(get, set)]
        pub modification_count: Cell<i32>,
    }

    #[glib::object_subclass]
    impl ObjectSubclass for Task {
        const NAME: &'static str = "GtdTask";
        type Type = super::Task;
        type ParentType = glib::Object;
    }

    impl ObjectImpl for Task {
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

    impl Task {
        fn due_date(&self) -> String {
            self.due_date.get().to_iso8601()
        }

        fn set_due_date(&self, value: String) {
            self.due_date.replace(
                NaiveDateTime::parse_from_iso8601(&value)
                    .expect("The value needs to be in a format recognizable by ISO8601"),
            );
        }

        fn completed(&self) -> String {
            self.completed.get().to_iso8601()
        }

        fn set_completed(&self, value: String) {
            self.completed.replace(
                NaiveDateTime::parse_from_iso8601(&value)
                    .expect("The value needs to be in a format recognizable by ISO8601"),
            );
        }

        fn created(&self) -> String {
            self.created.get().to_iso8601()
        }

        fn set_created(&self, value: String) {
            self.created.replace(
                NaiveDateTime::parse_from_iso8601(&value)
                    .expect("The value needs to be in a format recognizable by ISO8601"),
            );
        }

        fn last_modified(&self) -> String {
            self.last_modified.get().to_iso8601()
        }

        fn set_last_modified(&self, value: String) {
            self.last_modified.replace(
                NaiveDateTime::parse_from_iso8601(&value)
                    .expect("The value needs to be in a format recognizable by ISO8601"),
            );
        }
    }
}

glib::wrapper! {
    pub struct Task(ObjectSubclass<imp::Task>);
}

impl Task {
    #![allow(clippy::new_without_default)]

    /// Create a new Task
    pub fn new() -> Self {
        Object::new::<Self>()
    }

    /// Create a UID for the Task.
    /// The UID is based off RFC 5545, 3.8.4.7,
    /// and is generated based off the Creation Date
    /// as well as the App Name
    pub fn id(&self) -> String {
        let date = self.created();

        format!("{date}@ENDEAVOUR")
    }
}
