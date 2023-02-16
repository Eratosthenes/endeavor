use std::{
    fs,
    path::{Path, PathBuf},
};

use diesel::{
    self,
    prelude::*,
    r2d2::{self, ConnectionManager},
    SqliteConnection,
};
use diesel_migrations::{embed_migrations, EmbeddedMigrations, MigrationHarness};
use gtk::{
    glib::{self, Object},
    prelude::*,
    subclass::prelude::*,
};
use once_cell::sync::Lazy;

pub use crate::{config, provider::prelude::*};

type Pool = r2d2::Pool<ConnectionManager<SqliteConnection>>;

static DB_PATH: Lazy<PathBuf> =
    Lazy::new(|| PathBuf::new().join(config::DATADIR).join("endeavour"));
const MIGRATIONS: EmbeddedMigrations = embed_migrations!("migrations/");

fn create_pool<P: AsRef<Path>>(path: P) -> anyhow::Result<Pool>
where
    P: Clone,
    PathBuf: From<P>,
{
    fs::create_dir_all(path.clone())?;
    let db_path = PathBuf::from(path).join("endeavour.db");
    if !db_path.exists() {
        fs::File::create(&db_path)?;
    }

    let manager = ConnectionManager::<SqliteConnection>::new(db_path.to_str().unwrap_or_default());
    let pool = r2d2::Pool::builder().build(manager)?;

    let mut db = pool.get()?;
    db.run_pending_migrations(MIGRATIONS)
        .expect("Failed to setup database");

    Ok(pool)
}

mod imp {
    use gtk::gio::{GioFuture, ThemedIcon};

    use super::*;
    use crate::{schema, task::Task, utils::Iso8601};

    pub struct LocalProvider {
        pool: Lazy<Pool>,
    }

    #[glib::object_subclass]
    impl ObjectSubclass for LocalProvider {
        const NAME: &'static str = "GtdLocalProvider";
        type Type = super::LocalProvider;
        type ParentType = Provider;

        fn new() -> Self {
            Self {
                pool: Lazy::new(|| {
                    create_pool(&*DB_PATH).expect("Failed to create connection pool")
                }),
            }
        }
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

    impl ProviderImpl for LocalProvider {
        fn create_task(&self, obj: &Provider, title: &str) -> PinnedFuture<Task> {
            let _self = self.obj().clone();
            let _title = title.to_string();

            Box::pin(GioFuture::new(obj, move |_, _, send| {
                let task = Task::default();
                task.set_title(_title);

                let mut connection = _self.imp().pool().get().expect("Expected a Connection");
                let fields = vec![(
                    schema::tasks::dsl::id.eq(task.id()),
                    schema::tasks::dsl::title.eq(task.title()),
                    schema::tasks::dsl::description.eq(task.description()),
                    schema::tasks::dsl::due_date.eq(task.due_date()),
                    schema::tasks::dsl::completed.eq(task.completed()),
                    schema::tasks::dsl::priority.eq(task.priority()),
                    schema::tasks::dsl::created.eq(task.created()),
                    schema::tasks::dsl::last_modified.eq(task.last_modified()),
                    schema::tasks::dsl::modification_count.eq(task.modification_count()),
                )];

                diesel::insert_into(schema::tasks::dsl::tasks)
                    .values(fields)
                    .execute(&mut connection)
                    .unwrap();

                send.resolve(Ok(task))
            }))
        }

        fn update_task(&self, obj: &Provider, task: &Task) -> PinnedFuture<()> {
            let _self = self.obj().clone();
            let _task = task.clone();
            Box::pin(GioFuture::new(obj, move |_, _, send| {
                let current_time = chrono::Utc::now().naive_utc().to_iso8601();
                let mut connection = _self.imp().pool().get().expect("Expected a Connection");

                _task.set_last_modified(current_time);
                _task.set_modification_count(_task.modification_count() + 1);

                // TODO: Search for the properties that actually need to be updated
                diesel::update(schema::tasks::dsl::tasks)
                    .filter(schema::tasks::dsl::id.eq(_task.id()))
                    .set((
                        schema::tasks::dsl::title.eq(_task.title()),
                        schema::tasks::dsl::description.eq(_task.description()),
                        schema::tasks::dsl::due_date.eq(_task.due_date()),
                        schema::tasks::dsl::completed.eq(_task.completed()),
                        schema::tasks::dsl::priority.eq(_task.priority()),
                        schema::tasks::dsl::last_modified.eq(_task.last_modified()),
                        schema::tasks::dsl::modification_count.eq(_task.modification_count()),
                    ))
                    .execute(&mut connection)
                    .unwrap();

                send.resolve(Ok(()))
            }))
        }

        fn remove_task(&self, obj: &Provider, task: &Task) -> PinnedFuture<()> {
            let _self = self.obj().clone();
            let _task = task.clone();
            Box::pin(GioFuture::new(obj, move |_, _, send| {
                let mut connection = _self.imp().pool().get().expect("Expected a Connection");

                diesel::delete(
                    schema::tasks::dsl::tasks.filter(schema::tasks::dsl::id.eq(_task.id())),
                )
                .execute(&mut connection)
                .unwrap();

                send.resolve(Ok(()))
            }))
        }
    }

    impl LocalProvider {
        pub fn pool(&self) -> Pool {
            self.pool.clone()
        }
    }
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

#[cfg(test)]
mod tests {
    use std::{thread, time};

    use gtk::glib::MainLoop;

    use super::*;
    use crate::{schema, task::Task, utils::tests::run_in_main_loop};

    #[gtk::test]
    fn test_save_task() {
        let provider = LocalProvider::default();
        run_in_main_loop(move |main_loop| {
            provider.upcast::<Provider>().create_task_async(
                "Test Task",
                None,
                move |task, provider| {
                    let mut connection = provider
                        .clone()
                        .downcast::<LocalProvider>()
                        .unwrap()
                        .imp()
                        .pool()
                        .get()
                        .expect("Expected a Connection");

                    // Test that exactly 1 task with this data exists
                    let results = schema::tasks::dsl::tasks
                        .filter(schema::tasks::dsl::title.eq(task.title()))
                        .filter(schema::tasks::dsl::created.eq(task.created()))
                        .filter(schema::tasks::dsl::id.eq(task.id()))
                        .limit(1)
                        .load::<Task>(&mut connection)
                        .expect("Error loading Tasks");

                    test_remove_task(main_loop, provider, &task);

                    assert_eq!(results.len(), 1);
                },
            );
        });
    }

    #[gtk::test]
    fn test_update_task() {
        let provider = LocalProvider::default();
        run_in_main_loop(move |main_loop| {
            provider.upcast::<Provider>().create_task_async(
                "Test Task",
                None,
                move |task, provider| {
                    task.set_description("Test Description");

                    thread::sleep(time::Duration::from_secs(5));

                    let _task = task.clone();
                    provider.update_task_async(&task, None, move |_, provider| {
                        let mut connection = provider
                            .clone()
                            .downcast::<LocalProvider>()
                            .unwrap()
                            .imp()
                            .pool()
                            .get()
                            .expect("Expected a Connection");

                        // Test that exactly 1 task with this data exists
                        let results = schema::tasks::dsl::tasks
                            .filter(schema::tasks::dsl::description.eq(_task.description()))
                            .filter(schema::tasks::dsl::modification_count.eq(1))
                            .filter(schema::tasks::dsl::id.eq(_task.id()))
                            .limit(1)
                            .load::<Task>(&mut connection)
                            .expect("Error loading Tasks");

                        test_remove_task(main_loop, provider, &_task);

                        assert_eq!(results.len(), 1);
                        assert_eq!(_task.modification_count(), 1);
                    });
                },
            );
        });
    }

    fn test_remove_task(main_loop: MainLoop, provider: &Provider, task: &Task) {
        let _task = task.clone();
        let _loop = main_loop.clone();
        provider.remove_task_async(task, None, move |_, provider| {
            let mut connection = provider
                .clone()
                .downcast::<LocalProvider>()
                .unwrap()
                .imp()
                .pool()
                .get()
                .expect("Expected a Connection");

            let results = schema::tasks::dsl::tasks
                .filter(schema::tasks::dsl::id.eq(_task.id()))
                .limit(1)
                .load::<Task>(&mut connection)
                .expect("Error loading Tasks");

            _loop.quit();

            assert_eq!(results.len(), 0);
        });
    }
}
