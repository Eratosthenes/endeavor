/* gtd-todo-txt-parser.c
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

#define G_LOG_DOMAIN "GtdTodoTxtParser"

#include "gtd-debug.h"
#include "gtd-todo-txt-parser.h"

#include <glib/gi18n.h>


G_DEFINE_QUARK (GtdTodoTxtParserError, gtd_todo_txt_parser_error)


typedef enum
{
  TOKEN_START,
  TOKEN_COMPLETE,
  TOKEN_COMPLETION_DATE,
  TOKEN_CREATION_DATE,
  TOKEN_DESCRIPTION, /* This is the GtdTask Title, although it's a todo.txt description */
  TOKEN_TAG_DUE_DATE,
  TOKEN_TAG_DESCRIPTION, /* This is the GtdTask Description */
  TOKEN_CONTEXT_IMPORTANT,
  TOKEN_UNSUPPORTED
} Token;

typedef struct
{
  Token               last_token;
  gboolean            in_description;
} GtdTodoTxtParserState;


static GDateTime*
parse_date (const gchar *token)
{
  GDateTime *dt;
  GDate date;
  gint year;
  gint month;
  gint day;

  dt = NULL;
  g_date_clear (&date, 1);
  g_date_set_parse (&date, token);

  if (!g_date_valid (&date))
    return NULL;

  year = g_date_get_year (&date);
  month = g_date_get_month (&date);
  day = g_date_get_day (&date);

  dt = g_date_time_new_utc (year, month, day, 0, 0, 0);

  return dt;
}

static gboolean
is_date (const gchar *dt)
{
  GDate date;

  g_date_clear (&date, 1);
  g_date_set_parse (&date, dt);

  return g_date_valid (&date);
}

static Token
parse_token_id (const gchar           *token,
                GtdTodoTxtParserState *state)
{
  gint token_length;

  token_length = strlen (token);

  if (g_strcmp0 (token, "x") == 0)
    return TOKEN_COMPLETE;

  if (token_length == 3 && token[0] == '(' && token[2] == ')') {
    GTD_TODO ("Token Priority");
    return TOKEN_UNSUPPORTED;
  }

  if ((state->last_token == TOKEN_COMPLETE) &&
      is_date (token))
    return TOKEN_COMPLETION_DATE;

  if (state->last_token == TOKEN_COMPLETION_DATE && is_date (token))
    return TOKEN_CREATION_DATE;

  if (state->last_token == TOKEN_COMPLETE ||
      state->last_token == TOKEN_COMPLETION_DATE ||
      state->last_token == TOKEN_CREATION_DATE)
    return TOKEN_DESCRIPTION;

  if (g_str_has_prefix (token , "due:"))
    return TOKEN_TAG_DUE_DATE;

  if (state->in_description && g_str_has_prefix (token , "desc:"))
    return TOKEN_TAG_DESCRIPTION;

  if (state->in_description && g_strcmp0 (token , "+important"))
    return TOKEN_CONTEXT_IMPORTANT;

  return TOKEN_UNSUPPORTED;
}

static GStrv
tokenize_line (const gchar *line,
               const gchar *delimiter)
{
  GStrv tokens = NULL;
  gsize i;

  tokens = g_strsplit (line, delimiter, -1);

  for (i = 0; tokens && tokens[i]; i++)
    g_strstrip (tokens[i]);

  return tokens;
}

/**
 * get_line_indentation:
 * @line: the tasklist line to be parsed
 *
 * Parses indentation level of a task line
 *
 * Returns: indentation level or -1 if error
 */
static gint
get_line_indentation (const gchar  *line,
                      GError      **error)
{
  guint indent_level = 0;
  guint leading_space = 0;
  guint i;

  GTD_ENTRY;

  for (i = 0; line[i] != '\0'; i++)
    {
      if (line[i] == ' ')
        {
          leading_space += 1;
        }
      else if (line[i] == '\t')
        {
          g_set_error (error,
                       GTD_TODO_TXT_PARSER_ERROR,
                       GTD_TODO_TXT_PARSER_INVALID_INDENT,
                       "Invalid tabs found in task indentation");

          GTD_RETURN (-1);
        }
      else
        {
          break;
        }
    }

  indent_level = leading_space / INDENT_LEN;

  GTD_RETURN (indent_level);
}

/**
 * gtd_todo_txt_parser_parse_task:
 * @line: A line from a todo.txt
 *
 * Parses a todo.txt line into a #GtdTask
 *
 * Returns: A #GtdTask
 */
GtdTask*
gtd_todo_txt_parser_parse_task (const gchar  *line,
                                GError      **error)
{
  GTD_ENTRY;

  g_autoptr (GtdTask) task = NULL;
  GtdTodoTxtParserState state;
  g_auto (GStrv) tokens = NULL;
  GDateTime *dt;
  Token token_id;
  gint indent;
  guint i;

  dt = NULL;
  state.last_token = TOKEN_START;
  state.in_description = FALSE;
  indent = get_line_indentation (line, error);

  if (indent == -1)
    return NULL;

  task = gtd_task_new ();
  tokens = tokenize_line (line, " ");

  for (i = 0; tokens && tokens[i]; i++)
    {
      const gchar *token;

      token = tokens[i];
      token_id = parse_token_id (token, &state);

      switch (token_id)
        {
        case TOKEN_COMPLETE:
          gtd_task_set_complete (task, TRUE);
          break;

        case TOKEN_CREATION_DATE:
          dt = parse_date (token);
          gtd_task_set_creation_date (task, dt);
          break;

        case TOKEN_DESCRIPTION:
          gtd_task_set_title (task, token);
          break;

        case TOKEN_TAG_DUE_DATE:
          dt = parse_date (token + strlen ("due:"));
          gtd_task_set_due_date (task, dt);
          break;

        case TOKEN_TAG_DESCRIPTION:
          gtd_task_set_description (task, token);
          break;

        case TOKEN_CONTEXT_IMPORTANT:
          gtd_task_set_important (task, true);
          break;

        case TOKEN_UNSUPPORTED:
          g_set_error (error,
                       GTD_TODO_TXT_PARSER_ERROR,
                       GTD_TODO_TXT_PARSER_UNSUPPORTED_TOKEN,
                       "Unsupported token found in line");
          break;

        case TOKEN_COMPLETION_DATE:
        case TOKEN_START:
        default:
          break;
        }

      state.last_token = token_id;
    }

  g_object_set_data (G_OBJECT (task), "indent", GINT_TO_POINTER (indent));

  GTD_RETURN (g_steal_pointer (&task));
}

/**
 * gtd_todo_txt_parser_format_task:
 * @task: A #GtdTask to format
 *
 * Converts a #GtdTask to a formatted todo.txt task
 *
 * Returns: A formatted todo.txt line
 */
gchar *
gtd_todo_txt_parser_format_task (GtdTask      *task,
                                 GError      **error)
{
  GTD_ENTRY;

  g_autofree gchar *complete = NULL;
  g_autofree gchar *important = NULL;
  g_autofree gchar *completion_date = NULL;
  g_autofree gchar *creation_date = NULL;
  g_autofree const gchar *title = gtd_task_get_title (task);
  g_autofree gchar *due_date = NULL;
  g_autofree const gchar *description = NULL;

  if (gtd_task_get_complete (task) == true) {
    /* todo.txt looks for a generic "x" to mark completion */
    complete = "x";
  }

  if (gtd_task_get_important (task) == true) {
    important = "+important";
  }

  description = gtd_task_get_description (task);

  completion_date = g_date_time_format (gtd_task_get_completion_date (task),
                                        "F");
  creation_date = g_date_time_format (gtd_task_get_creation_date (task),
                                      "F");
  due_date = g_date_time_format (gtd_task_get_due_date (task),
                                 "F");

  GTD_RETURN (g_strdup_printf ("%s %s %s %s %s %s %s",
                               complete ? complete : "",
                               completion_date ? completion_date : "",
                               creation_date ? creation_date : "",
                               title,
                               important ? important : "",
                               g_strdup_printf ("desc:%s", description),
                               g_strdup_printf ("due:%s", due_date)));
}
