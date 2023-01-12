sources = []

#######
# VCS #
#######

configure_file(output: 'config.h', configuration: config_h)

vcs_tag = vcs_tag(
     input: 'gtd-vcs.h.in',
    output: 'gtd-vcs.h'
)

vcs_identifier_h = declare_dependency(sources: vcs_tag)

endeavour_deps += vcs_identifier_h

#########
# Enums #
#########

enum_headers = files(
  join_paths('animation', 'gtd-animation-enums.h'),
)

enum_types = 'gtd-enum-types'

gtd_enum_types = gnome.mkenums(
  enum_types,
     sources: enum_headers,
  c_template: enum_types + '.c.template',
  h_template: enum_types + '.h.template'
)

sources += gtd_enum_types

###########
# Plugins #
###########

incs = include_directories(
  'animation',
  'core',
  'engine',
  'gui',
  'models',
)

###########
# Subdirs #
###########

subdir('gui')

################
# Header files #
################

headers = files(
  'animation/gtd-animatable.h',
  'animation/gtd-animation-utils.h',
  'animation/gtd-easing.h',
  'animation/gtd-interval.h',
  'animation/gtd-keyframe-transition.h',
  'animation/gtd-property-transition.h',
  'animation/gtd-timeline.h',
  'animation/gtd-transition.h',
  'core/gtd-activatable.h',
  'core/gtd-clock.h',
  'core/gtd-manager.h',
  'core/gtd-notification.h',
  'core/gtd-object.h',
  'core/gtd-provider.h',
  'core/gtd-task.h',
  'core/gtd-task-list.h',
  'core/gtd-utils.h',
  'engine/e-source-endeavour.h',
  'engine/gtd-engine.h',
  'engine/gtd-provider-eds.h',
  'engine/gtd-provider-goa.h',
  'engine/gtd-provider-local.h',
  'engine/gtd-task-eds.h',
  'engine/gtd-task-list-eds.h',
  'gui/gtd-bin-layout.h',
  'gui/gtd-max-size-layout.h',
  'gui/gtd-menu-button.h',
  'gui/gtd-panel.h',
  'gui/gtd-panel-all-tasks.h',
  'gui/gtd-panel-inbox.h',
  'gui/gtd-panel-next-week.h',
  'gui/gtd-panel-task-list.h',
  'gui/gtd-panel-today.h',
  'gui/gtd-provider-popover.h',
  'gui/gtd-sidebar.h',
  'gui/gtd-sidebar-list-row.h',
  'gui/gtd-sidebar-panel-row.h',
  'gui/gtd-sidebar-provider-row.h',
  'gui/gtd-star-widget.h',
  'gui/gtd-task-lists-workspace.h',
  'gui/gtd-task-list-view.h',
  'gui/gtd-widget.h',
  'gui/gtd-window.h',
  'gui/gtd-workspace.h',
  'models/gtd-list-model-filter.h',
  'models/gtd-list-store.h',
  'gtd-types.h',
  'endeavour.h'
)

install_headers(headers, subdir: meson.project_name())


################
# Source files #
################

sources += files(
  'animation/gtd-animatable.c',
  'animation/gtd-animation-utils.c',
  'animation/gtd-easing.c',
  'animation/gtd-interval.c',
  'animation/gtd-keyframe-transition.c',
  'animation/gtd-property-transition.c',
  'animation/gtd-timeline.c',
  'animation/gtd-transition.c',
  'core/gtd-activatable.c',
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
  'gui/gtd-bin-layout.c',
  'gui/gtd-panel.c',
  'gui/gtd-panel-all-tasks.c',
  'gui/gtd-panel-inbox.c',
  'gui/gtd-panel-next-week.c',
  'gui/gtd-panel-task-list.c',
  'gui/gtd-panel-today.c',
  'gui/gtd-workspace.c',
  'gui/gtd-provider-popover.c',
  'gui/gtd-provider-row.c',
  'gui/gtd-provider-selector.c',
  'gui/gtd-sidebar.c',
  'gui/gtd-sidebar-list-row.c',
  'gui/gtd-sidebar-panel-row.c',
  'gui/gtd-sidebar-provider-row.c',
  'gui/gtd-edit-pane.c',
  'gui/gtd-markdown-renderer.c',
  'gui/gtd-new-task-row.c',
  'gui/gtd-task-list-popover.c',
  'gui/gtd-task-lists-workspace.c',
  'gui/gtd-task-list-view.c',
  'gui/gtd-task-row.c',
  'gui/gtd-color-button.c',
  'gui/gtd-menu-button.c',
  'gui/gtd-star-widget.c',
  'gui/gtd-application.c',
  'gui/gtd-initial-setup-window.c',
  'gui/gtd-max-size-layout.c',
  'gui/gtd-widget.c',
  'gui/gtd-window.c',
  'models/gtd-list-model-filter.c',
  'models/gtd-list-model-sort.c',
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


#########
# Debug #
#########

debug_conf = configuration_data()
debug_conf.set10('ENABLE_TRACING', endeavour_tracing)


sources += configure_file(
          input: 'gtd-debug.h.in',
         output: 'gtd-debug.h',
  configuration: debug_conf,
)


##############
# endeavour #
##############

endeavour = executable(
  meson.project_name(),
               sources,
  include_directories: incs,
         dependencies: [ vcs_identifier_h, endeavour_deps ],
               c_args: cflags,
            link_args: ldflags,
              install: true,
          install_dir: endeavour_bindir
)

libgtd = shared_library(
                'gtd',
              sources: sources,
              version: libversion,
            soversion: soversion,
  include_directories: incs,
         dependencies: endeavour_deps,
               c_args: cflags
)
