/* File: gui_sketch_style.h; Copyright and License: see below */

#ifndef GUI_SKETCH_STYLE_H
#define GUI_SKETCH_STYLE_H

/* public file for the doxygen documentation: */
/*!
 *  \file
 *  \brief Provides a set of size values used to draw icons and boxes and text
 *         consistently by several gui_sketch_... sub widgets
 */

#include "pencil_size.h"
#include "pencil_color_scheme.h"
#include <pango/pangocairo.h>
#include <cairo.h>
#include "gui_gdk.h"
#include "gui_gtk.h"
#include <stdint.h>
#include <stdbool.h>

/*!
 *  \brief attributes of the gui_sketch_style_t
 */
struct gui_sketch_style_struct {
    pencil_size_t pencil_size;  /*!< size, color and font settings derived from pencil package */
    double snap_to_grid_distance;  /*!< number of pixels by which a classifier which is close to a grid position is snapped to the grid */
    int32_t snap_to_relationship;  /*!< number of pixels by which a mouse position is selecting a close-by relationship */
    /* Colors */
    GdkRGBA widget_bgcolor;  /*!< background color of all standard objects */
    GdkRGBA card_bgcolor;  /*!< background color of all currently selected objects (user selected set): pink */
    GdkRGBA highlight_bgcolor;  /*!< background color of the current highlighted/mouse over object: turquoise */
    GdkRGBA focus_line_color;  /*!< focus_line_color of the current focused object: yellow/black */
    GdkRGBA create_bgcolor;  /*!< background color while in create mode: orange */
    GdkRGBA inactive_bgcolor;  /*!< background color of not selected objects: gray */
    GtkSettings *gtk_settings_or_null;  /*!< allows to determine dark mode or other modes */
    pencil_color_scheme_t color_mode;  /*!< defines the color mode: dark or light */
};

typedef struct gui_sketch_style_struct gui_sketch_style_t;

/*!
 *  \brief initializes the size values
 *
 *  \param this_ pointer to own object attributes
 */
static inline void gui_sketch_style_init( gui_sketch_style_t *this_ );

/*!
 *  \brief destroys the gui_sketch_style_t
 *
 *  \param this_ pointer to own object attributes
 */
static inline void gui_sketch_style_destroy( gui_sketch_style_t *this_ );

/*!
 *  \brief gets the attribute of gui_sketch_style_t: snap_to_grid_distance
 *
 *  \param this_ pointer to own object attributes
 */
static inline double gui_sketch_style_get_snap_to_grid( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the attribute of gui_sketch_style_t: snap_to_relationship
 *
 *  \param this_ pointer to own object attributes
 */
static inline int32_t gui_sketch_style_get_snap_to_relationship( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the attribute of gui_sketch_style_t: pencil_size
 *
 *  \param this_ pointer to own object attributes
 */
static inline const pencil_size_t *gui_sketch_style_get_pencil_size( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the attribute of gui_sketch_style_t: footnote_font_size
 *
 *  \param this_ pointer to own object attributes
 */
static inline double gui_sketch_style_get_footnote_font_size( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the PangoFontDescription for the footnote font
 *
 *  \param this_ pointer to own object attributes
 */
static inline const PangoFontDescription *gui_sketch_style_get_footnote_font_description( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the attribute of gui_sketch_style_t: standard_font_size
 *
 *  \param this_ pointer to own object attributes
 */
static inline double gui_sketch_style_get_standard_font_size( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the PangoFontDescription for the standard font
 *
 *  \param this_ pointer to own object attributes
 */
static inline const PangoFontDescription *gui_sketch_style_get_standard_font_description( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the attribute of gui_sketch_style_t: title_font_size
 *
 *  \param this_ pointer to own object attributes
 */
static inline double gui_sketch_style_get_title_font_size( const gui_sketch_style_t *this_ );

/*!
 *  \brief determines PangoFontDescription for the title font
 *
 *  \param this_ pointer to own object attributes
 */
static inline const PangoFontDescription *gui_sketch_style_get_title_font_description( const gui_sketch_style_t *this_ );

/*!
 *  \brief proposes a tab size
 *
 *  \param this_ pointer to own object attributes
 */
static inline double gui_sketch_style_get_font_tab_size( const gui_sketch_style_t *this_ );

/*!
 *  \brief determines the gap between font lines
 *
 *  \param this_ pointer to own object attributes
 */
static inline double gui_sketch_style_get_font_line_gap( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the attribute of gui_sketch_style_t: standard_line_width
 *
 *  \param this_ pointer to own object attributes
 */
static inline double gui_sketch_style_get_standard_line_width( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the attribute of gui_sketch_style_t: bold_line_width
 *
 *  \param this_ pointer to own object attributes
 */
static inline double gui_sketch_style_get_bold_line_width( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the attribute of gui_sketch_style_t: standard_object_border aka gap
 *
 *  \param this_ pointer to own object attributes
 */
static inline double gui_sketch_style_get_standard_object_border( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the attribute of gui_sketch_style_t: preferred_object_distance
 *
 *  \param this_ pointer to own object attributes
 */
static inline double gui_sketch_style_get_preferred_object_distance( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the attribute of gui_sketch_style_t: standard_color
 *
 *  \param this_ pointer to own object attributes
 */
static inline GdkRGBA gui_sketch_style_get_standard_color( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the attribute of gui_sketch_style_t: select_color
 *
 *  \param this_ pointer to own object attributes
 */
static inline GdkRGBA gui_sketch_style_get_select_color( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the attribute of gui_sketch_style_t: highlight_color
 *
 *  \param this_ pointer to own object attributes
 */
static inline GdkRGBA gui_sketch_style_get_highlight_color( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the attribute of gui_sketch_style_t: focus_color
 *
 *  \param this_ pointer to own object attributes
 */
static inline GdkRGBA gui_sketch_style_get_focus_color( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the background-color attribute of gui_sketch_style_t: emphasized_bgcolor
 *
 *  \param this_ pointer to own object attributes
 */
static inline GdkRGBA gui_sketch_style_get_emphasized_bgcolor( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the attribute of gui_sketch_style_t: gray_out_color
 *
 *  \param this_ pointer to own object attributes
 */
static inline GdkRGBA gui_sketch_style_get_gray_out_color( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the background-color attribute of gui_sketch_style_t: widget_bgcolor
 *
 *  \param this_ pointer to own object attributes
 */
static inline GdkRGBA gui_sketch_style_get_widget_bgcolor( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the background-color attribute of gui_sketch_style_t: card_bgcolor
 *
 *  \param this_ pointer to own object attributes
 */
static inline GdkRGBA gui_sketch_style_get_card_bgcolor( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the background-color attribute of gui_sketch_style_t: highlight_bgcolor
 *
 *  \param this_ pointer to own object attributes
 */
static inline GdkRGBA gui_sketch_style_get_highlight_bgcolor( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the focus_line_color attribute of gui_sketch_style_t: focus_line_color
 *
 *  \param this_ pointer to own object attributes
 */
static inline GdkRGBA gui_sketch_style_get_focus_line_color( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the background-color attribute of gui_sketch_style_t: create_bgcolor
 *
 *  \param this_ pointer to own object attributes
 */
static inline GdkRGBA gui_sketch_style_get_create_bgcolor( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the background-color attribute of gui_sketch_style_t: inactive_bgcolor
 *
 *  \param this_ pointer to own object attributes
 */
static inline GdkRGBA gui_sketch_style_get_inactive_bgcolor( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the attribute of gtk_settings: dark_mode
 *
 *  \param this_ pointer to own object attributes
 */
static inline bool gui_sketch_style_private_is_dark_mode( const gui_sketch_style_t *this_ );

/*!
 *  \brief gets the attribute of gui_sketch_style_t: color_mode
 *
 *  \param this_ pointer to own object attributes
 */
static inline pencil_color_scheme_t gui_sketch_style_get_color_mode( const gui_sketch_style_t *this_ );

/*!
 *  \brief sets the color mode of gui_sketch_style_t and updates the colors
 *
 *  \param this_ pointer to own object attributes
 *  \param color_mode selects dark or light colors
 */
static inline void gui_sketch_style_set_color_mode( gui_sketch_style_t *this_, pencil_color_scheme_t color_mode );

#include "gui_sketch_style.inl"

#endif  /* GUI_SKETCH_STYLE_H */


/*
Copyright 2021-2026 Andreas Warnke

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/
