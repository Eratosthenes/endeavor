/* gtd-import-export-dialog.h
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

#pragma once

#include "gtd-types.h"

#include <gtk/gtk.h>
#include <adwaita.h>

G_BEGIN_DECLS

typedef enum
{
  GTD_DIALOG_IMPORT,
  GTD_DIALOG_EXPORT
} GtdDialogType;

#define GTD_TYPE_IMPORT_EXPORT_DIALOG (gtd_import_export_dialog_get_type())

G_DECLARE_FINAL_TYPE (GtdImportExportDialog, gtd_import_export_dialog, GTD, IMPORT_EXPORT_DIALOG, AdwWindow)

GtkWidget*           gtd_import_export_dialog_new                (GtdDialogType      *type);

G_END_DECLS
