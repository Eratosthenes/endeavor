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
    use gtk::glib::{ParamSpec, ParamSpecBoolean, ParamSpecInt, ParamSpecString, Value};
    use once_cell::sync::Lazy;

    use super::*;

    /// A representation of a Task.
    /// Tasks are based off the iCal VTODO component,
    /// defined in RFC 5545, section 3.6.2
    #[derive(Default)]
    pub struct Task {
        // summary, RFC 5545, 3.8.1.12
        pub title: RefCell<String>,
        // description, RFC 5545, 3.8.1.5
        pub description: RefCell<String>,
        // due, RFC 5545, 3.8.2.3
        pub due_date: Cell<NaiveDateTime>,
        // completed, RFC 5545, 3.8.2.1
        pub completed: Cell<bool>,
        // priority, RFC 5545, 3.8.1.9
        pub priority: Cell<i32>,
        // created, RFC 5545, 3.8.7.1
        pub created: Cell<NaiveDateTime>,
        // last-modified, RFC 5545, 3.8.7.3
        // dtstamp, RFC 5545, 3.8.7.3 (No METHOD Property)
        pub last_modified: Cell<NaiveDateTime>,
        // sequence, RFC 5545, 3.8.7.4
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
            static PROPS: Lazy<Vec<ParamSpec>> = Lazy::new(|| {
                vec![
                    ParamSpecString::builder("title").build(),
                    ParamSpecString::builder("description").build(),
                    // We're going to pass the ISO 8601 string around instead
                    ParamSpecString::builder("due-date").build(),
                    ParamSpecBoolean::builder("completed").build(),
                    ParamSpecInt::builder("priority").build(),
                    ParamSpecString::builder("created").build(),
                    ParamSpecString::builder("last-modified").build(),
                    ParamSpecInt::builder("modification-count").build(),
                ]
            });
            PROPS.as_ref()
        }

        fn set_property(&self, _id: usize, value: &Value, pspec: &ParamSpec) {
            match pspec.name() {
                "title" => {
                    self.title.replace(
                        value
                            .get::<String>()
                            .expect("The value needs to be of type `String`"),
                    );
                }
                "description" => {
                    self.description.replace(
                        value
                            .get::<String>()
                            .expect("The value needs to be of type `String`"),
                    );
                }
                "due-date" => {
                    let dt = value
                        .get::<String>()
                        .expect("The value needs to be of type `String`");
                    self.due_date.replace(
                        NaiveDateTime::parse_from_iso8601(&dt)
                            .expect("The value needs to be in a format recognizable by ISO8601"),
                    );
                }
                "completed" => {
                    self.completed.replace(
                        value
                            .get::<bool>()
                            .expect("The value needs to be of type `bool`"),
                    );
                }
                "priority" => {
                    self.priority.replace(
                        value
                            .get::<i32>()
                            .expect("The value needs to be of type `i32`"),
                    );
                }
                "created" => {
                    let dt = value
                        .get::<String>()
                        .expect("The value needs to be of type `String`");
                    self.created.replace(
                        NaiveDateTime::parse_from_iso8601(&dt)
                            .expect("The value needs to be in a format recognizable by ISO8601"),
                    );
                }
                "last-modified" => {
                    let dt = value
                        .get::<String>()
                        .expect("The value needs to be of type `String`");
                    self.last_modified.replace(
                        NaiveDateTime::parse_from_iso8601(&dt)
                            .expect("The value needs to be in a format recognizable by ISO8601"),
                    );
                }
                "modification-count" => {
                    self.modification_count.replace(
                        value
                            .get::<i32>()
                            .expect("The value needs to be of type `i32`"),
                    );
                }
                _ => unimplemented!(),
            }
        }

        fn property(&self, _id: usize, pspec: &ParamSpec) -> Value {
            match pspec.name() {
                "title" => self.title.borrow().to_value(),
                "description" => self.description.borrow().to_value(),
                "due-date" => self.due_date.get().to_iso8601().to_value(),
                "completed" => self.completed.get().to_value(),
                "priority" => self.priority.get().to_value(),
                "created" => self.created.get().to_iso8601().to_value(),
                "last-modified" => self.last_modified.get().to_iso8601().to_value(),
                "modification-count" => self.modification_count.get().to_value(),
                _ => unimplemented!(),
            }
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
        Object::new::<Self>(&[])
    }

    /// Create a UID for the Task.
    /// The UID is based off RFC 5545, 3.8.4.7,
    /// and is generated based off the Creation Date
    /// as well as the App Name
    pub fn id(&self) -> String {
        let date = self.imp().created.get().to_iso8601();

        format!("{date}@ENDEAVOUR")
    }
}
