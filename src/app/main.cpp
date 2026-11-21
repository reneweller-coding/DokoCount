/** @file main.cpp
 *  @brief The program's start: window, sound, the screen loop.
 *
 *  Phase 0 shows one card that turns over when it is touched and plays a short tone; it proves that the build runs
 *  on Windows and on the phone (touch, sound, pause, turning). The trainer's screens follow in phase 4.
 *
 *  Command line (Windows): --mute (no sound device), --frames n (quit after n frames), --shot file.png (the last
 *  frame as a picture), --size wxh (the window's size).
 *
 *  @author DokoCount
 */
#include "raylib.h"
#include "rlgl.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace
{

/** What the command line asks for. */
struct OptionsT
{
    bool        m_mute   = false; ///< no sound device
    int         m_frames = 0;     ///< quit after so many frames (0: run until closed)
    std::string m_shot;           ///< write the last frame here as a PNG
    int         m_width  = 540;   ///< the window's width on Windows
    int         m_height = 960;   ///< the window's height on Windows
};

/** @brief Reads the command line.
 *  @param[in] argc the number of arguments
 *  @param[in] argv the arguments
 *  @return the options; unknown arguments are ignored
 */
OptionsT parseOptions( int argc, char **argv )
{
    OptionsT options;
    for ( int i = 1; i < argc; ++i )
    {
        const char *a = argv[ i ];
        if ( std::strcmp( a, "--mute" ) == 0 )
            options.m_mute = true;
        else if ( std::strcmp( a, "--frames" ) == 0 && i + 1 < argc )
            options.m_frames = std::atoi( argv[ ++i ] );
        else if ( std::strcmp( a, "--shot" ) == 0 && i + 1 < argc )
            options.m_shot = argv[ ++i ];
        else if ( std::strcmp( a, "--size" ) == 0 && i + 1 < argc )
            std::sscanf( argv[ ++i ], "%dx%d", &options.m_width, &options.m_height );
    }
    return options;
}

/** @brief Moves into the folder with the assets (Windows): beside the program, else the source tree's.
 *
 *  On Android raylib reads relative paths from the APK's assets, so nothing is to be done there.
 */
void enterAssets()
{
#if !defined( PLATFORM_ANDROID ) && !defined( __ANDROID__ )
    const std::string beside = std::string( GetApplicationDirectory() ) + "assets";
    if ( DirectoryExists( beside.c_str() ) )
        ChangeDirectory( beside.c_str() );
#ifdef DOKO_ASSETS
    else
        ChangeDirectory( DOKO_ASSETS );
#endif
#endif
}

/** @brief A short tone with a soft start and end.
 *  @param[in] hz the pitch
 *  @param[in] seconds the length
 *  @return the tone as a sound (unload it with UnloadSound)
 */
Sound makeTone( float hz, float seconds )
{
    const int          rate   = 44100;
    const int          frames = static_cast<int>( rate * seconds );
    std::vector<short> data( frames );
    for ( int i = 0; i < frames; ++i )
    {
        const float t    = static_cast<float>( i ) / rate;
        const float fade = std::min( 1.0f, std::min( t, seconds - t ) * 40.0f );
        data[ i ]        = static_cast<short>( 9000.0f * fade * std::sin( 6.2831853f * hz * t ) );
    }
    Wave wave       = {};
    wave.frameCount = frames;
    wave.sampleRate = rate;
    wave.sampleSize = 16;
    wave.channels   = 1;
    wave.data       = data.data();
    return LoadSoundFromWave( wave );
}

/** @brief A heart, the red suit sign, drawn from two circles and a triangle.
 *  @param[in] centre the middle of the sign
 *  @param[in] size its width
 *  @param[in] colour its colour
 */
void drawHeart( Vector2 centre, float size, Color colour )
{
    const float r = size * 0.27f;
    DrawCircleV( { centre.x - r * 0.95f, centre.y - r * 0.35f }, r, colour );
    DrawCircleV( { centre.x + r * 0.95f, centre.y - r * 0.35f }, r, colour );
    DrawTriangle( { centre.x - size * 0.5f, centre.y - r * 0.1f }, { centre.x, centre.y + size * 0.55f },
                  { centre.x + size * 0.5f, centre.y - r * 0.1f }, colour );
}

/** @brief One card, face or back.
 *  @param[in] box where it lies
 *  @param[in] face true for the face (heart ace), false for the back
 *  @param[in] font the font of the index
 */
void drawCard( Rectangle box, bool face, const Font &font )
{
    const Color paper = { 250, 248, 240, 255 };
    const Color red   = { 200, 30, 40, 255 };
    DrawRectangleRounded( { box.x + 6, box.y + 8, box.width, box.height }, 0.08f, 8, Fade( BLACK, 0.35f ) );
    DrawRectangleRounded( box, 0.08f, 8, paper );
    if ( !face )
    {
        const Rectangle inner = { box.x + box.width * 0.07f, box.y + box.width * 0.07f, box.width * 0.86f,
                                  box.height - box.width * 0.14f };
        DrawRectangleRounded( inner, 0.06f, 8, { 30, 70, 140, 255 } );
        for ( float x = inner.x - inner.height; x < inner.x + inner.width; x += box.width * 0.08f )
            DrawLineEx( { x, inner.y + inner.height }, { x + inner.height, inner.y }, 2.0f, { 60, 110, 190, 255 } );
        return;
    }
    const float index = box.width * 0.2f;
    DrawTextEx( font, "A", { box.x + box.width * 0.07f, box.y + box.width * 0.04f }, index, 0, red );
    drawHeart( { box.x + box.width * 0.13f, box.y + box.width * 0.33f }, box.width * 0.1f, red );
    drawHeart( { box.x + box.width * 0.5f, box.y + box.height * 0.5f }, box.width * 0.4f, red );
    // The second corner upside down, as on a real card.
    DrawTextPro( font, "A", { box.x + box.width * 0.93f, box.y + box.height - box.width * 0.04f }, { 0, 0 }, 180.0f,
                 index, 0, red );
}

/** @brief Writes the screen as it is now to a PNG (sized by the render, not by the desktop's scaling).
 *  @param[in] path where the picture goes
 */
void saveScreen( const std::string &path )
{
    const int      w      = GetRenderWidth();
    const int      h      = GetRenderHeight();
    unsigned char *pixels = rlReadScreenPixels( w, h );
    Image          image  = { pixels, w, h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
    ExportImage( image, path.c_str() );
    UnloadImage( image );
}

} // namespace

/** @brief The program's entry point (on Android called by raylib's android_main).
 *  @param[in] argc the number of arguments
 *  @param[in] argv the arguments
 *  @return 0
 */
int main( int argc, char **argv )
{
    const OptionsT options = parseOptions( argc, argv );

    SetConfigFlags( FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT );
    InitWindow( options.m_width, options.m_height, "DokoCount " DOKO_VERSION );
    SetTargetFPS( 60 );
    enterAssets();

    std::vector<int> codepoints;
    for ( int c = 32; c < 256; ++c )
        codepoints.push_back( c );
    const Font font = LoadFontEx( "fonts/Barlow-Regular.ttf", 96, codepoints.data(), static_cast<int>( codepoints.size() ) );
    SetTextureFilter( font.texture, TEXTURE_FILTER_BILINEAR );

    bool  sound = false;
    Sound tone  = {};
    if ( !options.m_mute )
    {
        InitAudioDevice();
        sound = IsAudioDeviceReady();
        if ( sound )
            tone = makeTone( 660.0f, 0.15f );
    }

    bool face     = true;
    int  turns    = 0;
    int  pauses   = 0;
    bool focused  = true;
    int  frame    = 0;
    while ( !WindowShouldClose() )
    {
        const int   w     = GetScreenWidth();
        const int   h     = GetScreenHeight();
        const float cardW = std::min( w * 0.55f, h * 0.36f );
        const float cardH = cardW * 91.0f / 59.0f; // the size of a Doppelkopf card: 59 x 91 mm
        const Rectangle box = { ( w - cardW ) * 0.5f, ( h - cardH ) * 0.42f, cardW, cardH };

        // Leaving the app (Android) or the window losing focus counts as a pause.
        const bool nowFocused = IsWindowFocused();
        if ( focused && !nowFocused )
            ++pauses;
        focused = nowFocused;

        if ( IsMouseButtonPressed( MOUSE_BUTTON_LEFT ) && CheckCollisionPointRec( GetMousePosition(), box ) )
        {
            face = !face;
            ++turns;
            if ( sound )
                PlaySound( tone );
        }

        BeginDrawing();
        ClearBackground( { 22, 92, 58, 255 } );
        drawCard( box, face, font );
        const float line = std::max( 18.0f, h * 0.028f );
        char        text[ 160 ];
        std::snprintf( text, sizeof( text ), "Karte antippen: umdrehen und Ton (%d)", turns );
        DrawTextEx( font, text, { w * 0.06f, box.y + cardH + line * 1.5f }, line, 0, RAYWHITE );
        std::snprintf( text, sizeof( text ), "Bildschirm %d x %d, Pausen %d, Ton %s", w, h, pauses,
                       sound ? "an" : "aus" );
        DrawTextEx( font, text, { w * 0.06f, box.y + cardH + line * 3.0f }, line * 0.8f, 0, { 200, 220, 200, 255 } );
        DrawTextEx( font, "Phase 0 - Prüfung: Fenster, Karte, Berührung, Ton, Drehen", { w * 0.06f, line },
                    line * 0.8f, 0, { 200, 220, 200, 255 } );
        ++frame;
        const bool last = options.m_frames > 0 && frame >= options.m_frames;
        if ( last && !options.m_shot.empty() )
        {
            rlDrawRenderBatchActive();
            saveScreen( options.m_shot );
        }
        EndDrawing();
        if ( last )
            break;
    }

    if ( sound )
    {
        UnloadSound( tone );
        CloseAudioDevice();
    }
    UnloadFont( font );
    CloseWindow();
    return 0;
}
