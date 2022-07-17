/* gtd-provider-todo-txt.h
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

#ifndef GTD_PROVIDER_TODO_TXT_H
#define GTD_PROVIDER_TODO_TXT_H

#include "endeavour.h"
#include "gtd-import-export-provider.h"

#include <glib.h>

G_BEGIN_DECLS

#define GTD_TYPE_PROVIDER_TODO_TXT (gtd_provider_todo_txt_get_type())
G_DECLARE_FINAL_TYPE (GtdProviderTodoTxt, gtd_provider_todo_txt, GTD, PROVIDER_TODO_TXT, GtdObject)

GtdProviderTodoTxt* gtd_provider_todo_txt_new                    ();

G_END_DECLS

#endif /* GTD_PROVIDER_TODO_TXT_H */
