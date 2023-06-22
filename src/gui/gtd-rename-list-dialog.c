/* gtd-rename-list-dialog.c
 *
 * Copyright (C) 2023 Jamie Murphy <jmurphy@gnome.org>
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

#define G_LOG_DOMAIN "GtdRenameListDialog"

#include "config.h"

#include "gtd-provider.h"
#include "gtd-manager.h"
#include "gtd-rename-list-dialog.h"

#include <glib/gi18n.h>

struct _GtdRenameListDialog
{
  AdwWindow    parent;

  GtkEntry    *entry;

  GtdTaskList *task_list;
};

G_DEFINE_TYPE (GtdRenameListDialog, gtd_rename_list_dialog, ADW_TYPE_MESSAGE_DIALOG)

enum
{
  PROP_0,
  PROP_TASK_LIST,
  N_PROPS
};

static GParamSpec *properties [N_PROPS];

static void
on_task_list_updated_cb (GObject      *source,
                         GAsyncResult *result,
                         gpointer      user_data)
{
  g_autoptr (GError) error = NULL;
  GtdRenameListDialog *dialog = user_data;

  if (gtk_widget_is_visible (GTK_WIDGET (dialog)))
      gtk_window_destroy (GTK_WINDOW (dialog));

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
response_cb (GtdRenameListDialog *self,
             gchar               *response)
{
  g_autofree gchar *new_name = NULL;

  g_assert (g_utf8_validate (gtk_editable_get_text (GTK_EDITABLE (self->entry)), -1, NULL));
  g_assert (self->task_list != NULL);

  if (g_strcmp0 (response, "cancel") == 0)
      return;

  new_name = g_strdup (gtk_editable_get_text (GTK_EDITABLE (self->entry)));
  new_name = g_strstrip (new_name);

  if (!new_name || new_name[0] == '\0')
    return;

  if (g_strcmp0 (new_name, gtd_task_list_get_name (self->task_list)) != 0)
    {
      gtd_task_list_set_name (self->task_list, new_name);
      gtd_provider_update_task_list (gtd_task_list_get_provider (self->task_list),
                                     self->task_list,
                                     NULL,
                                     on_task_list_updated_cb,
                                     self);
    }
}

static void
text_changed_cb (GtdRenameListDialog *self)
{
  g_autofree gchar *new_name = NULL;

  new_name = g_strdup (gtk_editable_get_text (GTK_EDITABLE (self->entry)));
  new_name = g_strstrip (new_name);

  adw_message_dialog_set_response_enabled (ADW_MESSAGE_DIALOG (self),
                                           "rename",
                                           new_name && new_name[0] != '\0');

}

static void
activated_cb (GtdRenameListDialog *self)
{
  g_signal_emit_by_name (self, "response");
}

static void
gtd_rename_list_dialog_get_property (GObject    *object,
                                     guint       prop_id,
                                     GValue     *value,
                                     GParamSpec *pspec)
{
  GtdRenameListDialog *self = GTD_RENAME_LIST_DIALOG (object);

  switch (prop_id)
    {
    case PROP_TASK_LIST:
      g_value_set_object (value, self->task_list);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
gtd_rename_list_dialog_set_property (GObject      *object,
                                     guint         prop_id,
                                     const GValue *value,
                                     GParamSpec   *pspec)
{
  GtdRenameListDialog *self = GTD_RENAME_LIST_DIALOG (object);

  switch (prop_id)
    {
    case PROP_TASK_LIST:
      self->task_list = g_object_ref (g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
gtd_rename_list_dialog_finalize (GObject *object)
{
  GtdRenameListDialog *self = (GtdRenameListDialog *)object;

  g_clear_object (&self->task_list);

  G_OBJECT_CLASS (gtd_rename_list_dialog_parent_class)->finalize (object);
}

static void
gtd_rename_list_dialog_constructed (GObject *object)
{
  GtdRenameListDialog *self = GTD_RENAME_LIST_DIALOG (object);

  G_OBJECT_CLASS (gtd_rename_list_dialog_parent_class)->constructed (object);

  gtk_entry_set_placeholder_text (self->entry,
                                  gtd_task_list_get_name (self->task_list));
}

static void
gtd_rename_list_dialog_class_init (GtdRenameListDialogClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->constructed = gtd_rename_list_dialog_constructed;
  object_class->finalize = gtd_rename_list_dialog_finalize;
  object_class->get_property = gtd_rename_list_dialog_get_property;
  object_class->set_property = gtd_rename_list_dialog_set_property;

  properties[PROP_TASK_LIST] = g_param_spec_object ("task-list",
                                                    "Task list",
                                                    "Task list",
                                                    GTD_TYPE_TASK_LIST,
                                                    G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, properties);

  gtk_widget_class_set_template_from_resource (widget_class, "/org/gnome/todo/ui/gtd-rename-list-dialog.ui");

  gtk_widget_class_bind_template_child (widget_class, GtdRenameListDialog, entry);

  gtk_widget_class_bind_template_callback (widget_class, activated_cb);
  gtk_widget_class_bind_template_callback (widget_class, text_changed_cb);
  gtk_widget_class_bind_template_callback (widget_class, response_cb);
}

static void
gtd_rename_list_dialog_init (GtdRenameListDialog *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));
}

GtkWidget *
gtd_rename_list_dialog_new (GtkWindow   *parent,
                            GtdTaskList *task_list)
{
  return g_object_new (GTD_TYPE_RENAME_LIST_DIALOG,
                       "transient-for", parent,
                       "task-list", task_list,
                       NULL);
}
