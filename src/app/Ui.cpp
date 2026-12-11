/** @file Ui.cpp
 *  @brief The shared parts of the screens.
 *  @author DokoCount
 */
#include "app/Ui.h"

#include <algorithm>
#include <cmath>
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

/** @brief The felt's texture: white or black with a little alpha per pixel, laid over the table colour. A fine
 *         grain, a few soft mottles, faint fibres, and the edges darkened (the vignette).
 *  @return the texture
 */
Texture2D makeGrain()
{
    const int          w = 360, h = 640;
    std::vector<Color> pixels( static_cast<size_t>( w ) * h );
    for ( int y = 0; y < h; ++y )
        for ( int x = 0; x < w; ++x )
        {
            const float fine    = hashOf( x, y, 1 ) * 0.030f;
            const float mottle  = valueNoise( x / 28.0f, y / 28.0f, 2 ) * 0.022f + valueNoise( x / 9.0f, y / 9.0f, 3 ) * 0.014f;
            const float fibre   = valueNoise( x / 3.0f, y / 30.0f, 4 ) * 0.010f;
            const float dx      = ( x + 0.5f ) / w * 2.0f - 1.0f, dy = ( y + 0.5f ) / h * 2.0f - 1.0f;
            const float r       = std::sqrt( dx * dx * 0.9f + dy * dy );
            const float edge    = std::clamp( ( r - 0.55f ) / 0.85f, 0.0f, 1.0f );
            const float shade   = edge * edge * ( 3.0f - 2.0f * edge ) * 0.34f;
            const float d       = fine + mottle + fibre - shade;
            const unsigned char a = static_cast<unsigned char>( std::clamp( std::fabs( d ) * 255.0f, 0.0f, 255.0f ) );
            pixels[ static_cast<size_t>( y ) * w + x ] = d > 0.0f ? Color{ 255, 255, 255, a } : Color{ 0, 0, 0, a };
        }
    Image image   = {};
    image.data    = pixels.data();
    image.width   = w;
    image.height  = h;
    image.mipmaps = 1;
    image.format  = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    Texture2D t   = LoadTextureFromImage( image );
    SetTextureFilter( t, TEXTURE_FILTER_BILINEAR );
    return t;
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

void Ui::load( bool sound )
{
    m_grain = makeGrain();
    std::vector<int> codepoints;
    for ( int c = 32; c < 256; ++c )
        codepoints.push_back( c );
    for ( const int c : { 0x2013, 0x2014, 0x201E, 0x201C, 0x2026, 0x00B7 } )
        codepoints.push_back( c );
    m_font = LoadFontEx( "fonts/Barlow-Regular.ttf", 72, codepoints.data(), static_cast<int>( codepoints.size() ) );
    GenTextureMipmaps( &m_font.texture );
    SetTextureFilter( m_font.texture, TEXTURE_FILTER_TRILINEAR );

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
}

void Ui::unload()
{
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
    UnloadTexture( m_grain );
    UnloadFont( m_font );
    if ( m_canvas.id != 0 )
        UnloadRenderTexture( m_canvas );
}

void Ui::beginFrame( bool split )
{
    const float w = static_cast<float>( GetScreenWidth() );
    const float h = static_cast<float>( GetScreenHeight() );
    m_split       = split && w > h * 1.1f;
    if ( m_split )
    {
        m_scale  = std::min( w / ( 2.0f * CanvasW ), h / SplitAt );
        m_offset = { ( w - 2.0f * CanvasW * m_scale ) * 0.5f, ( h - SplitAt * m_scale ) * 0.5f };
    }
    else
    {
        m_scale  = std::min( w / CanvasW, h / CanvasH );
        m_offset = { ( w - CanvasW * m_scale ) * 0.5f, ( h - CanvasH * m_scale ) * 0.5f };
    }

    ++m_frame;

    // The gamepad: move the focus to the nearest box in the direction pressed; A taps it.
    m_lastTargets = m_targets;
    m_targets.clear();
    m_padTap = false;
    if ( !IsGamepadAvailable( 0 ) || m_lastTargets.empty() )
        return;
    Vector2 dir = {};
    if ( IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_LEFT_FACE_UP ) )
        dir = { 0, -1 };
    else if ( IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_LEFT_FACE_DOWN ) )
        dir = { 0, 1 };
    else if ( IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_LEFT_FACE_LEFT ) )
        dir = { -1, 0 };
    else if ( IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT ) )
        dir = { 1, 0 };
    else
    {
        const float sx = GetGamepadAxisMovement( 0, GAMEPAD_AXIS_LEFT_X );
        const float sy = GetGamepadAxisMovement( 0, GAMEPAD_AXIS_LEFT_Y );
        if ( ( std::fabs( sx ) > 0.6f || std::fabs( sy ) > 0.6f ) && GetTime() - m_stickAt > 0.22 )
        {
            dir       = std::fabs( sx ) > std::fabs( sy ) ? Vector2{ sx > 0 ? 1.0f : -1.0f, 0 } : Vector2{ 0, sy > 0 ? 1.0f : -1.0f };
            m_stickAt = GetTime();
        }
    }
    // Keep the focus on the box that is now where it was.
    auto centre = []( Rectangle r ) { return Vector2{ r.x + r.width * 0.5f, r.y + r.height * 0.5f }; };
    int  at     = -1;
    float near  = 1e9f;
    for ( size_t i = 0; i < m_lastTargets.size(); ++i )
    {
        const Vector2 c = centre( m_lastTargets[ i ] ), f = centre( m_focus );
        const float   d = ( c.x - f.x ) * ( c.x - f.x ) + ( c.y - f.y ) * ( c.y - f.y );
        if ( d < near )
        {
            near = d;
            at   = static_cast<int>( i );
        }
    }
    if ( m_focus.x < 0 || at < 0 )
        at = 0;
    if ( dir.x != 0 || dir.y != 0 )
    {
        m_padUsed            = true;
        const Vector2 from   = centre( m_lastTargets[ at ] );
        int           best   = at;
        float         bestD  = 1e9f;
        for ( size_t i = 0; i < m_lastTargets.size(); ++i )
        {
            const Vector2 c  = centre( m_lastTargets[ i ] );
            const float   dx = c.x - from.x, dy = c.y - from.y;
            const float   along = dx * dir.x + dy * dir.y;
            if ( along <= 4.0f )
                continue;
            const float across = std::fabs( dx * dir.y - dy * dir.x );
            const float d      = along + 2.5f * across;
            if ( d < bestD )
            {
                bestD = d;
                best  = static_cast<int>( i );
            }
        }
        at = best;
    }
    m_focus = m_lastTargets[ at ];
    if ( IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN ) )
    {
        m_padUsed = true;
        m_padTap  = true;
    }
}

bool Ui::padBack() const
{
    return IsGamepadAvailable( 0 ) && IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT );
}

void Ui::beginCanvas()
{
    if ( m_canvas.id == 0 )
    {
        m_canvas = LoadRenderTexture( static_cast<int>( CanvasW * Detail ), static_cast<int>( CanvasH * Detail ) );
        SetTextureFilter( m_canvas.texture, TEXTURE_FILTER_BILINEAR );
    }
    BeginTextureMode( m_canvas );
    ClearBackground( BLANK );
    Camera2D c = {};
    c.zoom     = Detail;
    BeginMode2D( c );
}

void Ui::endCanvas()
{
    if ( m_padUsed && m_focus.x >= 0 )
        DrawRectangleRoundedLinesEx( { m_focus.x - 5, m_focus.y - 5, m_focus.width + 10, m_focus.height + 10 }, 0.2f, 8, 5.0f,
                                     colours::Gold );
    EndMode2D();
    EndTextureMode();
}

void Ui::present() const
{
    const Texture2D &t = m_canvas.texture;
    auto part = [&]( float top, float height, Vector2 at )
    {
        // Render textures lie upside down: the source counts from the bottom, with a negative height.
        const Rectangle source = { 0.0f, t.height - ( top + height ) * Detail, static_cast<float>( t.width ), -height * Detail };
        DrawTexturePro( t, source, { at.x, at.y, CanvasW * m_scale, height * m_scale }, { 0, 0 }, 0.0f, WHITE );
    };
    if ( m_split )
    {
        part( 0.0f, SplitAt, m_offset );
        part( SplitAt, CanvasH - SplitAt, { m_offset.x + CanvasW * m_scale, m_offset.y } );
    }
    else
        part( 0.0f, CanvasH, m_offset );
}

void Ui::clip( Rectangle area ) const
{
    BeginScissorMode( static_cast<int>( area.x * Detail ), static_cast<int>( area.y * Detail ),
                      static_cast<int>( area.width * Detail ), static_cast<int>( area.height * Detail ) );
}

Vector2 Ui::pointer() const
{
    const Vector2 p = GetMousePosition();
    if ( m_split )
    {
        const float half = CanvasW * m_scale;
        if ( p.x < m_offset.x + half )
            return { ( p.x - m_offset.x ) / m_scale, ( p.y - m_offset.y ) / m_scale };
        return { ( p.x - m_offset.x - half ) / m_scale, SplitAt + ( p.y - m_offset.y ) / m_scale };
    }
    return { ( p.x - m_offset.x ) / m_scale, ( p.y - m_offset.y ) / m_scale };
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

float Ui::width( const std::string &text, float size ) const
{
    return MeasureTextEx( m_font, text.c_str(), size, 0.0f ).x;
}

void Ui::draw( const std::string &text, float x, float y, float size, Color colour, AlignE align ) const
{
    float left = x;
    if ( align != AlignE::LEFT )
    {
        const float w = width( text, size );
        left          = align == AlignE::CENTRE ? x - w * 0.5f : x - w;
    }
    DrawTextEx( m_font, text.c_str(), { left, y }, size, 0.0f, colour );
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
    static const Color felts[] = { colours::Felt, { 24, 62, 104, 255 }, { 104, 30, 42, 255 } };
    return felts[ std::clamp( m_felt, 0, 2 ) ];
}

std::vector<std::string> Ui::wrap( const std::string &text, float width, float size ) const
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
        if ( !line.empty() && this->width( next, size ) > width )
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

float Ui::measureWrapped( const std::string &text, float width, float size ) const
{
    size *= m_textScale;
    return wrap( text, width, size ).size() * size * 1.15f;
}

float Ui::drawWrapped( const std::string &text, float x, float y, float width, float size, Color colour,
                       AlignE align ) const
{
    size *= m_textScale;
    const std::vector<std::string> lines = wrap( text, width, size );
    for ( size_t i = 0; i < lines.size(); ++i )
        draw( lines[ i ], align == AlignE::CENTRE ? x : x, y + i * size * 1.15f, size, colour, align );
    return lines.size() * size * 1.15f;
}

bool Ui::tapped( Rectangle box ) const
{
    m_targets.push_back( box );
    const bool hit = m_padTap ? std::fabs( box.x - m_focus.x ) < 1.0f && std::fabs( box.y - m_focus.y ) < 1.0f &&
                                    std::fabs( box.width - m_focus.width ) < 1.0f
                              : IsMouseButtonReleased( MOUSE_BUTTON_LEFT ) && CheckCollisionPointRec( pointer(), box );
    if ( hit )
    {
        m_tapFrame = m_frame;
        m_tapBox   = box;
    }
    return hit;
}

bool Ui::tappedNow( Rectangle &box ) const
{
    if ( m_tapFrame != m_frame )
        return false;
    box = m_tapBox;
    return true;
}

bool Ui::button( Rectangle box, const std::string &label, float size, bool enabled, Color fill ) const
{
    const bool inside  = enabled && CheckCollisionPointRec( pointer(), box );
    const bool pressed = inside && IsMouseButtonDown( MOUSE_BUTTON_LEFT );
#if defined( __ANDROID__ )
    const bool hover = false; // a finger leaves no pointer behind
#else
    const bool hover = inside && !pressed;
#endif
    // A raised tile: a soft shadow, a darker rim below the face; pressed, it sinks onto its rim and darkens a
    // little, hovered it lightens a little.
    const float     r     = roundness( box, 16.0f );
    const float     sink  = pressed ? 3.0f : 0.0f;
    const Color     base  = !enabled ? Fade( fill, 0.35f ) : fill;
    const Color     face  = pressed ? ColorBrightness( base, -0.10f ) : hover ? ColorBrightness( base, 0.06f ) : base;
    const Rectangle top   = { box.x, box.y + sink, box.width, box.height - 3.0f };
    if ( enabled )
        DrawRectangleRounded( { box.x + 2, box.y + ( pressed ? 4.0f : 6.0f ), box.width, box.height }, r, 8,
                              Fade( BLACK, pressed ? 0.18f : 0.28f ) );
    DrawRectangleRounded( { box.x, box.y + 3.0f, box.width, box.height - 3.0f }, r, 8, ColorBrightness( base, -0.22f ) );
    DrawRectangleRounded( top, r, 8, face );
    if ( enabled )
        DrawRectangleRoundedLinesEx( { top.x + 1.5f, top.y + 1.5f, top.width - 3.0f, top.height - 3.0f }, r, 8, 1.5f,
                                     Fade( WHITE, pressed ? 0.10f : 0.28f ) );
    draw( label, box.x + box.width * 0.5f, top.y + ( top.height - size ) * 0.5f, size,
          enabled ? colours::Ink : Fade( colours::Ink, 0.7f ), AlignE::CENTRE );
    return enabled && tapped( box );
}

void Ui::drawBackground( float alpha ) const
{
    const Color felt = Fade( this->felt(), alpha );
    const Color tint = Fade( WHITE, alpha );
    auto        part = [&]( float top, float height )
    {
        DrawRectangleRec( { 0.0f, top, CanvasW, height }, felt );
        DrawTexturePro( m_grain, { 0, 0, static_cast<float>( m_grain.width ), static_cast<float>( m_grain.height ) },
                        { 0.0f, top, CanvasW, height }, { 0, 0 }, 0.0f, tint );
    };
    if ( m_split )
    {
        part( 0.0f, SplitAt );
        part( SplitAt, CanvasH - SplitAt );
    }
    else
        part( 0.0f, CanvasH );
}

float Ui::panel( Rectangle box, const std::string &heading ) const
{
    const float r = roundness( box, 18.0f );
    DrawRectangleRounded( box, r, 10, colours::Panel );
    DrawRectangleRoundedLinesEx( box, r, 10, 1.5f, Fade( colours::Light, 0.10f ) );
    if ( heading.empty() )
        return box.y + 14.0f;
    draw( heading, box.x + 20.0f, box.y + 12.0f, 28.0f, colours::Gold );
    DrawRectangleRec( { box.x + 20.0f, box.y + 48.0f, box.width - 40.0f, 1.0f }, Fade( colours::Gold, 0.25f ) );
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
    DrawRectangleRounded( { box.x + 4, box.y + 6, box.width, box.height }, 0.08f, 6, Fade( BLACK, 0.28f ) );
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

void Ui::drawBack( Rectangle box ) const
{
    DrawRectangleRounded( { box.x + 4, box.y + 6, box.width, box.height }, 0.08f, 6, Fade( BLACK, 0.28f ) );
    // 0 the picture, 1 the same in red, from 2 on the program's own designs.
    const Color      tint = m_backKind == 1 ? Color{ 255, 150, 150, 255 } : WHITE;
    const Texture2D &back = m_backKind >= 2 && m_backKind < 2 + OwnBacks ? m_ownBacks[ m_backKind - 2 ] : m_back;
    DrawTexturePro( back, { 0, 0, static_cast<float>( back.width ), static_cast<float>( back.height ) }, box, { 0, 0 },
                    0.0f, tint );
}

void Ui::setVolume( int level )
{
    m_volume = std::clamp( level, 0, VolumeLevels - 1 );
    // Off, quiet, middle, loud.
    const float master[ VolumeLevels ] = { 0.0f, 0.3f, 0.6f, 1.0f };
    if ( m_audio )
        SetMasterVolume( master[ m_volume ] );
}

void Ui::soundRight() const
{
    if ( m_audio && m_volume > 0 )
        PlaySound( m_right );
}

void Ui::soundWrong() const
{
    if ( m_audio && m_volume > 0 )
        PlaySound( m_wrong );
}

void Ui::soundCard() const
{
    if ( m_audio && m_volume > 0 )
        PlaySound( m_card );
}

void Ui::soundDeal() const
{
    if ( m_audio && m_volume > 0 )
        PlaySound( m_deal );
}

void Ui::soundCollect() const
{
    if ( m_audio && m_volume > 0 )
        PlaySound( m_collect );
}

void Ui::soundChime() const
{
    if ( m_audio && m_volume > 0 )
        PlaySound( m_chime );
}

void Ui::soundSay() const
{
    if ( m_audio && m_volume > 0 )
        PlaySound( m_say );
}

} // namespace app
