/* File: draw_feature_symbol.inl; Copyright and License: see below */

#include "u8/u8_log.h"
#include <assert.h>

static inline geometry_dimensions_t draw_feature_symbol_get_port_pin_dimensions( const draw_feature_symbol_t *this_,
                                                                                 const pencil_size_t *pencil_size )
{
    assert( pencil_size != NULL );
    const double icon_size = pencil_size_get_standard_font_size( pencil_size );
    return geometry_dimensions_new( icon_size, icon_size );
}


static inline geometry_dimensions_t draw_feature_symbol_get_entry_exit_dimensions( const draw_feature_symbol_t *this_,
                                                                                   const pencil_size_t *pencil_size )
{
    assert( pencil_size != NULL );
    const double icon_size = pencil_size_get_standard_font_size( pencil_size );
    return geometry_dimensions_new( icon_size, icon_size );
}


static inline geometry_dimensions_t draw_feature_symbol_get_interface_dimensions( const draw_feature_symbol_t *this_,
                                                                                  const pencil_size_t *pencil_size )
{
    assert( pencil_size != NULL );
    const double icon_size = pencil_size_get_standard_font_size( pencil_size );
    return geometry_dimensions_new( icon_size, icon_size );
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
