/* File: pencil_relationship_painter.inl; Copyright and License: see below */

#include "u8/u8_log.h"
#include <assert.h>

static inline void pencil_relationship_painter_init( pencil_relationship_painter_t *this_ )
{
    U8_TRACE_BEGIN();

    draw_marker_init( &((*this_).marker) );
    draw_relationship_label_init( &((*this_).draw_relationship_label) );
    draw_relationship_shape_init( &((*this_).draw_relationship_shape) );

    U8_TRACE_END();
}

static inline void pencil_relationship_painter_destroy( pencil_relationship_painter_t *this_ )
{
    U8_TRACE_BEGIN();

    draw_relationship_shape_destroy( &((*this_).draw_relationship_shape) );
    draw_relationship_label_destroy( &((*this_).draw_relationship_label) );
    draw_marker_destroy( &((*this_).marker) );

    U8_TRACE_END();
}

static inline void pencil_relationship_painter_draw( pencil_relationship_painter_t *this_,
                                                     const layout_relationship_t *layouted_relationship,
                                                     bool mark_focused,
                                                     bool mark_highlighted,
                                                     bool mark_selected,
                                                     const data_profile_part_t *profile,
                                                     const pencil_size_t *pencil_size,
                                                     PangoLayout *layout,
                                                     cairo_t *cr )
{
    U8_TRACE_BEGIN();

    assert( NULL != layouted_relationship );
    assert( NULL != profile );
    assert( NULL != pencil_size );
    assert( NULL != layout );
    assert( NULL != cr );

    const data_relationship_t *const the_relationship
        = layout_relationship_get_data_const( layouted_relationship );

    if ( data_relationship_is_valid( the_relationship ) )
    {
        U8_TRACE_INFO_INT("drawing relationship id", data_relationship_get_row( the_relationship ) );

        GdkRGBA foreground_color;
        {
            if ( mark_highlighted )
            {
                foreground_color = pencil_size_get_highlight_color( pencil_size );
            }
            else if (( PENCIL_VISIBILITY_GRAY_OUT == layout_relationship_get_visibility( layouted_relationship ) )
                || ( PENCIL_VISIBILITY_IMPLICIT == layout_relationship_get_visibility( layouted_relationship ) ))
            {
                foreground_color = pencil_size_get_gray_out_color( pencil_size );
            }
            else
            {
                foreground_color = pencil_size_get_standard_color( pencil_size );
            }

        }

        /* draw the connector shape */
        const geometry_connector_t *const connector_shape
            = layout_relationship_get_shape_const( layouted_relationship );
        draw_relationship_shape_draw( &((*this_).draw_relationship_shape),
                                      connector_shape,
                                      data_relationship_get_main_type( the_relationship ),
                                      &foreground_color,
                                      pencil_size,
                                      layout,
                                      cr
                                    );

        /* draw the label */
        draw_relationship_label_draw_type_and_name ( &((*this_).draw_relationship_label),
                                                     the_relationship,
                                                     profile,
                                                     &foreground_color,
                                                     layout_relationship_get_label_box_const( layouted_relationship ),
                                                     pencil_size,
                                                     layout,
                                                     cr
                                                   );

        /* draw markers */
        if ( mark_selected )
        {
            const geometry_rectangle_t bounds
                = geometry_connector_get_bounding_rectangle( connector_shape );
            draw_marker_mark_selected_rectangle( &((*this_).marker), bounds, pencil_size, cr );
        }

        if ( mark_focused )
        {
            const geometry_rectangle_t bounds
                = geometry_connector_get_bounding_rectangle( connector_shape );
            draw_marker_mark_focused_rectangle( &((*this_).marker), bounds, pencil_size, cr );
        }
    }
    else
    {
        U8_LOG_ERROR("invalid relationship in array!");
    }

    U8_TRACE_END();
}


/*
 * Copyright 2026-2026 Andreas Warnke
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
