/* File: gui_sketch_style.inl; Copyright and License: see below */

#include "u8/u8_log.h"
#include "u8/u8_trace.h"
#include "utf8stringbuf/utf8string.h"
#include <stdlib.h>  /* for getenv */
#include <assert.h>

static const char *const GUI_SKETCH_STYLE_FONT_FAMILY = "Sans";

static inline void gui_sketch_style_init( gui_sketch_style_t *this_ )
{
    pencil_size_init_empty( &((*this_).pencil_size) );
    /* the grid is snapped to rather easily, there is no risk of accidentially selecting a close-by grid position */
    (*this_).snap_to_grid_distance = 8.000001;
    /* a relationship must be selected rather accurately, to avoid not being able to select something close by */
    (*this_).snap_to_relationship = 3;

    /* create an gtk_settings to determine dark mode or other modes */
    /* warning: gtk_settings_get_default may return NULL */
    (*this_).gtk_settings_or_null = gtk_settings_get_default();

    (*this_).color_mode
        = gui_sketch_style_private_is_dark_mode( this_ )
        ? PENCIL_COLOR_SCHEME_DARK
        : PENCIL_COLOR_SCHEME_LIGHT;
    gui_sketch_style_set_color_mode( this_, (*this_).color_mode );
}

static inline void gui_sketch_style_destroy( gui_sketch_style_t *this_ )
{
    /* unref the gtk_settings */
    if ( (*this_).gtk_settings_or_null != NULL )
    {
        /* no unref here, the gtk_settings_or_null is a singleton within gtk */
        /* g_object_unref( (*this_).gtk_settings_or_null ); */
        (*this_).gtk_settings_or_null = NULL;
    }

    pencil_size_destroy( &((*this_).pencil_size) );
}

static inline double gui_sketch_style_get_snap_to_grid( const gui_sketch_style_t *this_ )
{
    return (*this_).snap_to_grid_distance;
}

static inline int32_t gui_sketch_style_get_snap_to_relationship( const gui_sketch_style_t *this_ )
{
    return (*this_).snap_to_relationship;
}

static inline const pencil_size_t *gui_sketch_style_get_pencil_size( const gui_sketch_style_t *this_ )
{
    return &((*this_).pencil_size);
}

static inline double gui_sketch_style_get_footnote_font_size( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_footnote_font_size( &((*this_).pencil_size) );
}

static inline const PangoFontDescription *gui_sketch_style_get_footnote_font_description( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_footnote_font_description( &((*this_).pencil_size) );
}

static inline double gui_sketch_style_get_standard_font_size( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_standard_font_size( &((*this_).pencil_size) );
}

static inline const PangoFontDescription *gui_sketch_style_get_standard_font_description( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_standard_font_description( &((*this_).pencil_size) );
}

static inline double gui_sketch_style_get_title_font_size( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_title_font_size( &((*this_).pencil_size) );
}

static inline const PangoFontDescription *gui_sketch_style_get_title_font_description( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_title_font_description( &((*this_).pencil_size) );
}

static inline double gui_sketch_style_get_font_tab_size( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_font_tab_size( &((*this_).pencil_size) );
}

static inline double gui_sketch_style_get_font_line_gap( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_font_line_gap( &((*this_).pencil_size) );
}

static inline double gui_sketch_style_get_standard_line_width( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_standard_line_width( &((*this_).pencil_size) );
}

static inline double gui_sketch_style_get_bold_line_width( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_bold_line_width( &((*this_).pencil_size) );
}

static inline double gui_sketch_style_get_standard_object_border( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_standard_object_border( &((*this_).pencil_size) );
}

static inline double gui_sketch_style_get_preferred_object_distance( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_preferred_object_distance( &((*this_).pencil_size) );
}

static inline GdkRGBA gui_sketch_style_get_standard_color( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_standard_color( &((*this_).pencil_size) );
}

static inline GdkRGBA gui_sketch_style_get_select_color( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_select_color( &((*this_).pencil_size) );
}

static inline GdkRGBA gui_sketch_style_get_highlight_color( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_highlight_color( &((*this_).pencil_size) );
}

static inline GdkRGBA gui_sketch_style_get_focus_color( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_focus_color( &((*this_).pencil_size) );
}

static inline GdkRGBA gui_sketch_style_get_emphasized_bgcolor( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_emphasized_bgcolor( &((*this_).pencil_size) );
}

static inline GdkRGBA gui_sketch_style_get_gray_out_color( const gui_sketch_style_t *this_ )
{
    return pencil_size_get_gray_out_color( &((*this_).pencil_size) );
}

static inline GdkRGBA gui_sketch_style_get_widget_bgcolor( const gui_sketch_style_t *this_ )
{
    return (*this_).widget_bgcolor;
}

static inline GdkRGBA gui_sketch_style_get_card_bgcolor( const gui_sketch_style_t *this_ )
{
    return (*this_).card_bgcolor;
}

static inline GdkRGBA gui_sketch_style_get_highlight_bgcolor( const gui_sketch_style_t *this_ )
{
    return (*this_).highlight_bgcolor;
}

static inline GdkRGBA gui_sketch_style_get_focus_line_color( const gui_sketch_style_t *this_ )
{
    return (*this_).focus_line_color;
}

static inline GdkRGBA gui_sketch_style_get_create_bgcolor( const gui_sketch_style_t *this_ )
{
    return (*this_).create_bgcolor;
}

static inline GdkRGBA gui_sketch_style_get_inactive_bgcolor( const gui_sketch_style_t *this_ )
{
    return (*this_).inactive_bgcolor;
}

static inline bool gui_sketch_style_private_is_dark_mode( const gui_sketch_style_t *this_ )
{
    bool dark_mode = false;

    if ( (*this_).gtk_settings_or_null != NULL )
    {
#if GTK_CHECK_VERSION (4, 20, 0)
        GtkInterfaceColorScheme color_scheme = GTK_INTERFACE_COLOR_SCHEME_UNSUPPORTED;
        g_object_get( (*this_).gtk_settings_or_null,
                      "gtk-interface-color-scheme", 
                      &color_scheme,
                      NULL
                    );
        U8_TRACE_INFO_INT( "gtk-interface-color-scheme:", color_scheme );
        dark_mode |= ( color_scheme == GTK_INTERFACE_COLOR_SCHEME_DARK );
#endif

#if 0
        /* initialize GValue */
        GValue color_scheme_val = G_VALUE_INIT;

        /* set the expected type */
        g_value_init( &color_scheme_val, G_TYPE_ENUM );

        /* retrieve the property */
        g_object_get_property( G_OBJECT( (*this_).gtk_settings_or_null ), "gtk-interface-color-scheme", &color_scheme_val );

        /* extract the value */
        int color_scheme = g_value_get_enum( &color_scheme_val );
        U8_TRACE_INFO_INT( "gtk-interface-color-scheme:", color_scheme );
        dark_mode |= ( color_scheme == GTK_INTERFACE_COLOR_SCHEME_DARK );

        /* clean up memory */
        g_value_unset( &color_scheme_val );
#endif

        /* to allow dark mode also on windows, read the environment variable GTK_THEME */
        const char *theme = getenv("GTK_THEME");
        const bool overwrite_to_dark = ( theme != NULL ) ? (bool) utf8string_ends_with_str( theme, ":dark" ) : false;
        U8_TRACE_INFO_INT( "GTK_THEME:", overwrite_to_dark );

        dark_mode |= overwrite_to_dark;
    }

    return dark_mode;
}

static inline pencil_color_scheme_t gui_sketch_style_get_color_mode( const gui_sketch_style_t *this_ )
{
    return (*this_).color_mode;
}

static inline void gui_sketch_style_set_color_mode( gui_sketch_style_t *this_, pencil_color_scheme_t color_mode )
{
    pencil_size_set_color_mode( &((*this_).pencil_size), (*this_).color_mode );

    (*this_).color_mode = color_mode;

    if ( color_mode == PENCIL_COLOR_SCHEME_DARK )
    {
        (*this_).widget_bgcolor =         (GdkRGBA){ .red = 0.375,.green = 0.375,.blue = 0.375,.alpha = 1.0 };
        (*this_).card_bgcolor =           (GdkRGBA){ .red = 0.25, .green = 0.25, .blue = 0.25, .alpha = 1.0 };
        (*this_).highlight_bgcolor =      (GdkRGBA){ .red = 0.5,  .green = 0.5,  .blue = 0.5,  .alpha = 1.0 };
        (*this_).focus_line_color =       (GdkRGBA){ .red = 0.8,  .green = 0.75, .blue = 0.0,  .alpha = 1.0 };
        (*this_).create_bgcolor =         (GdkRGBA){ .red = 0.75, .green = 0.5,  .blue = 0.25, .alpha = 1.0 };
        (*this_).inactive_bgcolor =       (GdkRGBA){ .red = 0.375,.green = 0.375,.blue = 0.375,.alpha = 1.0 };
    }
    else /* light mode */
    {
        (*this_).widget_bgcolor =         (GdkRGBA){ .red = 0.75, .green = 0.75, .blue = 0.75, .alpha = 1.0 };
        (*this_).card_bgcolor =           (GdkRGBA){ .red = 1.0,  .green = 1.0,  .blue = 1.0,  .alpha = 1.0 };
        (*this_).highlight_bgcolor =      (GdkRGBA){ .red = 0.875,.green = 0.875,.blue = 0.875,.alpha = 1.0 };
        (*this_).focus_line_color =       (GdkRGBA){ .red = 0.0,  .green = 0.0,  .blue = 0.0,  .alpha = 1.0 };
        (*this_).create_bgcolor =         (GdkRGBA){ .red = 1.0,  .green = 0.75, .blue = 0.5,  .alpha = 1.0 };
        (*this_).inactive_bgcolor =       (GdkRGBA){ .red = 0.875,.green = 0.875,.blue = 0.875,.alpha = 1.0 };
    }
}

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
