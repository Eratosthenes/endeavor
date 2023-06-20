/* gtd-colour-button.c
 *
 * Copyright 2018-2020 Georges Basile Stavracas Neto <georges.stavracas@gmail.com>
 * Copyright 2023 Jamie Murphy <jmurphy@gnome.org>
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

#define G_LOG_DOMAIN "GtdcolourButton"

#include "gtd-colour-button.h"
#include "gtd-utils.h"

#define INTENSITY(r, g, b) ((r) * 0.30 + (g) * 0.59 + (b) * 0.11)

struct _GtdcolourButton
{
  GtkWidget           parent;

  GdkRGBA             colour;
};

G_DEFINE_TYPE (GtdcolourButton, gtd_colour_button, GTK_TYPE_WIDGET)

enum
{
  PROP_0,
  PROP_colour,
  N_PROPS
};

static GParamSpec *properties [N_PROPS];


/*
 * GtkWidget overrides
 */

static void
gtd_colour_button_snapshot (GtkWidget   *widget,
                           GtkSnapshot *snapshot)
{
  GtdcolourButton *self = GTD_colour_BUTTON (widget);
  graphene_rect_t bounds;

  if (gtk_widget_compute_bounds (widget,
                                 gtk_widget_get_parent (widget), &bounds))
    {
      gtk_snapshot_save (snapshot);

      gtk_snapshot_append_color (snapshot, &self->colour, &bounds);

      gtk_snapshot_restore (snapshot);
    }
}


/*
 * GObject overrides
 */

static void
gtd_colour_button_get_property (GObject    *object,
                               guint       prop_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  GtdcolourButton *self = GTD_colour_BUTTON (object);

  switch (prop_id)
    {
    case PROP_colour:
      g_value_set_boxed (value, &self->colour);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
gtd_colour_button_set_property (GObject      *object,
                               guint         prop_id,
                               const GValue *value,
                               GParamSpec   *pspec)
{
  GtdcolourButton *self = GTD_colour_BUTTON (object);

  switch (prop_id)
    {
    case PROP_colour:
      gtd_colour_button_set_colour (self, g_value_get_boxed (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
gtd_colour_button_class_init (GtdcolourButtonClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->get_property = gtd_colour_button_get_property;
  object_class->set_property = gtd_colour_button_set_property;
  widget_class->snapshot = gtd_colour_button_snapshot;

  properties[PROP_colour] = g_param_spec_boxed ("colour", "colour", "colour of the button",
                                               GDK_TYPE_RGBA,
                                               G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, properties);

  gtk_widget_class_set_css_name (widget_class, "colourbutton");
  gtk_widget_class_set_layout_manager_type (widget_class, GTK_TYPE_BIN_LAYOUT);
}

static void
gtd_colour_button_init (GtdcolourButton *self)
{
  gtk_widget_set_can_focus (GTK_WIDGET (self), TRUE);
}

GtkWidget*
gtd_colour_button_new (const GdkRGBA *colour)
{
  return g_object_new (GTD_TYPE_colour_BUTTON,
                       "colour", colour,
                       "overflow", GTK_OVERFLOW_HIDDEN,
                       NULL);
}

const GdkRGBA*
gtd_colour_button_get_colour (GtdcolourButton *self)
{
  g_return_val_if_fail (GTD_IS_colour_BUTTON (self), NULL);

  return &self->colour;
}

void
gtd_colour_button_set_colour (GtdcolourButton *self,
                            const GdkRGBA  *colour)
{
  g_return_if_fail (GTD_IS_colour_BUTTON (self));

  if (gdk_rgba_equal (&self->colour, colour))
    return;

  self->colour = *colour;
  self->colour.alpha = 1.0;

  /* ... and adjust the icon colour */
  if (INTENSITY (self->colour.red, self->colour.green, self->colour.blue) > 0.5)
    {
      gtk_widget_add_css_class (GTK_WIDGET (self), "light");
      gtk_widget_remove_css_class (GTK_WIDGET (self), "dark");
    }
  else
    {
      gtk_widget_add_css_class (GTK_WIDGET (self), "dark");
      gtk_widget_remove_css_class (GTK_WIDGET (self), "light");
    }

  gtk_widget_queue_draw (GTK_WIDGET (self));
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_colour]);
}

