/* gtd-import-export-dialog.c
 *
 * Copyright 2022 Jamie Murphy <hello@itsjamie.dev>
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

#include "endeavour.h"

#include "gtd-import-export-dialog.h"
#include "gtd-enum-types.h"

#include <glib/gi18n.h>

struct _GtdImportExportDialog
{
  AdwWindow           parent;

  GtkLabel           *select_service_label;
  GtkListBox         *service_listbox;

  GtdDialogType       dialog_type;
};

G_DEFINE_TYPE (GtdImportExportDialog, gtd_import_export_dialog, ADW_TYPE_WINDOW)

enum
{
  PROP_0,
  PROP_DIALOG_TYPE,
  N_PROPS
};

static GParamSpec *properties [N_PROPS];

static void
gtd_import_export_dialog_set_type (GtdImportExportDialog *self,
                                   GtdDialogType         type)
{
  self->dialog_type = type;

  if (type == GTD_DIALOG_IMPORT)
    gtk_label_set_label (self->select_service_label, _("Import Tasks"));
  else if (type == GTD_DIALOG_EXPORT)
    gtk_label_set_label (self->select_service_label, _("Export List"));
}

/*
 * Callbacks
 */

static GtkWidget*
create_row_for_provider_cb (gpointer item,
                            gpointer user_data)
{
  // GtdImportExportDialog *self;
  GtdImportExportProvider *provider;
  GtkWidget *row;

  // self = GTD_IMPORT_EXPORT_DIALOG (user_data);

  if (GTD_IS_IMPORT_EXPORT_PROVIDER (item))
    {
      provider = GTD_IMPORT_EXPORT_PROVIDER (item);
      row = adw_action_row_new ();

      adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row),
                                     gtd_import_export_provider_get_name (provider));

      adw_action_row_set_subtitle (ADW_ACTION_ROW (row),
                                   gtd_import_export_provider_get_description (provider));

      adw_action_row_add_prefix (ADW_ACTION_ROW (row),
                                 gtk_image_new_from_gicon (gtd_import_export_provider_get_icon (provider)));
    }
  else
    {
      row = gtk_list_box_row_new ();
    }

  return row;
}


/*
 * GObject overrides
 */

static void
gtd_import_export_dialog_get_property (GObject    *object,
                                       guint       prop_id,
                                       GValue     *value,
                                       GParamSpec *pspec)
{
  GtdImportExportDialog *self = GTD_IMPORT_EXPORT_DIALOG (object);

  switch (prop_id)
    {
    case PROP_DIALOG_TYPE:
      g_value_set_enum (value, self->dialog_type);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
gtd_import_export_dialog_set_property (GObject      *object,
                                       guint         prop_id,
                                       const GValue *value,
                                       GParamSpec   *pspec)
{
  GtdImportExportDialog *self = GTD_IMPORT_EXPORT_DIALOG (object);

  switch (prop_id)
    {
    case PROP_DIALOG_TYPE:
      gtd_import_export_dialog_set_type (self, g_value_get_enum (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
gtd_import_export_dialog_class_init (GtdImportExportDialogClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->get_property = gtd_import_export_dialog_get_property;
  object_class->set_property = gtd_import_export_dialog_set_property;

  properties[PROP_DIALOG_TYPE] = g_param_spec_enum ("dialog-type",
                                                    "Dialog Type",
                                                    "Whether this is a Import or Export dialog",
                                                    GTD_TYPE_DIALOG_TYPE,
                                                    GTD_DIALOG_IMPORT,
                                                    G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY);

  g_object_class_install_properties (object_class, N_PROPS, properties);

  gtk_widget_class_set_template_from_resource (widget_class,
                                               "/org/gnome/todo/plugins/task-lists-workspace/gtd-import-export-dialog.ui");
  
  gtk_widget_class_bind_template_child (widget_class, GtdImportExportDialog, service_listbox);
  gtk_widget_class_bind_template_child (widget_class, GtdImportExportDialog, select_service_label);
}

static void
gtd_import_export_dialog_init (GtdImportExportDialog *self)
{
  GListModel *model;

  gtk_widget_init_template (GTK_WIDGET (self));

  model = gtd_manager_get_import_export_providers_model (gtd_manager_get_default ());
  gtk_list_box_bind_model (self->service_listbox,
                           model,
                           create_row_for_provider_cb,
                           self,
                           NULL);
}

GtkWidget*
gtd_import_export_dialog_new (GtdDialogType *type)
{
  return g_object_new (GTD_TYPE_IMPORT_EXPORT_DIALOG,
                       "dialog-type", type,
                       NULL);
}
