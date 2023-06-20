/* gtd-create-list-dialog.c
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

#define G_LOG_DOMAIN "GtdCreateListDialog"

#include "config.h"

#include "gtd-create-list-dialog.h"
#include "gtd-provider.h"
#include "gtd-manager.h"

#include <glib/gi18n.h>

struct _GtdCreateListDialog
{
  AdwWindow            parent;

  AdwNavigationView   *nav_view;
  AdwEntryRow         *list_name_entry;
  GtkButton           *create_button;
  AdwActionRow        *provider;
  GtkImage            *provider_image;
  GtkListBox          *provider_listbox;
};

G_DEFINE_TYPE (GtdCreateListDialog, gtd_create_list_dialog, ADW_TYPE_WINDOW)

static GtdProvider *
get_selected_provider (GtdCreateListDialog *self)
{
  AdwActionRow *row;
  GtdProvider *provider = NULL;

  g_return_val_if_fail (GTD_IS_CREATE_LIST_DIALOG (self), NULL);

  row = ADW_ACTION_ROW (gtk_list_box_get_selected_row (self->provider_listbox));

  if (row != NULL)
    provider = g_object_get_data (G_OBJECT (row), "provider");

  return provider;
}

static void
on_task_list_created_cb (GObject      *source,
                         GAsyncResult *result,
                         gpointer      user_data)
{
  g_autoptr (GError) error = NULL;
  GtdCreateListDialog *dialog = user_data;

  gtd_provider_create_task_list_finish (GTD_PROVIDER (source), result, &error);

  gtk_window_destroy (GTK_WINDOW (dialog));

  if (error)
    {
      g_warning ("Error creating task list: %s", error->message);

      gtd_manager_emit_error_message (gtd_manager_get_default (),
                                      _("An error occurred while creating a task list"),
                                      error->message,
                                      NULL,
                                      NULL);
    }
}

static void
create_clicked_cb (GtdCreateListDialog *self,
                   GtkButton           *button)
{
  GtdProvider *provider;
  const gchar *name;

  g_return_if_fail (GTD_IS_CREATE_LIST_DIALOG (self));

  provider = get_selected_provider (self);
  name = gtk_editable_get_text (GTK_EDITABLE (self->list_name_entry));

  gtd_provider_create_task_list (provider,
                                 name,
                                 NULL,
                                 on_task_list_created_cb,
                                 self);
}

static void
switch_provider_clicked_cb (GtdCreateListDialog *self)
{
  g_return_if_fail (GTD_IS_CREATE_LIST_DIALOG (self));

  adw_navigation_view_push_by_tag (self->nav_view, "select-provider");
}

static void
text_changed_cb (GtdCreateListDialog *self,
                 GtkEditable         *entry)
{
  g_autofree gchar *new_name = NULL;
  gboolean valid;

  new_name = g_strdup (gtk_editable_get_text (entry));
  new_name = g_strstrip (new_name);

  valid = new_name && new_name[0] != '\0';

  gtk_widget_set_sensitive (GTK_WIDGET (self->create_button), valid);
}

static void
spawn (const gchar *action,
       const gchar *arg)
{
  const gchar *command[] = {"gnome-control-center", "online-accounts", action, arg, NULL};
  g_spawn_async (NULL, (gchar **) command, NULL, G_SPAWN_SEARCH_PATH | G_SPAWN_STDOUT_TO_DEV_NULL, NULL, NULL, NULL, NULL);
}

static void
default_provider_changed_cb (GtdCreateListDialog *self)
{
  GtdProvider *current;
  GtdManager *manager;
  GtkWidget *child;

  manager = gtd_manager_get_default ();
  current = gtd_manager_get_default_provider (manager);

  for (child = gtk_widget_get_first_child (GTK_WIDGET (self->provider_listbox));
       child;
       child = gtk_widget_get_next_sibling (child))
    {
      AdwActionRow *provider_row;
      GtdProvider *provider;

      if (!ADW_IS_ACTION_ROW (child))
        continue;

      provider_row = ADW_ACTION_ROW (child);
      provider = g_object_get_data (G_OBJECT (provider_row), "provider");

      if (provider != current)
        gtk_list_box_select_row (self->provider_listbox, GTK_LIST_BOX_ROW (provider_row));
    }
};

static void
provider_selected_cb (GtdCreateListDialog *self,
                      AdwActionRow        *row)
{
  g_return_if_fail (GTD_IS_CREATE_LIST_DIALOG (self));
  g_return_if_fail (ADW_IS_ACTION_ROW (row));

  GtdProvider *provider = g_object_get_data (G_OBJECT (row), "provider");

  if (!gtd_provider_get_enabled (provider))
    spawn ((gchar*) gtd_provider_get_id (provider), NULL);

  if (provider)
    {
      gtk_image_set_from_gicon (self->provider_image, gtd_provider_get_icon (provider));
      adw_action_row_set_subtitle (self->provider, gtd_provider_get_name (provider));

      adw_navigation_view_pop (self->nav_view);

      gtk_widget_grab_focus (GTK_WIDGET (self->list_name_entry));
    }
}

static void
remove_provider (GtdCreateListDialog *self,
                 GtdProvider         *provider)
{
  GtkWidget *child;

  g_return_if_fail (GTD_IS_CREATE_LIST_DIALOG (self));
  g_return_if_fail (GTD_IS_PROVIDER (provider));

  for (child = gtk_widget_get_first_child (GTK_WIDGET (self->provider_listbox));
       child;
       child = gtk_widget_get_next_sibling (child))
    {
      AdwActionRow *provider_row;
      GtdProvider *row_provider;

      if (!ADW_IS_ACTION_ROW (child))
        continue;

      provider_row = ADW_ACTION_ROW (child);

      row_provider = g_object_get_data (G_OBJECT (provider_row), "provider");

      if (row_provider == provider)
        gtk_list_box_remove (self->provider_listbox, child);
    }
}

static void
add_provider (GtdCreateListDialog *self,
              GtdProvider         *provider)
{
  GtkWidget *row;
  GtkImage *row_image;
  const gchar *provider_id;

  g_return_if_fail (GTD_IS_CREATE_LIST_DIALOG (self));
  g_return_if_fail (GTD_IS_PROVIDER (provider));

  row = adw_action_row_new ();
  row_image = GTK_IMAGE (gtk_image_new_from_gicon (gtd_provider_get_icon (provider)));
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), gtd_provider_get_description (provider));
  adw_action_row_set_subtitle (ADW_ACTION_ROW (row), gtd_provider_get_name (provider));
  adw_action_row_add_prefix (ADW_ACTION_ROW (row), GTK_WIDGET (row_image));
  gtk_list_box_row_set_activatable (GTK_LIST_BOX_ROW (row), true);
  g_signal_connect_object (row, "activated", (GCallback) provider_selected_cb, self, G_CONNECT_SWAPPED);

  g_object_set_data (G_OBJECT (row), "provider", provider);
  provider_id = gtd_provider_get_id (provider);

  g_debug ("Adding provider %s", provider_id);

  gtk_list_box_insert (self->provider_listbox, row, -1);

  /* Auto selects the default provider row when needed */
  if (!get_selected_provider (self))
    gtk_list_box_select_row (self->provider_listbox, GTK_LIST_BOX_ROW (row));
}

static void
fill_accounts (GtdCreateListDialog *self)
{
  GtdManager *manager = gtd_manager_get_default ();
  GList *providers;
  GList *l;

  g_return_if_fail (GTD_IS_CREATE_LIST_DIALOG (self));

  /* load accounts */
  providers = gtd_manager_get_providers (manager);

  for (l = providers; l != NULL; l = l->next)
    add_provider (self, l->data);

  g_list_free (providers);
}

static gint
sort_func (GtkListBoxRow *row1,
           GtkListBoxRow *row2,
           gpointer       user_data)
{
  GtdProvider *provider1;
  GtdProvider *provider2;

  if (!ADW_IS_ACTION_ROW (row1))
    return 1;
  else if (!ADW_IS_ACTION_ROW (row2))
    return -1;

  provider1 = g_object_get_data (G_OBJECT (row1), "provider");
  provider2 = g_object_get_data (G_OBJECT (row2), "provider");

  return provider2 != provider1;
}

static void
gtd_create_list_dialog_constructed (GObject *object)
{
  GtdCreateListDialog *self = GTD_CREATE_LIST_DIALOG (object);
  GtdProvider *provider;

  G_OBJECT_CLASS (gtd_create_list_dialog_parent_class)->constructed (object);

  gtk_list_box_set_sort_func (self->provider_listbox,
                              (GtkListBoxSortFunc) sort_func,
                              NULL, NULL);

  provider = get_selected_provider (self);

  if (provider)
    {
      gtk_image_set_from_gicon (self->provider_image, gtd_provider_get_icon (provider));
      adw_action_row_set_subtitle (self->provider, gtd_provider_get_name (provider));
    }
}

static void
gtd_create_list_dialog_class_init (GtdCreateListDialogClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->constructed = gtd_create_list_dialog_constructed;

  gtk_widget_class_set_template_from_resource (widget_class, "/org/gnome/todo/ui/gtd-create-list-dialog.ui");

  gtk_widget_class_bind_template_child (widget_class, GtdCreateListDialog, nav_view);
  gtk_widget_class_bind_template_child (widget_class, GtdCreateListDialog, list_name_entry);
  gtk_widget_class_bind_template_child (widget_class, GtdCreateListDialog, create_button);
  gtk_widget_class_bind_template_child (widget_class, GtdCreateListDialog, provider_listbox);
  gtk_widget_class_bind_template_child (widget_class, GtdCreateListDialog, provider);
  gtk_widget_class_bind_template_child (widget_class, GtdCreateListDialog, provider_image);

  gtk_widget_class_bind_template_callback (widget_class, create_clicked_cb);
  gtk_widget_class_bind_template_callback (widget_class, switch_provider_clicked_cb);
  gtk_widget_class_bind_template_callback (widget_class, text_changed_cb);
  gtk_widget_class_bind_template_callback (widget_class, provider_selected_cb);
}

static void
gtd_create_list_dialog_init (GtdCreateListDialog *self)
{
  GtdManager *manager = gtd_manager_get_default ();

  gtk_widget_init_template (GTK_WIDGET (self));

  fill_accounts (self);

  g_signal_connect_swapped (manager,
                            "notify::default-provider",
                            G_CALLBACK (default_provider_changed_cb),
                            self);

  g_signal_connect_swapped (manager,
                            "provider-added",
                            G_CALLBACK (add_provider),
                            self);

  g_signal_connect_swapped (manager,
                            "provider-removed",
                            G_CALLBACK (remove_provider),
                            self);
}

GtkWidget *
gtd_create_list_dialog_new (GtkWindow *parent)
{
  return g_object_new (GTD_TYPE_CREATE_LIST_DIALOG,
                       "transient-for", parent,
                       NULL);
}
