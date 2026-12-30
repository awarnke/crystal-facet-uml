/* File: draw_relationship_shape.h; Copyright and License: see below */

#ifndef DRAW_RELATIONSHIP_SHAPE_H
#define DRAW_RELATIONSHIP_SHAPE_H

/* public file for the doxygen documentation: */
/*!
 *  \file
 *  \brief Renders a relationship into a cairo drawing context
 */

#include "pencil_size.h"
#include "layout/layout_relationship.h"
#include "geometry/geometry_connector.h"
#include "entity/data_diagram.h"
#include "entity/data_id.h"
#include <cairo.h>
#include <stdint.h>

/*!
 *  \brief attributes of the relationship painter
 *
 *  \note This class is stateless.
 *        It may either be instantiated once and used many times or be instantiated per use.
 */
struct draw_relationship_shape_struct {
    int dummy;  /*!< This object is a collection of stateless drawing functions */
};

typedef struct draw_relationship_shape_struct draw_relationship_shape_t;

/*!
 *  \brief initializes the painter
 *
 *  \param this_ pointer to own object attributes
 */
void draw_relationship_shape_init( draw_relationship_shape_t *this_ );

/*!
 *  \brief destroys the painter
 *
 *  \param this_ pointer to own object attributes
 */
void draw_relationship_shape_destroy( draw_relationship_shape_t *this_ );

/*!
 *  \brief draws the chosen classifier contents into the diagram_bounds area of the cairo drawing context
 *
 *  \param this_ pointer to own object attributes
 *  \param connector_shape pointer to the connector_shape to be drawn
 *  \param main_type type of the relationship to draw
 *  \param color color to draw lines
 *  \param pencil_size set of sizes and colors for drawing lines and text
 *  \param layout structure to layout fonts
 *  \param cr a cairo drawing context
 */
void draw_relationship_shape_draw ( draw_relationship_shape_t *this_,
                                    const geometry_connector_t *connector_shape,
                                    data_relationship_type_t main_type,
                                    const GdkRGBA *color,
                                    const pencil_size_t *pencil_size,
                                    PangoLayout *layout,
                                    cairo_t *cr
                                  );

#endif  /* DRAW_RELATIONSHIP_SHAPE_H */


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
