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

/** @brief A sound made of tones in a row, each with a soft start and end; or a short noise when hz is 0.
 *  @param[in] notes pairs of pitch and length in seconds
 *  @param[in] volume 0 to 1
 *  @return the sound
 */
Sound synth( const std::vector<std::pair<float, float>> &notes, float volume )
{
    const int          rate = 44100;
    std::vector<short> data;
    unsigned           noise = 12345;
    for ( const auto &[ hz, seconds ] : notes )
    {
        const int frames = static_cast<int>( rate * seconds );
        float     low    = 0.0f;
        for ( int i = 0; i < frames; ++i )
        {
            const float t    = static_cast<float>( i ) / rate;
            const float fade = std::min( 1.0f, std::min( t * 200.0f, ( seconds - t ) * 30.0f ) );
            float       v    = 0.0f;
            if ( hz > 0.0f )
                v = std::sin( 6.2831853f * hz * t ) * 0.8f + std::sin( 6.2831853f * hz * 2.0f * t ) * 0.2f;
            else
            {
                noise = noise * 1664525u + 1013904223u;
                low += ( ( static_cast<float>( noise >> 9 ) / 8388608.0f - 1.0f ) - low ) * 0.35f;
                v = low * std::exp( -t * 40.0f );
            }
            data.push_back( static_cast<short>( 26000.0f * volume * fade * v ) );
        }
    }
    Wave wave       = {};
    wave.frameCount = static_cast<unsigned>( data.size() );
    wave.sampleRate = rate;
    wave.sampleSize = 16;
    wave.channels   = 1;
    wave.data       = data.data();
    return LoadSoundFromWave( wave );
}

} // namespace

void Ui::load( bool sound )
{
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

    if ( sound )
    {
        InitAudioDevice();
        m_audio = IsAudioDeviceReady();
    }
    if ( m_audio )
    {
        m_right = synth( { { 660.0f, 0.09f }, { 880.0f, 0.16f } }, 0.35f );
        m_wrong = synth( { { 220.0f, 0.22f } }, 0.3f );
        m_card  = synth( { { 0.0f, 0.08f } }, 0.5f );
    }
}

void Ui::unload()
{
    if ( m_audio )
    {
        UnloadSound( m_right );
        UnloadSound( m_wrong );
        UnloadSound( m_card );
        CloseAudioDevice();
        m_audio = false;
    }
    for ( auto &[ kind, t ] : m_cards )
        UnloadTexture( t );
    m_cards.clear();
    UnloadTexture( m_back );
    UnloadFont( m_font );
}

void Ui::beginFrame()
{
    const float w = static_cast<float>( GetScreenWidth() );
    const float h = static_cast<float>( GetScreenHeight() );
    m_scale       = std::min( w / CanvasW, h / CanvasH );
    m_offset      = { ( w - CanvasW * m_scale ) * 0.5f, ( h - CanvasH * m_scale ) * 0.5f };
}

Camera2D Ui::camera() const
{
    Camera2D c = {};
    c.offset   = m_offset;
    c.zoom     = m_scale;
    return c;
}

Vector2 Ui::pointer() const
{
    const Vector2 p = GetMousePosition();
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

float Ui::drawWrapped( const std::string &text, float x, float y, float width, float size, Color colour,
                       AlignE align ) const
{
    size *= m_textScale;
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
    for ( size_t i = 0; i < lines.size(); ++i )
        draw( lines[ i ], align == AlignE::CENTRE ? x : x, y + i * size * 1.15f, size, colour, align );
    return lines.size() * size * 1.15f;
}

bool Ui::tapped( Rectangle box ) const
{
    return released() && CheckCollisionPointRec( pointer(), box );
}

bool Ui::button( Rectangle box, const std::string &label, float size, bool enabled, Color fill ) const
{
    const bool  over = enabled && CheckCollisionPointRec( pointer(), box ) && IsMouseButtonDown( MOUSE_BUTTON_LEFT );
    const Color face = !enabled ? Fade( fill, 0.35f ) : over ? ColorBrightness( fill, -0.15f ) : fill;
    DrawRectangleRounded( { box.x + 3, box.y + 5, box.width, box.height }, 0.25f, 8, Fade( BLACK, 0.3f ) );
    DrawRectangleRounded( box, 0.25f, 8, face );
    draw( label, box.x + box.width * 0.5f, box.y + ( box.height - size ) * 0.5f, size, colours::Ink, AlignE::CENTRE );
    return enabled && tapped( box );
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
    const Color tint = m_backKind == 1 ? Color{ 255, 150, 150, 255 } : WHITE;
    DrawTexturePro( m_back, { 0, 0, static_cast<float>( m_back.width ), static_cast<float>( m_back.height ) }, box,
                    { 0, 0 }, 0.0f, tint );
}

void Ui::soundRight() const
{
    if ( m_audio && m_soundOn )
        PlaySound( m_right );
}

void Ui::soundWrong() const
{
    if ( m_audio && m_soundOn )
        PlaySound( m_wrong );
}

void Ui::soundCard() const
{
    if ( m_audio && m_soundOn )
        PlaySound( m_card );
}

} // namespace app
