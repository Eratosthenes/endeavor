/* gtd-import-export-provider.c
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

#define G_LOG_DOMAIN "GtdImportExportProvider"

#include "gtd-import-export-provider.h"
#include "gtd-utils.h"

/**
 * SECTION:gtd-import-export-provider
 * @short_description:Import and Export data sources for Endeavour
 * @title: GtdImportExportProvider
 * @stability:Unstable
 *
 * The #GtdImportExportProvider is the interface that Endeavour uses
 * to connect to sources for importing and exporting tasks and tasklists.
 * 
 * It is separate from a #GtdProvider in that it does not provide functions
 * for creating, updating, and removing individual tasks, and must rely on
 * a #GtdProvider for all task management.
 * 
 * An example of a #GtdImportExportProvider is todo-txt
 */

G_DEFINE_INTERFACE (GtdImportExportProvider, gtd_import_export_provider, GTD_TYPE_OBJECT)


static void
gtd_import_export_provider_default_init (GtdImportExportProviderInterface *iface)
{
  /**
   * GtdImportExportProvider::enabled:
   *
   * Whether the #GtdImportExportProvider is enabled.
   */
  g_object_interface_install_property (iface,
                                       g_param_spec_boolean ("enabled",
                                                             "Provider enabled status",
                                                             "Whether the #GtdImportExportProvider is enabled.",
                                                             FALSE,
                                                             G_PARAM_READABLE));

  /**
   * GtdImportExportProvider::icon
   *
   * The icon of the #GtdImportExportProvider, e.g.
   * the account icon of a GNOME Online Accounts' account.
   */
  g_object_interface_install_property (iface,
                                       g_param_spec_object ("icon",
                                                            "Icon of the provider",
                                                            "The icon of the provider",
                                                            G_TYPE_ICON,
                                                            G_PARAM_READABLE));

  /**
   * GtdImportExportProvider::id:
   *
   * The unique identifier of the #GtdImportExportProvider.
   */
  g_object_interface_install_property (iface,
                                       g_param_spec_string ("id",
                                                            "Identifier of the provider",
                                                            "The identifier of the provider",
                                                            NULL,
                                                            G_PARAM_READABLE));

  /**
   * GtdImportExportProvider::name:
   *
   * The user-visible name of the #GtdImportExportProvider.
   */
  g_object_interface_install_property (iface,
                                       g_param_spec_string ("name",
                                                            "Name of the provider",
                                                            "The user-visible name of the provider",
                                                            NULL,
                                                            G_PARAM_READABLE));

  /**
   * GtdImportExportProvider::provider-type:
   *
   * The type of the #GtdImportExportProvider.
   */
  g_object_interface_install_property (iface,
                                       g_param_spec_string ("provider-type",
                                                            "Type of the provider",
                                                            "The type of the provider",
                                                            NULL,
                                                            G_PARAM_READABLE | G_PARAM_STATIC_STRINGS));

  /**
   * GtdImportExportProvider::description:
   *
   * The description of the #GtdImportExportProvider,
   * e.g. the account user of a GNOME Online Accounts'
   * account.
   */
  g_object_interface_install_property (iface,
                                       g_param_spec_string ("description",
                                                            "Description of the provider",
                                                            "The description of the provider",
                                                            NULL,
                                                            G_PARAM_READABLE));
}

/**
 * gtd_import_export_provider_get_id:
 * @provider: a #GtdImportExportProvider
 *
 * Retrieves the identifier of @provider.
 *
 * Returns: (transfer none): the id of @provider
 */
const gchar*
gtd_import_export_provider_get_id (GtdImportExportProvider *provider)
{
  g_return_val_if_fail (GTD_IS_IMPORT_EXPORT_PROVIDER (provider),
                        NULL);
  g_return_val_if_fail (GTD_IMPORT_EXPORT_PROVIDER_GET_IFACE (provider)->get_id,
                        NULL);

  return GTD_IMPORT_EXPORT_PROVIDER_GET_IFACE (provider)->get_id (provider);
}

/**
 * gtd_import_export_provider_get_name:
 * @provider: a #GtdImportExportProvider
 *
 * Retrieves the user-visible name of @provider.
 *
 * Returns: (transfer none): the name of @provider
 */
const gchar*
gtd_import_export_provider_get_name (GtdImportExportProvider *provider)
{
  g_return_val_if_fail (GTD_IS_IMPORT_EXPORT_PROVIDER (provider),
                        NULL);
  g_return_val_if_fail (GTD_IMPORT_EXPORT_PROVIDER_GET_IFACE (provider)->get_name,
                        NULL);

  return GTD_IMPORT_EXPORT_PROVIDER_GET_IFACE (provider)->get_name (provider);
}

/**
 * gtd_import_export_provider_get_provider_type:
 * @provider: a #GtdImportExportProvider
 *
 * Retrieves the type of the @provider. This should return the
 * same value, regardless of the account name.
 *
 * For example: "todoist", "todo-txt" or "google"
 *
 * Returns: (transfer none): the type of the @provider
 */
const gchar*
gtd_import_export_provider_get_provider_type (GtdImportExportProvider *provider)
{
  g_return_val_if_fail (GTD_IS_IMPORT_EXPORT_PROVIDER (provider),
                        NULL);
  g_return_val_if_fail (GTD_IMPORT_EXPORT_PROVIDER_GET_IFACE (provider)->get_provider_type,
                        NULL);

  return GTD_IMPORT_EXPORT_PROVIDER_GET_IFACE (provider)->get_provider_type (provider);
}

/**
 * gtd_import_export_provider_get_description:
 * @provider: a #GtdImportExportProvider
 *
 * Retrieves the description of @provider.
 *
 * Returns: (transfer none): the description of @provider
 */
const gchar*
gtd_import_export_provider_get_description (GtdImportExportProvider *provider)
{
  g_return_val_if_fail (GTD_IS_IMPORT_EXPORT_PROVIDER (provider),
                        NULL);
  g_return_val_if_fail (GTD_IMPORT_EXPORT_PROVIDER_GET_IFACE (provider)->get_description,
                        NULL);

  return GTD_IMPORT_EXPORT_PROVIDER_GET_IFACE (provider)->get_description (provider);
}

/**
 * gtd_import_export_provider_get_enabled:
 * @provider: a #GtdImportExportProvider
 *
 * Retrieves whether @provider is enabled or not. A disabled
 * provider cannot be selected to import or export tasks or
 * tasklists from.
 *
 * Returns: %TRUE if provider is enabled, %FALSE otherwise.
 */
gboolean
gtd_import_export_provider_get_enabled (GtdImportExportProvider *provider)
{
  g_return_val_if_fail (GTD_IS_IMPORT_EXPORT_PROVIDER (provider),
                        FALSE);
  g_return_val_if_fail (GTD_IMPORT_EXPORT_PROVIDER_GET_IFACE (provider)->get_enabled,
                        FALSE);

  return GTD_IMPORT_EXPORT_PROVIDER_GET_IFACE (provider)->get_enabled (provider);
}

/**
 * gtd_import_export_provider_refresh:
 * @provider: a #GtdImportExportProvider
 *
 * Asks the provider to refresh. Online providers may want to
 * synchronize tasks and tasklists, credentials, etc, when this
 * is called.
 *
 * This is an optional feature. Providers that do not implement
 * the "refresh" vfunc will be ignored.
 */
void
gtd_import_export_provider_refresh (GtdImportExportProvider *provider)
{
  g_return_if_fail (GTD_IS_IMPORT_EXPORT_PROVIDER (provider));

  if (GTD_IMPORT_EXPORT_PROVIDER_GET_IFACE (provider)->refresh)
    GTD_IMPORT_EXPORT_PROVIDER_GET_IFACE (provider)->refresh (provider);
}

/**
 * gtd_import_export_provider_get_icon:
 * @provider: a #GtdImportExportProvider
 *
 * The icon of @provider.
 *
 * Returns: (transfer none): a #GIcon
 */
GIcon*
gtd_import_export_provider_get_icon (GtdImportExportProvider *provider)
{
  g_return_val_if_fail (GTD_IS_IMPORT_EXPORT_PROVIDER (provider),
                        NULL);
  g_return_val_if_fail (GTD_IMPORT_EXPORT_PROVIDER_GET_IFACE (provider)->get_icon,
                        NULL);

  return GTD_IMPORT_EXPORT_PROVIDER_GET_IFACE (provider)->get_icon (provider);
}
