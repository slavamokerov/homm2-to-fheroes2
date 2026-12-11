// Byte-level probe for original HoMM2 saves: prints the parsed header,
// players, heroes, castles and the converted world (races/colors per
// player). The reference tool for investigating "why does this save
// convert the way it does" — the CLI converter only writes files.
//
// Build: cmake -S . -B build -G Ninja && cmake --build build
// Run:   ./build/save_probe <save.GM1|GMC|GXC>

#include <cstdio>
#include <vector>

#include "convert.h"
#include "homm2_save.h"

int main( int argc, char ** argv )
{
    if ( argc < 2 )
        return 1;
    FILE * f = fopen( argv[1], "rb" );
    if ( !f )
        return 1;
    fseek( f, 0, SEEK_END );
    long sz = ftell( f );
    fseek( f, 0, SEEK_SET );
    std::vector<uint8_t> data( static_cast<size_t>( sz ) );
    if ( fread( data.data(), 1, data.size(), f ) != data.size() )
        return 1;
    fclose( f );

    h2::Save save;
    if ( !h2::parseSave( data, save ) ) {
        printf( "parse failed\n" );
        return 2;
    }
    const auto & h = save.header;
    printf( "map: %dx%d campaign=%d pol=%d curPlayer=%d\n", h.mapWidth, h.mapHeight, h.isCampaign, h.isPoLCampaign,
            h.curPlayer );
    printf( "factions: " );
    for ( auto v : h.playerFactions )
        printf( "%02X ", v );
    printf( "\ndead:     " );
    for ( auto v : h.playerDead )
        printf( "%d ", v );
    printf( "\ncolors:   " );
    for ( const auto & p : save.players )
        printf( "%d ", p.color );
    printf( "\n" );

    printf( "heroes (owner, faction, heroID):\n" );
    for ( size_t i = 0; i < save.heroes.size(); ++i ) {
        const auto & hr = save.heroes[i];
        printf( "  [%zu] owner=%d faction=%d heroID=%d pos=(%d,%d) name=[%s]\n", i, hr.ownerIdx, hr.factionID,
                hr.heroID, hr.x, hr.y, hr.name.c_str() );
    }
    printf( "castles (owner, faction, exists):\n" );
    for ( size_t i = 0; i < save.castles.size(); ++i ) {
        const auto & c = save.castles[i];
        printf( "  [%zu] owner=%d faction=%d exists=%d pos=(%d,%d)\n", i, c.ownerIdx, c.factionID, c.exists, c.x, c.y );
    }
    for ( size_t i = 0; i < save.players.size(); ++i ) {
        printf( "player %zu castlesOwned:", i );
        for ( int8_t ci : save.players[i].castlesOwned ) {
            if ( ci >= 0 )
                printf( " %d", ci );
        }
        printf( " curHeroIdx=%d\n", save.players[i].curHeroIdx );
    }

    for ( int fmt = 10033; fmt <= 10034; ++fmt ) {
        h2conv::WorldData world;
        h2conv::ConvertOptions options;
        options.formatVersion = static_cast<uint16_t>( fmt );
        if ( !h2::convert( save, world, options ) ) {
            printf( "convert failed\n" );
            return 3;
        }
        printf( "fmt %d: playersColors=%02X current=%02X players=%zu\n", fmt, world.playersColors,
                world.currentPlayerColor, world.players.size() );
        for ( const auto & p : world.players ) {
            printf( "  color=%02X control=%d race=%d name=[%s]\n", p.color, p.control, p.race, p.name.c_str() );
        }
        if ( fmt == 10033 ) {
            for ( size_t i = 0; i < world.heroes.size(); ++i ) {
                const auto & hr = world.heroes[i];
                if ( hr.name.empty() )
                    continue;
                printf( "hero[%zu] %s: artifacts=", i, hr.name.c_str() );
                for ( const auto & a : hr.artifacts )
                    printf( " %d", a.first );
                printf( " spells=%zu sec=%zu\n", hr.spells.size(), hr.secSkills.size() );
            }
        }
    }
    return 0;
}
