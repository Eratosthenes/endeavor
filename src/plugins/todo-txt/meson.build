plugins_ldflags += ['-Wl,--undefined=todo_txt_plugin_register_types']

plugins_sources += files(
  'gtd-plugin-todo-txt.c',
  'gtd-provider-todo-txt.c',
  'gtd-todo-txt-parser.c',
  'todo-txt-plugin.c',
)

plugins_sources += gnome.compile_resources(
  'todo-txt-resources',
  'todo-txt.gresource.xml',
  c_name: 'todo_txt_plugin',
)
