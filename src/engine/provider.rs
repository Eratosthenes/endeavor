use std::{future::Future, pin::Pin};

use gtk::{
    gio::{self, Cancellable, Icon},
    glib::{self, MainContext},
    prelude::*,
    subclass::prelude::*,
};

use crate::task::Task;

pub mod prelude {
    pub use super::{PinnedFuture, Provider, ProviderExt, ProviderImpl};
}

pub type PinnedFuture<T> = Pin<Box<dyn Future<Output = Result<T, anyhow::Error>> + 'static>>;

/// Provider-specific functions
pub trait ProviderImpl: ObjectImpl + 'static {
    /// Create a new task and save it to the provider's task storage.
    /// Returns a new GtdTask.
    fn create_task(&self, obj: &Provider, title: &str) -> PinnedFuture<Task> {
        self.parent_create_task(obj, title)
    }

    /// Updates an existing GtdTask
    /// This function handles updating the `last_modified` and
    /// `modification_count` properties, those properties should never be
    /// modified outside of this function.
    fn update_task(&self, obj: &Provider, task: &Task) -> PinnedFuture<()> {
        self.parent_update_task(obj, task)
    }

    /// Delete an existing GtdTask
    /// This only deletes the task from the backends, the UI
    /// should remove references to the task itself
    fn remove_task(&self, obj: &Provider, task: &Task) -> PinnedFuture<()> {
        self.parent_remove_task(obj, task)
    }
}

pub trait ProviderExt {
    fn create_task(&self, title: &str) -> PinnedFuture<Task>;
    fn update_task(&self, task: &Task) -> PinnedFuture<()>;
    fn remove_task(&self, task: &Task) -> PinnedFuture<()>;
}

pub trait ProviderImplExt: ObjectSubclass {
    fn parent_create_task(&self, obj: &Provider, title: &str) -> PinnedFuture<Task>;
    fn parent_update_task(&self, obj: &Provider, task: &Task) -> PinnedFuture<()>;
    fn parent_remove_task(&self, obj: &Provider, task: &Task) -> PinnedFuture<()>;
}

mod imp {
    use std::cell::RefCell;

    use gtk::{
        gio::{GioFuture, ThemedIcon},
        glib::{gobject_ffi::GObjectClass, ParamSpec, Properties, Value},
    };

    use super::*;

    type ProviderInstance = super::Provider;

    #[repr(C)]
    pub struct ProviderClass {
        pub parent_class: GObjectClass,

        pub create_task: fn(&ProviderInstance, title: &str) -> PinnedFuture<Task>,
        pub update_task: fn(&ProviderInstance, task: &Task) -> PinnedFuture<()>,
        pub remove_task: fn(&ProviderInstance, task: &Task) -> PinnedFuture<()>,
    }

    unsafe impl ClassStruct for ProviderClass {
        type Type = Provider;
    }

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

    fn create_task_default_trampoline(this: &ProviderInstance, title: &str) -> PinnedFuture<Task> {
        this.imp().create_task(this, title)
    }

    fn update_task_default_trampoline(this: &ProviderInstance, task: &Task) -> PinnedFuture<()> {
        this.imp().update_task(this, task)
    }

    fn remove_task_default_trampoline(this: &ProviderInstance, task: &Task) -> PinnedFuture<()> {
        this.imp().remove_task(this, task)
    }

    pub(super) fn provider_create_task(this: &ProviderInstance, title: &str) -> PinnedFuture<Task> {
        let klass = this.class();
        (klass.as_ref().create_task)(this, title)
    }

    pub(super) fn provider_update_task(this: &ProviderInstance, task: &Task) -> PinnedFuture<()> {
        let klass = this.class();
        (klass.as_ref().update_task)(this, task)
    }

    pub(super) fn provider_remove_task(this: &ProviderInstance, task: &Task) -> PinnedFuture<()> {
        let klass = this.class();
        (klass.as_ref().remove_task)(this, task)
    }

    #[glib::object_subclass]
    impl ObjectSubclass for Provider {
        const NAME: &'static str = "GtdProvider";
        type Type = super::Provider;
        type ParentType = glib::Object;
        type Class = ProviderClass;

        fn class_init(klass: &mut Self::Class) {
            klass.create_task = create_task_default_trampoline;
            klass.update_task = update_task_default_trampoline;
            klass.remove_task = remove_task_default_trampoline;
        }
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

    impl Provider {
        fn create_task(&self, obj: &super::Provider, _title: &str) -> PinnedFuture<Task> {
            Box::pin(GioFuture::new(
                obj,
                glib::clone!(@weak obj => move |_, _, send| {
                    let task = Task::default();
                    send.resolve(Ok(task))
                }),
            ))
        }

        fn update_task(&self, obj: &super::Provider, _task: &Task) -> PinnedFuture<()> {
            Box::pin(GioFuture::new(
                obj,
                glib::clone!(@weak obj => move |_, _, send| {
                    send.resolve(Ok(()))
                }),
            ))
        }

        fn remove_task(&self, obj: &super::Provider, _task: &Task) -> PinnedFuture<()> {
            Box::pin(GioFuture::new(
                obj,
                glib::clone!(@weak obj => move |_, _, send| {
                    send.resolve(Ok(()))
                }),
            ))
        }
    }
}

glib::wrapper! {
    pub struct Provider(ObjectSubclass<imp::Provider>);
}

impl Provider {
    pub fn create_task_async<Q: FnOnce(Task, &Provider) + 'static>(
        &self,
        title: &str,
        cancellable: Option<&Cancellable>,
        callback: Q,
    ) {
        let closure = move |task: gio::LocalTask<Task>, source_object: Option<&glib::Object>| {
            let value = task.propagate().unwrap();
            let source_object = source_object.unwrap().downcast_ref::<Provider>().unwrap();
            callback(value, source_object);
        };

        let task = unsafe {
            gio::LocalTask::new(
                Some(self.upcast_ref::<glib::Object>()),
                cancellable,
                closure,
            )
        };

        let _self = self.clone();
        let _title = title.to_string();
        MainContext::ref_thread_default().spawn_local(async move {
            let created_task = _self.create_task(&_title).await.unwrap();

            task.return_result(Ok(created_task));
        });
    }

    pub fn update_task_async<Q: FnOnce(bool, &Provider) + 'static>(
        &self,
        task: &Task,
        cancellable: Option<&Cancellable>,
        callback: Q,
    ) {
        let closure = move |task: gio::LocalTask<bool>, source_object: Option<&glib::Object>| {
            let value = task.propagate().unwrap();
            let source_object = source_object.unwrap().downcast_ref::<Provider>().unwrap();
            callback(value, source_object);
        };

        let gtask = unsafe {
            gio::LocalTask::new(
                Some(self.upcast_ref::<glib::Object>()),
                cancellable,
                closure,
            )
        };

        let _self = self.clone();
        let _task = task.clone();
        MainContext::ref_thread_default().spawn_local(async move {
            _self.update_task(&_task).await.unwrap();

            gtask.return_result(Ok(true));
        });
    }

    pub fn remove_task_async<Q: FnOnce(bool, &Provider) + 'static>(
        &self,
        task: &Task,
        cancellable: Option<&Cancellable>,
        callback: Q,
    ) {
        let closure = move |task: gio::LocalTask<bool>, source_object: Option<&glib::Object>| {
            let value = task.propagate().unwrap();
            let source_object = source_object.unwrap().downcast_ref::<Provider>().unwrap();
            callback(value, source_object);
        };

        let gtask = unsafe {
            gio::LocalTask::new(
                Some(self.upcast_ref::<glib::Object>()),
                cancellable,
                closure,
            )
        };

        let _self = self.clone();
        let _task = task.clone();
        MainContext::ref_thread_default().spawn_local(async move {
            _self.remove_task(&_task).await.unwrap();

            gtask.return_result(Ok(true));
        });
    }
}

impl<O: IsA<Provider>> ProviderExt for O {
    fn create_task(&self, title: &str) -> PinnedFuture<Task> {
        imp::provider_create_task(self.upcast_ref::<Provider>(), title)
    }
    fn update_task(&self, task: &Task) -> PinnedFuture<()> {
        imp::provider_update_task(self.upcast_ref::<Provider>(), task)
    }
    fn remove_task(&self, task: &Task) -> PinnedFuture<()> {
        imp::provider_remove_task(self.upcast_ref::<Provider>(), task)
    }
}

impl<T: ProviderImpl> ProviderImplExt for T {
    fn parent_create_task(&self, obj: &Provider, title: &str) -> PinnedFuture<Task> {
        unsafe {
            let data = Self::type_data();
            let parent_class = &*(data.as_ref().parent_class() as *mut imp::ProviderClass);
            (parent_class.create_task)(obj, title)
        }
    }
    fn parent_update_task(&self, obj: &Provider, task: &Task) -> PinnedFuture<()> {
        unsafe {
            let data = Self::type_data();
            let parent_class = &*(data.as_ref().parent_class() as *mut imp::ProviderClass);
            (parent_class.update_task)(obj, task)
        }
    }
    fn parent_remove_task(&self, obj: &Provider, task: &Task) -> PinnedFuture<()> {
        unsafe {
            let data = Self::type_data();
            let parent_class = &*(data.as_ref().parent_class() as *mut imp::ProviderClass);
            (parent_class.remove_task)(obj, task)
        }
    }
}

unsafe impl<T: ProviderImpl> IsSubclassable<T> for Provider {
    fn class_init(class: &mut glib::Class<Self>) {
        Self::parent_class_init::<T>(class.upcast_ref_mut());

        let klass = class.as_mut();
        klass.create_task = create_task_trampoline::<T>;
        klass.update_task = update_task_trampoline::<T>;
        klass.remove_task = remove_task_trampoline::<T>;
    }
}

fn create_task_trampoline<T>(this: &Provider, title: &str) -> PinnedFuture<Task>
where
    T: ObjectSubclass + ProviderImpl,
{
    let imp = this.dynamic_cast_ref::<T::Type>().unwrap().imp();
    imp.create_task(this, title)
}

fn update_task_trampoline<T>(this: &Provider, task: &Task) -> PinnedFuture<()>
where
    T: ObjectSubclass + ProviderImpl,
{
    let imp = this.dynamic_cast_ref::<T::Type>().unwrap().imp();
    imp.update_task(this, task)
}

fn remove_task_trampoline<T>(this: &Provider, task: &Task) -> PinnedFuture<()>
where
    T: ObjectSubclass + ProviderImpl,
{
    let imp = this.dynamic_cast_ref::<T::Type>().unwrap().imp();
    imp.remove_task(this, task)
}
