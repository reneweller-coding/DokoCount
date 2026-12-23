/** @file main.cpp
 *  @brief The program's start: window, the app's loop, the test options.
 *
 *  Command line (Windows): --mute (no sound device), --frames n (quit after n frames), --shot file.png (the last
 *  frame as a picture), --size wxh (the window), --profile file.json (the progress file instead of the user's),
 *  --lesson A1 (start straight in a lesson, E1 to E5 too; also probe, daily, puzzle, mine, repeat, drill:carry and
 *  the other keys of drill.* in the texts), --screen
 *  kladde|log|stats|settings|intro|intro2|intro3|title|free|freereview|freestelle|freewarum|
 *  freepractice|code|codefresh|codeplay|freelist|freetip|freearmut(ask|give|own|ownhold|owntable) (an Armut)|
 *  minehand|mineask|minedone|holdask|holdplay|holdcall (a played game held where the player may say Re or Kontra)|
 *  holdhome|bausteine (the building blocks of 1.4)|holdspielen|holdmehr|
 *  holdprofiles|holdname|
 *  holdmanual|holdcredits|holdcourseA…T (a course's lessons)|holdscrollA…T, holdscrollM (scrolled to the end),
 *  holdintro|holdshow|holdtalk|holddone|holdwrong|holdrecount|holdresult (a session held at its intro, its first step
 *  shown, its first feedback, a wrong answer, „Nachzählen“, its result), holdterm (held at the first feedback, with the glossary's
 *  card of the explanation's first word opened), holdguide (the first game E5 held at the player's card once a trick
 *  has been explained), holdglossary („Begriffe und Regeln“ under „Mehr“), gl:dulle (a card of it opened, any card's
 *  id after "gl:"), kladdeend|statsend (Kladde, Statistik scrolled to the end), logtyped (the evening log with
 *  numbers typed), handentry|handfresh|handbusy (Blatt eingeben judged, empty, held while it counts), freewait (the
 *  review held while the strong bot reckons), tempo|temporun|holdtempo („Tempo messen“: measure and end the run once
 *  the result shows; measure and keep going, for a picture while it runs; the page with the last result in the
 *  profile),
 *  --autoplay (a simulated learner plays the course; with --mute for automatic runs; automatic runs keep the
 *  portrait window, others open landscape; F11 and Alt+Enter: fullscreen),
 *  --pad udlr (gamepad steps, one every third frame: u, d, l, r the D-pad, less and greater signs L1 and R1, [ and ]
 *  L2 and R2, a, b, x, y the face buttons, v View/Select, s Start, a dot a step of nothing),
 *  --keys "1,enter,ctrl+2,shift+tab,alt+enter" (keyboard steps, one every third frame, separated by commas or spaces:
 *  0-9, a-z, enter, space, esc, back (Android's back key), bksp, tab, up, down, left, right, pgup, pgdn, f11, a dot to
 *  wait; prefixes ctrl+, shift+, alt+),
 *  --taps "t:360,900;d:360,1000,360,500,20;h:360,1000,40;w:640,400,-3;r:640,400;p:30" (pointer steps in canvas units,
 *  separated by semicolons or spaces: t tap, d drag from-to over n frames, h hold n frames (a long press), w the wheel,
 *  r a right click, p wait n frames; a first step "mouse" makes it the mouse, else a finger).
 *  The three scripts end just before the last frame (the picture) unless they begin with "@n " (start at frame n).
 *  --pad, --keys or --taps without --autoplay: a scripted run (hidden window, fixed time step, fixed deals, no
 *  simulated learner; it starts at the title like a real start). --record folder --seconds n --fps n
 *  --until result:s --from result|review|detail|ask|tip|game:n (frames of a hidden window on a fixed time step as
 *  pictures, Record.h; the size is 1920x1080 unless --size says else).
 *
 *  @author DokoCount
 */
#include "app/App.h"
#include "app/Record.h"

#include "rlgl.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace
{

/** @brief Reads the command line.
 *  @param[in] argc the number of arguments
 *  @param[in] argv the arguments
 *  @return the options; unknown arguments are ignored
 */
app::OptionsT parseOptions( int argc, char **argv )
{
    app::OptionsT options;
    bool          sized = false;
    options.m_sized = false;
    for ( int i = 1; i < argc; ++i )
    {
        const char *a    = argv[ i ];
        const bool  more = i + 1 < argc;
        if ( std::strcmp( a, "--mute" ) == 0 )
            options.m_mute = true;
        else if ( std::strcmp( a, "--autoplay" ) == 0 )
            options.m_autoplay = true;
        else if ( std::strcmp( a, "--frames" ) == 0 && more )
            options.m_frames = std::atoi( argv[ ++i ] );
        else if ( std::strcmp( a, "--shot" ) == 0 && more )
            options.m_shot = argv[ ++i ];
        else if ( std::strcmp( a, "--profile" ) == 0 && more )
            options.m_profile = argv[ ++i ];
        else if ( std::strcmp( a, "--lesson" ) == 0 && more )
            options.m_lesson = argv[ ++i ];
        else if ( std::strcmp( a, "--screen" ) == 0 && more )
            options.m_screen = argv[ ++i ];
        else if ( std::strcmp( a, "--size" ) == 0 && more )
        {
            std::sscanf( argv[ ++i ], "%dx%d", &options.m_width, &options.m_height );
            sized = true;
            options.m_sized = true;
        }
        else if ( std::strcmp( a, "--record" ) == 0 && more )
            options.m_record = argv[ ++i ];
        else if ( std::strcmp( a, "--seconds" ) == 0 && more )
            options.m_seconds = std::atoi( argv[ ++i ] );
        else if ( std::strcmp( a, "--fps" ) == 0 && more )
            options.m_fps = std::max( 1, std::atoi( argv[ ++i ] ) );
        else if ( std::strcmp( a, "--until" ) == 0 && more )
            options.m_until = argv[ ++i ];
        else if ( std::strcmp( a, "--from" ) == 0 && more )
            options.m_from = argv[ ++i ];
        else if ( std::strcmp( a, "--pad" ) == 0 && more )
            options.m_pad = argv[ ++i ];
        else if ( std::strcmp( a, "--keys" ) == 0 && more )
            options.m_keys = argv[ ++i ];
        else if ( std::strcmp( a, "--taps" ) == 0 && more )
            options.m_taps = argv[ ++i ];
    }
    options.m_sized = options.m_sized || options.automatic(); // automatic runs keep their size (portrait by default)
    if ( !options.m_record.empty() )
    {
        options.m_sized = true;
        // A recording is an automatic run with a camera: muted, hidden, 16:9.
        options.m_autoplay = true;
        options.m_mute     = true;
        if ( !sized )
        {
            options.m_width  = 1920;
            options.m_height = 1080;
        }
    }
    return options;
}

/** @brief Takes "@n " off the front of a script: the frame it starts at.
 *  @param[in,out] script the script, without the frame afterwards
 *  @return the frame, -1 when none was given
 */
long scriptStart( std::string &script )
{
    if ( script.empty() || script[ 0 ] != '@' )
        return -1;
    size_t     end   = 1;
    const long frame = std::strtol( script.c_str() + 1, nullptr, 10 );
    while ( end < script.size() && script[ end ] >= '0' && script[ end ] <= '9' )
        ++end;
    while ( end < script.size() && ( script[ end ] == ' ' || script[ end ] == ',' || script[ end ] == ';' ) )
        ++end;
    script.erase( 0, end );
    return frame;
}

/** @brief Moves into the folder with the assets (Windows): beside the program, else the source tree's.
 *
 *  On Android raylib reads relative paths from the APK's assets, so nothing is to be done there.
 */
void enterAssets()
{
#if !defined( __ANDROID__ )
    const std::string beside = std::string( GetApplicationDirectory() ) + "assets";
    if ( DirectoryExists( beside.c_str() ) )
        ChangeDirectory( beside.c_str() );
#ifdef DOKO_ASSETS
    else
        ChangeDirectory( DOKO_ASSETS );
#endif
#endif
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
    app::OptionsT options = parseOptions( argc, argv );
    app::Recorder       recorder;
    recorder.start( options );
    if ( options.automatic() )
        SetTraceLogLevel( LOG_WARNING );
    // Automatic runs (tests, screenshots) open their window hidden and without taking the focus.
    SetConfigFlags( FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT |
                    ( options.automatic() ? FLAG_WINDOW_HIDDEN | FLAG_WINDOW_UNFOCUSED : 0 ) );
    InitWindow( options.m_width, options.m_height, "DokoCount " DOKO_VERSION );
#if !defined( __ANDROID__ )
    if ( !options.m_sized )
    {
        // No size asked for: landscape, where every screen uses the full width. On the Steam Deck (Steam sets
        // SteamDeck=1) the screen itself, 1280 x 800; elsewhere 80 % of the monitor at 16:9.
        const int   monitor = GetCurrentMonitor();
        const int   mw = GetMonitorWidth( monitor ), mh = GetMonitorHeight( monitor );
        const char *deck = std::getenv( "SteamDeck" );
        int         w = 1280, h = 800;
        if ( !( deck && std::atoi( deck ) == 1 ) && mw > 0 && mh > 0 )
        {
            h = mh * 8 / 10;
            w = h * 16 / 9;
            if ( w > mw * 8 / 10 )
            {
                w = mw * 8 / 10;
                h = w * 9 / 16;
            }
        }
        SetWindowSize( w, h );
        SetWindowPosition( ( mw - w ) / 2, std::max( 20, ( mh - h ) / 2 - 20 ) );
    }
    // A window taller than the screen hides the bottom (the keypad): shrink it to fit, upright as before.
    else if ( !recorder.active() )
    {
        const int monitor = GetCurrentMonitor();
        const int room    = GetMonitorHeight( monitor ) - 120;
        if ( room > 200 && GetScreenHeight() > room )
        {
            SetWindowSize( GetScreenWidth() * room / GetScreenHeight(), room );
            SetWindowPosition( ( GetMonitorWidth( monitor ) - GetScreenWidth() ) / 2, 40 );
        }
    }
#endif
    SetExitKey( KEY_NULL ); // Escape and the phone's back key go back a screen
    SetTargetFPS( options.automatic() ? 0 : 60 );
    enterAssets();
#if !defined( __ANDROID__ )
    // The window's icon (the program's own comes from DokoCount.rc on Windows).
    if ( FileExists( "icon.png" ) )
    {
        Image icon = LoadImage( "icon.png" );
        SetWindowIcon( icon );
        UnloadImage( icon );
    }
#endif

    app::Ui ui;
    ui.load( !options.m_mute, options.m_autoplay );
    ui.setLogEffects( recorder.active() );
    ui.setFixedStep( options.automatic() );
    // The scripts end just before the last frame (the picture), but start at the 20th at the earliest; "@n " in front
    // starts one at the frame n instead.
    std::string pad = options.m_pad, keys = options.m_keys, taps = options.m_taps;
    const long  padAt = scriptStart( pad ), keysAt = scriptStart( keys ), tapsAt = scriptStart( taps );
    for ( const char c : pad )
        if ( !app::padStep( c ) )
            std::fprintf( stderr, "--pad: step '%c' unknown\n", c );
    std::vector<app::KeyStepT> keySteps;
    if ( const std::string bad = app::parseKeyScript( keys, keySteps ); !bad.empty() )
        std::fprintf( stderr, "--keys: step '%s' unknown\n", bad.c_str() );
    std::vector<app::PointerStepT> tapSteps;
    bool                           mouse = false;
    if ( const std::string bad = app::parsePointerScript( taps, tapSteps, mouse ); !bad.empty() )
        std::fprintf( stderr, "--taps: step '%s' unknown\n", bad.c_str() );
    auto start = [&]( long at, long length ) { return at >= 0 ? at : std::max( 20L, options.m_frames - length - 2 ); };
    ui.setPadScript( pad, start( padAt, 3 * static_cast<long>( pad.size() ) ) );
    ui.setKeyScript( keySteps, start( keysAt, 3 * static_cast<long>( keySteps.size() ) ) );
    ui.setPointerScript( tapSteps, mouse, start( tapsAt, app::pointerScriptLength( tapSteps ) ) );
    auto application = std::make_unique<app::App>( ui, options );
    int      frame = 0;
    bool     run   = true;
    while ( run && !WindowShouldClose() )
    {
        run = application->frame();
        ++frame;
        if ( recorder.active() )
            application->recordNote();
        bool last = ( options.m_frames > 0 && frame >= options.m_frames ) || application->autoplayDone();
        if ( recorder.active() )
        {
            // The frame just drawn is kept once the run has reached its place. The recording ends at its limit, at
            // the place it waited for, or after 40 minutes of the app's clock (a place never reached).
            if ( recorder.taken() > 0 || application->recordStarted() )
                last = recorder.capture( application->clock() ) >= recorder.limit() || application->recordDone() || last;
            last = last || frame >= 40 * 60 * options.m_fps;
        }
        if ( last && !options.m_shot.empty() )
        {
            rlDrawRenderBatchActive();
            saveScreen( options.m_shot );
        }
        EndDrawing();
        if ( last )
            run = false;
        else if ( application->restart() )
        {
            // Another profile: the app anew from its files, straight on its home screen.
            options.m_lesson.clear();
            options.m_screen.clear();
            options.m_before = application->progress();
            application      = std::make_unique<app::App>( ui, options );
        }
    }
    if ( options.m_autoplay )
        std::printf( "autoplay: %s after %d frames\n", application->autoplayDone() ? "all lessons done" : "stopped",
                     frame );
    recorder.finish();
    ui.unload();
    CloseWindow();
    return 0;
}
