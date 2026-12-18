/** @file Ui.cpp
 *  @brief The shared parts of the screens.
 *  @author DokoCount
 */
#include "app/Ui.h"

#include "app/Focus.h"

#include "rlgl.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace app
{

namespace
{

/** @brief Makes a sound of a mix; its last 30 ms fade out, so nothing is cut off.
 *  @param[in] mix the samples, about -1 to 1
 *  @param[in] volume 0 to 1
 *  @return the sound
 */
Sound toSound( const std::vector<float> &mix, float volume )
{
    const int          rate   = 44100;
    const int          frames = static_cast<int>( mix.size() );
    std::vector<short> data( frames );
    for ( int i = 0; i < frames; ++i )
    {
        const float end = std::min( 1.0f, ( frames - i ) / ( rate * 0.03f ) );
        data[ i ]       = static_cast<short>( std::clamp( 22000.0f * volume * end * mix[ i ], -32000.0f, 32000.0f ) );
    }
    Wave wave       = {};
    wave.frameCount = static_cast<unsigned>( data.size() );
    wave.sampleRate = rate;
    wave.sampleSize = 16;
    wave.channels   = 1;
    wave.data       = data.data();
    return LoadSoundFromWave( wave );
}

/** @brief A soft sound: chimes that overlap and die away like a struck bell (a plain sine with a faint octave, a
 *         slow start against clicks, an exponential decay); or, for a pitch of 0, a short muffled rustle.
 *  @param[in] notes pairs of pitch and start in seconds
 *  @param[in] seconds the whole length
 *  @param[in] volume 0 to 1
 *  @param[in] decay how fast a chime dies away, per second
 *  @return the sound
 */
Sound synth( const std::vector<std::pair<float, float>> &notes, float seconds, float volume, float decay )
{
    const int          rate   = 44100;
    const int          frames = static_cast<int>( rate * seconds );
    std::vector<float> mix( frames, 0.0f );
    unsigned           noise = 12345;
    for ( const auto &[ hz, start ] : notes )
    {
        float low = 0.0f, lower = 0.0f;
        for ( int i = static_cast<int>( rate * start ); i < frames; ++i )
        {
            const float t      = static_cast<float>( i ) / rate - start;
            const float attack = std::min( 1.0f, t * 120.0f ); // about 8 ms: no click
            float       v      = 0.0f;
            if ( hz > 0.0f )
                v = ( std::sin( 6.2831853f * hz * t ) * 0.9f + std::sin( 6.2831853f * hz * 2.0f * t ) * 0.1f ) *
                    std::exp( -t * decay );
            else
            {
                // Noise through two low passes: a soft brush, not a hiss.
                noise = noise * 1664525u + 1013904223u;
                low += ( ( static_cast<float>( noise >> 9 ) / 8388608.0f - 1.0f ) - low ) * 0.18f;
                lower += ( low - lower ) * 0.18f;
                v = lower * 2.5f * std::exp( -t * 45.0f );
            }
            mix[ i ] += attack * v;
        }
    }
    return toSound( mix, volume );
}

/** @brief Soft brushes of card on cloth: bursts of noise through two low passes, each swelling in and dying away.
 *  @param[in] bursts pairs of start in seconds and loudness (0 to 1)
 *  @param[in] seconds the whole length
 *  @param[in] volume 0 to 1
 *  @param[in] swell how long a burst takes to swell in, in seconds (long for a swish, short for a rustle)
 *  @param[in] decay how fast a burst dies away, per second
 *  @param[in] tone how bright, the low passes' factor (0.05 dark to 0.4 bright)
 *  @return the sound
 */
Sound brushes( const std::vector<std::pair<float, float>> &bursts, float seconds, float volume, float swell,
               float decay, float tone )
{
    const int          rate   = 44100;
    const int          frames = static_cast<int>( rate * seconds );
    std::vector<float> mix( frames, 0.0f );
    unsigned           noise = 2468u;
    for ( const auto &[ start, loud ] : bursts )
    {
        float low = 0.0f, lower = 0.0f;
        for ( int i = static_cast<int>( rate * start ); i < frames; ++i )
        {
            const float t    = static_cast<float>( i ) / rate - start;
            const float rise = std::min( 1.0f, t / std::max( swell, 0.002f ) );
            noise            = noise * 1664525u + 1013904223u;
            low += ( ( static_cast<float>( noise >> 9 ) / 8388608.0f - 1.0f ) - low ) * tone;
            lower += ( low - lower ) * tone;
            mix[ i ] += loud * rise * rise * lower * ( 0.45f / tone ) * std::exp( -t * decay );
        }
    }
    return toSound( mix, volume );
}

/** @brief A pseudo-random value for a lattice point.
 *  @param[in] x the column
 *  @param[in] y the row
 *  @param[in] seed which pattern
 *  @return -1 to 1
 */
float hashOf( int x, int y, unsigned seed )
{
    unsigned h = static_cast<unsigned>( x ) * 374761393u + static_cast<unsigned>( y ) * 668265263u + seed * 2246822519u;
    h          = ( h ^ ( h >> 13 ) ) * 1274126177u;
    h ^= h >> 16;
    return static_cast<float>( h & 0xFFFF ) / 32767.5f - 1.0f;
}

/** @brief Smooth value noise: the lattice values blended with a smooth step.
 *  @param[in] x where across, in lattice cells
 *  @param[in] y where down, in lattice cells
 *  @param[in] seed which pattern
 *  @return about -1 to 1
 */
float valueNoise( float x, float y, unsigned seed )
{
    const int   ix = static_cast<int>( std::floor( x ) ), iy = static_cast<int>( std::floor( y ) );
    const float fx = x - ix, fy = y - iy;
    const float sx = fx * fx * ( 3.0f - 2.0f * fx ), sy = fy * fy * ( 3.0f - 2.0f * fy );
    const float a = hashOf( ix, iy, seed ), b = hashOf( ix + 1, iy, seed );
    const float c = hashOf( ix, iy + 1, seed ), d = hashOf( ix + 1, iy + 1, seed );
    return ( a + ( b - a ) * sx ) + ( ( c + ( d - c ) * sx ) - ( a + ( b - a ) * sx ) ) * sy;
}

/** @brief Blends two colours.
 *  @param[in] a the colour at 0
 *  @param[in] b the colour at 1
 *  @param[in] t how far, clamped to 0 to 1
 *  @return the colour between
 */
Color mixOf( Color a, Color b, float t )
{
    const float k = std::clamp( t, 0.0f, 1.0f );
    auto        m = [k]( unsigned char x, unsigned char y )
    {
        return static_cast<unsigned char>( x + ( y - x ) * k + 0.5f );
    };
    return { m( a.r, b.r ), m( a.g, b.g ), m( a.b, b.b ), m( a.a, b.a ) };
}

/** @brief The felt of a whole window: the lamp light from the top middle (the light shade) over the middle shade
 *         to the dark rim, as in the design (a radial gradient 1100 x 620 wide at 720 high, its middle 8 % down),
 *         with the grain of 1.3 laid in: fine noise, a few soft mottles, faint fibres. Opaque; made at half the
 *         window's pixels (at most 1280 on the longer side) and drawn filtered.
 *  @param[in] w the window's width in pixels
 *  @param[in] h the window's height in pixels
 *  @param[in] cloth the table cloth's shades
 *  @return the texture
 */
Texture2D makeFelt( int w, int h, const theme::FeltT &cloth )
{
    const float        shrink = std::max( 2.0f, std::max( w, h ) / 1280.0f );
    const int          tw     = std::max( 16, static_cast<int>( w / shrink ) );
    const int          th     = std::max( 16, static_cast<int>( h / shrink ) );
    const float        unit = h / 720.0f;                       // window pixels per unit of the design
    const float        cx = w * 0.5f, cy = h * 0.08f, rx = 1100.0f * unit, ry = 620.0f * unit;
    const float        grain = std::max( 1.0f, std::min( w, h ) / 360.0f ); // window pixels per grain pixel
    std::vector<Color> pixels( static_cast<size_t>( tw ) * th );
    for ( int y = 0; y < th; ++y )
        for ( int x = 0; x < tw; ++x )
        {
            const float wx = ( x + 0.5f ) * w / tw, wy = ( y + 0.5f ) * h / th;
            const float dx = ( wx - cx ) / rx, dy = ( wy - cy ) / ry;
            const float t  = std::min( 1.0f, std::sqrt( dx * dx + dy * dy ) );
            Color       c  = t < 0.42f ? mixOf( cloth.m_light, cloth.m_mid, t / 0.42f )
                                       : mixOf( cloth.m_mid, cloth.m_dark, ( t - 0.42f ) / 0.58f );
            const float gx = wx / grain, gy = wy / grain;
            const float fine   = hashOf( static_cast<int>( gx ), static_cast<int>( gy ), 1 ) * 0.030f;
            const float mottle =
                valueNoise( gx / 28.0f, gy / 28.0f, 2 ) * 0.016f + valueNoise( gx / 9.0f, gy / 9.0f, 3 ) * 0.011f;
            const float fibre  = valueNoise( gx / 3.0f, gy / 30.0f, 4 ) * 0.010f;
            const float d      = fine + mottle + fibre;
            c = d > 0.0f ? mixOf( c, WHITE, d ) : mixOf( c, BLACK, -d );
            pixels[ static_cast<size_t>( y ) * tw + x ] = c;
        }
    Image image   = {};
    image.data    = pixels.data();
    image.width   = tw;
    image.height  = th;
    image.mipmaps = 1;
    image.format  = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    Texture2D t   = LoadTextureFromImage( image );
    SetTextureFilter( t, TEXTURE_FILTER_BILINEAR );
    SetTextureWrap( t, TEXTURE_WRAP_CLAMP );
    return t;
}

constexpr int ShadowCorner = 64; ///< the shadow texture's corner patch in pixels (half of it outside the shape)
constexpr int ShadowSide   = 2 * ShadowCorner + 2; ///< the shadow texture's side: two corners and a strip of 2

/** @brief The soft shadow's nine-patch: a rounded square blurred like a Gaussian (white; the alpha carries it). The
 *         shape's edge lies in the middle of each corner patch, so a corner drawn c wide stands for a corner radius
 *         and a blur of c / 2 each.
 *  @return the texture
 */
Texture2D makeShadow()
{
    const int          n = ShadowSide;
    const float        half = n * 0.5f, edge = ShadowCorner * 0.5f; // the shape from edge to n - edge
    const float        radius = edge, sigma = edge / 2.5f;
    std::vector<Color> pixels( static_cast<size_t>( n ) * n );
    for ( int y = 0; y < n; ++y )
        for ( int x = 0; x < n; ++x )
        {
            // The signed distance to the rounded square (negative inside), then the Gaussian's coverage.
            const float qx = std::fabs( x + 0.5f - half ) - ( half - edge - radius );
            const float qy = std::fabs( y + 0.5f - half ) - ( half - edge - radius );
            const float ox = std::max( qx, 0.0f ), oy = std::max( qy, 0.0f );
            const float d  = std::sqrt( ox * ox + oy * oy ) + std::min( std::max( qx, qy ), 0.0f ) - radius;
            const float a  = 0.5f * std::erfc( d / ( sigma * 1.41421356f ) );
            const auto  alpha = static_cast<unsigned char>( std::clamp( a, 0.0f, 1.0f ) * 255.0f + 0.5f );
            pixels[ static_cast<size_t>( y ) * n + x ] = { 255, 255, 255, alpha };
        }
    Image image   = {};
    image.data    = pixels.data();
    image.width   = n;
    image.height  = n;
    image.mipmaps = 1;
    image.format  = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    Texture2D t   = LoadTextureFromImage( image );
    SetTextureFilter( t, TEXTURE_FILTER_BILINEAR );
    SetTextureWrap( t, TEXTURE_WRAP_CLAMP );
    return t;
}

/** @brief A triangle with a colour per corner (raylib's DrawTriangle has one colour), in raylib's order.
 *  @param[in] a a corner
 *  @param[in] b the next corner
 *  @param[in] c the last corner
 *  @param[in] ca the colour at a
 *  @param[in] cb the colour at b
 *  @param[in] cc the colour at c
 */
void shadedTriangle( Vector2 a, Vector2 b, Vector2 c, Color ca, Color cb, Color cc )
{
    // Counter-clockwise as raylib wants it; swap two corners otherwise.
    if ( ( b.x - a.x ) * ( c.y - a.y ) - ( b.y - a.y ) * ( c.x - a.x ) > 0.0f )
    {
        std::swap( b, c );
        std::swap( cb, cc );
    }
    // As raylib draws its triangles: a quad with the second corner twice, on the shapes texture.
    const Texture2D shapes = GetShapesTexture();
    const Rectangle sr     = GetShapesTextureRectangle();
    const float     u0 = sr.x / shapes.width, v0 = sr.y / shapes.height;
    const float     u1 = ( sr.x + sr.width ) / shapes.width, v1 = ( sr.y + sr.height ) / shapes.height;
    rlSetTexture( shapes.id );
    rlBegin( RL_QUADS );
    rlColor4ub( ca.r, ca.g, ca.b, ca.a );
    rlTexCoord2f( u0, v0 );
    rlVertex2f( a.x, a.y );
    rlColor4ub( cb.r, cb.g, cb.b, cb.a );
    rlTexCoord2f( u0, v1 );
    rlVertex2f( b.x, b.y );
    rlTexCoord2f( u1, v1 );
    rlVertex2f( b.x, b.y );
    rlColor4ub( cc.r, cc.g, cc.b, cc.a );
    rlTexCoord2f( u1, v0 );
    rlVertex2f( c.x, c.y );
    rlEnd();
    rlSetTexture( 0 );
}

/** @brief A colour faded by a factor (its alpha multiplied).
 *  @param[in] c the colour
 *  @param[in] k the factor, 0 to 1
 *  @return the colour
 */
Color faded( Color c, float k )
{
    c.a = static_cast<unsigned char>( std::clamp( c.a * k, 0.0f, 255.0f ) );
    return c;
}


/** @brief A card back of the program's own, drawn pixel by pixel in the size of assets/cards/back.png: a cream
 *         edge with rounded corners, a fine gold frame, and a pattern inside.
 *  @param[in] design 0: dark green with a lattice of gold diamonds and cream dots; 1: night blue with small gold
 *             stars
 *  @return the texture
 */
Texture2D makeBack( int design )
{
    const int          w = 472, h = 728;
    const float        radius = 26.0f, edge = 18.0f, frame = 4.0f;
    const Color        cream  = colours::Paper;
    const Color        gold   = { 214, 174, 84, 255 };
    const Color        ground = design == 0 ? Color{ 24, 78, 56, 255 } : Color{ 26, 38, 84, 255 };
    const Color        line   = { 120, 112, 100, 255 };
    std::vector<Color> pixels( static_cast<size_t>( w ) * h );
    for ( int y = 0; y < h; ++y )
        for ( int x = 0; x < w; ++x )
        {
            const float px = x + 0.5f, py = y + 0.5f;
            // The distance to the card's rounded outline, positive inside.
            const float qx     = std::max( std::fabs( px - w * 0.5f ) - ( w * 0.5f - radius ), 0.0f );
            const float qy     = std::max( std::fabs( py - h * 0.5f ) - ( h * 0.5f - radius ), 0.0f );
            const float inside = radius - std::sqrt( qx * qx + qy * qy );
            // The pattern.
            float mark = 0.0f; // how much gold
            float dot  = 0.0f; // how much cream
            if ( design == 0 )
            {
                const float s = 44.0f;
                const float a = ( px + py * 0.62f ) / s, b = ( px - py * 0.62f ) / s;
                const float da = std::fabs( a - std::round( a ) ) * s, db = std::fabs( b - std::round( b ) ) * s;
                mark           = std::clamp( 2.2f - std::min( da, db ), 0.0f, 1.0f );
                const float ca = ( a - std::floor( a ) - 0.5f ) * s, cb = ( b - std::floor( b ) - 0.5f ) * s;
                dot            = std::clamp( 5.0f - std::sqrt( ca * ca + cb * cb ), 0.0f, 1.0f );
            }
            else
            {
                // Stars on a staggered grid: four points, drawn as an astroid.
                const float s   = 52.0f;
                const int   row = static_cast<int>( std::floor( py / ( s * 0.5f ) ) );
                const float ox  = ( row & 1 ) ? s * 0.5f : 0.0f;
                const float fx  = std::fabs( std::fmod( px + ox, s ) - s * 0.5f );
                const float fy  = std::fabs( std::fmod( py, s * 0.5f ) - s * 0.25f );
                const float big = ( row + static_cast<int>( std::floor( ( px + ox ) / s ) ) ) % 3 == 0 ? 11.0f : 6.5f;
                const float v   = std::sqrt( fx ) + std::sqrt( fy );
                mark            = std::clamp( ( std::sqrt( big ) - v ) * 3.0f, 0.0f, 1.0f );
            }
            Color c = mixOf( mixOf( ground, gold, mark ), cream, dot );
            // A little light from the top left.
            c = mixOf( c, WHITE, 0.07f * ( 1.0f - ( px / w + py / h ) * 0.5f ) );
            // The frame, the cream edge and the outline, each with a soft border.
            c   = mixOf( c, gold, std::min( edge + frame - inside, inside - edge + 1.0f ) );
            c   = mixOf( c, cream, edge - inside + 0.5f );
            c   = mixOf( c, line, 1.8f - inside );
            c.a = static_cast<unsigned char>( std::clamp( inside + 0.5f, 0.0f, 1.0f ) * 255.0f );
            pixels[ static_cast<size_t>( y ) * w + x ] = c;
        }
    Image image   = {};
    image.data    = pixels.data();
    image.width   = w;
    image.height  = h;
    image.mipmaps = 1;
    image.format  = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    Texture2D t   = LoadTextureFromImage( image );
    GenTextureMipmaps( &t );
    SetTextureFilter( t, TEXTURE_FILTER_TRILINEAR );
    return t;
}

/** @brief A filled triangle whatever the order of its corners (raylib wants them counter-clockwise).
 *  @param[in] a a corner
 *  @param[in] b a corner
 *  @param[in] c a corner
 *  @param[in] colour the colour
 */
void triangle( Vector2 a, Vector2 b, Vector2 c, Color colour )
{
    const float cross = ( b.x - a.x ) * ( c.y - a.y ) - ( b.y - a.y ) * ( c.x - a.x );
    if ( cross > 0.0f )
        DrawTriangle( a, c, b, colour );
    else
        DrawTriangle( a, b, c, colour );
}

/** @brief The roundness raylib wants for a corner radius.
 *  @param[in] box the box
 *  @param[in] radius the radius in canvas units
 *  @return the roundness, 0 to 1
 */
float roundness( Rectangle box, float radius )
{
    return std::clamp( 2.0f * radius / std::max( 1.0f, std::min( box.width, box.height ) ), 0.0f, 1.0f );
}

} // namespace

void Ui::load( bool sound, bool log )
{
    // The fonts' files are read once; their atlases are made when a size first needs them (fontFor()).
    for ( int c = 32; c < 256; ++c )
        m_codepoints.push_back( c );
    for ( const int c : { 0x2013, 0x2014, 0x2018, 0x2019, 0x201A, 0x201C, 0x201D, 0x201E, 0x2026, 0x2212 } )
        m_codepoints.push_back( c );
    const char *files[ FontRoles ] = { "fonts/Barlow-Regular.ttf", "fonts/Barlow-Medium.ttf",
                                       "fonts/Barlow-SemiBold.ttf", "fonts/Fraunces-SemiBold.ttf" };
    for ( int i = 0; i < FontRoles; ++i )
        m_fontData[ i ] = LoadFileData( files[ i ], &m_fontBytes[ i ] );
    m_icons = LoadTexture( "icons/atlas.png" );
    GenTextureMipmaps( &m_icons );
    SetTextureFilter( m_icons, TEXTURE_FILTER_TRILINEAR );
    m_shadow = makeShadow();
#if defined( __ANDROID__ )
    m_input = InputE::TOUCH;
#else
    // The Steam Deck (Steam sets SteamDeck=1) is played with its sticks: the focus shows from the start.
    const char *deck = std::getenv( "SteamDeck" );
    if ( deck && std::atoi( deck ) == 1 )
    {
        m_input   = InputE::PAD;
        m_padUsed = true;
    }
#endif

    if ( char *raw = LoadFileText( "text/de.txt" ) )
    {
        const char *line = raw;
        while ( *line )
        {
            const char *end = std::strchr( line, '\n' );
            std::string l( line, end ? end - line : std::strlen( line ) );
            if ( !l.empty() && l.back() == '\r' )
                l.pop_back();
            const size_t eq = l.find( " = " );
            if ( !l.empty() && l[ 0 ] != '#' && eq != std::string::npos )
                m_texts[ l.substr( 0, eq ) ] = l.substr( eq + 3 );
            if ( !end )
                break;
            line = end + 1;
        }
        UnloadFileText( raw );
    }

    for ( int kind = 0; kind < doko::KindCount; ++kind )
    {
        const std::string path = "cards/" + doko::code( doko::cardOfKind( kind ) ) + ".png";
        Texture2D         t    = LoadTexture( path.c_str() );
        GenTextureMipmaps( &t );
        SetTextureFilter( t, TEXTURE_FILTER_TRILINEAR );
        m_cards[ kind ] = t;
    }
    m_back = LoadTexture( "cards/back.png" );
    GenTextureMipmaps( &m_back );
    SetTextureFilter( m_back, TEXTURE_FILTER_TRILINEAR );
    for ( int i = 0; i < OwnBacks; ++i )
        m_ownBacks[ i ] = makeBack( i );

    if ( sound )
    {
        InitAudioDevice();
        m_audio = IsAudioDeviceReady();
    }
    if ( m_audio )
    {
        // Right: G5 then C6, a soft rising fourth. Wrong: a low E4 to C4, quiet and short. Card: a brush.
        m_right = synth( { { 784.0f, 0.0f }, { 1046.5f, 0.09f } }, 0.6f, 0.22f, 9.0f );
        m_wrong = synth( { { 329.6f, 0.0f }, { 261.6f, 0.11f } }, 0.5f, 0.16f, 11.0f );
        m_card  = synth( { { 0.0f, 0.0f } }, 0.1f, 0.35f, 0.0f );
        // Deal: twelve short brushes in the rhythm of the packets flying (0.065 s apart), a little uneven.
        std::vector<std::pair<float, float>> packets;
        for ( int i = 0; i < 12; ++i )
            packets.push_back( { i * 0.065f + ( i % 3 ) * 0.006f, 0.65f + 0.35f * ( ( i * 5 ) % 4 ) / 3.0f } );
        m_deal    = brushes( packets, 1.05f, 0.26f, 0.004f, 55.0f, 0.22f );
        // Collect: one dark swish that swells and fades. Chime: E6, G6, C7, quiet and bright.
        m_collect = brushes( { { 0.0f, 1.0f } }, 0.34f, 0.26f, 0.08f, 16.0f, 0.1f );
        m_chime   = synth( { { 1318.5f, 0.0f }, { 1568.0f, 0.07f }, { 2093.0f, 0.14f } }, 0.9f, 0.1f, 6.5f );
        // Say: a soft A4 and D5 close together, short: a voice at the table, not a signal.
        m_say     = synth( { { 440.0f, 0.0f }, { 587.3f, 0.06f } }, 0.32f, 0.12f, 16.0f );
        setVolume( m_volume );
    }
    m_music.open( m_audio, log, !log );
}

void Ui::unload()
{
    m_music.close();
    if ( m_audio )
    {
        UnloadSound( m_right );
        UnloadSound( m_wrong );
        UnloadSound( m_card );
        UnloadSound( m_deal );
        UnloadSound( m_collect );
        UnloadSound( m_chime );
        UnloadSound( m_say );
        CloseAudioDevice();
        m_audio = false;
    }
    for ( auto &[ kind, t ] : m_cards )
        UnloadTexture( t );
    m_cards.clear();
    UnloadTexture( m_back );
    for ( const Texture2D &t : m_ownBacks )
        UnloadTexture( t );
    UnloadTexture( m_icons );
    UnloadTexture( m_shadow );
    if ( m_feltTex.id != 0 )
        UnloadTexture( m_feltTex );
    for ( int i = 0; i < FontRoles; ++i )
    {
        for ( Font &f : m_fonts[ i ] )
            if ( f.texture.id != 0 )
                UnloadFont( f );
        UnloadFileData( m_fontData[ i ] );
        m_fontData[ i ] = nullptr;
    }
    if ( m_canvas.id != 0 )
        UnloadRenderTexture( m_canvas );
}

void Ui::beginFrame( bool split, float seam )
{
    const float w = static_cast<float>( GetScreenWidth() );
    const float h = static_cast<float>( GetScreenHeight() );
    m_split       = split && isWide( w, h );
    m_seam        = std::clamp( seam, 300.0f, CanvasH - 300.0f );
    if ( m_split )
    {
        const float tallest = std::max( m_seam, CanvasH - m_seam );
        m_scale             = std::min( w / ( 2.0f * CanvasW ), h / tallest );
        m_offset            = { ( w - 2.0f * CanvasW * m_scale ) * 0.5f, ( h - tallest * m_scale ) * 0.5f };
    }
    else
    {
        m_scale  = std::min( w / CanvasW, h / CanvasH );
        m_offset = { ( w - CanvasW * m_scale ) * 0.5f, ( h - CanvasH * m_scale ) * 0.5f };
    }
    m_fit = { m_split ? CanvasE::SPLIT : CanvasE::PORTRAIT, CanvasW, CanvasH, m_scale, m_offset.x, m_offset.y };
    readInput();
    fitTexture();
    fitFelt();
    readPad();
}

void Ui::beginFrame( CanvasE wanted )
{
    m_split  = false;
    m_seam   = SplitAt;
    m_fit    = fitCanvas( wanted == CanvasE::PORTRAIT ? CanvasE::PORTRAIT : CanvasE::LANDSCAPE,
                          static_cast<float>( GetScreenWidth() ), static_cast<float>( GetScreenHeight() ) );
    m_scale  = m_fit.m_scale;
    m_offset = { m_fit.m_x, m_fit.m_y };
    readInput();
    fitTexture();
    fitFelt();
    readPad();
}

void Ui::readInput()
{
    bool pad = false;
    if ( IsGamepadAvailable( 0 ) )
    {
        for ( int b = GAMEPAD_BUTTON_LEFT_FACE_UP; b <= GAMEPAD_BUTTON_RIGHT_THUMB; ++b )
            pad = pad || IsGamepadButtonPressed( 0, b );
        pad = pad || std::fabs( GetGamepadAxisMovement( 0, GAMEPAD_AXIS_LEFT_X ) ) > 0.6f ||
              std::fabs( GetGamepadAxisMovement( 0, GAMEPAD_AXIS_LEFT_Y ) ) > 0.6f;
    }
    // GetKeyPressed() empties raylib's queue of keys; the screens read keys with IsKeyPressed() and characters with
    // GetCharPressed(), which keep their own state.
    bool key = false;
    while ( GetKeyPressed() != 0 )
        key = true;
    const Vector2 moved   = GetMouseDelta();
    const bool    pointer = moved.x != 0.0f || moved.y != 0.0f || IsMouseButtonPressed( MOUSE_BUTTON_LEFT ) ||
                         IsMouseButtonPressed( MOUSE_BUTTON_RIGHT ) || GetMouseWheelMove() != 0.0f ||
                         GetTouchPointCount() > 0;
    // A press remembers where it was; moving away from there makes it a drag, whose release is no tap.
    if ( IsMouseButtonPressed( MOUSE_BUTTON_LEFT ) )
    {
        m_pressAtPointer = this->pointer();
        m_dragged        = false;
    }
    else if ( IsMouseButtonDown( MOUSE_BUTTON_LEFT ) && !m_dragged )
    {
        const Vector2 p = this->pointer();
        m_dragged       = std::hypot( p.x - m_pressAtPointer.x, p.y - m_pressAtPointer.y ) > 14.0f;
    }
    if ( pad )
        m_input = InputE::PAD;
    else if ( key )
        m_input = InputE::KEYBOARD;
    else if ( pointer )
#if defined( __ANDROID__ )
        m_input = InputE::TOUCH;
#else
        m_input = InputE::MOUSE;
#endif
}

void Ui::fitTexture()
{
    // About twice the window's pixels (the reduction when shown smooths edges and text); a phone keeps the texture
    // within 2560, a computer within 4096.
#if defined( __ANDROID__ )
    const float limit = 2560.0f;
#else
    const float limit = 4096.0f;
#endif
    m_detail     = detailOf( m_scale, m_fit.m_w, m_fit.m_h, limit );
    const int tw = static_cast<int>( std::ceil( m_fit.m_w * m_detail ) );
    const int th = static_cast<int>( std::ceil( m_fit.m_h * m_detail ) );
    if ( m_canvas.id != 0 && m_canvas.texture.width == tw && m_canvas.texture.height == th )
        return;
    if ( m_canvas.id != 0 )
        UnloadRenderTexture( m_canvas );
    m_canvas = LoadRenderTexture( tw, th );
    SetTextureFilter( m_canvas.texture, TEXTURE_FILTER_BILINEAR );
}

void Ui::fitFelt()
{
    const int w = GetScreenWidth(), h = GetScreenHeight();
    if ( m_feltTex.id != 0 && w == m_feltW && h == m_feltH && m_felt == m_feltOf )
    {
        m_feltWait = 0;
        return;
    }
    // While the window is dragged to a new size the old felt is stretched; it is made anew once the size rests.
    if ( m_feltTex.id != 0 && m_felt == m_feltOf && ++m_feltWait < 8 )
        return;
    if ( m_feltTex.id != 0 )
        UnloadTexture( m_feltTex );
    m_feltTex  = makeFelt( w, h, theme::feltOf( m_felt ) );
    m_feltW    = w;
    m_feltH    = h;
    m_feltOf   = m_felt;
    m_feltWait = 0;
}

void Ui::readPad()
{
    ++m_frame;

    // The gamepad, or the autoplay's script of it.
    std::vector<Rectangle> last;
    std::vector<TargetE>   kinds;
    std::vector<float>     radii;
    last.swap( m_targets );
    kinds.swap( m_kinds );
    radii.swap( m_radii );
    const int preferred = m_preferAt;
    m_preferAt          = -1;
    m_preferNext        = false;
    m_padTap  = false;
    int  dx = 0, dy = 0, shoulder = 0;
    bool press = false;
    if ( IsGamepadAvailable( 0 ) )
    {
        dy = IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_LEFT_FACE_UP )     ? -1
             : IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_LEFT_FACE_DOWN ) ? 1
                                                                          : 0;
        dx = IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_LEFT_FACE_LEFT )    ? -1
             : IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT ) ? 1
                                                                           : 0;
        shoulder = IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_LEFT_TRIGGER_1 )    ? -1
                   : IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_RIGHT_TRIGGER_1 ) ? 1
                                                                                 : 0;
        press = IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN );
        if ( dx == 0 && dy == 0 )
        {
            // The stick: one step on a push, then one every 0.22 s while it is held.
            const float sx = GetGamepadAxisMovement( 0, GAMEPAD_AXIS_LEFT_X );
            const float sy = GetGamepadAxisMovement( 0, GAMEPAD_AXIS_LEFT_Y );
            if ( std::fabs( sx ) > 0.6f || std::fabs( sy ) > 0.6f )
            {
                if ( GetTime() - m_stickAt > 0.22 )
                {
                    if ( std::fabs( sx ) > std::fabs( sy ) )
                        dx = sx > 0 ? 1 : -1;
                    else
                        dy = sy > 0 ? 1 : -1;
                    m_stickAt = GetTime();
                }
            }
            else
                m_stickAt = 0.0;
        }
        if ( padBack() || padHome() )
            m_padUsed = true;
    }
    if ( !m_padScript.empty() && m_frame >= m_padScriptFrom && m_frame % 3 == 0 )
    {
        const char c = m_padScript.front();
        m_padScript.erase( 0, 1 );
        dx       = c == 'l' ? -1 : c == 'r' ? 1 : dx;
        dy       = c == 'u' ? -1 : c == 'd' ? 1 : dy;
        shoulder = c == '<' ? -1 : c == '>' ? 1 : shoulder;
        press    = press || c == 'a';
        // The script runs as if the gamepad had been used before.
        m_padUsed = true;
        m_input   = InputE::PAD;
    }
    m_shoulder        = shoulder;
    const bool padNow = dx != 0 || dy != 0 || shoulder != 0 || press;
    // Touch or the mouse hide the focus again.
    if ( !padNow && ( m_input == InputE::MOUSE || m_input == InputE::TOUCH ) )
        m_padUsed = false;

    // Find the focus again among the boxes of the last frame: the same place in the same list (a list that scrolled,
    // cards that moved), else the box nearest to where it was.
    if ( last.empty() )
    {
        // Nothing to focus: A still taps (a screen that waits for any tap).
        m_padTap  = press;
        m_padUsed = m_padUsed || padNow;
        m_focusAt = -1;
        return;
    }
    std::vector<FocusBoxT> boxes( last.size() );
    for ( size_t i = 0; i < last.size(); ++i )
    {
        // In the split view the boxes lie as the player sees them: the bottom part to the right of the top.
        const Rectangle r     = last[ i ];
        const bool      right = m_split && r.y + r.height * 0.5f >= m_seam;
        boxes[ i ] = { r.x + ( right ? CanvasW : 0.0f ), r.y - ( right ? m_seam : 0.0f ), r.width, r.height,
                       kinds[ i ] == TargetE::CARD };
    }
    const bool same = m_focusAt >= 0 && m_focusAt < static_cast<int>( last.size() ) && last.size() == m_focusOf &&
                      std::fabs( last[ m_focusAt ].width - m_focus.width ) < 1.0f &&
                      std::fabs( last[ m_focusAt ].height - m_focus.height ) < 1.0f;
    if ( !same )
    {
        const bool  right = m_split && m_focus.y + m_focus.height * 0.5f >= m_seam;
        const float fx    = m_focus.x + m_focus.width * 0.5f + ( right ? CanvasW : 0.0f );
        const float fy    = m_focus.y + m_focus.height * 0.5f - ( right ? m_seam : 0.0f );
        // At first: the hand's first card, else the box at the top left.
        const int card    = nextCard( boxes, -1, 1 );
        const bool  prefer = preferred >= 0 && preferred < static_cast<int>( last.size() );
        m_focusAt          = m_focus.x >= 0 ? nearestFocus( boxes, fx, fy )
                             : prefer       ? preferred
                             : card >= 0    ? card
                                            : nearestFocus( boxes, 0, 0 );
    }
    // The first touch of the gamepad only shows the focus; then the D-pad moves it and A taps it.
    if ( padNow && !m_padUsed )
        m_padUsed = true;
    else if ( shoulder != 0 )
        m_focusAt = nextCard( boxes, m_focusAt, shoulder );
    else if ( dx != 0 || dy != 0 )
        m_focusAt = nextFocus( boxes, m_focusAt, dx, dy );
    else
        m_padTap = press;
    m_focus   = last[ m_focusAt ];
    m_focusOf = last.size();
}

bool Ui::padBack() const
{
    return IsGamepadAvailable( 0 ) && IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT );
}

bool Ui::padHome() const
{
    return IsGamepadAvailable( 0 ) && IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_MIDDLE_RIGHT );
}

bool Ui::padPressed( PadE pad ) const
{
    if ( !IsGamepadAvailable( 0 ) )
        return false;
    switch ( pad )
    {
    case PadE::A: return IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN );
    case PadE::B: return IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT );
    case PadE::X: return IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_RIGHT_FACE_LEFT );
    case PadE::Y: return IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_RIGHT_FACE_UP );
    default: return false;
    }
}

void Ui::beginScroll( Rectangle view, float content, float &offset )
{
    const float least = std::min( 0.0f, view.height - content );
    if ( CheckCollisionPointRec( pointer(), view ) )
    {
        offset += GetMouseWheelMove() * 90.0f;
        if ( IsMouseButtonDown( MOUSE_BUTTON_LEFT ) && m_dragged && CheckCollisionPointRec( m_pressAtPointer, view ) )
            offset += GetMouseDelta().y / std::max( 0.1f, m_scale );
    }
    offset        = std::clamp( offset, least, 0.0f );
    m_inView      = true;
    m_view        = view;
    m_viewContent = content;
    m_viewFirst   = m_targets.size();
    clip( view );
}

void Ui::endScroll( float &offset )
{
    EndScissorMode();
    m_inView = false;
    // The gamepad's focus on a box of the part that does not show fully: scroll it into view.
    if ( !m_padUsed || m_focusNowFrame != m_frame || m_focusNowIndex < m_viewFirst )
        return;
    const Rectangle f = m_focusNow, v = m_view;
    const float     margin = 14.0f;
    if ( f.y < v.y + margin )
        offset += v.y + margin - f.y;
    else if ( f.y + f.height > v.y + v.height - margin )
        offset -= f.y + f.height - ( v.y + v.height - margin );
    offset = std::clamp( offset, std::min( 0.0f, v.height - m_viewContent ), 0.0f );
}

void Ui::beginCanvas()
{
    BeginTextureMode( m_canvas );
    ClearBackground( BLANK );
    Camera2D c = {};
    c.zoom     = m_detail;
    BeginMode2D( c );
}

void Ui::endCanvas()
{
    // The gamepad's focus: a calm gold ring round the box as it is drawn now, in its shape (the hand shows its card
    // itself).
    if ( m_padUsed && m_focusAt >= 0 && m_focusAt < static_cast<int>( m_targets.size() ) &&
         m_kinds[ m_focusAt ] != TargetE::CARD )
    {
        const Rectangle f      = m_targets[ m_focusAt ];
        const float     radius = m_focusAt < static_cast<int>( m_radii.size() ) ? m_radii[ m_focusAt ] : 16.0f;
        const Rectangle r      = { f.x - 6, f.y - 6, f.width + 12, f.height + 12 };
        const Rectangle outer  = { r.x - 4, r.y - 4, r.width + 8, r.height + 8 };
        // In the split view the ring stays in the half of its box.
        const bool top = f.y + f.height * 0.5f < m_seam;
        if ( m_split )
            clip( top ? Rectangle{ 0.0f, 0.0f, CanvasW, m_seam }
                      : Rectangle{ 0.0f, m_seam, CanvasW, CanvasH - m_seam } );
        DrawRectangleRoundedLinesEx( r, roundness( r, radius + 6.0f ), 24, 4.0f, theme::Gold );
        DrawRectangleRoundedLinesEx( outer, roundness( outer, radius + 10.0f ), 24, 3.0f, Fade( theme::Gold, 0.3f ) );
        if ( m_split )
            EndScissorMode();
    }
    EndMode2D();
    EndTextureMode();
}

void Ui::present() const
{
    // The felt under the whole window, then the canvas over it (its own felt is the same, so it joins without edge).
    if ( m_feltTex.id != 0 )
    {
        const Rectangle all = { 0, 0, static_cast<float>( m_feltTex.width ), static_cast<float>( m_feltTex.height ) };
        DrawTexturePro( m_feltTex, all,
                        { 0, 0, static_cast<float>( GetScreenWidth() ), static_cast<float>( GetScreenHeight() ) },
                        { 0, 0 }, 0.0f, WHITE );
    }
    const Texture2D &t    = m_canvas.texture;
    auto             part = [&]( float top, float height, Vector2 at )
    {
        // Render textures lie upside down: the source counts from the bottom, with a negative height. At the seam
        // of the split view a texel and a half is left out (the seam need not fall on a texel's edge), so neither the
        // other half's felt nor the filter reaches across.
        const float     cutTop = top > 0.0f ? 1.5f : 0.0f, cutBottom = top + height < m_fit.m_h ? 1.5f : 0.0f;
        const Rectangle source = { 0.0f, t.height - ( top + height ) * m_detail + cutBottom,
                                   static_cast<float>( t.width ), -height * m_detail + cutTop + cutBottom };
        DrawTexturePro( t, source, { at.x, at.y, m_fit.m_w * m_scale, height * m_scale }, { 0, 0 }, 0.0f, WHITE );
    };
    if ( m_split )
    {
        part( 0.0f, m_seam, m_offset );
        part( m_seam, CanvasH - m_seam, { m_offset.x + CanvasW * m_scale, m_offset.y } );
    }
    else
        part( 0.0f, m_fit.m_h, m_offset );
}

void Ui::clip( Rectangle area ) const
{
    BeginScissorMode( static_cast<int>( area.x * m_detail ), static_cast<int>( area.y * m_detail ),
                      static_cast<int>( std::ceil( area.width * m_detail ) ),
                      static_cast<int>( std::ceil( area.height * m_detail ) ) );
}

Vector2 Ui::pointer() const
{
    const Vector2 p = GetMousePosition();
    if ( m_split )
    {
        const float half = CanvasW * m_scale;
        if ( p.x < m_offset.x + half )
            return { ( p.x - m_offset.x ) / m_scale, ( p.y - m_offset.y ) / m_scale };
        return { ( p.x - m_offset.x - half ) / m_scale, m_seam + ( p.y - m_offset.y ) / m_scale };
    }
    Vector2 c;
    toCanvas( m_fit, p.x, p.y, c.x, c.y );
    return c;
}

std::string Ui::text( const std::string &key, const std::vector<std::string> &args ) const
{
    const auto  it = m_texts.find( key );
    std::string s  = it == m_texts.end() ? key : it->second;
    for ( size_t i = 0; i < args.size(); ++i )
    {
        const std::string mark = "{" + std::to_string( i ) + "}";
        for ( size_t at = s.find( mark ); at != std::string::npos; at = s.find( mark, at + args[ i ].size() ) )
            s.replace( at, mark.size(), args[ i ] );
    }
    return s;
}

const Font &Ui::fontFor( FontE font, float size ) const
{
    // Atlases at fixed pixel sizes, each with mipmaps, and the text drawn from the smallest one at least as large as
    // it is in the canvas texture: reduced at most 1.5 times between two sizes, never enlarged up to 180 pixels, so
    // it stays sharp from the phone (about 1.1 pixels a unit) to 4K (4). The sizes do not depend on the window, so
    // nothing is made anew on a resize. Signed distance fields would need a shader per GL version and draw small
    // text worse; a few atlases of Latin-1 are cheap (each made when first needed).
    static const int sizes[ FontSizes ] = { 36, 54, 80, 120, 180 };
    const float      pixels             = size * m_detail;
    int              k                  = 0;
    while ( k + 1 < FontSizes && sizes[ k ] < pixels )
        ++k;
    const int role = static_cast<int>( font );
    Font     &f    = m_fonts[ role ][ k ];
    if ( f.texture.id == 0 && m_fontData[ role ] )
    {
        f = LoadFontFromMemory( ".ttf", m_fontData[ role ], m_fontBytes[ role ], sizes[ k ],
                                const_cast<int *>( m_codepoints.data() ), static_cast<int>( m_codepoints.size() ) );
        GenTextureMipmaps( &f.texture );
        SetTextureFilter( f.texture, TEXTURE_FILTER_TRILINEAR );
    }
    return f.texture.id != 0 ? f : m_fonts[ 0 ][ k ];
}

float Ui::width( const std::string &text, float size, FontE font, float spacing ) const
{
    return MeasureTextEx( fontFor( font, size ), text.c_str(), size, spacing ).x;
}

float Ui::fitted( const std::string &text, float size, float room, FontE font ) const
{
    const float w = width( text, size, font );
    return w <= room || w <= 0.0f ? size : std::max( size * 0.5f, size * room / w );
}

void Ui::draw( const std::string &text, float x, float y, float size, Color colour, AlignE align, FontE font,
               float spacing ) const
{
    const Font &f    = fontFor( font, size );
    float       left = x;
    if ( align != AlignE::LEFT )
    {
        const float w = MeasureTextEx( f, text.c_str(), size, spacing ).x;
        left          = align == AlignE::CENTRE ? x - w * 0.5f : x - w;
    }
    DrawTextEx( f, text.c_str(), { left, y }, size, spacing, colour );
}

void Ui::heading( const std::string &text, float x, float y, float size, Color colour ) const
{
    draw( text, x, y, size, colour, AlignE::LEFT, FontE::SEMIBOLD, size * 0.06f );
}

void Ui::setLook( int felt, int back, float textScale, bool bigIndex )
{
    m_felt      = felt;
    m_backKind  = back;
    m_textScale = textScale;
    m_bigIndex  = bigIndex;
}

Color Ui::felt() const
{
    return theme::feltOf( m_felt ).m_mid;
}

std::vector<std::string> Ui::wrap( const std::string &text, float width, float size, FontE font ) const
{
    std::vector<std::string> lines;
    std::string              line;
    size_t                   at = 0;
    while ( at <= text.size() )
    {
        size_t end = text.find( ' ', at );
        if ( end == std::string::npos )
            end = text.size();
        const std::string word = text.substr( at, end - at );
        const std::string next = line.empty() ? word : line + " " + word;
        if ( !line.empty() && this->width( next, size, font ) > width )
        {
            lines.push_back( line );
            line = word;
        }
        else
            line = next;
        at = end + 1;
    }
    if ( !line.empty() )
        lines.push_back( line );
    return lines;
}

float Ui::measureWrapped( const std::string &text, float width, float size, FontE font ) const
{
    size *= m_textScale;
    return wrap( text, width, size, font ).size() * size * 1.15f;
}

float Ui::drawWrapped( const std::string &text, float x, float y, float width, float size, Color colour,
                       AlignE align, FontE font ) const
{
    size *= m_textScale;
    const std::vector<std::string> lines = wrap( text, width, size, font );
    for ( size_t i = 0; i < lines.size(); ++i )
        draw( lines[ i ], x, y + i * size * 1.15f, size, colour, align, font );
    return lines.size() * size * 1.15f;
}

bool Ui::tapped( Rectangle box, TargetE kind ) const
{
    bool pad = false;
    // Inside a scrolling part: a box out of view is for the gamepad only, the pointer hits only what shows.
    const bool shows = !m_inView || CheckCollisionPointRec( pointer(), m_view );
    if ( m_inView && kind == TargetE::BUTTON && !CheckCollisionRecs( box, m_view ) )
        kind = TargetE::HIDDEN;
    if ( kind != TargetE::NONE )
    {
        if ( m_preferNext )
        {
            m_preferAt   = static_cast<int>( m_targets.size() );
            m_preferNext = false;
        }
        if ( static_cast<int>( m_targets.size() ) == m_focusAt )
        {
            m_focusNow      = box;
            m_focusNowFrame = m_frame;
            m_focusNowIndex = m_targets.size();
        }
        pad = m_padTap && static_cast<int>( m_targets.size() ) == m_focusAt;
        m_targets.push_back( box );
        m_kinds.push_back( kind );
        m_radii.push_back( m_nextRadius >= 0.0f ? m_nextRadius : 16.0f );
    }
    m_nextRadius   = -1.0f;
    const bool hit = pad || ( kind != TargetE::HIDDEN && shows && !m_dragged &&
                              IsMouseButtonReleased( MOUSE_BUTTON_LEFT ) && CheckCollisionPointRec( pointer(), box ) );
    if ( hit )
    {
        m_tapFrame = m_frame;
        m_tapBox   = box;
        m_pressAt  = GetTime();
        m_pressBox = box;
    }
    return hit;
}

bool Ui::focused() const
{
    return m_padUsed && m_focusAt >= 0 && static_cast<int>( m_targets.size() ) == m_focusAt + 1;
}

bool Ui::tappedNow( Rectangle &box ) const
{
    if ( m_tapFrame != m_frame )
        return false;
    box = m_tapBox;
    return true;
}

Ui::PressT Ui::pressOf( Rectangle box, bool enabled ) const
{
    PressT p;
    if ( !enabled )
        return p;
    const bool inside = CheckCollisionPointRec( pointer(), box );
    const bool down   = inside && IsMouseButtonDown( MOUSE_BUTTON_LEFT ) && m_input != InputE::PAD;
    // A tap (also by the gamepad) leaves the button pressed for 120 ms.
    const bool after = m_pressAt >= 0.0 && GetTime() - m_pressAt < 0.12 && std::fabs( m_pressBox.x - box.x ) < 0.5f &&
                       std::fabs( m_pressBox.y - box.y ) < 0.5f && std::fabs( m_pressBox.width - box.width ) < 0.5f;
    if ( down || after )
    {
        p.m_scale = 0.97f;
        p.m_dark  = 0.10f;
    }
    else
        p.m_hover = inside && m_input == InputE::MOUSE;
    return p;
}

void Ui::shadow( Rectangle box, float radius, float blur, float alpha, float dy, Color colour ) const
{
    // The nine-patch's corner stands for a radius and a blur of half its width each (makeShadow()).
    const float     c       = std::max( 2.0f, std::min( { radius + blur, box.width, box.height } ) );
    const Rectangle outer   = { box.x - c * 0.5f, box.y - c * 0.5f + dy, box.width + c, box.height + c };
    const float     sc      = static_cast<float>( ShadowCorner );
    const float     xs[ 4 ] = { 0.0f, sc, sc + 2.0f, static_cast<float>( ShadowSide ) };
    const float     xd[ 4 ] = { outer.x, outer.x + c, outer.x + outer.width - c, outer.x + outer.width };
    const float     yd[ 4 ] = { outer.y, outer.y + c, outer.y + outer.height - c, outer.y + outer.height };
    const Color     tint    = faded( colour, alpha );
    for ( int j = 0; j < 3; ++j )
        for ( int i = 0; i < 3; ++i )
        {
            const Rectangle src = { xs[ i ], xs[ j ], xs[ i + 1 ] - xs[ i ], xs[ j + 1 ] - xs[ j ] };
            const Rectangle dst = { xd[ i ], yd[ j ], xd[ i + 1 ] - xd[ i ], yd[ j + 1 ] - yd[ j ] };
            if ( dst.width > 0.01f && dst.height > 0.01f )
                DrawTexturePro( m_shadow, src, dst, { 0, 0 }, 0.0f, tint );
        }
}

void Ui::fillRounded( Rectangle box, float radius, Color from, Color to, bool diagonal ) const
{
    const float r = std::clamp( radius, 0.0f, std::min( box.width, box.height ) * 0.5f );
    // The outline: four quarter circles, enough steps for the canvas texture's pixels.
    const int            steps = std::clamp( static_cast<int>( r * m_detail / 3.0f ), 3, 24 );
    std::vector<Vector2> rim;
    const Vector2        centres[ 4 ] = { { box.x + box.width - r, box.y + r },
                                          { box.x + box.width - r, box.y + box.height - r },
                                          { box.x + r, box.y + box.height - r },
                                          { box.x + r, box.y + r } };
    for ( int k = 0; k < 4; ++k )
        for ( int i = 0; i <= steps; ++i )
        {
            const float a = ( -90.0f + 90.0f * k + 90.0f * i / steps ) * DEG2RAD;
            rim.push_back( { centres[ k ].x + r * std::cos( a ), centres[ k ].y + r * std::sin( a ) } );
        }
    auto colourAt = [&]( Vector2 p )
    {
        const float t = diagonal ? ( ( p.x - box.x ) + ( p.y - box.y ) ) / std::max( 1.0f, box.width + box.height )
                                 : ( p.y - box.y ) / std::max( 1.0f, box.height );
        return mixOf( from, to, t );
    };
    const Vector2 mid = { box.x + box.width * 0.5f, box.y + box.height * 0.5f };
    const Color   cm  = colourAt( mid );
    for ( size_t i = 0; i < rim.size(); ++i )
    {
        const Vector2 a = rim[ i ], b = rim[ ( i + 1 ) % rim.size() ];
        shadedTriangle( mid, a, b, cm, colourAt( a ), colourAt( b ) );
    }
}

void Ui::glass( Rectangle box, float radius, GlassE kind ) const
{
    const float r   = roundness( box, radius );
    const int   seg = std::clamp( static_cast<int>( radius * m_detail / 3.0f ), 6, 24 );
    if ( kind == GlassE::FLOATING )
        shadow( box, radius, 22.0f, 0.30f, 8.0f );
    if ( kind == GlassE::GOLDEN )
        fillRounded( box, radius, faded( theme::Gold, 0.20f ), faded( WHITE, 0.05f ), true );
    else
        DrawRectangleRounded( box, r, seg, kind == GlassE::HIGH ? theme::GlassHigh : theme::Glass );
    DrawRectangleRoundedLinesEx( box, r, seg, 1.0f, theme::Line );
}

bool Ui::pill( Rectangle box, const std::string &label, PillE rank, IconE icon, bool enabled, float size ) const
{
    return pillWith( box, label, rank, icon, enabled, size, 1.0f, box.height * 0.5f );
}

bool Ui::pillWith( Rectangle box, const std::string &label, PillE rank, IconE icon, bool enabled, float size,
                   float alpha, float radius ) const
{
    const PressT    p    = pressOf( box, enabled );
    const float     k    = alpha * ( enabled ? 1.0f : 0.45f );
    const Rectangle face = { box.x + box.width * ( 1.0f - p.m_scale ) * 0.5f,
                             box.y + box.height * ( 1.0f - p.m_scale ) * 0.5f, box.width * p.m_scale,
                             box.height * p.m_scale };
    const float     rad  = radius * p.m_scale;
    Color           ink;
    if ( rank == PillE::PRIMARY )
    {
        if ( enabled )
        {
            const bool down = p.m_scale < 1.0f;
            shadow( face, rad, 18.0f, 0.28f * alpha * ( down ? 0.6f : 1.0f ), down ? 3.0f : 6.0f );
        }
        const float light = p.m_hover ? 0.07f : -p.m_dark;
        fillRounded( face, rad, faded( ColorBrightness( theme::GoldLight, light ), k ),
                     faded( ColorBrightness( theme::Gold, light ), k ) );
        ink = faded( theme::GoldInk, k );
    }
    else
    {
        const Color ground = p.m_hover ? Color{ 255, 255, 255, 44 } : theme::GlassHigh;
        const int   seg    = std::clamp( static_cast<int>( rad * m_detail / 3.0f ), 6, 24 );
        DrawRectangleRounded( face, roundness( face, rad ), seg, faded( ground, k ) );
        if ( p.m_dark > 0.0f )
            DrawRectangleRounded( face, roundness( face, rad ), seg, faded( BLACK, p.m_dark * 1.5f * k ) );
        DrawRectangleRoundedLinesEx( face, roundness( face, rad ), seg, 1.0f, faded( theme::Line, k ) );
        ink = faded( theme::Cream, k );
    }
    // The icon and the text as one group in the middle; the text shrinks to fit.
    const float textSize = ( size > 0.0f ? size : std::clamp( box.height * 0.39f, 16.0f, 24.0f ) ) * p.m_scale;
    const float iconSize = icon == IconE::NONE ? 0.0f : textSize * 1.15f;
    const float gap      = icon == IconE::NONE || label.empty() ? 0.0f : textSize * 0.45f;
    const float pad      = std::min( std::min( face.height, 56.0f ) * 0.35f, face.width * 0.08f );
    const float room     = face.width - 2.0f * pad - iconSize - gap;
    const float t        = label.empty() ? textSize : fitted( label, textSize, room, FontE::SEMIBOLD );
    const float group    = iconSize + gap + ( label.empty() ? 0.0f : width( label, t, FontE::SEMIBOLD ) );
    const float left     = face.x + ( face.width - group ) * 0.5f;
    const float cy       = face.y + face.height * 0.5f;
    if ( icon != IconE::NONE )
        this->icon( icon, { left + iconSize * 0.5f, cy }, iconSize, ink );
    if ( !label.empty() )
        draw( label, left + iconSize + gap, cy - t * 0.52f, t, ink, AlignE::LEFT, FontE::SEMIBOLD );
    m_nextRadius = radius;
    return enabled && tapped( box );
}

bool Ui::button( Rectangle box, const std::string &label, float size, bool enabled, Color fill ) const
{
    // Gold is the main action; everything else is glass. Long boxes become pills, squarish ones (keys) keep corners.
    const bool  gold   = fill.r > 200 && fill.g > 150 && fill.g < 215 && fill.b < 140;
    const float radius = box.width >= box.height * 1.8f ? box.height * 0.5f : std::min( box.width, box.height ) * 0.3f;
    // "<" is the old back button (square) or the keypad's rubber (wide): now an icon.
    const bool  back   = label == "<";
    const IconE icon   = !back ? IconE::NONE : box.width < box.height * 1.3f ? IconE::CHEVRON_LEFT : IconE::BACKSPACE;
    return pillWith( box, back ? std::string() : label, gold ? PillE::PRIMARY : PillE::SECONDARY, icon, enabled,
                     std::min( size, box.height * 0.62f ) * ( back ? 0.8f : 1.0f ), fill.a / 255.0f, radius );
}

bool Ui::toolButton( Vector2 centre, IconE icon, const std::string &word, bool on, float diameter, bool enabled ) const
{
    const Rectangle box    = { centre.x - diameter * 0.5f, centre.y - diameter * 0.5f, diameter, diameter };
    const PressT    p      = pressOf( box, enabled );
    const float     r      = diameter * 0.5f * p.m_scale;
    const float     k      = enabled ? 1.0f : 0.45f;
    const Color     ground = on          ? Color{ 237, 187, 76, 51 }
                             : p.m_hover ? Color{ 255, 255, 255, 44 }
                                         : theme::GlassHigh;
    DrawCircleV( centre, r, faded( ground, k ) );
    if ( p.m_dark > 0.0f )
        DrawCircleV( centre, r, faded( BLACK, p.m_dark * 1.5f ) );
    DrawRing( centre, r - 1.0f, r, 0.0f, 360.0f, 48, faded( theme::Line, k ) );
    this->icon( icon, centre, diameter * 0.47f * p.m_scale, faded( on ? theme::GoldText : theme::Cream, k ) );
    if ( !word.empty() )
        draw( word, centre.x, centre.y + diameter * 0.5f + 4.0f, 14.0f, faded( theme::Soft, k ), AlignE::CENTRE,
              FontE::MEDIUM );
    m_nextRadius = diameter * 0.5f;
    return enabled && tapped( box );
}

bool Ui::tile( Rectangle box, IconE icon, const std::string &title, const std::string &sub, float progress,
               bool enabled ) const
{
    const PressT    p    = pressOf( box, enabled );
    const Rectangle face = { box.x + box.width * ( 1.0f - p.m_scale ) * 0.5f,
                             box.y + box.height * ( 1.0f - p.m_scale ) * 0.5f, box.width * p.m_scale,
                             box.height * p.m_scale };
    const float     k    = enabled ? 1.0f : 0.5f;
    glass( face, 22.0f, p.m_hover ? GlassE::HIGH : GlassE::PLAIN );
    if ( p.m_dark > 0.0f )
        DrawRectangleRounded( face, roundness( face, 22.0f ), 12, faded( BLACK, p.m_dark ) );
    // Sizes from the tile's height: 130 high in landscape (icon 30, title 21, line 15, bar 8).
    const float u   = std::clamp( face.height / 130.0f, 0.6f, 1.3f );
    const float pad = 18.0f * u;
    float       y   = face.y + pad;
    if ( icon != IconE::NONE )
    {
        this->icon( icon, { face.x + pad + 15.0f * u, y + 15.0f * u }, 30.0f * u, faded( theme::GoldText, k ) );
        y += 36.0f * u;
    }
    const float room = face.width - 2.0f * pad;
    draw( title, face.x + pad, y, fitted( title, 22.0f * u, room, FontE::SEMIBOLD ), faded( theme::Cream, k ),
          AlignE::LEFT, FontE::SEMIBOLD );
    y += 26.0f * u;
    if ( !sub.empty() )
        draw( sub, face.x + pad, y, fitted( sub, 17.0f * u, room ), faded( theme::Soft, k ) );
    if ( progress >= 0.0f )
        progressBar( { face.x + pad, face.y + face.height - pad - 8.0f * u, room, 8.0f * u }, progress );
    m_nextRadius = 22.0f;
    return enabled && tapped( box );
}

bool Ui::card( Rectangle box, float radius, GlassE kind, bool enabled ) const
{
    const PressT    p    = pressOf( box, enabled );
    const Rectangle face = { box.x + box.width * ( 1.0f - p.m_scale ) * 0.5f,
                             box.y + box.height * ( 1.0f - p.m_scale ) * 0.5f, box.width * p.m_scale,
                             box.height * p.m_scale };
    glass( face, radius, p.m_hover && kind == GlassE::PLAIN ? GlassE::HIGH : kind );
    if ( p.m_hover && kind != GlassE::PLAIN )
        DrawRectangleRounded( face, roundness( face, radius ), 12, Color{ 255, 255, 255, 14 } );
    if ( p.m_dark > 0.0f )
        DrawRectangleRounded( face, roundness( face, radius ), 12, faded( BLACK, p.m_dark ) );
    m_nextRadius = radius;
    return enabled && tapped( box );
}

float Ui::chipWidth( const std::string &text, IconE icon, float height ) const
{
    const float size = height * 0.5f;
    return height * 0.82f + width( text, size, FontE::MEDIUM ) + ( icon == IconE::NONE ? 0.0f : size * 1.05f + 8.0f );
}

float Ui::chip( float x, float y, const std::string &text, IconE icon, ChipE kind, AlignE align, float height ) const
{
    const float w    = chipWidth( text, icon, height );
    const float left = align == AlignE::LEFT ? x : align == AlignE::CENTRE ? x - w * 0.5f : x - w;
    Color       ground, ink;
    switch ( kind )
    {
    case ChipE::GOLDEN:
        ground = { 237, 187, 76, 46 };
        ink    = theme::GoldText;
        break;
    case ChipE::MINT:
        ground = { 111, 208, 160, 51 };
        ink    = theme::MintText;
        break;
    case ChipE::AMBER:
        ground = { 240, 166, 70, 51 };
        ink    = theme::AmberText;
        break;
    default:
        ground = theme::GlassHigh;
        ink    = theme::Cream;
        break;
    }
    DrawRectangleRounded( { left, y, w, height }, 1.0f, 16, ground );
    const float size = height * 0.5f;
    float       at   = left + height * 0.41f;
    if ( icon != IconE::NONE )
    {
        this->icon( icon, { at + size * 0.52f, y + height * 0.5f }, size * 1.05f, ink );
        at += size * 1.05f + 8.0f;
    }
    draw( text, at, y + ( height - size ) * 0.5f - size * 0.02f, size, ink, AlignE::LEFT, FontE::MEDIUM );
    return w;
}

void Ui::progressRing( Vector2 centre, float radius, float share, const std::string &label ) const
{
    const float thick = radius * 0.22f;
    DrawCircleV( centre, radius - thick, Fade( theme::FeltDeep, 0.55f ) );
    DrawRing( centre, radius - thick, radius, 0.0f, 360.0f, 96, theme::Track );
    const float s = std::clamp( share, 0.0f, 1.0f );
    if ( s > 0.0f )
        DrawRing( centre, radius - thick, radius, -90.0f, -90.0f + 360.0f * s, 96, theme::Gold );
    const float size = radius * 0.48f;
    draw( label, centre.x, centre.y - size * 0.55f, size, theme::Cream, AlignE::CENTRE, FontE::SEMIBOLD );
}

void Ui::progressBar( Rectangle box, float share, Color colour ) const
{
    DrawRectangleRounded( box, 1.0f, 8, theme::Track );
    const float s = std::clamp( share, 0.0f, 1.0f );
    if ( s > 0.0f )
        DrawRectangleRounded( { box.x, box.y, std::max( box.height, box.width * s ), box.height }, 1.0f, 8, colour );
}

void Ui::progressBand( Rectangle box, const std::vector<BandE> &parts ) const
{
    if ( parts.empty() )
        return;
    const float gap = 6.0f;
    const float w   = ( box.width - gap * ( parts.size() - 1 ) ) / parts.size();
    for ( size_t i = 0; i < parts.size(); ++i )
    {
        const Color c = parts[ i ] == BandE::RIGHT     ? theme::Mint
                        : parts[ i ] == BandE::CLOSE   ? theme::Amber
                        : parts[ i ] == BandE::CURRENT ? theme::Gold
                                                       : Color{ 255, 255, 255, 36 };
        DrawRectangleRounded( { box.x + i * ( w + gap ), box.y, w, box.height }, 1.0f, 8, c );
    }
}

int Ui::segmented( Rectangle box, const std::vector<std::string> &options, int current, bool enabled ) const
{
    if ( options.empty() )
        return current;
    const float k   = enabled ? 1.0f : 0.45f;
    const int   seg = std::clamp( static_cast<int>( box.height * 0.5f * m_detail / 3.0f ), 6, 24 );
    DrawRectangleRounded( box, 1.0f, seg, faded( Color{ 0, 0, 0, 56 }, k ) );
    DrawRectangleRoundedLinesEx( box, 1.0f, seg, 1.0f, faded( theme::Line, k ) );
    const float pad    = 4.0f;
    const float w      = ( box.width - 2.0f * pad ) / options.size();
    const float size   = std::clamp( box.height * 0.4f, 16.0f, 22.0f );
    int         chosen = current;
    for ( size_t i = 0; i < options.size(); ++i )
    {
        const bool      on = static_cast<int>( i ) == current;
        const Rectangle s  = { box.x + pad + i * w, box.y + pad, w, box.height - 2.0f * pad };
        const PressT    p  = pressOf( s, enabled && !on );
        const Rectangle face = { s.x + s.width * ( 1.0f - p.m_scale ) * 0.5f,
                                 s.y + s.height * ( 1.0f - p.m_scale ) * 0.5f, s.width * p.m_scale,
                                 s.height * p.m_scale };
        if ( on )
            DrawRectangleRounded( face, 1.0f, seg, faded( Color{ 237, 187, 76, 64 }, k ) );
        else if ( p.m_hover )
            DrawRectangleRounded( face, 1.0f, seg, Color{ 255, 255, 255, 30 } );
        if ( p.m_dark > 0.0f )
            DrawRectangleRounded( face, 1.0f, seg, faded( BLACK, p.m_dark ) );
        const float t = fitted( options[ i ], size, s.width - 14.0f, FontE::SEMIBOLD );
        draw( options[ i ], s.x + s.width * 0.5f, s.y + s.height * 0.5f - t * 0.52f, t,
              faded( on ? theme::GoldText : theme::Soft, k ), AlignE::CENTRE, FontE::SEMIBOLD );
        m_nextRadius = s.height * 0.5f;
        if ( enabled && tapped( s ) )
            chosen = static_cast<int>( i );
    }
    return chosen;
}

bool Ui::numberKey( Vector2 centre, const std::string &label, IconE icon, bool accent, float diameter,
                    bool enabled ) const
{
    const Rectangle box    = { centre.x - diameter * 0.5f, centre.y - diameter * 0.5f, diameter, diameter };
    const PressT    p      = pressOf( box, enabled );
    const float     r      = diameter * 0.5f * p.m_scale;
    const float     k      = enabled ? 1.0f : 0.45f;
    const Color     ground = accent      ? Color{ 237, 187, 76, 51 }
                             : p.m_hover ? Color{ 255, 255, 255, 44 }
                                         : theme::GlassHigh;
    DrawCircleV( centre, r, faded( ground, k ) );
    if ( p.m_dark > 0.0f )
        DrawCircleV( centre, r, faded( BLACK, p.m_dark * 1.5f ) );
    DrawRing( centre, r - 1.0f, r, 0.0f, 360.0f, 64, faded( theme::Line, k ) );
    const Color ink = faded( accent ? theme::GoldText : theme::Cream, k );
    if ( icon != IconE::NONE )
        this->icon( icon, centre, diameter * 0.37f * p.m_scale, ink );
    else
    {
        const float size = diameter * 0.4f * p.m_scale;
        draw( label, centre.x, centre.y - size * 0.53f, size, ink, AlignE::CENTRE, FontE::MEDIUM );
    }
    m_nextRadius = diameter * 0.5f;
    return enabled && tapped( box );
}

void Ui::feedbackGlow( Rectangle box, float radius, bool right, float age ) const
{
    if ( age < 0.0f || age > 0.6f )
        return;
    const float t = age / 0.6f;
    // Swells quickly, fades slowly: a soft light round the box, no hard ring.
    const float strength = std::min( 1.0f, t * 6.0f ) * ( 1.0f - t ) * ( 1.0f - t );
    shadow( box, radius, 14.0f + 16.0f * t, 0.85f * strength, 0.0f, right ? theme::Mint : theme::Amber );
}

float Ui::padGlyph( PadE pad, float x, float cy, float size ) const
{
    const float text = size * 0.58f;
    if ( pad == PadE::A || pad == PadE::B || pad == PadE::X || pad == PadE::Y )
    {
        static const char *const letters[] = { "A", "B", "X", "Y" };
        const Color              grounds[] = { theme::PadA, theme::PadB, theme::PadX, theme::PadY };
        const int                i         = static_cast<int>( pad );
        DrawCircleV( { x + size * 0.5f, cy }, size * 0.5f, grounds[ i ] );
        draw( letters[ i ], x + size * 0.5f, cy - text * 0.55f, text, theme::PadInk, AlignE::CENTRE, FontE::SEMIBOLD );
        return size;
    }
    static const char *const names[] = { "L1", "R1", "L2", "R2", "Start", "Select" };
    const char              *name    = names[ static_cast<int>( pad ) - static_cast<int>( PadE::L1 ) ];
    const float              w       = width( name, text, FontE::SEMIBOLD ) + size * 0.7f;
    DrawRectangleRounded( { x, cy - size * 0.5f, w, size }, 0.6f, 8, theme::PadGrey );
    draw( name, x + w * 0.5f, cy - text * 0.55f, text, theme::PadInk, AlignE::CENTRE, FontE::SEMIBOLD );
    return w;
}

float Ui::keyCap( const std::string &key, float x, float cy, float size ) const
{
    const float text = size * 0.54f;
    const float w    = std::max( size, width( key, text, FontE::SEMIBOLD ) + size * 0.6f );
    // A cap: a darker rim below the face.
    DrawRectangleRounded( { x, cy - size * 0.5f, w, size }, 0.3f, 6, ColorBrightness( theme::PadGrey, -0.35f ) );
    DrawRectangleRounded( { x, cy - size * 0.5f, w, size - 3.0f }, 0.3f, 6, theme::PadGrey );
    draw( key, x + w * 0.5f, cy - 1.5f - text * 0.55f, text, theme::PadInk, AlignE::CENTRE, FontE::SEMIBOLD );
    return w;
}

float Ui::hintLine( const std::vector<HintT> &hints, float left ) const
{
    const bool pad = m_input == InputE::PAD;
    if ( !pad && m_input != InputE::KEYBOARD )
        return 0.0f;
    const float h = 40.0f, size = 17.0f, glyph = 26.0f, gap = 30.0f;
    const float top = m_fit.m_h - h, cy = top + h * 0.5f;
    // The entries' widths first, to centre the line.
    auto glyphWidth = [&]( PadE p )
    {
        if ( p <= PadE::Y )
            return glyph;
        const char *name = p == PadE::START ? "Start" : p == PadE::SELECT ? "Select" : "L1";
        return width( name, glyph * 0.58f, FontE::SEMIBOLD ) + glyph * 0.7f;
    };
    auto measure = [&]( const HintT &e )
    {
        float w = 0.0f;
        if ( pad )
            for ( const PadE p : e.m_pads )
                w += glyphWidth( p ) + 6.0f;
        else
            for ( const std::string &k : e.m_keys )
                w += std::max( glyph, width( k, glyph * 0.54f, FontE::SEMIBOLD ) + glyph * 0.6f ) + 6.0f;
        return w + 2.0f + width( e.m_word, size );
    };
    std::vector<const HintT *> shown;
    float                      total = 0.0f;
    for ( const HintT &e : hints )
        if ( pad ? !e.m_pads.empty() : !e.m_keys.empty() )
        {
            shown.push_back( &e );
            total += measure( e ) + ( shown.size() > 1 ? gap : 0.0f );
        }
    if ( shown.empty() )
        return 0.0f;
    DrawRectangleRec( { left, top, m_fit.m_w - left, h }, theme::HintBar );
    float x = left + ( m_fit.m_w - left - total ) * 0.5f;
    for ( const HintT *e : shown )
    {
        if ( pad )
            for ( const PadE p : e->m_pads )
                x += padGlyph( p, x, cy, glyph ) + 6.0f;
        else
            for ( const std::string &k : e->m_keys )
                x += keyCap( k, x, cy, glyph ) + 6.0f;
        x += 2.0f;
        draw( e->m_word, x, cy - size * 0.55f, size, theme::Soft );
        x += width( e->m_word, size ) + gap;
    }
    return h;
}

void Ui::icon( IconE icon, Vector2 centre, float size, Color tint ) const
{
    if ( icon == IconE::NONE || icon >= IconE::COUNT || m_icons.id == 0 )
        return;
    const IconPlaceT &at  = IconPlaces[ static_cast<int>( icon ) ];
    const float       sx  = static_cast<float>( m_icons.width ) / IconAtlasSide;
    const Rectangle   src = { at.m_x * sx, at.m_y * sx, IconPixels * sx, IconPixels * sx };
    DrawTexturePro( m_icons, src, { centre.x - size * 0.5f, centre.y - size * 0.5f, size, size }, { 0, 0 }, 0.0f,
                    tint );
}

void Ui::feltUnder( Rectangle band, Vector2 at, Color tint ) const
{
    if ( m_feltTex.id == 0 )
        return;
    // The window's corner lies at the band's corner less its place in the window, in canvas units.
    const Rectangle dest = { band.x - at.x / m_scale, band.y - at.y / m_scale, GetScreenWidth() / m_scale,
                             GetScreenHeight() / m_scale };
    DrawTexturePro( m_feltTex, { 0, 0, static_cast<float>( m_feltTex.width ), static_cast<float>( m_feltTex.height ) },
                    dest, { 0, 0 }, 0.0f, tint );
}

void Ui::drawBackground( float alpha ) const
{
    const Color tint = Fade( WHITE, alpha );
    if ( m_split )
    {
        // Each half shows the felt of the place it lies at in the window, so the two join without an edge.
        const Rectangle top    = { 0.0f, 0.0f, CanvasW, m_seam };
        const Rectangle bottom = { 0.0f, m_seam, CanvasW, CanvasH - m_seam };
        clip( top );
        feltUnder( top, m_offset, tint );
        clip( bottom );
        feltUnder( bottom, { m_offset.x + CanvasW * m_scale, m_offset.y }, tint );
        EndScissorMode();
    }
    else
        feltUnder( { 0.0f, 0.0f, m_fit.m_w, m_fit.m_h }, m_offset, tint );
}

float Ui::panel( Rectangle box, const std::string &heading ) const
{
    glass( box, 22.0f );
    if ( heading.empty() )
        return box.y + 14.0f;
    draw( heading, box.x + 20.0f, box.y + 12.0f, fitted( heading, 27.0f, box.width - 40.0f, FontE::TITLE ),
          theme::TitleGold, AlignE::LEFT, FontE::TITLE );
    DrawRectangleRec( { box.x + 20.0f, box.y + 48.0f, box.width - 40.0f, 1.0f }, theme::Line );
    return box.y + 58.0f;
}

void Ui::drawPip( PipE pip, Vector2 c, float size, Color colour ) const
{
    const float s = size;
    switch ( pip )
    {
    case PipE::HEARTS:
        DrawCircleV( { c.x - 0.22f * s, c.y - 0.16f * s }, 0.25f * s, colour );
        DrawCircleV( { c.x + 0.22f * s, c.y - 0.16f * s }, 0.25f * s, colour );
        triangle( { c.x - 0.46f * s, c.y - 0.08f * s }, { c.x + 0.46f * s, c.y - 0.08f * s }, { c.x, c.y + 0.46f * s },
                  colour );
        break;
    case PipE::DIAMONDS:
        triangle( { c.x, c.y - 0.5f * s }, { c.x - 0.36f * s, c.y }, { c.x + 0.36f * s, c.y }, colour );
        triangle( { c.x, c.y + 0.5f * s }, { c.x - 0.36f * s, c.y }, { c.x + 0.36f * s, c.y }, colour );
        break;
    case PipE::SPADES:
        DrawCircleV( { c.x - 0.22f * s, c.y + 0.08f * s }, 0.24f * s, colour );
        DrawCircleV( { c.x + 0.22f * s, c.y + 0.08f * s }, 0.24f * s, colour );
        triangle( { c.x - 0.45f * s, c.y + 0.02f * s }, { c.x + 0.45f * s, c.y + 0.02f * s }, { c.x, c.y - 0.5f * s },
                  colour );
        triangle( { c.x, c.y + 0.1f * s }, { c.x - 0.16f * s, c.y + 0.5f * s }, { c.x + 0.16f * s, c.y + 0.5f * s },
                  colour );
        break;
    case PipE::CLUBS:
        DrawCircleV( { c.x, c.y - 0.24f * s }, 0.22f * s, colour );
        DrawCircleV( { c.x - 0.24f * s, c.y + 0.08f * s }, 0.22f * s, colour );
        DrawCircleV( { c.x + 0.24f * s, c.y + 0.08f * s }, 0.22f * s, colour );
        triangle( { c.x, c.y }, { c.x - 0.16f * s, c.y + 0.5f * s }, { c.x + 0.16f * s, c.y + 0.5f * s }, colour );
        break;
    }
}

void Ui::drawCard( doko::Card card, Rectangle box, Color tint ) const
{
    const auto it = m_cards.find( doko::kindOf( card ) );
    if ( it == m_cards.end() )
        return;
    const Texture2D &t = it->second;
    // A soft shadow below (the design: 8 down, 18 wide at 112 across).
    shadow( box, box.width * 0.07f, box.width * 0.15f, 0.36f, box.width * 0.06f );
    DrawTexturePro( t, { 0, 0, static_cast<float>( t.width ), static_cast<float>( t.height ) }, box, { 0, 0 }, 0.0f,
                    tint );
    if ( m_bigIndex && box.width >= 60.0f )
    {
        // The index field enlarged over the corner, for poor eyes.
        const Rectangle source = { 0.0f, 0.0f, t.width * 0.23f, t.height * 0.25f };
        const Rectangle big    = { box.x + 2, box.y + 2, box.width * 0.36f, box.width * 0.36f * 0.25f / 0.23f * 728.0f / 472.0f };
        DrawRectangleRounded( big, 0.2f, 6, colours::Paper );
        DrawTexturePro( t, source, big, { 0, 0 }, 0.0f, tint );
    }
}

void Ui::drawCorner( doko::Card card, Rectangle box ) const
{
    const auto it = m_cards.find( doko::kindOf( card ) );
    if ( it == m_cards.end() )
        return;
    const Texture2D &t = it->second;
    // The index field of make_cards.py: about the left fifth and the top quarter of the card.
    const Rectangle source = { 0.0f, 0.0f, t.width * 0.23f, t.height * 0.25f };
    DrawRectangleRounded( box, 0.2f, 6, colours::Paper );
    DrawTexturePro( t, source, box, { 0, 0 }, 0.0f, WHITE );
}

void Ui::turn( Vector2 centre, float degrees ) const
{
    rlPushMatrix();
    rlTranslatef( centre.x, centre.y, 0.0f );
    rlRotatef( degrees, 0.0f, 0.0f, 1.0f );
}

void Ui::unturn() const
{
    rlPopMatrix();
}

void Ui::drawBack( Rectangle box ) const
{
    shadow( box, box.width * 0.07f, box.width * 0.15f, 0.36f, box.width * 0.06f );
    // 0 the picture, 1 the same in red, from 2 on the program's own designs.
    const Color      tint = m_backKind == 1 ? Color{ 255, 150, 150, 255 } : WHITE;
    const Texture2D &back = m_backKind >= 2 && m_backKind < 2 + OwnBacks ? m_ownBacks[ m_backKind - 2 ] : m_back;
    DrawTexturePro( back, { 0, 0, static_cast<float>( back.width ), static_cast<float>( back.height ) }, box, { 0, 0 },
                    0.0f, tint );
}

void Ui::setVolume( int level )
{
    m_volume = std::clamp( level, 0, VolumeLevels - 1 );
    // Off, quiet, middle, loud: the effects only (music and voices have their own levels).
    const float gain[ VolumeLevels ] = { 0.0f, 0.3f, 0.6f, 1.0f };
    if ( m_audio )
        for ( const Sound &s : { m_right, m_wrong, m_card, m_deal, m_collect, m_chime, m_say } )
            SetSoundVolume( s, gain[ m_volume ] );
}

void Ui::logEffect( const char *name ) const
{
    if ( !m_logEffects || m_volume == 0 )
        return;
    std::fprintf( stderr, "audio: %.3f s effect %s\n", m_music.now(), name );
    std::fflush( stderr );
}

void Ui::soundRight() const
{
    logEffect( "right" );
    if ( m_audio && m_volume > 0 )
        PlaySound( m_right );
}

void Ui::soundWrong() const
{
    logEffect( "wrong" );
    if ( m_audio && m_volume > 0 )
        PlaySound( m_wrong );
}

void Ui::soundCard() const
{
    logEffect( "card" );
    if ( m_audio && m_volume > 0 )
        PlaySound( m_card );
}

void Ui::soundDeal() const
{
    logEffect( "deal" );
    if ( m_audio && m_volume > 0 )
        PlaySound( m_deal );
}

void Ui::soundCollect() const
{
    logEffect( "collect" );
    if ( m_audio && m_volume > 0 )
        PlaySound( m_collect );
}

void Ui::soundChime() const
{
    logEffect( "chime" );
    if ( m_audio && m_volume > 0 )
        PlaySound( m_chime );
}

void Ui::soundSay() const
{
    logEffect( "say" );
    if ( m_audio && m_volume > 0 )
        PlaySound( m_say );
}

} // namespace app
