/* File: pencil_feature_painter.c; Copyright and License: see below */

#include "pencil_feature_painter.h"
#include "layout/layout_visible_set.h"
#include "u8/u8_trace.h"
#include <pango/pangocairo.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

void pencil_feature_painter_init( pencil_feature_painter_t *this_ )
{
    U8_TRACE_BEGIN();

    pencil_marker_init( &((*this_).marker) );
    draw_feature_label_init( &((*this_).draw_feature_label) );
    draw_feature_symbol_init( &((*this_).draw_feature_symbol) );

    U8_TRACE_END();
}

void pencil_feature_painter_destroy( pencil_feature_painter_t *this_ )
{
    U8_TRACE_BEGIN();

    draw_feature_symbol_destroy( &((*this_).draw_feature_symbol) );
    draw_feature_label_destroy( &((*this_).draw_feature_label) );
    pencil_marker_destroy( &((*this_).marker) );

    U8_TRACE_END();
}

void pencil_feature_painter_draw( pencil_feature_painter_t *this_,
                                  const layout_feature_t *layouted_feature,
                                  bool mark_focused,
                                  bool mark_highlighted,
                                  bool mark_selected,
                                  bool gray_out,
                                  layout_relationship_iter_t *relationships,
                                  const data_profile_part_t *profile,
                                  const pencil_size_t *pencil_size,
                                  PangoLayout *layout,
                                  cairo_t *cr )
{
    U8_TRACE_BEGIN();
    assert( NULL != profile );
    assert( NULL != pencil_size );
    assert( NULL != layouted_feature );
    assert( NULL != layout );
    assert( NULL != cr );

    const data_feature_t *the_feature = layout_feature_get_data_const( layouted_feature );
    const geometry_rectangle_t *const feature_symbol_box = layout_feature_get_symbol_box_const( layouted_feature );

    if ( data_feature_is_valid( the_feature ) )
    {
        U8_TRACE_INFO_INT("drawing feature id", data_feature_get_row( the_feature ) );

        /* select color */
        GdkRGBA foreground_color;
        {
            if ( mark_highlighted )
            {
                foreground_color = pencil_size_get_highlight_color( pencil_size );
            }
            else if ( gray_out )
            {
                foreground_color = pencil_size_get_gray_out_color( pencil_size );
            }
            else
            {
                foreground_color = pencil_size_get_standard_color( pencil_size );
            }
            cairo_set_source_rgba( cr, foreground_color.red, foreground_color.green, foreground_color.blue, foreground_color.alpha );
        }

        switch ( data_feature_get_main_type (the_feature) )
        {
            case DATA_FEATURE_TYPE_PORT:  /* or */
            case DATA_FEATURE_TYPE_IN_PORT_PIN:  /* or */
            case DATA_FEATURE_TYPE_OUT_PORT_PIN:
            {
                pencil_feature_painter_private_draw_port_pin_icon( this_,
                                                                   layouted_feature,
                                                                   &foreground_color,
                                                                   pencil_size,
                                                                   cr
                                                                 );
            }
            break;

            case DATA_FEATURE_TYPE_ENTRY:  /* or */
            case DATA_FEATURE_TYPE_EXIT:
            {
                pencil_feature_painter_private_draw_entry_exit_icon( this_,
                                                                     layouted_feature,
                                                                     &foreground_color,
                                                                     pencil_size,
                                                                     cr
                                                                   );
            }
            break;

            case DATA_FEATURE_TYPE_PROVIDED_INTERFACE:  /* or */
            case DATA_FEATURE_TYPE_REQUIRED_INTERFACE:
            {
                pencil_feature_painter_private_draw_interface_icon( this_,
                                                                    layouted_feature,
                                                                    &foreground_color,
                                                                    pencil_size,
                                                                    cr
                                                                  );
            }
            break;

            case DATA_FEATURE_TYPE_LIFELINE:
            {
                pencil_feature_painter_private_draw_lifeline_icon( this_,
                                                                   layouted_feature,
                                                                   mark_highlighted,
                                                                   relationships,
                                                                   pencil_size,
                                                                   cr
                                                                 );
            }
            break;

            case DATA_FEATURE_TYPE_PROPERTY: /* or */
            case DATA_FEATURE_TYPE_OPERATION: /* or */
            case DATA_FEATURE_TYPE_TAGGED_VALUE:
            {
                /* no icon */
            }
            break;

            default:
            {
                U8_LOG_ANOMALY("unknown feature type in pencil_feature_painter_draw");
                /* this may happen if a new database file has been read by an old program version */
                /* no icon */
            }
            break;
        }

        /* draw the label */
        draw_feature_label_draw_key_and_value( &((*this_).draw_feature_label),
                                               layout_feature_get_data_const( layouted_feature ),
                                               profile,
                                               &foreground_color,
                                               layout_feature_get_label_box_const( layouted_feature ),
                                               pencil_size,
                                               layout,
                                               cr
                                             );

        if ( mark_selected )
        {
            pencil_marker_mark_selected_rectangle( &((*this_).marker), *feature_symbol_box, cr );
        }

        if ( mark_focused )
        {
            pencil_marker_mark_focused_rectangle( &((*this_).marker), *feature_symbol_box, cr );
        }
    }
    else
    {
        U8_LOG_ERROR("invalid visible feature in array!");
    }

    U8_TRACE_END();
}

void pencil_feature_painter_private_draw_lifeline_icon ( pencil_feature_painter_t *this_,
                                                         const layout_feature_t *layouted_feature,
                                                         bool marked,
                                                         layout_relationship_iter_t *relationships,
                                                         const pencil_size_t *pencil_size,
                                                         cairo_t *cr )
{
    U8_TRACE_BEGIN();
    assert( NULL != pencil_size );
    assert( NULL != layouted_feature );
    assert( NULL != cr );

    /* reset the draw_feature_symbol helper class */
    draw_feature_symbol_reinit( &((*this_).draw_feature_symbol) );

    const geometry_rectangle_t *const feature_symbol_box = layout_feature_get_symbol_box_const( layouted_feature );
    const data_feature_t *const feature_data = layout_feature_get_data_const( layouted_feature );
    const data_id_t feature_id = data_feature_get_data_id( feature_data );

    if ( GEOMETRY_DIRECTION_RIGHT == layout_feature_get_icon_direction( layouted_feature ) )
    {
        /* lifeline in timing diagrams */
        bool past_active = false;  /* flag that tells if the line left of the current drawing position is active (bold) or inactive (dashed) */
        while ( layout_relationship_iter_has_next( relationships ) )
        {
            const layout_relationship_t *const message_layout = layout_relationship_iter_next( relationships );
            const data_relationship_t *const message_data = layout_relationship_get_data_const( message_layout );
            const data_relationship_type_t message_type = data_relationship_get_main_type( message_data );
            const data_id_t from_feat = data_relationship_get_from_feature_data_id( message_data );
            const data_id_t to_feat = data_relationship_get_to_feature_data_id( message_data );
            const bool depart_from_here = data_id_equals( &feature_id, &from_feat );
            const bool arrive_here = data_id_equals( &feature_id, &to_feat );

            if ((( message_type == DATA_RELATIONSHIP_TYPE_UML_SYNC_CALL )
                || ( message_type == DATA_RELATIONSHIP_TYPE_UML_RETURN_CALL ))
                && ( depart_from_here || arrive_here ))
            {
                /* determine x location */
                const geometry_connector_t *const conn = layout_relationship_get_shape_const( message_layout );
                if ( arrive_here )
                {
                    const double x1 = geometry_connector_get_destination_end_x( conn );
                    draw_feature_symbol_draw_timeline( &((*this_).draw_feature_symbol),
                                                       feature_symbol_box,
                                                       x1,   /* to_x */
                                                       true,  /* active */
                                                       pencil_size,
                                                       cr
                                                     );
                    past_active = false;  /* note that we are traversing backwards in time */
                }
                if ( depart_from_here )
                {
                    const double x2 = geometry_connector_get_source_end_x( conn );
                    draw_feature_symbol_draw_timeline( &((*this_).draw_feature_symbol),
                                                       feature_symbol_box,
                                                       x2,   /* to_x */
                                                       false,  /* active */
                                                       pencil_size,
                                                       cr
                                                     );
                    past_active = true;  /* note that we are traversing backwards in time */
                }


            }
        }
        draw_feature_symbol_draw_timeline( &((*this_).draw_feature_symbol),
                                           feature_symbol_box,
                                           -INFINITY,   /* to_x */
                                           past_active,  /* active */
                                           pencil_size,
                                           cr
                                         );
    }
    else if ( GEOMETRY_DIRECTION_DOWN == layout_feature_get_icon_direction( layouted_feature ) )
    {
        /* lifeline in sequence diagrams */
        uint32_t past_depth = 0;  /* estimated depth of activity bars above the current drawing position */
        while ( layout_relationship_iter_has_next( relationships ) )
        {
            const layout_relationship_t *const message_layout = layout_relationship_iter_next( relationships );
            const data_relationship_t *const message_data = layout_relationship_get_data_const( message_layout );
            const data_relationship_type_t message_type = data_relationship_get_main_type( message_data );
            const data_id_t from_feat = data_relationship_get_from_feature_data_id( message_data );
            const data_id_t to_feat = data_relationship_get_to_feature_data_id( message_data );
            const bool depart_from_here = data_id_equals( &feature_id, &from_feat );
            const bool arrive_here = data_id_equals( &feature_id, &to_feat );

            if ((( message_type == DATA_RELATIONSHIP_TYPE_UML_SYNC_CALL )
                || ( message_type == DATA_RELATIONSHIP_TYPE_UML_RETURN_CALL ))
                && ( depart_from_here || arrive_here ))
            {
                /* determine y location */
                const geometry_connector_t *const conn = layout_relationship_get_shape_const( message_layout );
                if ( arrive_here && ( message_type == DATA_RELATIONSHIP_TYPE_UML_SYNC_CALL ))
                {
                    /* past_depth = ( past_depth == 0 ) ? 1 : past_depth; */  /* adjust the estimation when there is an arriving edge */
                    const double y1 = geometry_connector_get_destination_end_y( conn );
                    draw_feature_symbol_draw_execution_spec( &((*this_).draw_feature_symbol),
                                                             feature_symbol_box,
                                                             y1,   /* to_y */
                                                             past_depth,  /* depth */
                                                             pencil_size,
                                                             cr
                                                           );
                    past_depth = ( past_depth > 0 ) ? ( past_depth - 1 ) : 0;  /* decrease the depth of activity bars */
                }
                if ( depart_from_here && ( message_type == DATA_RELATIONSHIP_TYPE_UML_RETURN_CALL ) )
                {
                    const double y2 = geometry_connector_get_source_end_y( conn );
                    draw_feature_symbol_draw_execution_spec( &((*this_).draw_feature_symbol),
                                                             feature_symbol_box,
                                                             y2,   /* to_y */
                                                             past_depth,  /* depth */
                                                             pencil_size,
                                                             cr
                                                           );
                    past_depth = past_depth + 1;  /* increase the depth of activity bars */
                }
            }
        }
        draw_feature_symbol_draw_execution_spec( &((*this_).draw_feature_symbol),
                                                 feature_symbol_box,
                                                 -INFINITY,   /* to_y */
                                                 past_depth,  /* depth */
                                                 pencil_size,
                                                 cr
                                               );
    }
    else
    {
        /* lifeline in communication and interaction overview diagrams, */
        /* or comments in other interaction diagrams */
        /* are only drawn if highlighted (marked): */
        draw_feature_symbol_draw_life_rectangle( &((*this_).draw_feature_symbol),
                                                 feature_symbol_box,
                                                 marked,
                                                 pencil_size,
                                                 cr
                                               );
    }

    U8_TRACE_END();
}

void pencil_feature_painter_private_draw_port_pin_icon ( pencil_feature_painter_t *this_,
                                                         const layout_feature_t *layouted_feature,
                                                         const GdkRGBA *foreground_color,
                                                         const pencil_size_t *pencil_size,
                                                         cairo_t *cr )
{
    U8_TRACE_BEGIN();
    assert( NULL != foreground_color );
    assert( NULL != layouted_feature );
    assert( NULL != pencil_size );
    assert( NULL != cr );

    const geometry_rectangle_t *const symbol_box_bounds = layout_feature_get_symbol_box_const( layouted_feature );

    draw_feature_symbol_draw_port_pin( &((*this_).draw_feature_symbol),
                                       symbol_box_bounds,
                                       layout_feature_get_icon_direction( layouted_feature ),
                                       foreground_color,
                                       pencil_size,
                                       cr
                                     );


    U8_TRACE_END();
}

void pencil_feature_painter_private_draw_entry_exit_icon ( pencil_feature_painter_t *this_,
                                                           const layout_feature_t *layouted_feature,
                                                           const GdkRGBA *foreground_color,
                                                           const pencil_size_t *pencil_size,
                                                           cairo_t *cr )
{
    U8_TRACE_BEGIN();
    assert( NULL != layouted_feature );
    assert( NULL != foreground_color );
    assert( NULL != pencil_size );
    assert( NULL != cr );

    const data_feature_t *the_feature = layout_feature_get_data_const( layouted_feature );
    const geometry_rectangle_t *const symbol_box_bounds = layout_feature_get_symbol_box_const( layouted_feature );

    draw_feature_symbol_draw_entry_exit( &((*this_).draw_feature_symbol),
                                         symbol_box_bounds,
                                         ( data_feature_get_main_type( the_feature ) == DATA_FEATURE_TYPE_EXIT ),
                                         foreground_color,
                                         pencil_size,
                                         cr
                                       );

    U8_TRACE_END();
}

void pencil_feature_painter_private_draw_interface_icon ( pencil_feature_painter_t *this_,
                                                          const layout_feature_t *layouted_feature,
                                                          const GdkRGBA *foreground_color,
                                                          const pencil_size_t *pencil_size,
                                                          cairo_t *cr )
{
    U8_TRACE_BEGIN();
    assert( NULL != layouted_feature );
    assert( NULL != foreground_color );
    assert( NULL != pencil_size );
    assert( NULL != cr );

    const geometry_rectangle_t *const symbol_box_bounds = layout_feature_get_symbol_box_const( layouted_feature );

    draw_feature_symbol_draw_interface( &((*this_).draw_feature_symbol),
                                        symbol_box_bounds,
                                        layout_feature_get_icon_direction( layouted_feature ),
                                        foreground_color,
                                        pencil_size,
                                        cr
                                      );


    U8_TRACE_END();
}


/*
Copyright 2017-2026 Andreas Warnke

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
