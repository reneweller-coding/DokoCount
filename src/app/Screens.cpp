/** @file Screens.cpp
 *  @brief The screens around the lessons: the first start, the settings, the notebook (Kladde), the evening log.
 *  @author DokoCount
 */
#include "app/App.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <sstream>

#if defined( __ANDROID__ )
#include <android_native_app_glue.h>
extern "C" struct android_app *GetAndroidApp( void );
#endif

namespace app
{

namespace
{

/** @brief A day number as a date.
 *  @param[in] day days since 1970
 *  @return "21.11."
 */
std::string dateOf( int day )
{
    const std::time_t when = static_cast<std::time_t>( day ) * 86400 + 43200;
    char              text[ 16 ];
    std::strftime( text, sizeof( text ), "%d.%m.", std::gmtime( &when ) );
    return text;
}

/** @brief Where the progress is exported to and imported from: the documents folder on Windows, the app's
 *         folder on the shared storage on Android (Android/data/app.dokocount.trainer/files).
 *  @return the path
 */
std::string exportPath()
{
    return App::exportFolder() + "/DokoCount-Fortschritt.json";
}

/** All badges in the order of the notebook. */
const char *const Badges[] = { "fuchs", "doppelkopf", "karlchen", "schwarz", "serie7", "augen",
                               "karten", "partner", "blatt",     "probe",   "tag",    "spiel" };

/** @brief Draws a badge as a medal: earned a gold disc with ribbons and its emblem, not yet earned a faint ring
 *         with the emblem as a shadow.
 *  @param[in] ui the shared parts (font, pips)
 *  @param[in] badge the index in Badges
 *  @param[in] c the centre
 *  @param[in] r the radius
 *  @param[in] earned whether it has been earned
 */
void drawMedal( const Ui &ui, int badge, Vector2 c, float r, bool earned )
{
    const Color ribbons[] = { { 176, 64, 52, 255 }, { 52, 96, 160, 255 }, { 60, 130, 80, 255 } };
    const Color ink       = earned ? Color{ 110, 72, 18, 255 } : Fade( colours::Soft, 0.32f );
    if ( earned )
    {
        // Two ribbon tails behind, a shadow, the rim and the face.
        const Color band = ribbons[ badge % 3 ];
        DrawTriangle( { c.x - 0.15f * r, c.y + 0.4f * r }, { c.x - 0.7f * r, c.y + 1.25f * r },
                      { c.x - 0.25f * r, c.y + 1.1f * r }, band );
        DrawTriangle( { c.x + 0.15f * r, c.y + 0.4f * r }, { c.x + 0.25f * r, c.y + 1.1f * r },
                      { c.x + 0.7f * r, c.y + 1.25f * r }, band );
        DrawCircleV( { c.x + 2.0f, c.y + 4.0f }, r, Fade( BLACK, 0.3f ) );
        DrawCircleV( c, r, Color{ 196, 146, 52, 255 } );
        DrawCircleV( c, r * 0.86f, colours::Gold );
        DrawRing( c, r * 0.70f, r * 0.74f, 0.0f, 360.0f, 36, Fade( Color{ 150, 100, 30, 255 }, 0.6f ) );
        DrawCircleV( { c.x - 0.3f * r, c.y - 0.35f * r }, r * 0.22f, Fade( WHITE, 0.25f ) ); // a glint
    }
    else
    {
        DrawCircleV( c, r, Fade( BLACK, 0.12f ) );
        DrawRing( c, r - 2.5f, r, 0.0f, 360.0f, 40, Fade( colours::Soft, 0.35f ) );
    }
    const float s = r * 0.55f; // the emblem's scale
    switch ( badge )
    {
    case 0: // Fuchs: a fox's head, a broad triangle with two ears.
        DrawTriangle( { c.x - s, c.y - 0.45f * s }, { c.x, c.y + 0.85f * s }, { c.x + s, c.y - 0.45f * s }, ink );
        DrawTriangle( { c.x - s, c.y - 0.45f * s }, { c.x - 0.45f * s, c.y - 0.45f * s }, { c.x - 0.8f * s, c.y - s },
                      ink );
        DrawTriangle( { c.x + 0.45f * s, c.y - 0.45f * s }, { c.x + s, c.y - 0.45f * s }, { c.x + 0.8f * s, c.y - s },
                      ink );
        break;
    case 1: // Doppelkopf: the 40 of a big trick.
        ui.draw( "40", c.x, c.y - 0.85f * s, 1.7f * s, ink, AlignE::CENTRE );
        break;
    case 2: // Karlchen: the Kreuz of the Kreuz-Bube.
        ui.drawPip( PipE::CLUBS, c, 1.8f * s, ink );
        break;
    case 3: // Schwarz: every trick, a full dark disc.
        DrawCircleV( c, 0.75f * s, earned ? Color{ 40, 32, 24, 255 } : ink );
        break;
    case 4: // Eine Woche: seven dots in an arc.
        for ( int i = 0; i < 7; ++i )
        {
            const float a = 3.14159f * ( 1.1f + 0.8f * i / 6.0f );
            DrawCircleV( { c.x + std::cos( a ) * 0.85f * s, c.y + 0.3f * s + std::sin( a ) * 0.85f * s }, 0.16f * s, ink );
        }
        break;
    case 5: // Augenzähler: an eye.
        DrawEllipse( static_cast<int>( c.x ), static_cast<int>( c.y ), 1.0f * s, 0.55f * s, ink );
        DrawCircleV( c, 0.38f * s, earned ? colours::Gold : Fade( BLACK, 0.3f ) );
        DrawCircleV( c, 0.2f * s, ink );
        break;
    case 6: // Kartengedächtnis: three cards fanned.
        for ( int i = -1; i <= 1; ++i )
            DrawRectanglePro( { c.x, c.y + 0.7f * s, 0.75f * s, 1.15f * s }, { 0.375f * s, 1.25f * s }, 18.0f * i,
                              i == 0 ? ink : Fade( ink, 0.75f ) );
        break;
    case 7: // Menschenkenner: two heads side by side.
        for ( int i = -1; i <= 1; i += 2 )
        {
            DrawCircleV( { c.x + i * 0.42f * s, c.y - 0.3f * s }, 0.3f * s, ink );
            DrawCircleSector( { c.x + i * 0.42f * s, c.y + 0.75f * s }, 0.55f * s, 180.0f, 360.0f, 16, ink );
        }
        break;
    case 8: // Blattleser: a card with a Herz.
        DrawRectangleRounded( { c.x - 0.55f * s, c.y - 0.8f * s, 1.1f * s, 1.6f * s }, 0.25f, 6, ink );
        ui.drawPip( PipE::HEARTS, c, 0.9f * s, earned ? colours::Gold : Fade( BLACK, 0.3f ) );
        break;
    case 9: // Probe bestanden: a tick.
        DrawLineEx( { c.x - 0.7f * s, c.y }, { c.x - 0.15f * s, c.y + 0.55f * s }, 0.28f * s, ink );
        DrawLineEx( { c.x - 0.15f * s, c.y + 0.55f * s }, { c.x + 0.8f * s, c.y - 0.6f * s }, 0.28f * s, ink );
        break;
    case 11: // Spielführer: a trick, four small cards in a cross.
        for ( int i = 0; i < 4; ++i )
        {
            const float a = 3.14159f * 0.5f * i;
            DrawRectanglePro( { c.x + std::cos( a ) * 0.5f * s, c.y + std::sin( a ) * 0.5f * s, 0.5f * s, 0.75f * s },
                              { 0.25f * s, 0.375f * s }, 90.0f * i, i == 0 ? ink : Fade( ink, 0.8f ) );
        }
        break;
    default: // Tagesspiel: a sun.
        DrawCircleV( c, 0.42f * s, ink );
        for ( int i = 0; i < 8; ++i )
        {
            const float a = 3.14159f * i / 4.0f;
            DrawLineEx( { c.x + std::cos( a ) * 0.6f * s, c.y + std::sin( a ) * 0.6f * s },
                        { c.x + std::cos( a ) * 0.95f * s, c.y + std::sin( a ) * 0.95f * s }, 0.14f * s, ink );
        }
        break;
    }
}

} // namespace

std::string App::exportFolder()
{
#if defined( __ANDROID__ )
    const char *dir = GetAndroidApp()->activity->externalDataPath;
    return std::string( dir ? dir : "." );
#else
    const char *home = std::getenv( "USERPROFILE" );
    if ( !home )
        home = std::getenv( "HOME" );
    return std::string( home ? home : "." ) + "/Documents";
#endif
}

void App::title()
{
    if ( m_titleArt.id == 0 )
    {
        m_titleArt  = LoadTexture( "title/title_art.jpg" );
        m_titleLogo = LoadTexture( "title/logo.png" );
        SetTextureFilter( m_titleArt, TEXTURE_FILTER_BILINEAR );
        SetTextureFilter( m_titleLogo, TEXTURE_FILTER_BILINEAR );
    }
    // The picture fills the top 700 (the left half of the landscape view), the logo and the start button the rest.
    const Rectangle art = { 0.0f, 0.0f, static_cast<float>( m_titleArt.width ),
                            static_cast<float>( m_titleArt.height ) };
    DrawTexturePro( m_titleArt, art, { 0.0f, 0.0f, CanvasW, SplitAt }, { 0, 0 }, 0.0f, WHITE );
    DrawRectangleGradientV( 0, static_cast<int>( SplitAt ) - 90, static_cast<int>( CanvasW ), 90, Fade( m_ui.felt(), 0.0f ),
                            m_ui.felt() ); // the picture melts into the felt
    if ( m_titleLogo.id != 0 )
    {
        const float w = 600.0f;
        const float h = w * static_cast<float>( m_titleLogo.height ) / static_cast<float>( m_titleLogo.width );
        const Rectangle src = { 0.0f, 0.0f, static_cast<float>( m_titleLogo.width ),
                                static_cast<float>( m_titleLogo.height ) };
        DrawTexturePro( m_titleLogo, src, { ( CanvasW - w ) * 0.5f, 800.0f, w, h }, { 0, 0 }, 0.0f, WHITE );
    }
    else
        m_ui.draw( "DokoCount", CanvasW * 0.5f, 830.0f, 96.0f, colours::Gold, AlignE::CENTRE );
    m_ui.draw( m_ui.text( "title.tagline" ), CanvasW * 0.5f, 950.0f, 34.0f, colours::Soft, AlignE::CENTRE );
    const bool key = IsKeyPressed( KEY_ENTER ) || IsKeyPressed( KEY_KP_ENTER ) || IsKeyPressed( KEY_SPACE ) ||
                     ( IsGamepadAvailable( 0 ) && IsGamepadButtonPressed( 0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN ) );
    const bool hit = m_ui.button( { 110.0f, 1110.0f, CanvasW - 220.0f, 96.0f }, m_ui.text( "title.start" ), 40.0f, true,
                                  colours::Gold );
    if ( hit || key || ( m_ui.released() && !m_options.m_autoplay ) )
    {
        UnloadTexture( m_titleArt );
        UnloadTexture( m_titleLogo );
        m_titleArt  = {};
        m_titleLogo = {};
        m_screen    = m_afterTitle;
    }
}

void App::intro()
{
    const int page = std::clamp( m_introPage, 0, 2 );
    m_ui.draw( m_ui.text( "intro." + std::to_string( page + 1 ) + ".title" ), CanvasW * 0.5f, 120.0f, 56.0f, colours::Gold,
               AlignE::CENTRE );
    float y = 240.0f;
    y += m_ui.drawWrapped( m_ui.text( "intro." + std::to_string( page + 1 ) + ".text" ), CanvasW * 0.5f, y, CanvasW - 100.0f,
                           36.0f, colours::Light, AlignE::CENTRE );
    if ( page == 0 )
    {
        y += 40.0f;
        m_ui.drawWrapped( m_ui.text( "intro.basics" ), CanvasW * 0.5f, y, CanvasW - 100.0f, 30.0f, colours::Soft,
                          AlignE::CENTRE );
        // A taste of the cards.
        const char *show[] = { "CQ", "HT", "DA", "CJ" };
        for ( int i = 0; i < 4; ++i )
            m_ui.drawCard( *doko::parseCard( show[ i ] ), { 60.0f + i * 156.0f, 760.0f, 140.0f, 140.0f * CardRatio } );
    }
    // Where in the three pages the player is.
    for ( int i = 0; i < 3; ++i )
        DrawCircleV( { CanvasW * 0.5f + ( i - 1 ) * 26.0f, 1090.0f }, i == page ? 7.0f : 5.0f,
                     i == page ? colours::Gold : Fade( colours::Soft, 0.4f ) );
    if ( page < 2 )
    {
        if ( m_ui.button( { 160.0f, 1130.0f, 400.0f, 96.0f }, m_ui.text( "ui.continue" ), 40.0f ) )
            ++m_introPage;
        return;
    }
    if ( m_ui.button( { 60.0f, 1000.0f, CanvasW - 120.0f, 96.0f }, m_ui.text( "intro.placement" ), 38.0f, true,
                      colours::Gold ) )
        startSession( "A0" );
    if ( m_ui.button( { 60.0f, 1120.0f, CanvasW - 120.0f, 96.0f }, m_ui.text( "intro.start" ), 38.0f ) )
        startSession( "A1" );
}

void App::settings()
{
    m_ui.draw( m_ui.text( "ui.settings" ), CanvasW * 0.5f, 22.0f, 56.0f, colours::Gold, AlignE::CENTRE );
    doko::RulesT &rules = m_progress.m_rules;
    auto          get   = [this]( const char *key, int fallback )
    {
        const auto it = m_progress.m_choices.find( key );
        return it == m_progress.m_choices.end() ? fallback : std::atoi( it->second.c_str() );
    };
    auto set = [this]( const char *key, int value ) { m_progress.m_choices[ key ] = std::to_string( value ); };
    int  mastered = 0;
    for ( const auto &[ id, s ] : m_progress.m_lessons )
        mastered += s.m_mastered && id != "A0" ? 1 : 0;

    // Three panels: the rules, sound and look, the progress file. Rows are buttons that step through their values.
    const float left = 24.0f, wide = CanvasW - 48.0f, noteW = wide - 40.0f;
    // Landscape: the rules and the progress left of the cut, the look and the Back button right of it (rows a little
    // slimmer, so that the look's panel fits).
    const bool  land = m_ui.split();
    const float h = land ? 44.0f : 48.0f, gap = land ? 4.0f : 6.0f;
    float       y     = 0.0f;
    float       inset = 0.0f; // room kept free at the right of a row (the preview of the cards)
    auto        row   = [&]( const std::string &label )
    {
        const bool hit = m_ui.button( { left + 16.0f, y, wide - 32.0f - inset, h }, label, 26.0f );
        y += h + gap;
        return hit;
    };
    bool changed = false;
    auto rulesPanel = [&]( float at )
    {
        const float rulesNote = m_ui.measureWrapped( m_ui.text( "set.note" ), noteW, 22.0f );
        y = m_ui.panel( { left, at, wide, Ui::panelExtra( true ) + 4 * ( h + gap ) + rulesNote },
                        m_ui.text( "set.group.rules" ) );
        if ( row( m_ui.text( rules.m_nines ? "set.nines.on" : "set.nines.off" ) ) )
        {
            rules.m_nines = !rules.m_nines;
            changed       = true;
        }
        if ( row( m_ui.text( rules.m_secondTenBeatsFirst ? "set.ten.on" : "set.ten.off" ) ) )
        {
            rules.m_secondTenBeatsFirst = !rules.m_secondTenBeatsFirst;
            changed                     = true;
        }
        if ( row( m_ui.text( rules.m_specialPoints ? "set.special.on" : "set.special.off" ) ) )
        {
            rules.m_specialPoints = !rules.m_specialPoints;
            changed               = true;
        }
        const int swines = !rules.m_swines ? 0 : rules.m_swinesCovert ? 2 : 1; // the default is 2
        if ( row( m_ui.text( "set.swines." + std::to_string( swines ) ) ) )
        {
            const int next        = ( swines + 1 ) % 3;
            rules.m_swines        = next > 0;
            rules.m_swinesCovert  = next == 2;
            changed               = true;
        }
        y += m_ui.drawWrapped( m_ui.text( "set.note" ), left + 20.0f, y, noteW, 22.0f, colours::Soft ) + 8.0f + 12.0f;
    };

    // Unlocks (PLAN 5): table colours with 5 and 15 lessons mastered, the red back with 10.
    const int   felts     = mastered >= 15 ? 3 : mastered >= 5 ? 2 : 1;
    // The program's own backs are open from the start.
    std::vector<int> backs = { 0 };
    if ( mastered >= 10 )
        backs.push_back( 1 );
    for ( int i = 0; i < Ui::OwnBacks; ++i )
        backs.push_back( 2 + i );
    const bool  locked    = felts < 3 || mastered < 10;
    const float lookNote  = locked ? m_ui.measureWrapped( m_ui.text( "felt.locked" ), noteW, 22.0f ) : -gap;
    auto lookPanel = [&]( float at )
    {
        y = m_ui.panel( { left, at, wide, Ui::panelExtra( true ) + 8 * ( h + gap ) + lookNote },
                        m_ui.text( "set.group.look" ) );
        if ( row( m_ui.text( "set.volume." + std::to_string( m_ui.volume() ) ) ) )
        {
            m_ui.setVolume( ( m_ui.volume() + 1 ) % Ui::VolumeLevels );
            set( "volume", m_ui.volume() );
            m_ui.soundRight(); // to hear the new loudness
            changed = true;
        }
        const int music = m_ui.audio().musicLevel();
        if ( row( m_ui.text( "set.music." + std::to_string( music ) ) ) )
        {
            m_ui.audio().setMusicLevel( ( music + 1 ) % Audio::MusicLevels );
            set( "music", m_ui.audio().musicLevel() );
            changed = true;
        }
        const bool voices = m_ui.audio().voices();
        if ( row( m_ui.text( voices ? "set.voices.1" : "set.voices.0" ) ) )
        {
            m_ui.audio().setVoices( !voices );
            set( "voices", voices ? 0 : 1 );
            changed = true;
        }
        const int text = get( "text", 100 );
        if ( row( m_ui.text( "set.text", { std::to_string( text ) } ) ) )
        {
            set( "text", text >= 140 ? 100 : text + 20 );
            changed = true;
        }
        const int index = get( "index", 0 );
        if ( row( m_ui.text( index ? "set.index.on" : "set.index.off" ) ) )
        {
            set( "index", index ? 0 : 1 );
            changed = true;
        }
        // The Spickzettel of the free game (also switched on the table itself).
        const int crib = get( "free.crib", 0 );
        if ( row( m_ui.text( crib ? "set.crib.on" : "set.crib.off" ) ) )
        {
            set( "free.crib", crib ? 0 : 1 );
            changed = true;
        }
        // The table colour and the back, with the two shown beside them.
        inset           = 150.0f;
        const float pre = y;
        const int   felt  = get( "felt", 0 );
        if ( row( m_ui.text( "set.felt", { m_ui.text( "felt." + std::to_string( felt ) ) } ) ) )
        {
            set( "felt", ( felt + 1 ) % felts );
            changed = true;
        }
        const int back  = get( "back", 0 );
        if ( row( m_ui.text( "set.back", { m_ui.text( "back." + std::to_string( back ) ) } ) ) )
        {
            const auto next = std::find( backs.begin(), backs.end(), back );
            set( "back", next == backs.end() || next + 1 == backs.end() ? 0 : *( next + 1 ) );
            changed = true;
        }
        if ( changed )
        {
            m_ui.setLook( get( "felt", 0 ), get( "back", 0 ), get( "text", 100 ) / 100.0f, get( "index", 0 ) != 0 );
            save();
        }
        inset = 0.0f;
        {
            // The preview: a card on a patch of the chosen felt, and the back.
            const float     cw    = 56.0f;
            const float     cy    = pre + ( 2 * h + gap - cw * CardRatio ) * 0.5f;
            const Rectangle patch = { left + wide - 158.0f, pre, 142.0f, 2 * h + gap };
            DrawRectangleRounded( patch, 0.15f, 8, m_ui.felt() );
            DrawRectangleRoundedLinesEx( patch, 0.15f, 8, 1.5f, Fade( colours::Light, 0.2f ) );
            m_ui.drawCard( *doko::parseCard( "CQ" ), { patch.x + 10.0f, cy, cw, cw * CardRatio } );
            m_ui.drawBack( { patch.x + 76.0f, cy, cw, cw * CardRatio } );
        }
        if ( locked )
            y += m_ui.drawWrapped( m_ui.text( "felt.locked" ), left + 20.0f, y, noteW, 22.0f, colours::Soft ) + 8.0f;
        else
            y -= gap;
        y += 8.0f + 12.0f;
    };

    // Taking the progress to another device.
    auto progressPanel = [&]( float at )
    {
        y                 = m_ui.panel( { left, at, wide, Ui::panelExtra( true ) + 60.0f },
                                        m_ui.text( "set.group.progress" ) );
        const float halfW = ( wide - 32.0f - 12.0f ) * 0.5f;
        if ( m_ui.button( { left + 16.0f, y, halfW, 60.0f }, m_ui.text( "set.export" ), 26.0f ) )
        {
            std::ofstream out( exportPath(), std::ios::binary | std::ios::trunc );
            out << trainer::saveProgress( m_progress );
            m_toast      = m_ui.text( "set.exported", { exportPath() } );
            m_toastUntil = m_now + 4.0;
        }
        if ( m_ui.button( { left + 16.0f + halfW + 12.0f, y, halfW, 60.0f }, m_ui.text( "set.import" ), 26.0f ) )
        {
            std::ifstream      in( exportPath(), std::ios::binary );
            std::stringstream  content;
            content << in.rdbuf();
            trainer::ProgressT loaded;
            if ( in && trainer::loadProgress( content.str(), loaded ) )
            {
                m_progress = loaded;
                save();
                m_toast = m_ui.text( "set.imported" );
            }
            else
                m_toast = m_ui.text( "set.import_failed", { exportPath() } );
            m_toastUntil = m_now + 4.0;
        }
    };
    if ( !land )
    {
        rulesPanel( 96.0f );
        lookPanel( y );
        progressPanel( y );
    }
    else
    {
        rulesPanel( 96.0f );
        progressPanel( y );
        lookPanel( m_ui.seam() + 12.0f );
    }
    if ( m_ui.button( { 40.0f, 1176.0f, CanvasW - 80.0f, 80.0f }, m_ui.text( "ui.back" ), 38.0f ) )
        m_screen = ScreenE::HOME;
}

void App::kladde()
{
    m_ui.draw( m_ui.text( "kladde.title" ), CanvasW * 0.5f, 22.0f, 56.0f, colours::Gold, AlignE::CENTRE );
    const float left = 24.0f, wide = CanvasW - 48.0f, gap = 12.0f;
    // Landscape: the lessons and the overview left of the cut, the rest right of it (a little higher at the top).
    const bool  land = m_ui.split();
    float       y    = land ? 84.0f : 96.0f;

    // The lessons: a row per course, a tile per lesson, filled by its share right; gold rimmed when passed.
    {
        const char  courses[] = { 'A', 'K', 'P', 'B', 'S', 'T' };
        const float cell = 44.0f, pitch = 48.0f, rowH = 50.0f;
        const float top  = m_ui.panel( { left, y, wide, Ui::panelExtra( true ) + 6 * rowH - 6.0f },
                                       m_ui.text( "kladde.lessons" ) );
        for ( int c = 0; c < 6; ++c )
        {
            const float ry = top + c * rowH;
            m_ui.draw( m_ui.text( std::string( "course." ) + courses[ c ] ), left + 20.0f, ry + 11.0f, 20.0f,
                       colours::Soft );
            int n = 0;
            for ( const trainer::LessonT &l : trainer::lessons() )
            {
                if ( l.m_course != courses[ c ] )
                    continue;
                const trainer::LessonStateT s   = m_course.state( l.m_id );
                const Rectangle             box = { left + 112.0f + n * pitch, ry, cell, cell };
                ++n;
                if ( s.m_tasks == 0 )
                {
                    DrawRectangleRoundedLinesEx( box, 0.25f, 6, 1.5f, Fade( colours::Light, 0.14f ) );
                    m_ui.draw( l.m_id, box.x + cell * 0.5f, box.y + 12.0f, 17.0f, Fade( colours::Soft, 0.45f ),
                               AlignE::CENTRE );
                    continue;
                }
                const float share = static_cast<float>( s.m_right ) / s.m_tasks;
                DrawRectangleRounded( box, 0.25f, 6, Fade( colours::Good, 0.18f + 0.5f * share ) );
                if ( s.m_mastered )
                    DrawRectangleRoundedLinesEx( box, 0.25f, 6, 2.5f, colours::Gold );
                m_ui.draw( l.m_id, box.x + cell * 0.5f, box.y + 3.0f, 17.0f, colours::Light, AlignE::CENTRE );
                m_ui.draw( std::to_string( static_cast<int>( 100 * share + 0.5f ) ), box.x + cell * 0.5f, box.y + 22.0f, 17.0f,
                           s.m_mastered ? colours::Gold : colours::Light, AlignE::CENTRE );
            }
        }
        y = top + 6 * rowH + 8.0f + gap;
    }

    // The overview: the most common mistake, the probes, the real table.
    {
        std::string top  = m_ui.text( "kladde.none" );
        int         most = 0;
        for ( const auto &[ kind, count ] : m_progress.m_errors )
            if ( count > most && kind != "none" )
            {
                most = count;
                top  = m_ui.text( "err." + kind );
            }
        std::string probes;
        for ( size_t i = m_progress.m_probes.size() > 5 ? m_progress.m_probes.size() - 5 : 0; i < m_progress.m_probes.size();
              ++i )
            probes += ( probes.empty() ? "" : ", " ) + dateOf( m_progress.m_probes[ i ].m_day ) + " " +
                      std::to_string( m_progress.m_probes[ i ].m_right ) + "/" +
                      std::to_string( m_progress.m_probes[ i ].m_total );
        int exact = 0;
        for ( const trainer::LogEntryT &e : m_progress.m_log )
            exact += e.m_own == e.m_actual ? 1 : 0;
        int appRight = 0, appTasks = 0;
        for ( const auto &[ id, s ] : m_progress.m_lessons )
        {
            appRight += s.m_right;
            appTasks += s.m_tasks;
        }
        const std::string lines[] = {
            m_ui.text( "kladde.errors", { top } ),
            m_ui.text( "kladde.probe", { probes.empty() ? m_ui.text( "kladde.none" ) : probes } ),
            m_ui.text( "kladde.log", { std::to_string( exact ), std::to_string( m_progress.m_log.size() ),
                                       std::to_string( appTasks ? 100 * appRight / appTasks : 0 ) } ) };
        const float textW  = wide - 40.0f;
        float       height = 0.0f;
        for ( const std::string &l : lines )
            height += m_ui.measureWrapped( l, textW, 24.0f ) + 6.0f;
        float ty = m_ui.panel( { left, y, wide, Ui::panelExtra( true ) + height - 6.0f }, m_ui.text( "kladde.overview" ) );
        for ( const std::string &l : lines )
            ty += m_ui.drawWrapped( l, left + 20.0f, ty, textW, 24.0f, colours::Light ) + 6.0f;
        y = ty + 8.0f + gap;
        if ( land )
            y = m_ui.seam() + 10.0f;
    }

    // The calibration of B3 (per chance chosen, how often the bots' rollouts won) and the games of the day, side by
    // side when there are both.
    const bool calibration = !m_progress.m_calibration.empty();
    const bool daily       = !m_progress.m_dailyLog.empty();
    if ( calibration || daily )
    {
        const float h    = Ui::panelExtra( true ) + 5 * 26.0f + 4.0f;
        const float half = calibration && daily ? ( wide - gap ) * 0.5f : wide;
        float       x    = left;
        if ( calibration )
        {
            float ty = m_ui.panel( { x, y, half, h }, m_ui.text( "kladde.calibration.title" ) );
            for ( int level = 0; level < 5; ++level, ty += 26.0f )
            {
                int count = 0, sum = 0;
                for ( const auto &c : m_progress.m_calibration )
                    if ( c[ 0 ] == level )
                    {
                        ++count;
                        sum += c[ 1 ];
                    }
                m_ui.draw( m_ui.text( "chance." + std::to_string( level ) ), x + 20.0f, ty, 20.0f, colours::Soft );
                const Rectangle bar = { x + 130.0f, ty + 7.0f, half - 230.0f, 10.0f };
                DrawRectangleRounded( bar, 1.0f, 4, Fade( colours::Light, 0.10f ) );
                if ( count > 0 )
                    DrawRectangleRounded( { bar.x, bar.y, bar.width * sum / count / 100.0f, bar.height }, 1.0f, 4,
                                          colours::Gold );
                m_ui.draw( count ? std::to_string( sum / count ) + " % (" + std::to_string( count ) + ")" : "–",
                           x + half - 16.0f, ty, 18.0f, colours::Light, AlignE::RIGHT );
            }
            x += half + gap;
        }
        if ( daily )
        {
            // Right counts as bars, seconds as dots, the last games.
            const float ty    = m_ui.panel( { x, y, half, h }, m_ui.text( "kladde.daily.title" ) );
            const auto &log   = m_progress.m_dailyLog;
            const int   fit   = static_cast<int>( ( half - 40.0f ) / 26.0f );
            const size_t first = log.size() > static_cast<size_t>( fit ) ? log.size() - fit : 0;
            int          slow  = 1;
            for ( size_t i = first; i < log.size(); ++i )
                slow = std::max( slow, log[ i ][ 2 ] );
            const float base = ty + 84.0f;
            DrawRectangleRec( { x + 18.0f, base, half - 36.0f, 1.5f }, Fade( colours::Light, 0.25f ) );
            for ( size_t i = first; i < log.size(); ++i )
            {
                const float bx = x + 20.0f + ( i - first ) * 26.0f;
                const float bh = 76.0f * log[ i ][ 1 ] / 2.0f;
                if ( bh > 0.0f )
                    DrawRectangleRounded( { bx, base - bh, 18.0f, bh }, 0.3f, 4, colours::Gold );
                DrawCircleV( { bx + 9.0f, base - 76.0f * log[ i ][ 2 ] / slow }, 4.0f, colours::Light );
            }
            m_ui.draw( m_ui.text( "kladde.daily.note" ), x + 20.0f, base + 8.0f, 16.0f, colours::Soft );
        }
        y += h + gap;
    }

    // The badges as medals, six to a row, the name under each.
    {
        const int   all  = static_cast<int>( sizeof( Badges ) / sizeof( Badges[ 0 ] ) );
        const float rowH = 112.0f;
        const float top  = m_ui.panel( { left, y, wide, Ui::panelExtra( true ) + 2 * rowH - 8.0f },
                                       m_ui.text( "kladde.badges", { std::to_string( m_progress.m_badges.size() ),
                                                                     std::to_string( all ) } ) );
        const float col  = ( wide - 20.0f ) / 6.0f;
        for ( int i = 0; i < all; ++i )
        {
            const bool has = std::find( m_progress.m_badges.begin(), m_progress.m_badges.end(), Badges[ i ] ) !=
                             m_progress.m_badges.end();
            // A shorter second row sits between the first row's medals; a full one under them.
            const float   shift = i >= 6 && all < 12 ? col * 0.5f : 0.0f;
            const float   cx = left + 10.0f + col * ( i % 6 + 0.5f ) + shift;
            const Vector2 c  = { cx, top + ( i / 6 ) * rowH + 32.0f };
            drawMedal( m_ui, i, c, 28.0f, has );
            const std::string name = m_ui.text( std::string( "badge." ) + Badges[ i ] );
            const float       size =
                std::min( 17.0f, 17.0f * ( col - 14.0f ) / std::max( 1.0f, m_ui.width( name, 17.0f ) ) );
            m_ui.draw( name, cx, c.y + 44.0f, size, has ? colours::Light : Fade( colours::Soft, 0.6f ), AlignE::CENTRE );
        }
    }

    if ( m_ui.button( { 40.0f, 1160.0f, 310.0f, 86.0f }, m_ui.text( "stats.open" ), 32.0f ) )
    {
        m_statsBack = ScreenE::KLADDE;
        m_screen    = ScreenE::STATS;
    }
    if ( m_ui.button( { 370.0f, 1160.0f, 310.0f, 86.0f }, m_ui.text( "ui.back" ), 38.0f ) )
        m_screen = ScreenE::HOME;
}

void App::statsScreen()
{
    m_ui.draw( m_ui.text( "stats.title" ), CanvasW * 0.5f, 22.0f, 52.0f, colours::Gold, AlignE::CENTRE );
    const float left = 24.0f, wide = CanvasW - 48.0f, gap = 12.0f, textW = wide - 40.0f, tx = left + 20.0f;
    // Landscape: the rating, the curve and the error profile left of the cut, the rest right of it.
    const bool  land = m_ui.split();
    float       y = land ? 86.0f : 92.0f;
    // A paragraph drawn, or only measured (to size its panel first).
    auto para = [&]( bool draw, const std::string &text, float x, float yy, float width, float size, Color colour )
    { return draw ? m_ui.drawWrapped( text, x, yy, width, size, colour ) : m_ui.measureWrapped( text, width, size ); };

    // The rating and the tournaments.
    {
        std::string head = m_ui.text( "stats.rating", { std::to_string( static_cast<int>( m_progress.m_rating + 0.5 ) ) } );
        if ( !m_progress.m_tournaments.empty() )
        {
            int best = 4;
            for ( const trainer::TournamentT &t : m_progress.m_tournaments )
                best = std::min( best, t.m_place );
            const trainer::TournamentT &last = m_progress.m_tournaments.back();
            head += " · " + m_ui.text( "stats.tournaments", { std::to_string( m_progress.m_tournaments.size() ),
                                                              std::to_string( best ), std::to_string( last.m_place ),
                                                              std::to_string( last.m_total ) } );
        }
        const float h  = m_ui.measureWrapped( head, textW, 24.0f );
        const float ty = m_ui.panel( { left, y, wide, h + Ui::panelExtra( false ) } );
        m_ui.drawWrapped( head, tx, ty, textW, 24.0f, colours::Light );
        y += h + Ui::panelExtra( false ) + gap;
    }

    // The counting curve: the share right per week, the last ten weeks; gold the lessons, light the free games.
    {
        const int                          week = today() / 7;
        std::array<std::array<int, 4>, 10> weeks{};
        bool                               any = false;
        for ( const auto &[ day, c ] : m_progress.m_countDays )
        {
            const int ago = week - day / 7;
            if ( ago >= 0 && ago < 10 )
                for ( int i = 0; i < 4; ++i )
                {
                    weeks[ 9 - ago ][ i ] += c[ i ];
                    any = any || ( i % 2 == 0 && c[ i ] > 0 );
                }
        }
        const float h  = 100.0f;
        const float ty = m_ui.panel( { left, y, wide, Ui::panelExtra( true ) + h + 40.0f }, m_ui.text( "stats.curve" ) );
        const float x0 = tx + 44.0f, x1 = left + wide - 20.0f, base = ty + 6.0f + h;
        // The grid: 0, 50 and 100 %.
        for ( int g = 0; g <= 2; ++g )
        {
            const float gy = base - h * g * 0.5f;
            DrawRectangleRec( { x0, gy, x1 - x0, g == 0 ? 2.0f : 1.0f }, Fade( colours::Soft, g == 0 ? 0.5f : 0.18f ) );
            m_ui.draw( std::to_string( 50 * g ), x0 - 8.0f, gy - 10.0f, 17.0f, colours::Soft, AlignE::RIGHT );
        }
        const float slot = ( x1 - x0 ) / 10.0f;
        for ( int w = 0; w < 10; ++w )
        {
            const float x = x0 + w * slot + slot * 0.5f - 23.0f;
            for ( int k = 0; k < 2; ++k )
            {
                const int asked = weeks[ w ][ 2 * k ];
                if ( asked == 0 )
                    continue;
                const float share = static_cast<float>( weeks[ w ][ 2 * k + 1 ] ) / asked;
                if ( share > 0.0f )
                    DrawRectangleRounded( { x + k * 24.0f, base - h * share, 21.0f, h * share }, 0.25f, 4,
                                          k == 0 ? colours::Gold : colours::Light );
            }
        }
        if ( !any )
            m_ui.draw( m_ui.text( "stats.curve.empty" ), ( x0 + x1 ) * 0.5f, base - h * 0.5f - 12.0f, 22.0f,
                       colours::Soft, AlignE::CENTRE );
        m_ui.draw( m_ui.text( "stats.curve_note" ), tx, base + 10.0f, 19.0f, colours::Soft );
        y += Ui::panelExtra( true ) + h + 40.0f + gap;
    }

    // The error profile: the reasons of the costly cards in the reviewed games, the most costly first.
    const size_t pending = m_progress.m_profilePending.size();
    {
        const auto ranking = trainer::profileRanking( m_progress );
        auto       body    = [&]( bool draw, float yy )
        {
            const float start = yy;
            if ( pending > 0 )
                yy += para( draw, m_ui.text( "stats.profile_wait", { std::to_string( pending ) } ), tx, yy, textW, 22.0f,
                            colours::Gold ) +
                      8.0f;
            if ( ranking.empty() && pending == 0 )
                yy += para( draw, m_ui.text( "stats.profile_none" ), tx, yy, textW, 22.0f, colours::Soft ) + 8.0f;
            for ( size_t i = 0; i < ranking.size() && i < 3; ++i )
            {
                const auto &[ key, e ]   = ranking[ i ];
                const std::string reason = key == "other" ? "review.other" : key;
                const int         tenths = static_cast<int>( e.m_loss * 10 + 0.5 );
                // Left of the cut only as many entries as fit above it.
                if ( land && i > 0 )
                {
                    const float need =
                        m_ui.measureWrapped( m_ui.text( reason + ".advice" ), textW - 20.0f, 20.0f ) + 50.0f;
                    if ( ( yy - start ) + need > m_ui.seam() - 14.0f - y - Ui::panelExtra( true ) )
                        break;
                }
                yy += para( draw,
                            m_ui.text( "stats.profile_line", { m_ui.text( reason ), std::to_string( e.m_count ),
                                                               std::to_string( tenths / 10 ) + "," +
                                                                   std::to_string( tenths % 10 ) } ),
                            tx, yy, textW, 22.0f, colours::Light );
                yy += para( draw, m_ui.text( reason + ".advice" ), tx + 20.0f, yy + 2.0f, textW - 20.0f, 20.0f,
                            colours::Soft ) +
                      10.0f;
            }
            return yy - start;
        };
        const float h  = body( false, 0.0f ) - 8.0f;
        const float ty = m_ui.panel( { left, y, wide, Ui::panelExtra( true ) + h },
                                     m_ui.text( "stats.profile", { std::to_string( m_progress.m_profileGames ) } ) );
        body( true, ty );
        y += Ui::panelExtra( true ) + h + gap;
        if ( land )
            y = m_ui.seam() + 8.0f;
    }

    // The Bilanz gegen die Figuren: the counted free games with each character at the table, the most played first.
    {
        std::vector<std::pair<int, trainer::CharacterStatsT>> rows;
        for ( int i = 0; i < doko::CharacterCount; ++i )
        {
            const auto it = m_progress.m_characters.find( doko::character( i ).m_id );
            if ( it != m_progress.m_characters.end() && it->second.m_games > 0 )
                rows.emplace_back( i, it->second );
        }
        std::stable_sort( rows.begin(), rows.end(),
                          []( const auto &a, const auto &b ) { return a.second.m_games > b.second.m_games; } );
        const float rowH = 40.0f, headH = 28.0f, noteH = 30.0f;
        // As many rows as leave the games below room for one entry; the rest are counted in the header.
        const float room  = 1140.0f - 14.0f - 240.0f - y - Ui::panelExtra( true ) - headH - noteH;
        const int   shown = std::min( static_cast<int>( rows.size() ), std::max( 1, static_cast<int>( room / rowH ) ) );
        const float h     = rows.empty() ? 26.0f : headH + shown * rowH + noteH - 8.0f;
        const float ty    = m_ui.panel( { left, y, wide, Ui::panelExtra( true ) + h }, m_ui.text( "stats.chars" ) );
        if ( rows.empty() )
            m_ui.draw( m_ui.text( "stats.chars_none" ), tx, ty, 21.0f, colours::Soft );
        else
        {
            const float colGames = left + 316.0f, colWith = left + 418.0f, colAgainst = left + 526.0f;
            const float colScore = left + wide - 22.0f;
            if ( shown < static_cast<int>( rows.size() ) )
                m_ui.draw( m_ui.text( "stats.chars_more", { std::to_string( rows.size() - shown ) } ), tx, ty, 18.0f,
                           colours::Soft );
            m_ui.draw( m_ui.text( "stats.chars_games" ), colGames, ty, 18.0f, colours::Soft, AlignE::CENTRE );
            m_ui.draw( m_ui.text( "stats.chars_with" ), colWith, ty, 18.0f, colours::Soft, AlignE::CENTRE );
            m_ui.draw( m_ui.text( "stats.chars_against" ), colAgainst, ty, 18.0f, colours::Soft, AlignE::CENTRE );
            m_ui.draw( m_ui.text( "stats.chars_points" ), colScore, ty, 18.0f, colours::Soft, AlignE::RIGHT );
            for ( int i = 0; i < shown; ++i )
            {
                const auto &[ who, c ] = rows[ i ];
                const float yy         = ty + headH + i * rowH;
                DrawRectangleRec( { tx, yy - 4.0f, wide - 40.0f, 1.0f }, Fade( colours::Soft, 0.18f ) );
                drawCharacterMedal( { tx + 16.0f, yy + 15.0f }, who, 15.0f );
                m_ui.draw( m_ui.text( std::string( "char." ) + doko::character( who ).m_id ), tx + 44.0f, yy + 1.0f,
                           24.0f, colours::Light );
                m_ui.draw( std::to_string( c.m_games ), colGames, yy + 1.0f, 24.0f, colours::Light, AlignE::CENTRE );
                m_ui.draw( m_ui.text( "stats.chars_of",
                                      { std::to_string( c.m_wonTogether ), std::to_string( c.m_together ) } ),
                           colWith, yy + 3.0f, 21.0f, colours::Light, AlignE::CENTRE );
                m_ui.draw( std::to_string( c.m_wonAgainst ) + " : " + std::to_string( c.m_lostAgainst ), colAgainst,
                           yy + 3.0f, 21.0f, colours::Light, AlignE::CENTRE );
                const Color tone = c.m_score > 0 ? colours::Good : c.m_score < 0 ? colours::Bad : colours::Soft;
                m_ui.draw( ( c.m_score > 0 ? "+" : "" ) + std::to_string( c.m_score ), colScore, yy + 1.0f, 24.0f,
                           tone, AlignE::RIGHT );
            }
            m_ui.draw( m_ui.text( "stats.chars_note" ), tx, ty + headH + shown * rowH + 2.0f, 17.0f, colours::Soft );
        }
        y += Ui::panelExtra( true ) + h + gap;
    }

    // The games, by the rules and the opponents, as many as fit above the button.
    {
        std::vector<std::pair<std::string, trainer::GameStatsT>> rows( m_progress.m_gameStats.begin(),
                                                                       m_progress.m_gameStats.end() );
        std::sort( rows.begin(), rows.end(),
                   []( const auto &a, const auto &b ) { return a.second.m_games > b.second.m_games; } );
        const std::string now     = trainer::rulesKey( m_progress.m_rules, m_free.m_round.m_level );
        auto              percent = []( int part, int all )
        { return std::to_string( all > 0 ? ( 100 * part + all / 2 ) / all : 0 ); };
        const float bottom = 1140.0f - 14.0f;
        auto        body   = [&]( bool draw, float yy )
        {
            const float start = yy;
            yy += para( draw, m_ui.text( "stats.intro" ), tx, yy, textW, 20.0f, colours::Soft ) + 10.0f;
            if ( rows.empty() )
                yy += para( draw, m_ui.text( "kladde.none" ), tx, yy, textW, 24.0f, colours::Soft ) + 10.0f;
            for ( const auto &[ key, g ] : rows )
            {
                if ( key.size() < 13 || key[ 12 ] != 'L' )
                    break;
                // The key is "n0 d1 s2 p1 L3" (trainer::rulesKey).
                doko::RulesT rules;
                rules.m_nines               = key[ 1 ] == '1';
                rules.m_secondTenBeatsFirst = key[ 4 ] == '1';
                rules.m_swines              = key[ 7 ] != '0';
                rules.m_swinesCovert        = key[ 7 ] == '2';
                rules.m_specialPoints       = key[ 10 ] == '1';
                const std::string level     = key.substr( 13 );
                const std::string title     = rulesLine( rules ) + " · " + m_ui.text( "level." + level );
                const int         n         = std::max( 1, g.m_games );
                const double      score     = static_cast<double>( g.m_score ) / n;
                char              perGame[ 16 ];
                std::snprintf( perGame, sizeof( perGame ), "%+.2f", score );
                std::replace( perGame, perGame + sizeof( perGame ), '.', ',' );
                std::string text = m_ui.text( "stats.line", { std::to_string( g.m_games ), percent( g.m_won, g.m_games ),
                                                              perGame, std::to_string( ( g.m_augen + n / 2 ) / n ),
                                                              percent( g.m_re, g.m_games ), std::to_string( g.m_soloWon ),
                                                              std::to_string( g.m_solos ), percent( g.m_calls, g.m_games ) } );
                if ( g.m_asked > 0 )
                    text += " · " + m_ui.text( "stats.asked", { std::to_string( g.m_askedRight ), std::to_string( g.m_asked ) } );
                if ( g.m_tips + g.m_undos > 0 )
                    text += " · " + m_ui.text( "stats.helps", { std::to_string( g.m_tips ), std::to_string( g.m_undos ) } );
                if ( g.m_crib > 0 )
                    text += " · " + m_ui.text( "stats.crib", { std::to_string( g.m_crib ) } );
                const float need = m_ui.measureWrapped( title, textW, 22.0f ) + 4.0f +
                                   m_ui.measureWrapped( text, textW - 20.0f, 20.0f ) + 14.0f;
                if ( ( yy - start ) + need > bottom - y - Ui::panelExtra( true ) )
                    break;
                yy += para( draw, title, tx, yy, textW, 22.0f, key == now ? colours::Gold : colours::Light );
                yy += 4.0f + para( draw, text, tx + 20.0f, yy + 4.0f, textW - 20.0f, 20.0f, colours::Soft ) + 14.0f;
            }
            return yy - start;
        };
        const float h  = body( false, 0.0f ) - 10.0f;
        const float ty = m_ui.panel( { left, y, wide, Ui::panelExtra( true ) + h }, m_ui.text( "stats.games" ) );
        body( true, ty );
    }

    if ( m_ui.button( { 40.0f, 1160.0f, CanvasW - 80.0f, 86.0f }, m_ui.text( "ui.back" ), 38.0f ) )
        m_screen = m_statsBack;
    // One waiting game is reviewed a frame, after a frame with the waiting line has been shown.
    static int waited = 0;
    if ( m_screen == ScreenE::STATS && pending > 0 && ++waited >= 2 )
    {
        waited = 0;
        reviewQueued();
    }
}

void App::logScreen()
{
    m_ui.draw( m_ui.text( "log.title" ), CanvasW * 0.5f, 30.0f, 56.0f, colours::Gold, AlignE::CENTRE );
    float y = 110.0f;
    y += m_ui.drawWrapped( m_ui.text( "log.about" ), CanvasW * 0.5f, y, CanvasW - 80.0f, 26.0f, colours::Soft,
                           AlignE::CENTRE ) +
         12.0f;

    // The last entries.
    const auto &log = m_progress.m_log;
    if ( log.empty() )
        m_ui.draw( m_ui.text( "log.empty" ), CanvasW * 0.5f, y, 26.0f, colours::Soft, AlignE::CENTRE );
    for ( size_t i = log.size() > 6 ? log.size() - 6 : 0; i < log.size(); ++i )
    {
        const trainer::LogEntryT &e = log[ i ];
        m_ui.draw( m_ui.text( "log.entry", { dateOf( e.m_day ), std::to_string( e.m_own ), std::to_string( e.m_actual ) } ),
                   60.0f, y, 26.0f, e.m_own == e.m_actual ? colours::Good : colours::Light );
        y += 32.0f;
    }

    // The two fields and the pad.
    const float fy = 420.0f;
    for ( int f = 0; f < 2; ++f )
    {
        const bool      on  = m_logActualField == ( f == 1 );
        const Rectangle box = { 40.0f + f * 330.0f, fy + 34.0f, 310.0f, 80.0f };
        m_ui.draw( m_ui.text( f == 0 ? "log.own" : "log.actual" ), box.x + 4, fy, 26.0f, colours::Soft );
        DrawRectangleRounded( box, 0.2f, 8, on ? colours::Gold : colours::Paper );
        const std::string &v = f == 0 ? m_logOwn : m_logActual;
        m_ui.draw( v.empty() ? "_" : v, box.x + box.width * 0.5f, box.y + 12.0f, 54.0f, colours::Ink, AlignE::CENTRE );
        if ( m_ui.tapped( box ) )
            m_logActualField = f == 1;
    }
    std::string &entry  = m_logActualField ? m_logActual : m_logOwn;
    const char  *keys[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "<", "0", ">" };
    for ( int i = 0; i < 12; ++i )
    {
        const Rectangle box = { 40.0f + ( i % 3 ) * 220.0f, 560.0f + ( i / 3 ) * 82.0f, 200.0f, 70.0f };
        if ( m_ui.button( box, keys[ i ], 40.0f ) )
        {
            if ( i == 9 && !entry.empty() )
                entry.pop_back();
            else if ( i == 11 )
                m_logActualField = !m_logActualField;
            else if ( i != 9 && entry.size() < 3 )
                entry += keys[ i ];
        }
    }
    for ( int c = GetCharPressed(); c > 0; c = GetCharPressed() )
        if ( c >= '0' && c <= '9' && entry.size() < 3 )
            entry += static_cast<char>( c );
    const bool ready = !m_logOwn.empty() && !m_logActual.empty();
    if ( m_ui.button( { 40.0f, 910.0f, 310.0f, 86.0f }, m_ui.text( "log.add" ), 34.0f, ready, colours::Gold ) )
    {
        m_progress.m_log.push_back( { today(), std::stoi( m_logOwn ), std::stoi( m_logActual ) } );
        if ( m_progress.m_days.empty() || m_progress.m_days.back() != today() )
            m_progress.m_days.push_back( today() );
        m_logOwn.clear();
        m_logActual.clear();
        m_logActualField = false;
        save();
    }
    if ( m_ui.button( { 370.0f, 910.0f, 310.0f, 86.0f }, m_ui.text( "log.delete" ), 30.0f, !log.empty() ) )
    {
        m_progress.m_log.pop_back();
        save();
    }
    if ( m_ui.button( { 40.0f, 1030.0f, CanvasW - 80.0f, 90.0f }, m_ui.text( "hand.open" ), 34.0f ) )
        m_screen = ScreenE::HANDENTRY; // Blatt eingeben (HandEntry.cpp)
    if ( m_ui.button( { 40.0f, 1150.0f, CanvasW - 80.0f, 90.0f }, m_ui.text( "ui.back" ), 38.0f ) )
        m_screen = ScreenE::HOME;
}

} // namespace app
