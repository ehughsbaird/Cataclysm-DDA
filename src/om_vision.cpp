#include "character.h"
#include "game.h"
#include "iuse.h"
#include "options.h"
#include "overmap_noise.h"
#include "overmapbuffer.h"

namespace
{
void reveal_height( const tripoint_abs_omt &p )
{
    double height = overmap_buffer.height_of( p.xy() );
    std::array<double, 13> levels = {{13.0, 12.0, 11.0, 10.0, 9.0, 8.0, 7.0, 6.0, 5.0, 4.0, 3.0, 2.0, 1.0}};
    std::array<oter_str_id, 14> ters = {{
            oter_str_id( "D" ),
            oter_str_id( "C" ),
            oter_str_id( "B" ),
            oter_str_id( "A" ),
            oter_str_id( "9" ),
            oter_str_id( "8" ),
            oter_str_id( "7" ),
            oter_str_id( "6" ),
            oter_str_id( "5" ),
            oter_str_id( "4" ),
            oter_str_id( "3" ),
            oter_str_id( "2" ),
            oter_str_id( "1" ),
            oter_str_id( "0" )
        }
    };
    int idx = 0;
    for( ; idx < static_cast<int>( levels.size() ); ++idx ) {
        if( height >= levels[idx] ) {
            break;
        }
    }
    overmap_buffer.ter_set( p, ters[idx].id() );
    overmap_buffer.set_seen( p, om_vision_level::full );
}

void reveal_heightmap( const tripoint_abs_omt &center )
{
    const int max_dist = get_option<int>( "MAX_OM_SIGHT" );
    for( const tripoint_abs_omt &p : points_in_radius( center, max_dist ) ) {
        const point_rel_omt delta = p.xy() - center.xy();
        const int h_squared = delta.x() * delta.x() + delta.y() * delta.y();
        const int h = sqrt( h_squared );
        if( h > max_dist ) {
            continue;
        }
        reveal_height( p );
    }
}
} // namespace

std::optional<int> iuse::reveal_oms( Character *looker, item_location &, const tripoint_bub_ms & )
{
    if( query_yn( "Heightmap?" ) ) {
        reveal_heightmap( looker->pos_abs_omt() );
        return std::nullopt;
    }
    const int max_dist = get_option<int>( "MAX_OM_SIGHT" );
    const tripoint_abs_omt ompos = looker->pos_abs_omt();
    std::vector<tripoint_abs_omt> endpoints;
    for( const tripoint_abs_omt &p : points_in_radius( ompos, max_dist ) ) {
        const point_rel_omt delta = p.xy() - ompos.xy();
        const int h_squared = delta.x() * delta.x() + delta.y() * delta.y();
        const int h = sqrt( h_squared );
        if( h > max_dist - 1 ) {
            continue;
        }
        endpoints.push_back( p );
    }
    for( const tripoint_abs_omt &endpoint : endpoints ) {
        std::vector<tripoint_abs_omt> ray = line_to( ompos, endpoint );
        double max_height = 0.0;
        double visibility = 1.0;
        int dist = 0;
        for( auto it = ray.begin(); it != ray.end(); ++it ) {
            const oter_id &ter = overmap_buffer.ter( *it );
            visibility *= 1.0 - ter->get_see_cost();
            ++dist;
            double height = overmap_buffer.height_of( it->xy() );
            max_height = std::max( height, max_height );
            if( height < max_height ) {
                continue;
            }
            if( visibility > get_option<float>( "OM_FULL_THRESH" ) &&
                dist < get_option<int>( "OM_FULL_DIST" ) ) {
                overmap_buffer.set_seen( *it, om_vision_level::full );
            } else if( visibility > get_option<float>( "OM_DETAILS_THRESH" ) &&
                       dist < get_option<int>( "OM_DETAILS_DIST" ) ) {
                overmap_buffer.set_seen( *it, om_vision_level::details );
            } else if( visibility > get_option<float>( "OM_OUTLINES_THRESH" ) &&
                       dist < get_option<int>( "OM_OUTLINES_DIST" ) ) {
                overmap_buffer.set_seen( *it, om_vision_level::outlines );
            } else if( visibility > get_option<float>( "OM_VAGUE_THRESH" ) &&
                       dist < get_option<int>( "OM_VAGUE_DIST" ) ) {
                overmap_buffer.set_seen( *it, om_vision_level::vague );
            }
        }
    }
    return std::nullopt;
}
