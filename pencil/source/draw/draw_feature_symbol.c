/* File: draw_feature_symbol.c; Copyright and License: see below */

#include "draw/draw_feature_symbol.h"
#include "u8/u8_trace.h"
#include "u8/u8_f64.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <math.h>

/*! where to place the control points of a bezier curve to get a good approximation for a 90 degree curve */
const static double BEZIER_CTRL_POINT_FOR_90_DEGREE_CIRCLE = 0.552284749831;
const static double SINE_OF_45_DEGREE = 0.707106781187;

void draw_feature_symbol_init( draw_feature_symbol_t *this_ )
{
    U8_TRACE_BEGIN();

    (*this_).last_depth = 0;
    (*this_).last_location = INFINITY;

    U8_TRACE_END();
}

void draw_feature_symbol_reinit( draw_feature_symbol_t *this_ )
{
    U8_TRACE_BEGIN();

    (*this_).last_depth = 0;
    (*this_).last_location = INFINITY;

    U8_TRACE_END();
}

void draw_feature_symbol_destroy( draw_feature_symbol_t *this_ )
{
    U8_TRACE_BEGIN();
    U8_TRACE_END();
}

void draw_feature_symbol_draw_execution_spec( draw_feature_symbol_t *this_,
                                              const geometry_rectangle_t *bounds,
                                              double to_y,
                                              uint32_t depth,
                                              const pencil_size_t *pencil_size,
                                              cairo_t *cr )
{
    U8_TRACE_BEGIN();
    assert ( NULL != bounds );
    assert ( NULL != pencil_size );
    assert ( NULL != cr );

    const double x = geometry_rectangle_get_center_x ( bounds );
    double top = geometry_rectangle_get_top ( bounds );
    double bottom = geometry_rectangle_get_bottom ( bounds );
    const double gap = pencil_size_get_preferred_object_distance( pencil_size );
    const double half_gap = 0.5 * gap;

    /* DRAW THE NON EXECUTION SPEC LIFELINES (DASHED LINE) */
    {
        double dashes[2];
        dashes[0] = 2.0 * pencil_size_get_line_dash_length( pencil_size );
        dashes[1] = 1.0 * pencil_size_get_line_dash_length( pencil_size );
        cairo_set_dash ( cr, dashes, 2, 0.0 );
    }

    /* do not fill the top gap with an execution specification bar */
    if (( to_y == ( -INFINITY ) )&&( depth != 0 ))
    {
        const double start_exec_bar = ( (*this_).last_location > ( top + gap ) ) ? ( top + gap ) : u8_f64_max2( (*this_).last_location, top );

        cairo_move_to ( cr, x, start_exec_bar );
        cairo_line_to ( cr, x, top );
        cairo_stroke (cr);

        /* overwrite top value by start_exec_bar */
        top = start_exec_bar;
    }

    /* do not fill the bottom gap with an execution specification bar */
    if (( (*this_).last_location == ( INFINITY ) )&&( depth != 0 ))
    {
        const double end_exec_bar = ( to_y < ( bottom - gap ) ) ? ( bottom - gap ) : u8_f64_min2( to_y, bottom );

        cairo_move_to ( cr, x, bottom );
        cairo_line_to ( cr, x, end_exec_bar );
        cairo_stroke (cr);

        /* overwrite bottom value by end_exec_bar */
        bottom = end_exec_bar;
    }

    /* draw a normal, dashed lifeline */
    if ( depth == 0 )
    {
        cairo_move_to ( cr, x, u8_f64_min2( (*this_).last_location, bottom ) );
        cairo_line_to ( cr, x, u8_f64_max2( to_y, top ) );
        cairo_stroke (cr);
    }

    /* restore cr drawing context */
    {
        cairo_set_dash ( cr, NULL, 0, 0.0 );
    }

    /* DRAW THE EXECUTION SPECIFICATION */

    /* draw the stacked activity bars */
    for ( int depth_run = 0; depth_run < depth; depth_run ++ )
    {
        cairo_move_to ( cr, x - half_gap + depth_run * half_gap, u8_f64_min2( (*this_).last_location, bottom ) );
        cairo_line_to ( cr, x - half_gap + depth_run * half_gap, u8_f64_max2( to_y, top ) );
        cairo_stroke (cr);
    }
    if ( depth > 0 )
    {
        cairo_move_to ( cr, x + half_gap * depth, u8_f64_min2( (*this_).last_location, bottom ) );
        cairo_line_to ( cr, x + half_gap * depth, u8_f64_max2( to_y, top ) );
        cairo_stroke (cr);
    }

    /* draw the top line of activity bars */
    const double half_line = 0.5 * pencil_size_get_standard_line_width( pencil_size );
    if (( to_y == ( -INFINITY ) )&&( depth != 0 ))
    {
        cairo_move_to ( cr, x - half_gap - half_line, top );
        cairo_line_to ( cr, x + depth * half_gap + half_line, top );
        cairo_stroke (cr);
    }

    /* draw the bottom line of activity bars */
    const int32_t keep_depth = u8_i32_min2( depth, (*this_).last_depth );
    const int32_t total_depth = u8_i32_max2( depth, (*this_).last_depth );
    if ( total_depth > keep_depth )
    {
        cairo_move_to ( cr, x - half_gap + keep_depth * half_gap - half_line, u8_f64_min2( (*this_).last_location, bottom ) );
        cairo_line_to ( cr, x + total_depth * half_gap + half_line, u8_f64_min2( (*this_).last_location, bottom ) );
        cairo_stroke (cr);
    }

    (*this_).last_depth = depth;
    (*this_).last_location = u8_f64_max2( to_y, top );

    U8_TRACE_END();
}

void draw_feature_symbol_draw_timeline( draw_feature_symbol_t *this_,
                                        const geometry_rectangle_t *bounds,
                                        double to_x,
                                        bool active,
                                        const pencil_size_t *pencil_size,
                                        cairo_t *cr )
{
    U8_TRACE_BEGIN();
    assert ( NULL != bounds );
    assert ( NULL != pencil_size );
    assert ( NULL != cr );

    const double left = geometry_rectangle_get_left ( bounds );
    const double right = geometry_rectangle_get_right ( bounds );
    const double y = geometry_rectangle_get_center_y ( bounds );

    if ( ! active )
    {
        double dashes[2];
        dashes[0] = 2.0 * pencil_size_get_line_dash_length( pencil_size );
        dashes[1] = 1.0 * pencil_size_get_line_dash_length( pencil_size );
        cairo_set_dash ( cr, dashes, 2, 0.0 );
    }
    else
    {
        cairo_set_line_width( cr, pencil_size_get_bold_line_width( pencil_size ) );
    }

    cairo_move_to ( cr, u8_f64_min2( (*this_).last_location, right ), y );
    cairo_line_to ( cr, u8_f64_max2( to_x, left ), y );
    cairo_stroke (cr);

    cairo_set_dash ( cr, NULL, 0, 0.0 );
    cairo_set_line_width( cr, pencil_size_get_standard_line_width( pencil_size ) );

    (*this_).last_location = u8_f64_max2( to_x, left );

    U8_TRACE_END();
}

void draw_feature_symbol_draw_life_rectangle( const draw_feature_symbol_t *this_,
                                              const geometry_rectangle_t *bounds,
                                              bool highlighted,
                                              const pencil_size_t *pencil_size,
                                              cairo_t *cr )
{
    U8_TRACE_BEGIN();
    assert ( NULL != bounds );
    assert ( NULL != pencil_size );
    assert ( NULL != cr );

    const double top = geometry_rectangle_get_top ( bounds );
    const double left = geometry_rectangle_get_left ( bounds );
    const double right = geometry_rectangle_get_right ( bounds );
    const double bottom = geometry_rectangle_get_bottom ( bounds );

    if ( highlighted )
    {
        double dashes[2];
        dashes[0] = 2.0 * pencil_size_get_line_dash_length( pencil_size );
        dashes[1] = 1.0 * pencil_size_get_line_dash_length( pencil_size );
        cairo_set_dash ( cr, dashes, 2, 0.0 );

        cairo_move_to ( cr, left, top );
        cairo_line_to ( cr, left, bottom );
        cairo_line_to ( cr, right, bottom );
        cairo_line_to ( cr, right, top );
        cairo_line_to ( cr, left, top );
        cairo_stroke (cr);

        cairo_set_dash ( cr, NULL, 0, 0.0 );
    }

    U8_TRACE_END();
}

void draw_feature_symbol_draw_port_pin( const draw_feature_symbol_t *this_,
                                        const geometry_rectangle_t *bounds,
                                        geometry_direction_t arrow,
                                        const GdkRGBA *color,
                                        const pencil_size_t *pencil_size,
                                        cairo_t *cr )
{
    U8_TRACE_BEGIN();
    assert( bounds != NULL );
    assert( color != NULL );
    assert( pencil_size != NULL );
    assert( cr != NULL );

    const double left = geometry_rectangle_get_left ( bounds );
    const double top = geometry_rectangle_get_top ( bounds );
    const double width = geometry_rectangle_get_width ( bounds );
    const double height = geometry_rectangle_get_height ( bounds );

    cairo_rectangle ( cr, left, top, width, height );

    /* Note: It is possible to read out the current color and set it again */
    /* but the interface for that looks like this might result in 1 additional memory allocation */
    /* which shall be avoided */
    /* cairo_pattern_t *const defined_color = cairo_get_source( cr ); */
    /* cairo_pattern_reference( defined_color );                      */
    /* ...                                                            */
    /* cairo_set_source( cr, defined_color );                         */
    /* cairo_pattern_destroy( defined_color );                        */

    const GdkRGBA bg_color
    = ( PENCIL_COLOR_SCHEME_DARK == pencil_size_get_color_mode( pencil_size ) )
    ? (GdkRGBA){ .red=0.25, .green=0.25, .blue=0.25, .alpha=1.0 }
    : (GdkRGBA){ .red=1.0, .green=1.0, .blue=1.0, .alpha=1.0 };
    cairo_set_source_rgba( cr, bg_color.red, bg_color.green, bg_color.blue, bg_color.alpha );  /* background */
    cairo_fill_preserve (cr);  /* preserve allows to use the path again below: */
    cairo_set_source_rgba( cr, color->red, color->green, color->blue, color->alpha );
    cairo_stroke (cr);

    /* draw the arrow */
    const double center_x = geometry_rectangle_get_center_x ( bounds );
    const double center_y = geometry_rectangle_get_center_y ( bounds );
    const double h_arrow_left = left + 0.25*width;
    const double h_arrow_right = left + 0.75*width;
    const double h_arrow_top = top + 0.25*height;
    const double h_arrow_bottom = top + 0.75*height;
    const double v_arrow_left = left + 0.25*width;
    const double v_arrow_right = left + 0.75*width;
    const double v_arrow_top = top + 0.25*height;
    const double v_arrow_bottom = top + 0.75*height;
    switch ( arrow )
    {
        case GEOMETRY_DIRECTION_LEFT:
        {
            cairo_move_to ( cr, h_arrow_left, center_y );
            cairo_line_to ( cr, h_arrow_right, center_y );
            cairo_move_to ( cr, h_arrow_right, h_arrow_top );
            cairo_line_to ( cr, h_arrow_left, center_y );
            cairo_line_to ( cr, h_arrow_right, h_arrow_bottom );

            cairo_stroke (cr);
        }
        break;

        case GEOMETRY_DIRECTION_UP:
        {
            cairo_move_to ( cr, center_x, v_arrow_top );
            cairo_line_to ( cr, center_x, v_arrow_bottom );
            cairo_move_to ( cr, v_arrow_left, v_arrow_bottom );
            cairo_line_to ( cr, center_x, v_arrow_top );
            cairo_line_to ( cr, v_arrow_right, v_arrow_bottom );

            cairo_stroke (cr);
        }
        break;

        case GEOMETRY_DIRECTION_RIGHT:
        {
            cairo_move_to ( cr, h_arrow_right, center_y );
            cairo_line_to ( cr, h_arrow_left, center_y );
            cairo_move_to ( cr, h_arrow_left, h_arrow_top );
            cairo_line_to ( cr, h_arrow_right, center_y );
            cairo_line_to ( cr, h_arrow_left, h_arrow_bottom );

            cairo_stroke (cr);
        }
        break;

        case GEOMETRY_DIRECTION_DOWN:
        {
            cairo_move_to ( cr, center_x, v_arrow_bottom );
            cairo_line_to ( cr, center_x, v_arrow_top );
            cairo_move_to ( cr, v_arrow_left, v_arrow_top );
            cairo_line_to ( cr, center_x, v_arrow_bottom );
            cairo_line_to ( cr, v_arrow_right, v_arrow_top );

            cairo_stroke (cr);
        }
        break;

        case GEOMETRY_DIRECTION_CENTER:
        {
            /* no arrow */
        }
        break;

        default:
        {
            U8_LOG_ERROR( "unexpected value in geometry_direction_t." );
        }
        break;
    }

    U8_TRACE_END();
}

void draw_feature_symbol_draw_entry_exit( const draw_feature_symbol_t *this_,
                                          const geometry_rectangle_t *bounds,
                                          bool exit,
                                          const GdkRGBA *color,
                                          const pencil_size_t *pencil_size,
                                          cairo_t *cr )
{
    U8_TRACE_BEGIN();
    assert( bounds != NULL );
    assert( color != NULL );
    assert( pencil_size != NULL );
    assert( cr != NULL );

    const double left = geometry_rectangle_get_left ( bounds );
    const double top = geometry_rectangle_get_top ( bounds );
    const double center_x = geometry_rectangle_get_center_x( bounds );
    const double center_y = geometry_rectangle_get_center_y( bounds );
    const double circle_x_radius = center_x - left;
    const double circle_y_radius = center_y - top;
    const double bottom = geometry_rectangle_get_bottom( bounds );
    const double right = geometry_rectangle_get_right( bounds );
    const double ctrl_x_offset = circle_x_radius * (1.0-BEZIER_CTRL_POINT_FOR_90_DEGREE_CIRCLE);
    const double ctrl_y_offset = circle_y_radius * (1.0-BEZIER_CTRL_POINT_FOR_90_DEGREE_CIRCLE);

    cairo_move_to ( cr, center_x, bottom );
    cairo_curve_to ( cr, left + ctrl_x_offset, bottom, left, bottom - ctrl_y_offset, left /* end point x */, center_y /* end point y */ );
    cairo_curve_to ( cr, left, top + ctrl_y_offset, left + ctrl_x_offset, top, center_x /* end point x */, top /* end point y */ );
    cairo_curve_to ( cr, right - ctrl_x_offset, top, right, top + ctrl_y_offset, right /* end point x */, center_y /* end point y */ );
    cairo_curve_to ( cr, right, bottom - ctrl_y_offset, right - ctrl_x_offset, bottom, center_x /* end point x */, bottom /* end point y */ );

    const GdkRGBA bg_color
    = ( PENCIL_COLOR_SCHEME_DARK == pencil_size_get_color_mode( pencil_size ) )
    ? (GdkRGBA){ .red=0.25, .green=0.25, .blue=0.25, .alpha=1.0 }
    : (GdkRGBA){ .red=1.0, .green=1.0, .blue=1.0, .alpha=1.0 };
    cairo_set_source_rgba( cr, bg_color.red, bg_color.green, bg_color.blue, bg_color.alpha );  /* background */
    cairo_fill_preserve (cr);  /* preserve allows to use the path again below: */
    cairo_set_source_rgba( cr, color->red, color->green, color->blue, color->alpha );
    cairo_stroke (cr);

    /* draw X of exit icon */
    if ( exit )
    {
        const double half_width = geometry_rectangle_get_width ( bounds )/2.0;
        const double half_height = geometry_rectangle_get_height ( bounds )/2.0;
        const double cross_end_dx = half_width * SINE_OF_45_DEGREE;
        const double cross_end_dy = half_height * SINE_OF_45_DEGREE;

        cairo_move_to ( cr, center_x + cross_end_dx, center_y - cross_end_dy );
        cairo_line_to ( cr, center_x - cross_end_dx, center_y + cross_end_dy );
        cairo_move_to ( cr, center_x - cross_end_dx, center_y - cross_end_dy );
        cairo_line_to ( cr, center_x + cross_end_dx, center_y + cross_end_dy );

        cairo_stroke (cr);
    }

    U8_TRACE_END();
}

void draw_feature_symbol_draw_interface( const draw_feature_symbol_t *this_,
                                         const geometry_rectangle_t *bounds,
                                         geometry_direction_t open_side,
                                         const GdkRGBA *color,
                                         const pencil_size_t *pencil_size,
                                         cairo_t *cr )
{
    U8_TRACE_BEGIN();
    assert( bounds != NULL );
    assert( color != NULL );
    assert( pencil_size != NULL );
    assert( cr != NULL );

    const double left = geometry_rectangle_get_left ( bounds );
    const double top = geometry_rectangle_get_top ( bounds );
    const double width = geometry_rectangle_get_width ( bounds );
    const double height = geometry_rectangle_get_height ( bounds );

    double bottom = top + height;
    double right = left + width;
    double half_width = 0.5 * width;
    double half_height = 0.5 * height;
    double center_x = left + half_width;
    double center_y = top + half_height;
    double ctrl_xoffset = half_width * (1.0-BEZIER_CTRL_POINT_FOR_90_DEGREE_CIRCLE);
    double ctrl_yoffset = half_height * (1.0-BEZIER_CTRL_POINT_FOR_90_DEGREE_CIRCLE);

    switch ( open_side )
    {
        case GEOMETRY_DIRECTION_LEFT:
        {
            cairo_move_to ( cr, center_x, top );
            cairo_curve_to ( cr, right - ctrl_xoffset, top, right, top + ctrl_yoffset, right /* end point x */, center_y /* end point y */ );
            cairo_curve_to ( cr, right, bottom - ctrl_yoffset, right - ctrl_xoffset, bottom, center_x /* end point x */, bottom /* end point y */ );
            cairo_stroke (cr);
        }
        break;

        case GEOMETRY_DIRECTION_UP:
        {
            cairo_move_to ( cr, right, center_y );
            cairo_curve_to ( cr, right, bottom - ctrl_yoffset, right - ctrl_xoffset, bottom, center_x /* end point x */, bottom /* end point y */ );
            cairo_curve_to ( cr, left + ctrl_xoffset, bottom, left, bottom - ctrl_yoffset, left /* end point x */, center_y /* end point y */ );
            cairo_stroke (cr);
        }
        break;

        case GEOMETRY_DIRECTION_RIGHT:
        {
            cairo_move_to ( cr, center_x, bottom );
            cairo_curve_to ( cr, left + ctrl_xoffset, bottom, left, bottom - ctrl_yoffset, left /* end point x */, center_y /* end point y */ );
            cairo_curve_to ( cr, left, top + ctrl_yoffset, left + ctrl_xoffset, top, center_x /* end point x */, top /* end point y */ );
            cairo_stroke (cr);
        }
        break;

        case GEOMETRY_DIRECTION_DOWN:
        {
            cairo_move_to ( cr, left, center_y );
            cairo_curve_to ( cr, left, top + ctrl_yoffset, left + ctrl_xoffset, top, center_x /* end point x */, top /* end point y */ );
            cairo_curve_to ( cr, right - ctrl_xoffset, top, right, top + ctrl_yoffset, right /* end point x */, center_y /* end point y */ );
            cairo_stroke (cr);
        }
        break;

        case GEOMETRY_DIRECTION_CENTER:
        {
            cairo_move_to ( cr, center_x, bottom );
            cairo_curve_to ( cr, left + ctrl_xoffset, bottom, left, bottom - ctrl_yoffset, left /* end point x */, center_y /* end point y */ );
            cairo_curve_to ( cr, left, top + ctrl_yoffset, left + ctrl_xoffset, top, center_x /* end point x */, top /* end point y */ );
            cairo_curve_to ( cr, right - ctrl_xoffset, top, right, top + ctrl_yoffset, right /* end point x */, center_y /* end point y */ );
            cairo_curve_to ( cr, right, bottom - ctrl_yoffset, right - ctrl_xoffset, bottom, center_x /* end point x */, bottom /* end point y */ );
            cairo_stroke (cr);
        }
        break;

        default:
        {
            U8_LOG_ERROR( "unexpected value in geometry_direction_t." );
        }
        break;
    }

    U8_TRACE_END();
}


/*
Copyright 2026-2026 Andreas Warnke
    http://www.apache.org/licenses/LICENSE-2.0

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at


Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/
