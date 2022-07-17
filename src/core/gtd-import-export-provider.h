/* gtd-import-export-provider.h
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

#ifndef GTD_IMPORT_EXPORT_PROVIDER_H
#define GTD_IMPORT_EXPORT_PROVIDER_H

#include "gtd-object.h"
#include "gtd-types.h"

#include <gio/gio.h>
#include <glib.h>

G_BEGIN_DECLS

#define GTD_TYPE_IMPORT_EXPORT_PROVIDER (gtd_import_export_provider_get_type())

G_DECLARE_INTERFACE (GtdImportExportProvider, gtd_import_export_provider, GTD, IMPORT_EXPORT_PROVIDER, GtdObject)

struct _GtdImportExportProviderInterface
{
  GTypeInterface parent;

  /* Information */
  const gchar*       (*get_id)                                    (GtdImportExportProvider *provider);

  const gchar*       (*get_name)                                  (GtdImportExportProvider *provider);

  const gchar*       (*get_provider_type)                         (GtdImportExportProvider *provider);

  const gchar*       (*get_description)                           (GtdImportExportProvider *provider);

  gboolean           (*get_enabled)                               (GtdImportExportProvider *provider);

  void               (*refresh)                                   (GtdImportExportProvider *provider);

  /* Customs */
  GIcon*             (*get_icon)                                  (GtdImportExportProvider *provider);
};

const gchar*         gtd_import_export_provider_get_id            (GtdImportExportProvider *provider);

const gchar*         gtd_import_export_provider_get_name          (GtdImportExportProvider *provider);

const gchar*         gtd_import_export_provider_get_provider_type (GtdImportExportProvider *provider);

const gchar*         gtd_import_export_provider_get_description   (GtdImportExportProvider *provider);

gboolean             gtd_import_export_provider_get_enabled       (GtdImportExportProvider *provider);

void                 gtd_import_export_provider_refresh           (GtdImportExportProvider *provider);

GIcon*               gtd_import_export_provider_get_icon          (GtdImportExportProvider *provider);

G_END_DECLS

#endif /* GTD_IMPORT_EXPORT_PROVIDER_H */
