/** @file App.cpp
 *  @brief The frame of the app, the flow of a session (its screens are in Lesson.cpp) and the badges.
 *  @author DokoCount
 */
#include "app/App.h"

#include "trainer_core/Extras.h"
#include "trainer_core/Play.h"
#include "trainer_core/Simulation.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>

#if defined( __ANDROID__ )
#include <android_native_app_glue.h>
extern "C" struct android_app *GetAndroidApp( void );
#endif

namespace app
{

namespace
{

/** @brief The progress file in the user's folder.
 *  @return its path
 */
std::string defaultProfile()
{
#if defined( __ANDROID__ )
    return std::string( GetAndroidApp()->activity->internalDataPath ) + "/progress.json";
#elif defined( _WIN32 )
    const char     *base = std::getenv( "APPDATA" );
    std::string     dir  = std::string( base ? base : "." ) + "/DokoCount";
    std::error_code ignored;
    std::filesystem::create_directories( dir, ignored );
    return dir + "/progress.json";
#else
    // Linux and the Steam Deck: the user's data folder (XDG), never the install folder, which an update replaces.
    // Before 1.3.0 the file landed in <install>/assets/DokoCount (APPDATA is unset there); it is moved over once.
    const char     *xdg  = std::getenv( "XDG_DATA_HOME" );
    const char     *home = std::getenv( "HOME" );
    const std::string base = xdg && *xdg ? std::string( xdg ) : home ? std::string( home ) + "/.local/share" : ".";
    const std::string dir  = base + "/DokoCount";
    std::error_code   ignored;
    std::filesystem::create_directories( dir, ignored );
    const std::string old = "./DokoCount"; // relative to the assets folder, where main() has changed to
    for ( const char *name : { "/progress.json", "/freegame.txt", "/freegame-original.txt" } )
        if ( std::filesystem::exists( old + name, ignored ) && !std::filesystem::exists( dir + name, ignored ) )
            std::filesystem::copy_file( old + name, dir + name, ignored );
    return dir + "/progress.json";
#endif
}

} // namespace

App::App( Ui &ui, const OptionsT &options )
    : m_ui( ui ), m_options( options ), m_course( m_progress ), m_auto( trainer::LearnerProfileT(), 7 )
{
    m_base = options.m_profile.empty() ? defaultProfile() : options.m_profile;
    if ( std::ifstream list{ profilesPath(), std::ios::binary } )
    {
        std::stringstream text;
        text << list.rdbuf();
        trainer::loadProfiles( text.str(), m_profiles );
    }
    m_path = profileFile( m_profiles.m_current );
    if ( m_profiles.m_current != 0 )
    {
        std::error_code ignored;
        std::filesystem::create_directories( std::filesystem::path( m_path ).parent_path(), ignored );
    }
    // Automatic runs export beside their profile: a script or the autoplay must never touch the user's documents.
    if ( options.automatic() )
        setExportFolder( std::filesystem::path( m_path ).parent_path().string() );
    std::ifstream in( m_path, std::ios::binary );
    const bool    known = static_cast<bool>( in );
    if ( in )
    {
        std::stringstream text;
        text << in.rdbuf();
        trainer::loadProgress( text.str(), m_progress );
    }
    if ( options.m_before )
    {
        // Another profile on the same device: how fast it is is known, and a new profile starts as loud as the last.
        const trainer::ProgressT &before = *options.m_before;
        if ( before.m_tempo.m_day > m_progress.m_tempo.m_day )
            m_progress.m_tempo = before.m_tempo;
        for ( const char *key : { "volume", "music", "voices" } )
            if ( !known && before.m_choices.count( key ) )
                m_progress.m_choices[ key ] = before.m_choices.at( key );
    }
    // „Tempo messen“: the lesson makers count less on a device measured slow, and the strong bots start with the time
    // per sample measured (both change nothing on a fast device).
    trainer::setEffort( m_progress.m_tempo.m_day >= 0 ? m_progress.m_tempo.m_effort : 1.0 );
    m_free.m_msPerSample = m_progress.m_tempo.m_msPerSample;
    // The free round left last time (it goes on when the free game is opened).
    if ( std::ifstream round{ roundPath(), std::ios::binary } )
    {
        std::stringstream text;
        text << round.rdbuf();
        m_free.m_round.load( text.str() );
    }
    auto choice = [this]( const char *key, int fallback )
    {
        const auto it = m_progress.m_choices.find( key );
        return it == m_progress.m_choices.end() ? fallback : std::atoi( it->second.c_str() );
    };
    // The loudness; before 1.2.4 there was only "sound" on or off.
    m_ui.setVolume( choice( "volume", choice( "sound", 1 ) != 0 ? 2 : 0 ) );
    m_ui.audio().setMusicLevel( choice( "music", 1 ) );
    m_ui.audio().setVoices( choice( "voices", 1 ) != 0 );
    m_ui.setLook( choice( "felt", 0 ), choice( "back", 0 ), choice( "text", 100 ) / 100.0f, choice( "index", 0 ) != 0,
                  choice( "four", 0 ) != 0 );
    m_seed   = static_cast<std::uint64_t>( std::time( nullptr ) );
    m_autoAt     = m_options.m_record.empty() ? 0.0 : 4.0; // a video: the first screen is looked at first
    m_afterTitle = known || options.m_autoplay ? ScreenE::HOME : ScreenE::INTRO;
    m_screen     = options.m_autoplay ? ScreenE::HOME : options.m_before ? m_afterTitle : ScreenE::TITLE;
    if ( m_options.m_autoplay )
    {
        trainer::LearnerProfileT strong;
        strong.m_value   = 0.93;
        strong.m_pattern = 0.9;
        strong.m_memory  = 0.93;
        strong.m_side    = 0.93;
        strong.m_deck    = 0.9;
        strong.m_learn   = 0.05;
        strong.m_speed   = 0.5;
        m_auto           = trainer::SimLearner( strong, 11 );
        m_seed           = 1;
    }
    if ( m_options.scripted() )
        m_seed = 1; // the same tasks in every scripted run
    if ( m_options.m_screen == "kladde" || m_options.m_screen == "kladdeend" )
        m_area = AreaE::KLADDE;
    else if ( m_options.m_screen == "log" || m_options.m_screen == "logtyped" )
    {
        m_area   = AreaE::MORE; // the log returns to „Mehr“
        m_screen = ScreenE::LOG;
        if ( m_options.m_screen == "logtyped" )
        {
            m_logOwn         = "96";
            m_logActual      = "1";
            m_logActualField = true;
        }
    }
    else if ( m_options.m_screen == "settings" || m_options.m_screen == "holdmehr" )
        m_area = AreaE::MORE;
    else if ( m_options.m_screen == "holdmanual" || m_options.m_screen == "holdcredits" )
    {
        m_area     = AreaE::MORE;
        m_morePage = m_options.m_screen == "holdmanual" ? MorePageE::MANUAL : MorePageE::CREDITS;
    }
    else if ( m_options.m_screen == "holdprofiles" || m_options.m_screen == "holdname" )
    {
        trainer::addProfile( m_profiles, "Mia" ); // in memory only, for pictures
        trainer::addProfile( m_profiles, "Opa Karl" );
        openProfiles();
        if ( m_options.m_screen == "holdname" )
        {
            m_name   = "Jörg";
            m_screen = ScreenE::NAME;
        }
    }
    else if ( m_options.m_screen == "holdspielen" )
        m_area = AreaE::PLAY;
    else if ( m_options.m_screen == "holdglossary" || m_options.m_screen.rfind( "gl:", 0 ) == 0 )
    {
        // „Begriffe und Regeln“ under „Mehr“; gl:dulle (any card's id) opens a card over it (for pictures).
        m_area     = AreaE::MORE;
        m_morePage = MorePageE::GLOSSARY;
        if ( m_options.m_screen.rfind( "gl:", 0 ) == 0 )
            m_glossaryCard = m_options.m_screen.substr( 3 );
    }
    else if ( m_options.m_screen == "tempo" || m_options.m_screen == "temporun" || m_options.m_screen == "holdtempo" )
    {
        m_area     = AreaE::MORE; // „Tempo messen“: measuring (to its end, or held while it runs), or the last result
        m_morePage = MorePageE::TEMPO;
    }
    else if ( m_options.m_screen.rfind( "holdcourse", 0 ) == 0 && m_options.m_screen.size() > 10 )
        m_courseOpen = m_options.m_screen[ 10 ]; // holdcourseA ... holdcourseT: a course's lessons
    else if ( m_options.m_screen.rfind( "holdscroll", 0 ) == 0 && m_options.m_screen.size() > 10 )
    {
        // holdscrollA ...: a course's lessons scrolled to the end; holdscrollM: the page „Mehr“ scrolled.
        m_courseOpen = m_options.m_screen[ 10 ] == 'M' ? 0 : m_options.m_screen[ 10 ];
        m_area       = m_options.m_screen[ 10 ] == 'M' ? AreaE::MORE : AreaE::LEARN;
        m_pageScroll = -100000.0f;
    }
    else if ( m_options.m_screen == "stats" || m_options.m_screen == "statsend" )
        m_area = AreaE::STATS;
    else if ( m_options.m_screen.rfind( "hand", 0 ) == 0 ) // handentry, handfresh, handbusy
    {
        m_area   = AreaE::MORE;
        m_screen = ScreenE::HANDENTRY;
    }
    else if ( m_options.m_screen.rfind( "code", 0 ) == 0 ) // code (held), codefresh, codeplay: a game shared
    {
        m_area   = AreaE::PLAY;
        m_screen = ScreenE::CODE;
        doko::OtherT other;
        other.m_set   = true;
        other.m_augen = 134;
        other.m_points = 2;
        if ( m_options.m_screen != "codefresh" )
            m_code = trainer::shareSigns( trainer::shareCode( { m_progress.m_rules, 1, { 0, 4, 6 }, 3, 55835000023ull,
                                                               other } ) );
    }
    else if ( m_options.m_screen == "title" )
        m_screen = ScreenE::TITLE;
    else if ( m_options.m_screen == "bausteine" )
        m_screen = ScreenE::BAUSTEINE;
    else if ( m_options.m_screen.rfind( "intro", 0 ) == 0 ) // intro, intro2, intro3: the pages (for pictures)
    {
        m_screen    = ScreenE::INTRO;
        m_introPage = m_options.m_screen.size() > 5 ? m_options.m_screen[ 5 ] - '1' : 0;
    }
    else if ( m_options.m_screen.rfind( "free", 0 ) == 0 ) // free, freereview, freestelle, freepractice, freewait …
        startFreeGame();
    if ( m_options.m_lesson == "probe" )
        startProbe();
    else if ( m_options.m_lesson == "daily" )
        startDaily();
    else if ( m_options.m_lesson == "puzzle" )
        startPuzzle();
    else if ( m_options.m_lesson == "mine" || m_options.m_screen.rfind( "mine", 0 ) == 0 ) // minehand, mineask ...
        startMistakes();
    else if ( m_options.m_lesson == "repeat" )
        startRepeat();
    else if ( m_options.m_lesson.rfind( "drill:", 0 ) == 0 ) // drill:carry ...: the training of a kind of mistake
        startDrill( m_options.m_lesson.substr( 6 ) );
    else if ( !m_options.m_lesson.empty() && trainer::findLesson( m_options.m_lesson ) )
        startSession( m_options.m_lesson );
    m_shownScreen = m_screen; // the first screen comes without a fade
    trainer::noteDay( m_progress, today() );
    if ( !m_options.automatic() && m_progress.m_puzzleDone != today() )
        preparePuzzle();
}

int App::today()
{
    return static_cast<int>( std::time( nullptr ) / 86400 );
}

void App::save()
{
    trainer::noteDay( m_progress, today() ); // for the look back
    std::ofstream out( m_path, std::ios::binary | std::ios::trunc );
    out << trainer::saveProgress( m_progress );
}

int App::place() const
{
    int mastered = 0;
    for ( const auto &[ id, s ] : m_progress.m_lessons )
        mastered += s.m_mastered && id != "A0" ? 1 : 0;
    return mastered < 5 ? 0 : mastered < 13 ? 1 : mastered < 23 ? 2 : 3;
}

bool App::frame()
{
    // The clock: a recording's fixed step, the automatic runs' 1/60 s a frame, else the real time; it stands while a
    // dialog is open (the bots wait, nothing moves).
    static long  frames = 0;
    const double raw    = !m_options.m_record.empty() ? ++frames / static_cast<double>( m_options.m_fps )
                          : m_options.automatic()     ? ++frames / 60.0
                                                      : GetTime();
    // A dialog or a glossary's card over the screen: the clock stands and the screen takes no input.
    const bool modal = m_confirm != ConfirmE::NONE || !m_glossaryCard.empty();
    if ( modal && m_rawLast >= 0.0 )
        m_pausedFor += raw - m_rawLast;
    m_rawLast = raw;
    m_now     = raw - m_pausedFor;
    musicFrame();
    // Every screen is drawn for the canvas of 1.4: landscape on a wide window, portrait otherwise.
    m_ui.beginFrame( CanvasE::LANDSCAPE );
    // F11 and Alt+Enter: borderless fullscreen and back (an automatic run's window is hidden: there it is only
    // noted). Enter does nothing else then (Ui::key()).
    if ( m_ui.fullscreenKey() )
    {
#if !defined( __ANDROID__ )
        if ( !m_options.automatic() )
            ToggleBorderlessWindowed();
        else
            std::printf( "fullscreen: toggled\n" );
#endif
    }
    // Back (Esc, the phone's back key, B, a right click) closes an open dialog, else goes back a step.
    if ( m_ui.backRequested() )
    {
        if ( m_confirm != ConfirmE::NONE )
            openConfirm( ConfirmE::NONE );
        else if ( !m_glossaryCard.empty() )
            m_glossaryCard.clear();
        else
            goBack();
    }
    // Start on the gamepad: in a game or a session the pause with the question to leave; elsewhere home (it never
    // quits).
    if ( m_ui.startPressed() )
    {
        if ( m_confirm != ConfirmE::NONE )
            openConfirm( ConfirmE::NONE );
        else if ( !m_glossaryCard.empty() )
            m_glossaryCard.clear();
        else if ( m_screen == ScreenE::FREE && freeRunning() )
            openConfirm( ConfirmE::LEAVE_GAME );
        else if ( m_screen == ScreenE::SESSION )
            openConfirm( ConfirmE::LEAVE_LESSON );
        else if ( m_screen != ScreenE::HOME && m_screen != ScreenE::TITLE )
            m_screen = ScreenE::HOME;
    }

    if ( m_screen != m_shownScreen )
    {
        m_shownScreen = m_screen;
        m_changedAt   = m_now;
    }
    // A new screen, area, page or phase: the focus is placed anew (on what the screen prefers).
    const std::string context = focusContext();
    if ( context != m_focusContext )
    {
        m_focusContext = context;
        m_ui.resetFocus();
    }

    m_ui.beginCanvas();
    m_ui.drawBackground();
    m_ui.setBlocked( m_confirm != ConfirmE::NONE || !m_glossaryCard.empty() );
    switch ( m_screen )
    {
    case ScreenE::TITLE: title(); break;
    case ScreenE::INTRO: intro(); break;
    case ScreenE::HOME: home(); break;
    case ScreenE::SESSION: session(); break;
    case ScreenE::RESULT: result(); break;
    case ScreenE::LOG: logScreen(); break;
    case ScreenE::FREE: freePlay(); break;
    case ScreenE::REVIEW: reviewScreen(); break;
    case ScreenE::HANDENTRY: handEntry(); break;
    case ScreenE::CODE: codeEntry(); break;
    case ScreenE::NAME: nameEntry(); break;
    case ScreenE::BAUSTEINE: bausteine(); break;
    }
    if ( m_screen == ScreenE::SESSION )
        drawFlash();
    if ( m_screen == ScreenE::RESULT )
        drawCelebration();
    drawLifted();
    m_ui.setBlocked( false );
    drawTransition();
    if ( !m_glossaryCard.empty() && m_confirm == ConfirmE::NONE )
        glossaryCard();
    if ( m_confirm != ConfirmE::NONE )
        confirmDialog();
    if ( m_now < m_toastUntil )
    {
        // A short message as a floating glass pill near the foot, above the hint line and the bar.
        const float w = m_ui.canvasWidth(), h = m_ui.canvasHeight();
        const bool  wide = m_ui.layer() == CanvasE::LANDSCAPE;
        // At the table in landscape the hand lies there: the message takes the place of the line above it, between the
        // player's own speech bubble at the left and the tools.
        const auto &game = m_free.m_round.m_game;
        const bool  hand = wide && m_screen == ScreenE::FREE && game && !game->isOver();
        const float size = wide ? 20.0f : 24.0f, room = hand ? 490.0f : w - ( wide ? 160.0f : 64.0f );
        const float text = m_ui.fitted( m_toast, size, room - 48.0f, FontE::MEDIUM );
        const float tw   = std::min( room, m_ui.width( m_toast, text, FontE::MEDIUM ) + 48.0f );
        const float th   = wide ? 52.0f : 64.0f;
        const float top  = hand ? tableLayout( m_ui.fit() ).m_turn.m_y - 12.0f
                                : h - ( wide ? HintH + 24.0f : BarH + 24.0f ) - th;
        const Rectangle box = { ( w - tw ) * 0.5f, top, tw, th };
        m_ui.shadow( box, th * 0.5f, 22.0f, 0.45f, 8.0f );
        DrawRectangleRounded( box, 1.0f, 24, Fade( theme::FeltDark, 0.94f ) );
        DrawRectangleRoundedLinesEx( box, 1.0f, 24, 1.5f, Fade( theme::Gold, 0.55f ) );
        m_ui.draw( m_toast, w * 0.5f, box.y + ( th - text ) * 0.5f - 1.0f, text, theme::GoldText, AlignE::CENTRE,
                   FontE::MEDIUM );
    }
    m_ui.endCanvas();
    BeginDrawing();
    ClearBackground( ColorBrightness( m_ui.felt(), -0.3f ) );
    m_ui.present();
    return !m_quit;
}

void App::goBack()
{
    // Out of a course's lessons or a page of „Mehr“, then from an area to „Lernen“, from there the question to quit.
    // The review goes back to its list (portrait) or where it came from; the statistics opened from a game's result
    // back to it; the intro a page back. A running game and a session in progress ask first.
    if ( m_screen == ScreenE::TITLE )
        openConfirm( ConfirmE::QUIT );
    else if ( m_screen == ScreenE::FREE && freeRunning() )
        openConfirm( ConfirmE::LEAVE_GAME );
    else if ( m_screen == ScreenE::SESSION && sessionAtStake() )
        openConfirm( ConfirmE::LEAVE_LESSON );
    else if ( m_screen == ScreenE::REVIEW )
    {
        if ( m_ui.layer() != CanvasE::LANDSCAPE && m_reviewPick >= 0 )
            m_reviewPick = -1;
        else
            m_screen = m_reviewBack;
    }
    else if ( m_screen == ScreenE::INTRO && m_introPage > 0 )
        --m_introPage;
    else if ( m_screen == ScreenE::HOME && m_area == AreaE::STATS && m_statsBack == ScreenE::FREE )
    {
        m_statsBack = ScreenE::HOME;
        m_screen    = ScreenE::FREE;
    }
    else if ( m_screen != ScreenE::HOME )
    {
        if ( m_screen == ScreenE::FREE )
            saveRound();
        m_screen = ScreenE::HOME;
    }
    else if ( m_courseOpen != 0 || m_morePage != MorePageE::MAIN )
    {
        m_courseOpen = 0;
        m_morePage   = MorePageE::MAIN;
        m_pageScroll = 0.0f;
    }
    else if ( m_area != AreaE::LEARN )
        goArea( AreaE::LEARN );
    else
        openConfirm( ConfirmE::QUIT );
}

void App::openConfirm( ConfirmE kind )
{
    m_confirm      = kind;
    m_confirmFresh = kind != ConfirmE::NONE;
    m_ui.resetFocus();
}

bool App::freeRunning() const
{
    const doko::Round &r = m_free.m_round;
    return m_free.m_step == 1 && r.m_game && !r.m_game->isOver() && !r.m_practice;
}

bool App::sessionAtStake() const
{
    const SessionT &s = m_session;
    if ( ( s.m_kind == KindE::PROBE || s.m_kind == KindE::DAILY ) && ( s.m_done > 0 || s.m_phase != PhaseE::INTRO ) )
        return true;
    const bool played = s.m_game && s.m_game->trickIndex() > 0;
    return s.m_phase != PhaseE::INTRO &&
           ( s.m_step > 0 || !s.m_answers.empty() || s.m_phase != PhaseE::SHOW || played );
}

std::string App::focusContext() const
{
    std::string c = std::to_string( static_cast<int>( m_screen ) ) + "/" +
                    std::to_string( static_cast<int>( m_confirm ) ) + "/" + m_glossaryCard;
    switch ( m_screen )
    {
    case ScreenE::HOME:
        c += "/" + std::to_string( static_cast<int>( m_area ) ) + "/" + std::string( 1, m_courseOpen ) + "/" +
             std::to_string( static_cast<int>( m_morePage ) );
        break;
    case ScreenE::SESSION:
        c += "/" + std::to_string( static_cast<int>( m_session.m_phase ) ) + "/" +
             std::to_string( m_session.m_question ) + "/" + std::to_string( m_session.m_done );
        break;
    case ScreenE::FREE: c += "/" + std::to_string( m_free.m_step ) + ( m_free.m_asking ? "/ask" : "" ); break;
    case ScreenE::REVIEW: c += "/" + std::to_string( m_reviewPick >= 0 ? 1 : 0 ); break;
    case ScreenE::INTRO: c += "/" + std::to_string( m_introPage ); break;
    default: break;
    }
    return c;
}

void App::confirmDialog()
{
    const bool  wide = m_ui.layer() == CanvasE::LANDSCAPE;
    const float w = m_ui.canvasWidth(), h = m_ui.canvasHeight();
    std::string title, text, yes, no;
    switch ( m_confirm )
    {
    case ConfirmE::LEAVE_GAME:
        title = m_ui.text( "confirm.game" );
        text  = m_ui.text( "confirm.game.text" );
        yes   = m_ui.text( "confirm.leave" );
        no    = m_ui.text( "confirm.game.stay" );
        break;
    case ConfirmE::LEAVE_LESSON:
    {
        const KindE kind = m_session.m_kind;
        title = m_ui.text( kind == KindE::PROBE   ? "confirm.probe"
                           : kind == KindE::DAILY ? "confirm.daily"
                           : kind == KindE::LESSON ? "confirm.lesson"
                                                   : "confirm.practice" );
        const bool whole = kind == KindE::PROBE || kind == KindE::DAILY;
        text  = m_ui.text( whole ? "confirm.whole.text" : "confirm.lesson.text" );
        yes   = m_ui.text( "confirm.leave" );
        no    = m_ui.text( "confirm.lesson.stay" );
        break;
    }
    case ConfirmE::DELETE_PROFILE:
        title = m_ui.text( "confirm.profile", { profileName( m_profileAsk ) } );
        text  = m_ui.text( "confirm.profile.text" );
        yes   = m_ui.text( "profile.delete" );
        no    = m_ui.text( "confirm.cancel" );
        break;
    case ConfirmE::QUIT:
        title = m_ui.text( "confirm.quit" );
        text  = m_ui.text( "confirm.quit.text" );
        yes   = m_ui.text( "confirm.quit.yes" );
        no    = m_ui.text( "confirm.cancel" );
        break;
    case ConfirmE::CALL:
    {
        const doko::Game *g    = m_free.m_round.m_game ? &*m_free.m_round.m_game : nullptr;
        std::string       word = g ? doko::callName( static_cast<doko::CallE>( m_confirmCall ), g->partyOf( 0 ) ) : "";
        if ( !word.empty() && word[ 0 ] >= 'a' && word[ 0 ] <= 'z' )
            word[ 0 ] = static_cast<char>( word[ 0 ] - 'a' + 'A' );
        bool played = false;
        for ( const doko::MoveT &m : m_free.m_round.m_moves )
            played = played || ( !m.m_call && m.m_player == 0 );
        title = m_ui.text( "confirm.call", { word } );
        text  = m_ui.text( played ? "confirm.call.text" : "confirm.call.first" );
        yes   = m_ui.text( "confirm.call.yes" );
        no    = m_ui.text( "confirm.cancel" );
        break;
    }
    case ConfirmE::NONE: return;
    }
    // The screen dimmed, the dialog as floating glass in the middle: the title in Fraunces, one line, two pills.
    DrawRectangleRec( { 0, 0, w, h }, Fade( BLACK, 0.55f ) );
    const float pad = wide ? 32.0f : 40.0f, bw = wide ? 600.0f : 640.0f, inner = bw - 2.0f * pad;
    const float titleSize = wide ? 32.0f : 40.0f, textSize = ( wide ? 20.0f : 26.0f ) * m_ui.textScale();
    const float pillH = wide ? 56.0f : 72.0f, gap = 16.0f;
    const float textH = m_ui.measureWrapped( text, inner, textSize );
    const float bh    = pad + titleSize * 1.2f + 14.0f + textH + 28.0f + pillH + pad;
    const Rectangle box = { ( w - bw ) * 0.5f, ( h - bh ) * 0.5f - ( wide ? 10.0f : 40.0f ), bw, bh };
    m_ui.shadow( box, 26.0f, 30.0f, 0.55f, 12.0f );
    m_ui.fillRounded( box, 26.0f, Fade( theme::FeltDeep, 0.96f ), Fade( theme::FeltDark, 0.98f ) );
    m_ui.glass( box, 26.0f, GlassE::FLOATING );
    float y = box.y + pad;
    m_ui.draw( title, box.x + pad, y, m_ui.fitted( title, titleSize, inner, FontE::TITLE ), theme::TitleGold,
               AlignE::LEFT, FontE::TITLE );
    y += titleSize * 1.2f + 14.0f;
    y += m_ui.drawWrapped( text, box.x + pad, y, inner, textSize, theme::Cream ) + 28.0f;
    const float pw = ( inner - gap ) * 0.5f;
    // What cannot be undone is not what Enter and A do at once: there „Abbrechen“ is the main action.
    const bool  careful = m_confirm == ConfirmE::DELETE_PROFILE;
    if ( careful )
        m_ui.preferFocus();
    const bool stay =
        m_ui.pill( { box.x + pad, y, pw, pillH }, no, careful ? PillE::PRIMARY : PillE::SECONDARY );
    if ( !careful )
        m_ui.preferFocus();
    const bool go = m_ui.pill( { box.x + pad + pw + gap, y, pw, pillH }, yes,
                               careful ? PillE::SECONDARY : PillE::PRIMARY );
    // A tap beside the dialog closes it, like „Abbrechen“.
    const bool beside = !m_confirmFresh && m_ui.pointerReleased() && !m_ui.dragged() &&
                        !CheckCollisionPointRec( m_ui.pressPoint(), box ) &&
                        !CheckCollisionPointRec( m_ui.pointer(), box );
    if ( wide && m_ui.hintsShown() )
    {
        // The dialog's own hint line over the screen's.
        DrawRectangleRec( { 0, h - HintH, w, HintH }, theme::FeltDeep );
        m_ui.hintLine( { { { PadE::A }, { m_ui.text( "key.enter" ) }, careful ? no : yes },
                         { { PadE::B }, { m_ui.text( "key.esc" ) }, no } } );
    }
    m_confirmFresh = false;
    if ( go )
    {
        const ConfirmE kind = m_confirm;
        openConfirm( ConfirmE::NONE );
        switch ( kind )
        {
        case ConfirmE::LEAVE_GAME:
            saveRound();
            m_screen = ScreenE::HOME;
            break;
        case ConfirmE::LEAVE_LESSON: m_screen = ScreenE::HOME; break;
        case ConfirmE::DELETE_PROFILE: deleteProfile( m_profileAsk ); break;
        case ConfirmE::QUIT: m_quit = true; break;
        case ConfirmE::CALL:
        {
            doko::Round      &r    = m_free.m_round;
            const doko::CallE call = static_cast<doko::CallE>( m_confirmCall );
            if ( r.m_game && r.m_game->mayCall( 0, call ) )
            {
                r.call( 0, call );
                saveRound();
            }
            break;
        }
        case ConfirmE::NONE: break;
        }
    }
    else if ( stay || beside )
        openConfirm( ConfirmE::NONE );
}

void App::musicFrame()
{
    std::string cue = "menu";
    if ( m_screen == ScreenE::SESSION )
        cue = "lesson";
    else if ( m_screen == ScreenE::FREE )
        cue = m_tableCue;
    m_ui.audio().frame( m_now, cue );
}

void App::drawTransition()
{
    // The screen that was changed to during the last frame has already been drawn once: fade it in from the felt.
    // The autoplay runs without, so a picture after a fixed number of frames shows the screen itself.
    const double fade = 0.18;
    if ( fast() || m_changedAt < 0.0 || m_now - m_changedAt >= fade )
        return;
    const float t = static_cast<float>( ( m_now - m_changedAt ) / fade );
    m_ui.drawBackground( ( 1.0f - t ) * ( 1.0f - t ) );
}

void App::drawFlash()
{
    // The box answered with glows softly: mint when right, amber when not.
    if ( m_flashAt < 0.0 || m_now - m_flashAt > 0.6 )
        return;
    m_ui.feedbackGlow( m_flashBox, 18.0f, m_flashRight, static_cast<float>( m_now - m_flashAt ) );
}

void App::drawCelebration()
{
    const double length = 1.5;
    if ( m_celebrateAt < 0.0 )
        return;
    const double age = m_now - m_celebrateAt;
    if ( age > length || ( age > 0.1 && m_ui.released() ) )
    {
        m_celebrateAt = -1.0;
        return;
    }
    // The suits shrink away in the last quarter (shapes laid over each other show their seams when faded).
    const float t      = static_cast<float>( age / length );
    const float shrink = t < 0.75f ? 1.0f : ( 1.0f - t ) / 0.25f;
    const float w      = m_ui.canvasWidth();
    // Suits fall over the whole width, each at its own place, pace and sway; red ones in berry, black ones in cream,
    // every third one gold.
    const int count = w > PortraitW ? 26 : 18;
    for ( int i = 0; i < count; ++i )
    {
        const unsigned h     = static_cast<unsigned>( i ) * 2654435761u;
        const float    x     = 30.0f + static_cast<float>( h % static_cast<unsigned>( w - 60.0f ) );
        const float    speed = 520.0f + static_cast<float>( ( h >> 10 ) % 380 );
        const float    delay = static_cast<float>( ( h >> 20 ) % 40 ) / 100.0f;
        const float    a     = static_cast<float>( age ) - delay;
        if ( a < 0.0f )
            continue;
        const float y    = -40.0f + a * speed;
        const float sway = std::sin( a * 3.0f + i ) * 18.0f;
        const PipE  pip  = static_cast<PipE>( i % 4 );
        const bool  red  = pip == PipE::HEARTS || pip == PipE::DIAMONDS;
        const float size = ( 30.0f + static_cast<float>( ( h >> 6 ) % 18 ) ) * shrink;
        m_ui.drawPip( pip, { x + sway, y }, size, i % 3 == 2 ? theme::Gold : red ? theme::Berry : theme::Cream );
    }
}

std::string App::status( const std::string &id ) const
{
    if ( !m_course.unlocked( id ) )
        return m_ui.text( "status.locked" );
    if ( m_course.mastered( id ) )
        return m_ui.text( "status.mastered" );
    const trainer::LessonStateT s = m_course.state( id );
    if ( s.m_testing )
        return m_ui.text( "status.testing" );
    if ( s.m_tasks == 0 )
        return m_ui.text( "status.new" );
    const trainer::LessonT *lesson = trainer::findLesson( id );
    const int rungs = static_cast<int>( lesson->m_rungs.size() );
    return m_ui.text( "status.rung", { std::to_string( std::min( s.m_rung + 1, rungs ) ), std::to_string( rungs ) } );
}

void App::startSession( const std::string &lesson )
{
    const trainer::LessonT *l = trainer::findLesson( lesson );
    m_session                 = SessionT();
    m_session.m_lesson        = lesson;
    m_session.m_total         = l ? l->m_session : 1;
    m_session.m_errorsBefore  = m_progress.m_errors;
    m_screen                  = ScreenE::SESSION;
    if ( l && lesson != "A0" )
        m_progress.m_choices[ "last.lesson" ] = lesson; // „Weiter lernen“ continues the lesson played last
    startTask();
    // The technique, or the stage's principle (Spielführung), rule (Einstieg) or convention (P9), is explained first.
    if ( l && ( l->m_course == 'T' || l->m_course == 'S' || l->m_course == 'E' || !l->m_switch.empty() ) )
        m_session.m_phase = PhaseE::INTRO;
}

void App::startProbe()
{
    m_session          = SessionT();
    m_session.m_kind   = KindE::PROBE;
    m_session.m_lesson = "probe";
    m_session.m_queue  = trainer::makeProbe( trainer::lessonRules( m_progress.m_rules ), m_seed++ );
    m_session.m_total  = static_cast<int>( m_session.m_queue.size() );
    m_screen           = ScreenE::SESSION;
    startTask();
}

void App::startRepeat()
{
    m_session          = SessionT();
    m_session.m_kind   = KindE::REPEAT;
    m_session.m_lesson = "repeat";
    m_session.m_queue  = trainer::reviewTasks( m_course, m_progress, today(), m_seed++ );
    m_session.m_total  = static_cast<int>( m_session.m_queue.size() );
    if ( m_session.m_queue.empty() )
        return;
    m_screen = ScreenE::SESSION;
    startTask();
}

void App::startDrill( const std::string &kind )
{
    m_session          = SessionT();
    m_session.m_kind   = KindE::DRILL;
    m_session.m_lesson = "drill";
    m_session.m_drill  = kind;
    m_session.m_queue  = trainer::drillTasks( kind, trainer::lessonRules( m_progress.m_rules ), m_seed++ );
    m_session.m_total  = static_cast<int>( m_session.m_queue.size() );
    m_screen           = ScreenE::SESSION;
    startTask();
}

void App::startMistakes()
{
    m_session          = SessionT();
    m_session.m_kind   = KindE::MISTAKES;
    m_session.m_lesson = "mine";
    m_session.m_queue  = trainer::mistakeTasks( m_progress.m_mistakes, today(), m_seed++ );
    m_session.m_total  = static_cast<int>( m_session.m_queue.size() );
    if ( m_session.m_queue.empty() )
        return;
    m_screen = ScreenE::SESSION;
    startTask();
}

void App::startDaily()
{
    m_session          = SessionT();
    m_session.m_kind   = KindE::DAILY;
    m_session.m_lesson = "daily";
    m_session.m_total  = 1;
    m_screen           = ScreenE::SESSION;
    startTask();
}

void App::preparePuzzle()
{
    const int day = today();
    if ( m_puzzleDay == day )
        return;
    m_puzzleDay = day;
    // A detached thread: making it takes a second on a phone, and quitting must not wait for it.
    std::packaged_task<trainer::PuzzleT()> task( [day]() { return trainer::makePuzzle( day ); } );
    m_puzzleJob = task.get_future();
    std::thread( std::move( task ) ).detach();
}

void App::startPuzzle()
{
    m_session          = SessionT();
    m_session.m_kind   = KindE::PUZZLE;
    m_session.m_lesson = "puzzle";
    preparePuzzle();
    m_session.m_puzzle = m_puzzleJob.valid() ? m_puzzleJob.get() : trainer::makePuzzle( today() );
    m_puzzleDay        = -1; // taken; a second start makes it again
    m_session.m_began  = m_now;
    m_session.m_total  = trainer::puzzleDepth( m_session.m_puzzle->m_start );
    m_screen           = ScreenE::SESSION;
    startTask();
}

void App::finishPuzzleMove()
{
    SessionT               &s    = m_session;
    trainer::PuzzleT       &p    = *s.m_puzzle;
    const std::vector<std::string> &choices = s.m_task.m_questions.front().m_choices;
    const int               at   = std::clamp( s.m_answers.empty() ? 0 : s.m_answers.back(), 0,
                                               static_cast<int>( choices.size() ) - 1 );
    if ( !trainer::puzzlePlay( p, *doko::parseCard( choices[ at ] ) ) )
    {
        // The same position again, without the tricks before it.
        s.m_puzzleMissed = true;
        p.m_shown        = static_cast<int>( p.m_now.tricks().size() );
        startTask();
        return;
    }
    s.m_results.push_back( s.m_puzzleMissed ? 0 : 1 );
    s.m_right += s.m_puzzleMissed ? 0 : 1;
    s.m_puzzleMissed = false;
    ++s.m_done;
    if ( !p.m_now.isOver() )
    {
        s.m_total = s.m_done + std::max( 1, trainer::puzzleDepth( p.m_now ) );
        startTask();
        return;
    }
    s.m_total = s.m_done;
    const doko::PartyE own   = p.m_now.partyOf( 0 );
    const std::string  party = m_ui.text( "party." + std::to_string( static_cast<int>( own ) ) );
    auto               sign  = []( int v )
    { return ( v > 0 ? "+" : v < 0 ? "−" : "" ) + std::to_string( std::abs( v ) ); };
    s.m_messages.push_back( m_ui.text( "puzzle.end", { party, std::to_string( p.m_now.pointsOf( own ) ),
                                                      sign( trainer::puzzlePoints( p.m_best ) ),
                                                      sign( trainer::puzzlePoints( p.m_missed ) ) } ) );
    if ( m_progress.m_puzzleDone != today() )
    {
        m_progress.m_puzzleDone = today();
        m_progress.m_puzzleLog.push_back( { today(), p.m_misses, static_cast<int>( m_now - s.m_began ) } );
    }
    const int clean = static_cast<int>( std::count_if( m_progress.m_puzzleLog.begin(), m_progress.m_puzzleLog.end(),
                                                       []( const std::array<int, 3> &l ) { return l[ 1 ] == 0; } ) );
    s.m_messages.push_back( m_ui.text( "puzzle.log", { std::to_string( m_progress.m_puzzleLog.size() ),
                                                      std::to_string( clean ) } ) );
    if ( m_progress.m_days.empty() || m_progress.m_days.back() != today() )
        m_progress.m_days.push_back( today() );
    m_screen      = ScreenE::RESULT;
    m_celebrateAt = p.m_misses == 0 ? m_now : -1.0;
    m_autoAt      = m_now + pause( 0.05, 6.0 );
    save();
}

std::string App::puzzleShare() const
{
    char              date[ 32 ];
    const std::time_t day = static_cast<std::time_t>( m_session.m_puzzle->m_day ) * 86400 + 43200;
    std::strftime( date, sizeof( date ), "%d.%m.%Y", std::localtime( &day ) );
    const int misses = m_session.m_puzzle->m_misses;
    return m_ui.text( misses == 0 ? "puzzle.share0" : misses == 1 ? "puzzle.share1" : "puzzle.share",
                      { date, std::to_string( misses ) } );
}

void App::startTask()
{
    SessionT &s = m_session;
    if ( s.m_kind == KindE::PROBE || s.m_kind == KindE::REPEAT || s.m_kind == KindE::DRILL ||
         s.m_kind == KindE::MISTAKES )
    {
        s.m_task = s.m_queue.front();
        s.m_queue.erase( s.m_queue.begin() );
    }
    else if ( s.m_kind == KindE::DAILY )
        s.m_task = trainer::makeDailyGame( trainer::lessonRules( m_progress.m_rules ), today() );
    else if ( s.m_kind == KindE::PUZZLE )
        s.m_task = trainer::puzzleTask( *s.m_puzzle );
    else
        s.m_task = m_course.next( s.m_lesson, m_seed++ );
    s.m_step     = 0;
    s.m_question = 0;
    s.m_answers.clear();
    s.m_seconds.clear();
    s.m_entry.clear();
    s.m_mask      = 0;
    s.m_pile      = 0;
    s.m_revealed  = s.m_task.m_partiesShown;
    s.m_talkSaid  = -1;
    s.m_talkReply = -1;
    s.m_taskStart = m_now;
    s.m_shownAt   = m_now;
    s.m_game.reset();
    s.m_lastTrick.reset();
    widgetStart();
    if ( s.m_task.m_play )
    {
        s.m_game  = trainer::startPlay( s.m_task );
        s.m_phase = PhaseE::PLAY;
        s.m_botAt = m_now + 0.6;
        return;
    }
    s.m_phase = PhaseE::SHOW;
    if ( m_options.m_autoplay )
    {
        double                       seconds = 0.0;
        std::vector<trainer::ErrorE> made;
        s.m_autoAnswers = m_auto.answer( s.m_task, seconds, made );
    }
    const trainer::StepT &first = s.m_task.m_steps.front();
    if ( first.m_kind == trainer::StepKindE::CARDS || first.m_kind == trainer::StepKindE::SITUATION )
        advance(); // ask at once, or go on
}

bool App::turnableStep() const
{
    const trainer::TaskT &t = m_session.m_task;
    if ( m_session.m_step >= static_cast<int>( t.m_steps.size() ) )
        return false;
    const trainer::StepT &step = t.m_steps[ m_session.m_step ];
    if ( step.m_kind == trainer::StepKindE::TRICK )
        return true;
    // The placement's running part: tricks shown as cards but counted.
    return t.m_type == trainer::TaskTypeE::PLACEMENT && step.m_counted;
}

void App::advance()
{
    SessionT             &s = m_session;
    const trainer::TaskT &t = s.m_task;
    if ( s.m_question < static_cast<int>( t.m_questions.size() ) && t.m_questions[ s.m_question ].m_afterStep == s.m_step )
    {
        s.m_phase   = PhaseE::ASK;
        s.m_entry.clear();
        s.m_mask    = 0;
        s.m_askedAt = m_now;
        s.m_shownAt = m_now;
        return;
    }
    ++s.m_step;
    if ( s.m_step >= static_cast<int>( t.m_steps.size() ) )
    {
        finishTask();
        return;
    }
    s.m_phase   = PhaseE::SHOW;
    s.m_shownAt = m_now;
    const trainer::StepT &step = t.m_steps[ s.m_step ];
    const bool            asks = s.m_question < static_cast<int>( t.m_questions.size() ) &&
                      t.m_questions[ s.m_question ].m_afterStep == s.m_step;
    if ( !turnableStep() && ( step.m_kind == trainer::StepKindE::CARDS || asks ) )
        advance();
}

void App::answer( int value )
{
    SessionT                 &s = m_session;
    const trainer::QuestionT &q = s.m_task.m_questions[ s.m_question ];
    s.m_answers.push_back( value );
    s.m_seconds.push_back( m_now - s.m_askedAt );
    s.m_lastRight = trainer::isRight( q, value );
    m_flashRight  = s.m_lastRight;
    m_flashAt     = m_ui.tappedNow( m_flashBox ) ? m_now : -1.0;
    s.m_explain.clear();
    if ( q.m_grade == trainer::GradeE::BET )
    {
        s.m_betScore += trainer::betScore( value, q.m_answer >= 3 );
        ++s.m_bets;
    }
    if ( !s.m_lastRight )
    {
        const trainer::ErrorE error = trainer::classify( s.m_task, s.m_question, value );
        s.m_explain                 = m_ui.text( "err." + trainer::errorKey( error ) );
        m_ui.soundWrong();
    }
    else
    {
        m_ui.soundRight();
        // A Doppelkopf counted right: a trick of 40 or more inside a right running total.
        if ( countQuestion( q ) && !s.m_task.m_play )
            for ( int i = 0; i <= q.m_afterStep && i < static_cast<int>( s.m_task.m_steps.size() ); ++i )
                if ( s.m_task.m_steps[ i ].m_counted && doko::points( s.m_task.m_steps[ i ].m_cards ) >= 40 )
                    s.m_doppelkopf = true;
    }
    if ( s.m_kind == KindE::PUZZLE && !s.m_lastRight )
        s.m_explain = m_ui.text( "puzzle.wrong" );
    if ( !q.m_explain.empty() )
    {
        std::vector<std::string> args;
        for ( const std::string &a : q.m_explainArgs )
            args.push_back( argText( a ) );
        s.m_explain += ( s.m_explain.empty() ? "" : " " ) + m_ui.text( q.m_explain, args );
        // „Meine Fehler“: the principle behind the better card, as the review named it.
        if ( s.m_task.m_lesson == "mine" && q.m_explainArgs.size() >= 6 && !q.m_explainArgs[ 3 ].empty() )
            s.m_explain += " " + m_ui.text( q.m_explainArgs[ 3 ], { args[ 0 ], args[ 1 ], args[ 4 ], args[ 5 ] } );
    }
    if ( s.m_task.m_type == trainer::TaskTypeE::SUIT_RUN && q.m_kind == trainer::AnswerE::CHOICE )
        s.m_explain += " " + m_ui.text( "ui.run_note" );
    if ( s.m_task.m_lesson.size() == 2 && ( ( s.m_task.m_lesson[ 0 ] == 'B' && s.m_task.m_lesson != "B1" ) ||
                                         s.m_task.m_lesson == "S1" || s.m_task.m_lesson == "S3" ) )
        s.m_explain += " " + m_ui.text( "ui.bots_note" );
    if ( s.m_task.m_lesson == "B3" )
        m_progress.m_calibration.push_back(
            { value, q.m_explainArgs.empty() ? 0 : std::atoi( q.m_explainArgs[ 0 ].c_str() ) } );
    s.m_phase   = PhaseE::FEEDBACK;
    s.m_shownAt = m_now;
}

void App::finishTask()
{
    SessionT &s       = m_session;
    double    seconds = m_now - s.m_taskStart;
    if ( s.m_kind == KindE::PUZZLE )
    {
        finishPuzzleMove();
        return;
    }
    if ( s.m_game && s.m_game->isOver() )
    {
        trainer::tricksAsSteps( s.m_task, *s.m_game );
        m_lastPlayed = *s.m_game;
        s.m_played   = true;
    }
    int right = 0;
    for ( size_t i = 0; i < s.m_answers.size() && i < s.m_task.m_questions.size(); ++i )
        right += trainer::isRight( s.m_task.m_questions[ i ], s.m_answers[ i ] ) ? 1 : 0;
    // The counting curve: the Augen counted in the lessons, the probe and the game of the day.
    if ( s.m_task.m_lesson.rfind( "A", 0 ) == 0 || s.m_kind == KindE::PROBE || s.m_kind == KindE::DAILY )
        for ( size_t i = 0; i < s.m_answers.size() && i < s.m_task.m_questions.size(); ++i )
            if ( s.m_task.m_questions[ i ].m_kind == trainer::AnswerE::NUMBER )
            {
                std::array<int, 4> &day = m_progress.m_countDays[ today() ];
                ++day[ 0 ];
                day[ 1 ] += trainer::isRight( s.m_task.m_questions[ i ], s.m_answers[ i ] ) ? 1 : 0;
            }
    bool correct = !s.m_task.m_questions.empty() &&
                   right >= s.m_task.m_passShare * static_cast<double>( s.m_task.m_questions.size() ) - 1e-9;
    bool newStage = false; // the Einstieg explains a new stage before its first task

    if ( s.m_kind == KindE::PROBE )
    {
        // The probe counts the last question: the other party's points.
        correct = !s.m_answers.empty() && trainer::isRight( s.m_task.m_questions.back(), s.m_answers.back() );
    }
    else if ( s.m_kind == KindE::REPEAT )
    {
        m_course.review( s.m_task.m_reviewKey, correct, today() );
        trainer::noteToday( m_progress, trainer::GoalE::REPEAT, today() );
    }
    else if ( s.m_kind == KindE::DRILL )
    {
    }
    else if ( s.m_kind == KindE::MISTAKES )
    {
        // Right on two different days: the position is done. A wrong answer costs nothing; it comes again.
        if ( trainer::mistakeAnswered( m_progress.m_mistakes, trainer::mistakeId( s.m_task ), correct, today() ) )
            s.m_messages.push_back( m_ui.text( "mine.solved" ) );
        trainer::noteToday( m_progress, trainer::GoalE::MISTAKES, today() );
    }
    else if ( s.m_kind == KindE::DAILY )
    {
        s.m_dailyAnswers           = s.m_answers;
        m_progress.m_dailyDone     = today();
        m_progress.m_dailyLog.push_back( { today(), right, static_cast<int>( seconds ) } );
        if ( correct )
            award( "tag" );
    }
    else if ( s.m_task.m_type == trainer::TaskTypeE::PLACEMENT )
    {
        const int skipped = m_course.place( s.m_task, s.m_answers, s.m_seconds );
        trainer::noteToday( m_progress, trainer::GoalE::PLACEMENT, today() );
        s.m_messages.push_back( m_ui.text( "msg.placed", { std::to_string( skipped ) } ) );
        // All card values right but too slow: say why nothing was skipped.
        const double each = trainer::placementCardTime( s.m_task, s.m_seconds );
        bool         cards = s.m_answers.size() >= 5;
        for ( int i = 0; cards && i < 5; ++i )
            cards = trainer::isRight( s.m_task.m_questions[ i ], s.m_answers[ i ] );
        if ( skipped == 0 && cards && each > trainer::PlacementSeconds )
        {
            const int tenths = static_cast<int>( each * 10 + 0.5 );
            s.m_messages.push_back( m_ui.text( "msg.placed_slow", { std::to_string( tenths / 10 ) + "," +
                                                                        std::to_string( tenths % 10 ) } ) );
        }
    }
    else
    {
        const bool               first = m_course.state( s.m_task.m_lesson ).m_tasks == 0;
        const trainer::FeedbackT f     = m_course.submit( s.m_task, s.m_answers, seconds, today() );
        correct                        = f.m_correct;
        if ( trainer::stageReached( f, first ) )
            trainer::noteToday( m_progress, trainer::GoalE::STAGE, today() ); // the day's goal (Goal.h)
        if ( f.m_testStarted )
            s.m_messages.push_back( m_ui.text( "msg.test" ) );
        if ( f.m_passed )
        {
            s.m_messages.push_back( m_ui.text( "msg.passed" ) );
            s.m_passed = true;
            if ( correct )
                award( "karlchen" );
        }
        if ( f.m_failed )
            s.m_messages.push_back( m_ui.text( "msg.failed" ) );
        if ( f.m_harder )
            s.m_messages.push_back( m_ui.text( "msg.harder" ) );
        if ( f.m_easier )
            s.m_messages.push_back( m_ui.text( "msg.easier" ) );
        newStage = ( f.m_harder || f.m_easier ) && s.m_lesson.rfind( "E", 0 ) == 0;
        // The step up or down, and the test beginning, show a moment over the stage of the next task.
        const char *notice = f.m_testStarted ? "msg.test" : f.m_failed ? "msg.failed" : f.m_harder ? "msg.harder"
                             : f.m_easier    ? "msg.easier" : nullptr;
        if ( notice )
        {
            s.m_notice   = m_ui.text( notice );
            s.m_noticeAt = m_now;
        }
    }
    if ( m_progress.m_days.empty() || m_progress.m_days.back() != today() )
        m_progress.m_days.push_back( today() );
    ++s.m_done;
    s.m_right += correct ? 1 : 0;
    s.m_results.push_back( correct ? 1 : 0 );
    if ( s.m_done >= s.m_total || s.m_passed )
    {
        if ( s.m_kind == KindE::DRILL )
            trainer::drillDone( m_progress, s.m_drill );
        if ( s.m_kind == KindE::PROBE )
        {
            m_progress.m_probes.push_back( { today(), s.m_right, s.m_done } );
            s.m_messages.push_back( m_ui.text( "probe.result", { std::to_string( s.m_right ), std::to_string( s.m_done ) } ) );
            if ( s.m_right == s.m_done )
                award( "probe" );
        }
        checkBadges( trainer::sessionPoints( s.m_right, s.m_done ) );
        m_screen      = ScreenE::RESULT;
        m_celebrateAt = s.m_passed ? m_now : -1.0;
        m_autoAt = m_now + pause( 0.05, 6.0 );
    }
    else
    {
        startTask();
        if ( newStage )
            s.m_phase = PhaseE::INTRO;
    }
    save();
}

void App::award( const std::string &key )
{
    if ( std::find( m_progress.m_badges.begin(), m_progress.m_badges.end(), key ) != m_progress.m_badges.end() )
        return;
    m_progress.m_badges.push_back( key );
    const std::string name = m_ui.text( "badge." + key );
    m_session.m_messages.push_back( m_ui.text( "msg.badge", { name } ) );
    m_toast      = m_ui.text( "msg.badge", { name } );
    m_toastUntil = m_now + 3.0;
}

void App::checkBadges( int points )
{
    const SessionT &s = m_session;
    if ( points == 240 && s.m_done >= 6 )
        award( "schwarz" );
    if ( s.m_doppelkopf )
        award( "doppelkopf" );
    if ( trainer::streak( m_progress.m_days, today() ) >= 7 )
        award( "serie7" );
    // A kind of mistake made at least three times before, not once in a session of six tasks or more.
    if ( s.m_done >= 6 )
        for ( const auto &[ kind, before ] : s.m_errorsBefore )
            if ( before >= 3 && m_progress.m_errors[ kind ] == before )
            {
                award( "fuchs" );
                break;
            }
    const std::pair<char, const char *> courses[] = { { 'A', "augen" }, { 'K', "karten" }, { 'P', "partner" },
                                                      { 'B', "blatt" },  { 'S', "spiel" } };
    for ( const auto &[ course, badge ] : courses )
    {
        bool all = true;
        for ( const trainer::LessonT &l : trainer::lessons() )
            if ( l.m_course == course && l.m_id != "A0" && m_course.shown( l ) )
                all = all && m_course.mastered( l.m_id );
        if ( all )
            award( badge );
    }
}

std::string App::sessionTitle() const
{
    const SessionT &s = m_session;
    return s.m_kind == KindE::PROBE      ? m_ui.text( "probe.title" )
           : s.m_kind == KindE::DAILY    ? m_ui.text( "daily.title" )
           : s.m_kind == KindE::PUZZLE   ? m_ui.text( "puzzle.title" )
           : s.m_kind == KindE::REPEAT   ? m_ui.text( "home.repeat.title" )
           : s.m_kind == KindE::MISTAKES ? m_ui.text( "home.mine.title" )
           : s.m_kind == KindE::DRILL    ? m_ui.text( "home.drill", { m_ui.text( "drill." + s.m_drill ) } )
                                         : m_ui.text( "lesson." + s.m_lesson );
}

} // namespace app
