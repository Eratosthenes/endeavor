sources = []

##########
# Config #
##########

configure_file(output: 'config.h', configuration: config_h)

vcs_tag = vcs_tag(
       command: ['git', 'rev-parse', '--short', 'HEAD'],
	 input: configure_file(
	   input: 'gtd-vcs.h.in',
  	   output: 'gtd-vcs.h.in',
	   configuration: {'VERSION': meson.project_version()}
    	 ),
         output: 'gtd-vcs.h',
 replace_string: '%VCS_TAG%'
)

vcs_identifier_h = declare_dependency(sources: vcs_tag)

endeavour_deps += vcs_identifier_h

################
# Header files #
################

incs = include_directories(
  'core',
  'engine',
  'gui',
  'models',
)

###########
# Subdirs #
###########

subdir('appdata')
subdir('gui')

################
# Source files #
################

sources += files(
  'core/gtd-clock.c',
  'core/gtd-log.c',
  'core/gtd-manager.c',
  'core/gtd-notification.c',
  'core/gtd-object.c',
  'core/gtd-provider.c',
  'core/gtd-task.c',
  'core/gtd-task-list.c',
  'core/gtd-utils.c',
  'engine/e-source-endeavour.c',
  'engine/gtd-engine.c',
  'engine/gtd-provider-eds.c',
  'engine/gtd-provider-goa.c',
  'engine/gtd-provider-local.c',
  'engine/gtd-task-eds.c',
  'engine/gtd-task-list-eds.c',
  'gui/gtd-application.c',
  'gui/gtd-color-button.c',
  'gui/gtd-edit-pane.c',
  'gui/gtd-markdown-renderer.c',
  'gui/gtd-max-size-layout.c',
  'gui/gtd-new-task-row.c',
  'gui/gtd-panel.c',
  'gui/gtd-panel-all-tasks.c',
  'gui/gtd-panel-inbox.c',
  'gui/gtd-panel-next-week.c',
  'gui/gtd-panel-task-list.c',
  'gui/gtd-panel-today.c',
  'gui/gtd-provider-popover.c',
  'gui/gtd-provider-row.c',
  'gui/gtd-provider-selector.c',
  'gui/gtd-sidebar.c',
  'gui/gtd-sidebar-list-row.c',
  'gui/gtd-sidebar-panel-row.c',
  'gui/gtd-sidebar-provider-row.c',
  'gui/gtd-star-widget.c',
  'gui/gtd-task-list-popover.c',
  'gui/gtd-task-list-view.c',
  'gui/gtd-task-row.c',
  'gui/gtd-window.c',
  'models/gtd-list-store.c',
  'models/gtd-task-list-view-model.c',
  'models/gtd-task-model.c',
  'main.c'
)

#############
# Resources #
#############

sources += compile_schemas

sources += gnome.compile_resources(
  'gtd-resources',
  'todo.gresource.xml',
  c_name: 'todo',
  export: true,
)

sources += gnome.compile_resources(
  'gtd-icon-resources',
  join_paths(icons_dir, 'icons.gresource.xml'),
    source_dir: [ icons_dir ],
        c_name: 'todo_icons',
        export: true,
)

cflags = [
  '-DPACKAGE_DATA_DIR="@0@"'.format(endeavour_pkgdatadir),
  '-DPACKAGE_LIB_DIR="@0@"'.format(endeavour_pkglibdir),
  '-DPACKAGE_LOCALE_DIR="@0@"'.format(endeavour_localedir),
  '-DPACKAGE_SRC_DIR="@0@"'.format(meson.current_source_dir()),
  '-DUI_DATA_DIR="@0@"'.format(join_paths(endeavour_pkgdatadir, 'style'))
]

ldflags = [ '-Wl,--export-dynamic' ]

##############
# Endeavour #
##############

executable(
  meson.project_name(),
               sources,
  include_directories: incs,
         dependencies: [ vcs_identifier_h, endeavour_deps ],
               c_args: cflags,
            link_args: ldflags,
              install: true,
          install_dir: endeavour_bindir
)
