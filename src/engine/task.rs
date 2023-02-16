use chrono::NaiveDateTime;
use diesel::{sqlite::Sqlite, Queryable};
use gtk::{
    glib::{self, Object},
    prelude::*,
    subclass::prelude::*,
};
use rand::{
    distributions::{Alphanumeric, DistString},
    prelude::*,
};

use crate::{schema, utils::Iso8601};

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
        // uid, RFC 5545, 3.8.4.7
        #[property(get, set, construct_only)]
        pub id: RefCell<String>,
        // summary, RFC 5545, 3.8.1.12
        #[property(get, set)]
        pub title: RefCell<Option<String>>,
        // description, RFC 5545, 3.8.1.5
        #[property(get, set)]
        pub description: RefCell<Option<String>>,
        // due, RFC 5545, 3.8.2.3
        #[property(get = Self::due_date, set = Self::set_due_date, type = Option<String>)]
        pub due_date: Cell<Option<NaiveDateTime>>,
        // completed, RFC 5545, 3.8.2.1
        #[property(get = Self::completed, set = Self::set_completed, type = Option<String>)]
        pub completed: Cell<Option<NaiveDateTime>>,
        // priority, RFC 5545, 3.8.1.9
        #[property(get, set, default = 9, minimum = 1, maximum = 9, construct)]
        pub priority: Cell<i32>,
        // created, RFC 5545, 3.8.7.1
        #[property(get = Self::created, set = Self::set_created, type = String, construct_only)]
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
        fn due_date(&self) -> Option<String> {
            self.due_date.get().map(|s| s.to_iso8601())
        }

        fn set_due_date(&self, value: Option<String>) {
            self.due_date.replace(value.map(|v| {
                NaiveDateTime::parse_from_iso8601(&v)
                    .expect("The value needs to be in a format recognizable by ISO8601")
            }));
        }

        fn completed(&self) -> Option<String> {
            self.completed.get().map(|s| s.to_iso8601())
        }

        fn set_completed(&self, value: Option<String>) {
            self.completed.replace(value.map(|v| {
                NaiveDateTime::parse_from_iso8601(&v)
                    .expect("The value needs to be in a format recognizable by ISO8601")
            }));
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

impl Default for Task {
    /// Create a new Task
    /// The `created`, `last-modified`, and `modification-count` properties
    /// are preset using this method and do not need to be set again. Use `new`
    /// to create a Task with no defaults
    fn default() -> Self {
        let current_time = chrono::Utc::now().naive_utc().to_iso8601();
        Object::builder()
            .property("id", Task::generate_id(current_time.clone()))
            .property("created", current_time.clone())
            .property("last-modified", current_time)
            .property("modification-count", 0)
            .build()
    }
}

impl Task {
    #![allow(clippy::too_many_arguments)]

    /// Create a new Task with values from a database
    pub fn new(
        id: String,
        title: Option<String>,
        description: Option<String>,
        due_date: Option<NaiveDateTime>,
        completed: Option<NaiveDateTime>,
        priority: Option<i32>,
        created: NaiveDateTime,
        last_modified: NaiveDateTime,
        modification_count: i32,
    ) -> Self {
        Object::builder()
            .property("id", id)
            .property("title", title)
            .property("description", description)
            .property("due-date", due_date.map(|s| s.to_iso8601()))
            .property("completed", completed.map(|s| s.to_iso8601()))
            .property("priority", priority.unwrap_or(9))
            .property("created", created.to_iso8601())
            .property("last-modified", last_modified.to_iso8601())
            .property("modification-count", modification_count)
            .build()
    }

    /// Create a UID for the Task.
    /// The UID is based off RFC 5545, 3.8.4.7,
    /// and is generated based off the Creation Date
    /// as well as the App Name
    pub fn generate_id(created: String) -> String {
        let unique_id: String = Alphanumeric.sample_string(&mut thread_rng(), 12);
        format!("{created}-{unique_id}@ENDEAVOUR")
    }
}

impl Queryable<schema::tasks::SqlType, Sqlite> for Task {
    type Row = (
        String,         // id
        Option<String>, // title
        Option<String>, // description
        Option<String>, // due_date
        Option<String>, // completed
        Option<i32>,    // priority
        String,         // created
        String,         // last_modified
        i32,            // modification_count
        Option<i32>,    // list
    );

    fn build(row: Self::Row) -> diesel::deserialize::Result<Self> {
        Ok(Self::new(
            row.0,
            row.1,
            row.2,
            row.3
                .map(|s| NaiveDateTime::parse_from_iso8601(&s).expect("Expected NaiveDateTime")),
            row.4
                .map(|s| NaiveDateTime::parse_from_iso8601(&s).expect("Expected NaiveDateTime")),
            row.5,
            NaiveDateTime::parse_from_iso8601(&row.6).expect("Expected NaiveDateTime"),
            NaiveDateTime::parse_from_iso8601(&row.7).expect("Expected NaiveDateTime"),
            row.8,
        ))
    }
}

unsafe impl Sync for Task {}
unsafe impl Send for Task {}

#[cfg(test)]
mod tests {
    use super::Task;

    #[test]
    fn test_priority_setting() {
        let task = Task::default();
        assert_eq!(task.priority(), 9);
        task.set_priority(5);
        assert_eq!(task.priority(), 5);
    }

    #[test]
    #[should_panic]
    fn test_priority_setting_low() {
        let task = Task::default();
        task.set_priority(0);
    }

    #[test]
    #[should_panic]
    fn test_priority_setting_high() {
        let task = Task::default();
        task.set_priority(10);
    }
}
