/* gtd-create-list-dialog.h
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

#ifndef GTD_CREATE_LIST_DIALOG_H
#define GTD_CREATE_LIST_DIALOG_H

#include <adwaita.h>

G_BEGIN_DECLS

#define GTD_TYPE_CREATE_LIST_DIALOG (gtd_create_list_dialog_get_type ())

G_DECLARE_FINAL_TYPE (GtdCreateListDialog, gtd_create_list_dialog, GTD, CREATE_LIST_DIALOG, AdwWindow)

GtkWidget *        gtd_create_list_dialog_new                     (GtkWindow *parent);

G_END_DECLS

#endif /* GTD_CREATE_LIST_DIALOG_H */
