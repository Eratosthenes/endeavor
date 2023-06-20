/* gtd-panel-task-list.c
 *
 * Copyright 2018-2020 Georges Basile Stavracas Neto <georges.stavracas@gmail.com>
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
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#define G_LOG_DOMAIN "GtdPanelTaskList"

#include <glib/gi18n.h>

#include "gtd-colour-button.h"
#include "gtd-debug.h"
#include "gtd-manager.h"
#include "gtd-panel.h"
#include "gtd-provider.h"
#include "gtd-task-list.h"
#include "gtd-panel-task-list.h"
#include "gtd-task-list-view.h"
#include "gtd-utils.h"

struct _GtdPanelTaskList
{
  GtkBox              parent;

  GtkButton          *archive_button;
  GtkFlowBox         *colours_box;
  GtkPopover         *popover;
  GtkStack           *popover_stack;
  GtkWidget          *rename_button;
  GtkEditable        *rename_entry;
  GtdTaskListView    *task_list_view;
};


static void          on_colour_button_toggled_cb                 (GtdPanelTaskList *self,
                                                                  GtkToggleButton  *toggle);

static void          on_task_list_updated_cb                     (GObject           *source,
                                                                  GAsyncResult      *result,
                                                                  gpointer           user_data);

static void          gtd_panel_iface_init                        (GtdPanelInterface  *iface);


G_DEFINE_TYPE_WITH_CODE (GtdPanelTaskList, gtd_panel_task_list, GTK_TYPE_BOX,
                         G_IMPLEMENT_INTERFACE (GTD_TYPE_PANEL, gtd_panel_iface_init))

enum
{
  PROP_0,
  PROP_ICON,
  PROP_MENU,
  PROP_NAME,
  PROP_PRIORITY,
  PROP_SUBTITLE,
  PROP_TITLE,
  N_PROPS
};

enum
{
  LIST_DELETED,
  N_SIGNALS
};

static guint signals[N_SIGNALS] = { 0, };

/*
 * Auxiliary methods
 */

static const gchar * const colours[] =
{
  "#3584e4",
  "#33d17a",
  "#f6d32d",
  "#ff7800",
  "#e01b24",
  "#9141ac",
  "#986a44",
  "#3d3846",
};

static GtkWidget *
get_flow_box_child (GtdPanelTaskList *self,
                    uint              index)
{
  GtkFlowBoxChild *fb_child = gtk_flow_box_get_child_at_index (self->colours_box,
                                                              index);
  GtkWidget *child = NULL;

  if (fb_child)
    child = gtk_flow_box_child_get_child (fb_child);

  return child;
}

static void
populate_colour_grid (GtdPanelTaskList *self)
{
  guint i;

  for (i = 0; i < G_N_ELEMENTS (colours); i++)
    {
      GtkWidget *button = GTK_WIDGET (gtk_toggle_button_new ());
      GtkWidget *colour_widget;
      GtkToggleButton *grouping_button = GTK_TOGGLE_BUTTON (get_flow_box_child (self, 0));
      GdkRGBA colour;

      gdk_rgba_parse (&colour, colours[i]);

      colour_widget = gtd_colour_button_new (&colour);

      gtk_widget_add_css_class (button, "colour-button");
      gtk_widget_set_overflow (button, GTK_OVERFLOW_HIDDEN);
      gtk_button_set_child (GTK_BUTTON (button), colour_widget);
      g_signal_connect_object (button, "toggled",
                               G_CALLBACK (on_colour_button_toggled_cb),
                               self,
                               G_CONNECT_SWAPPED);

      if (grouping_button != NULL)
        gtk_toggle_button_set_group (GTK_TOGGLE_BUTTON (button), grouping_button);

      gtk_flow_box_insert (self->colours_box, button, -1);
    }
}

static void
update_selected_colour (GtdPanelTaskList *self)
{
  g_autoptr (GdkRGBA) colour = NULL;
  GtdTaskList *list;
  GtkWidget *button;
  guint i;

  list = GTD_TASK_LIST (gtd_task_list_view_get_model (self->task_list_view));
  colour = gtd_task_list_get_color (list);
  button = NULL;

  for (i = 0; i < G_N_ELEMENTS (colours); i++)
    {
      GdkRGBA c;

      gdk_rgba_parse (&c, colours[i]);

      if (gdk_rgba_equal (&c, colour))
        {
          button = get_flow_box_child (self, i);
          break;
        }
    }

  if (button)
    gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (button), true);
}

static void
rename_list (GtdPanelTaskList *self)
{
  g_autofree gchar *new_name = NULL;
  GtdTaskList *list;

  g_assert (gtk_widget_get_visible (GTK_WIDGET (self->popover)));
  g_assert (g_utf8_validate (gtk_editable_get_text (self->rename_entry), -1, NULL));

  list = GTD_TASK_LIST (gtd_task_list_view_get_model (self->task_list_view));
  g_assert (list != NULL);

  new_name = g_strdup (gtk_editable_get_text (self->rename_entry));
  new_name = g_strstrip (new_name);

  /*
   * Even though the Rename button is insensitive, we may still reach here
   * by activating the entry.
   */
  if (!new_name || new_name[0] == '\0')
    return;

  if (g_strcmp0 (new_name, gtd_task_list_get_name (list)) != 0)
    {
      gtd_task_list_set_name (list, new_name);
      gtd_provider_update_task_list (gtd_task_list_get_provider (list),
                                     list,
                                     NULL,
                                     on_task_list_updated_cb,
                                     self);
    }

  gtk_popover_popdown (self->popover);
  gtk_editable_set_text (self->rename_entry, "");
}

static void
update_archive_button (GtdPanelTaskList *self)
{
  GtdTaskList *list;
  gboolean archived;

  GTD_ENTRY;

  list = GTD_TASK_LIST (gtd_task_list_view_get_model (self->task_list_view));
  g_assert (list != NULL);

  archived = gtd_task_list_get_archived (list);
  g_object_set (self->archive_button,
                "text", archived ? _("Unarchive") : _("Archive"),
                NULL);

  GTD_EXIT;
}


/*
 * Callbacks
 */

static void
on_task_list_updated_cb (GObject      *source,
                         GAsyncResult *result,
                         gpointer      user_data)
{
  g_autoptr (GError) error = NULL;

  gtd_provider_update_task_list_finish (GTD_PROVIDER (source), result, &error);

  if (error)
    {
      g_warning ("Error creating task: %s", error->message);

      gtd_manager_emit_error_message (gtd_manager_get_default (),
                                      _("An error occurred while updating a task"),
                                      error->message,
                                      NULL,
                                      NULL);
    }
}

static void
on_archive_button_clicked_cb (GtkButton        *button,
                              GtdPanelTaskList *self)
{
  GtdProvider *provider;
  GtdTaskList *list;
  gboolean archived;

  GTD_ENTRY;

  list = GTD_TASK_LIST (gtd_task_list_view_get_model (self->task_list_view));
  g_assert (list != NULL);

  archived = gtd_task_list_get_archived (list);
  gtd_task_list_set_archived (list, !archived);

  update_archive_button (self);

  provider = gtd_task_list_get_provider (list);
  gtd_provider_update_task_list (provider,
                                 list,
                                 NULL,
                                 on_task_list_updated_cb,
                                 self);

  GTD_EXIT;
}

static void
on_colour_button_toggled_cb (GtdPanelTaskList *self,
                             GtkToggleButton  *toggle)
{
  GtdcolourButton *colour_button = GTD_colour_BUTTON (gtk_widget_get_first_child (GTK_WIDGET (toggle)));
  const GdkRGBA *colour = gtd_colour_button_get_colour (colour_button);
  GtdTaskList *list;

  list = GTD_TASK_LIST (gtd_task_list_view_get_model (self->task_list_view));

  g_assert (list != NULL);

  g_debug ("Setting new colour for task list '%s'", gtd_task_list_get_name (list));

  gtd_task_list_set_color (list, colour);

  gtd_provider_update_task_list (gtd_task_list_get_provider (list),
                                 list,
                                 NULL,
                                 on_task_list_updated_cb,
                                 self);
}

static void
on_delete_button_clicked_cb (GtkButton        *button,
                             GtdPanelTaskList *self)
{
  GtdTaskList *list;

  list = GTD_TASK_LIST (gtd_task_list_view_get_model (self->task_list_view));
  g_assert (list != NULL);

  GTD_TRACE_MSG ("Emitting GtdPanelTaskList:list-deleted");

  g_signal_emit (self, signals[LIST_DELETED], 0, list);
}

static void
on_go_to_rename_page_button_clicked_cb (GtkButton        *button,
                                        GtdPanelTaskList *self)
{
  gtk_stack_set_visible_child_name (self->popover_stack, "rename");
}

static void
on_popover_hidden_cb (GtkPopover       *popover,
                      GtdPanelTaskList *self)
{
  gtk_editable_set_text (self->rename_entry, "");
  gtk_stack_set_visible_child_name (self->popover_stack, "main");
}

static void
on_rename_button_clicked_cb (GtkButton        *button,
                             GtdPanelTaskList *self)
{
  rename_list (self);
}

static void
on_rename_entry_activated_cb (GtkEntry         *entry,
                              GtdPanelTaskList *self)
{
  rename_list (self);
}

static void
on_rename_entry_text_changed_cb (GtkEditable      *entry,
                                 GParamSpec       *pspec,
                                 GtdPanelTaskList *self)
{
  g_autofree gchar *new_name = NULL;
  gboolean valid;

  new_name = g_strdup (gtk_editable_get_text (entry));
  new_name = g_strstrip (new_name);

  valid = new_name && new_name[0] != '\0';

  gtk_widget_set_sensitive (self->rename_button, valid);
}


/*
 * GtdPanel iface
 */

static const gchar*
gtd_panel_task_list_get_panel_name (GtdPanel *panel)
{
  return "panel-task-list";
}

static const gchar*
gtd_panel_task_list_get_panel_title (GtdPanel *panel)
{
  GtdPanelTaskList *self;
  GtdTaskList *list;

  self = GTD_PANEL_TASK_LIST (panel);
  list = (GtdTaskList *) gtd_task_list_view_get_model (self->task_list_view);

  return list ? gtd_task_list_get_name (list) : "";
}

static const GMenu*
gtd_panel_task_list_get_menu (GtdPanel *panel)
{
  return NULL;
}

static GIcon*
gtd_panel_task_list_get_icon (GtdPanel *panel)
{
  return NULL;
}

static GtkPopover*
gtd_panel_task_list_get_popover (GtdPanel *panel)
{
  GtdPanelTaskList *self = GTD_PANEL_TASK_LIST (panel);
  return self->popover;
}


static guint32
gtd_panel_task_list_get_priority (GtdPanel *panel)
{
  return 0;
}

static gchar*
gtd_panel_task_list_get_subtitle (GtdPanel *panel)
{
  return NULL;
}

static void
gtd_panel_task_list_activate (GtdPanel *panel,
                              GVariant *parameters)
{
  GtdPanelTaskList *self;
  GVariantDict dict;
  GtdTaskList *list;
  GListModel *model;
  const gchar *task_list_id;
  const gchar *provider_id;
  guint i;

  GTD_ENTRY;

  self = GTD_PANEL_TASK_LIST (panel);

  /*
   * The task list panel must receive an a{sv} and looks for:
   *
   *  * provider-id: the id of the provider
   *  * task-list-id: the id of the task list
   *
   * So it can find the task list from the GtdManager.
   */

  g_variant_dict_init (&dict, parameters);
  g_variant_dict_lookup (&dict, "provider-id", "&s", &provider_id);
  g_variant_dict_lookup (&dict, "task-list-id", "&s", &task_list_id);

  GTD_TRACE_MSG ("Activating %s with 'provider-id': %s and 'task-list-id': %s",
                 G_OBJECT_TYPE_NAME (self),
                 provider_id,
                 task_list_id);

  model = gtd_manager_get_task_lists_model (gtd_manager_get_default ());
  list = NULL;

  for (i = 0; i < g_list_model_get_n_items (model); i++)
    {
      g_autoptr (GtdTaskList) task_list = NULL;
      GtdProvider *provider;

      task_list = g_list_model_get_item (model, i);
      if (g_strcmp0 (gtd_object_get_uid (GTD_OBJECT (task_list)), task_list_id) != 0)
        continue;

      provider = gtd_task_list_get_provider (task_list);
      if (g_strcmp0 (gtd_provider_get_id (provider), provider_id) != 0)
        return;

      list = task_list;
      break;
    }

  g_assert (list != NULL);

  gtd_panel_task_list_set_task_list (self, list);

  GTD_EXIT;
}

static void
gtd_panel_iface_init (GtdPanelInterface *iface)
{
  iface->get_panel_name = gtd_panel_task_list_get_panel_name;
  iface->get_panel_title = gtd_panel_task_list_get_panel_title;
  iface->get_menu = gtd_panel_task_list_get_menu;
  iface->get_icon = gtd_panel_task_list_get_icon;
  iface->get_popover = gtd_panel_task_list_get_popover;
  iface->get_priority = gtd_panel_task_list_get_priority;
  iface->get_subtitle = gtd_panel_task_list_get_subtitle;
  iface->activate = gtd_panel_task_list_activate;
}


/*
 * GObject overrides
 */

static void
gtd_panel_task_list_get_property (GObject    *object,
                                  guint       prop_id,
                                  GValue     *value,
                                  GParamSpec *pspec)
{
  switch (prop_id)
    {
    case PROP_ICON:
      g_value_set_object (value, NULL);
      break;

    case PROP_MENU:
      g_value_set_object (value, NULL);
      break;

    case PROP_NAME:
      g_value_set_string (value, "panel-task-list");
      break;

    case PROP_PRIORITY:
      g_value_set_uint (value, 0);
      break;

    case PROP_SUBTITLE:
      g_value_take_string (value, NULL);
      break;

    case PROP_TITLE:
      g_value_set_string (value, gtd_panel_get_panel_title (GTD_PANEL (object)));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
gtd_panel_task_list_set_property (GObject      *object,
                                  guint         prop_id,
                                  const GValue *value,
                                  GParamSpec   *pspec)
{
  G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
}


static void
gtd_panel_task_list_class_init (GtdPanelTaskListClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->get_property = gtd_panel_task_list_get_property;
  object_class->set_property = gtd_panel_task_list_set_property;

  g_object_class_override_property (object_class, PROP_ICON, "icon");
  g_object_class_override_property (object_class, PROP_MENU, "menu");
  g_object_class_override_property (object_class, PROP_NAME, "name");
  g_object_class_override_property (object_class, PROP_PRIORITY, "priority");
  g_object_class_override_property (object_class, PROP_SUBTITLE, "subtitle");
  g_object_class_override_property (object_class, PROP_TITLE, "title");

  signals[LIST_DELETED] = g_signal_new ("list-deleted",
                                        GTD_TYPE_PANEL_TASK_LIST,
                                        G_SIGNAL_RUN_LAST,
                                        0,
                                        NULL,
                                        NULL,
                                        NULL,
                                        G_TYPE_NONE,
                                        1,
                                        GTD_TYPE_TASK_LIST);

  gtk_widget_class_set_template_from_resource (widget_class, "/org/gnome/todo/ui/gtd-panel-task-list.ui");

  gtk_widget_class_bind_template_child (widget_class, GtdPanelTaskList, archive_button);
  gtk_widget_class_bind_template_child (widget_class, GtdPanelTaskList, colours_box);
  gtk_widget_class_bind_template_child (widget_class, GtdPanelTaskList, popover);
  gtk_widget_class_bind_template_child (widget_class, GtdPanelTaskList, popover_stack);
  gtk_widget_class_bind_template_child (widget_class, GtdPanelTaskList, rename_button);
  gtk_widget_class_bind_template_child (widget_class, GtdPanelTaskList, rename_entry);
  gtk_widget_class_bind_template_child (widget_class, GtdPanelTaskList, rename_entry);
  gtk_widget_class_bind_template_child (widget_class, GtdPanelTaskList, task_list_view);

  gtk_widget_class_bind_template_callback (widget_class, on_archive_button_clicked_cb);
  gtk_widget_class_bind_template_callback (widget_class, on_delete_button_clicked_cb);
  gtk_widget_class_bind_template_callback (widget_class, on_go_to_rename_page_button_clicked_cb);
  gtk_widget_class_bind_template_callback (widget_class, on_popover_hidden_cb);
  gtk_widget_class_bind_template_callback (widget_class, on_rename_button_clicked_cb);
  gtk_widget_class_bind_template_callback (widget_class, on_rename_entry_activated_cb);
  gtk_widget_class_bind_template_callback (widget_class, on_rename_entry_text_changed_cb);
}

static void
gtd_panel_task_list_init (GtdPanelTaskList *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));

  populate_colour_grid (self);
}

GtkWidget*
gtd_panel_task_list_new (void)
{
  return g_object_new (GTD_TYPE_PANEL_TASK_LIST, NULL);
}

GtdTaskList*
gtd_panel_task_list_get_task_list (GtdPanelTaskList *self)
{
  g_return_val_if_fail (GTD_IS_PANEL_TASK_LIST (self), NULL);

  return GTD_TASK_LIST (gtd_task_list_view_get_model (self->task_list_view));
}

void
gtd_panel_task_list_set_task_list (GtdPanelTaskList *self,
                                   GtdTaskList      *list)
{
  g_return_if_fail (GTD_IS_PANEL_TASK_LIST (self));
  g_return_if_fail (GTD_IS_TASK_LIST (list));

  gtd_task_list_view_set_model (self->task_list_view, G_LIST_MODEL (list));

  update_selected_colour (self);
  update_archive_button (self);

  g_object_notify (G_OBJECT (self), "title");
}

