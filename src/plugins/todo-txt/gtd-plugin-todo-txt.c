/* gtd-plugin-todo-txt.c
 *
 * Copyright (C) 2022 Jamie Murphy <hello@itsjamie.dev>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#define G_LOG_DOMAIN "GtdPluginTodoTxt"

#include "gtd-debug.h"
#include "gtd-plugin-todo-txt.h"
#include "gtd-provider-todo-txt.h"

#include <glib/gi18n.h>
#include <glib-object.h>

/**
 * The #GtdPluginTodoTxt is a class that loads the
 * #GtdImportExportProvider for Todo.txt support.
 */

struct _GtdPluginTodoTxt
{
  GObject             parent;

  GtkWidget          *preferences_box;
  GtkWidget          *preferences; 
};

enum
{
  PROP_0,
  PROP_PREFERENCES_PANEL,
  LAST_PROP
};

static void          gtd_activatable_iface_init                  (GtdActivatableInterface  *iface);

G_DEFINE_TYPE_WITH_CODE (GtdPluginTodoTxt, gtd_plugin_todo_txt, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (GTD_TYPE_ACTIVATABLE, gtd_activatable_iface_init))

/*
 *  GtdActivatable interface implementation
 */

static void
gtd_plugin_todo_txt_activate (GtdActivatable *activatable)
{
  ;
}

static void
gtd_plugin_todo_txt_deactivate (GtdActivatable *activatable)
{
  ;
}

static GtkWidget*
gtd_plugin_todo_txt_get_preferences_panel (GtdActivatable *activatable)
{
  GtdPluginTodoTxt *plugin = GTD_PLUGIN_TODO_TXT (activatable);

  return plugin->preferences_box;

}

static void
gtd_activatable_iface_init (GtdActivatableInterface *iface)
{
  iface->activate = gtd_plugin_todo_txt_activate;
  iface->deactivate = gtd_plugin_todo_txt_deactivate;
  //iface->get_preferences_panel = gtd_plugin_todo_txt_get_preferences_panel;
}

/*
 * Auxiliary methods
 */

static void
gtd_plugin_todo_txt_register_provider (GtdPluginTodoTxt *self)
{
  GtdProviderTodoTxt *provider;
  GtdManager *manager;

  manager = gtd_manager_get_default ();

  /* Load the todo.txt provider */
  provider = gtd_provider_todo_txt_new ();

  gtd_manager_add_import_export_provider (manager, GTD_IMPORT_EXPORT_PROVIDER (provider));
}

static void
setup_preferences_panel (GtdPluginTodoTxt *self)
{
  g_autofree gchar *path = NULL;
  GtkWidget *label;
  GtkWidget *box;

  /* Preferences */
  box = g_object_new (GTK_TYPE_BOX,
                      "spacing", 12,
                      "expand", TRUE,
                      "orientation", GTK_ORIENTATION_VERTICAL,
                      NULL);

  label = gtk_label_new (_("Select a Todo.txt-formatted file:"));
  //gtk_container_add (GTK_CONTAINER (box), label);

  /* Filechooser */
  //self->preferences = gtk_file_chooser_button_new (_("Select a file"), GTK_FILE_CHOOSER_ACTION_OPEN);
  gtk_widget_set_size_request (GTK_WIDGET (box), 300, 0);
  gtk_widget_set_halign (GTK_WIDGET (box), GTK_ALIGN_CENTER);
  gtk_widget_set_valign (GTK_WIDGET (box), GTK_ALIGN_CENTER);

  //gtk_container_add (GTK_CONTAINER (box), self->preferences);

  /* If there's a file set, select it */

  /* Big warning label reminding the user that this is experimental */
  label = gtk_label_new ("");
  gtk_label_set_markup (GTK_LABEL (label),
                        _("<b>Warning!</b> Todo.txt support is experimental and unstable. "
                          "You may experience instability, errors and eventually data loss. "
                          "It is not recommended to use Todo.txt integration on production systems."));
  gtk_label_set_max_width_chars (GTK_LABEL (label), 60);
  gtk_label_set_wrap (GTK_LABEL (label), FALSE);
  gtk_label_set_xalign (GTK_LABEL (label), 0.0);
  gtk_label_set_lines (GTK_LABEL (label), 3);
  gtk_widget_set_margin_top (label, 18);

  //gtk_container_add (GTK_CONTAINER (box), label);

  /* Store the box, and report it as the preferences panel itself */
  self->preferences_box = box;
}

/*
 * GObject overrides
 */

static void
gtd_plugin_todo_txt_finalize (GObject *object)
{
  G_OBJECT_CLASS (gtd_plugin_todo_txt_parent_class)->finalize (object);
}

static void
gtd_plugin_todo_txt_get_property (GObject    *object,
                                  guint       prop_id,
                                  GValue     *value,
                                  GParamSpec *pspec)
{
  GtdPluginTodoTxt *self = GTD_PLUGIN_TODO_TXT (object);
  switch (prop_id)
    {
    case PROP_PREFERENCES_PANEL:
      g_value_set_object (value, self->preferences);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
gtd_plugin_todo_txt_class_init (GtdPluginTodoTxtClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = gtd_plugin_todo_txt_finalize;
  object_class->get_property = gtd_plugin_todo_txt_get_property;

  g_object_class_override_property (object_class,
                                    PROP_PREFERENCES_PANEL,
                                    "preferences-panel");
}

static void
gtd_plugin_todo_txt_init (GtdPluginTodoTxt *self)
{
  setup_preferences_panel (self);

  /* load the provider */
  gtd_plugin_todo_txt_register_provider (self);
}
