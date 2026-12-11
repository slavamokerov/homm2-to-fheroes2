// libFuzzer harness: parse and convert arbitrary bytes. Save files are
// untrusted binary input, so the whole parse -> convert -> serialize path is
// fuzzed. Seed corpus: tests/fixtures (existing saves).

#include <cstddef>
#include <cstdint>
#include <vector>

#include "convert.h"
#include "fheroes2_save.h"
#include "homm2_save.h"

extern "C" int LLVMFuzzerTestOneInput( const uint8_t * data, size_t size )
{
    std::vector<uint8_t> bytes( data, data + size );

    h2::Save save;
    if ( !h2::parseSave( bytes, save ) )
        return 0;

    h2conv::WorldData world;
    h2conv::ConvertOptions options;
    if ( !h2::convert( save, world, options ) )
        return 0;

    ( void )h2conv::serializeWorld( world, options.formatVersion );
    return 0;
}
