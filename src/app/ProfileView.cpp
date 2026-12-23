/** @file ProfileView.cpp
 *  @brief Several people on one device: the page „Profile“ under „Mehr“ and the page a name is typed on.
 *
 *  Changing the profile saves the one before and starts the app anew from the other's files (main.cpp), so that
 *  nothing of the one before stays behind.
 *
 *  @author DokoCount
 */
#include "app/App.h"
#include "app/Layout.h"

#include "trainer_core/Extras.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace app
{

namespace
{

/** The keys of the name page, eight in a row: the capital and the small letter. */
constexpr const char *NameKeys[ 32 ][ 2 ] = {
    { "A", "a" }, { "B", "b" }, { "C", "c" }, { "D", "d" }, { "E", "e" }, { "F", "f" }, { "G", "g" }, { "H", "h" },
    { "I", "i" }, { "J", "j" }, { "K", "k" }, { "L", "l" }, { "M", "m" }, { "N", "n" }, { "O", "o" }, { "P", "p" },
    { "Q", "q" }, { "R", "r" }, { "S", "s" }, { "T", "t" }, { "U", "u" }, { "V", "v" }, { "W", "w" }, { "X", "x" },
    { "Y", "y" }, { "Z", "z" }, { "Ä", "ä" }, { "Ö", "ö" }, { "Ü", "ü" }, { "ß", "ß" }, { "-", "-" }, { ".", "." } };

/** The discs behind the initials, by the profile's id. */
constexpr Color Discs[] = { { 46, 120, 92, 255 }, { 168, 64, 88, 255 }, { 62, 92, 158, 255 }, { 146, 104, 34, 255 },
                            { 112, 66, 134, 255 }, { 34, 112, 124, 255 } };

/** @brief The first character of a name.
 *  @param[in] name the name
 *  @return it, with all its bytes
 */
std::string initial( const std::string &name )
{
    size_t end = name.empty() ? 0 : 1;
    while ( end < name.size() && ( static_cast<unsigned char>( name[ end ] ) & 0xC0 ) == 0x80 )
        ++end;
    return name.substr( 0, end );
}

} // namespace

std::string App::profileFile( int id ) const
{
    if ( id == 0 )
        return m_base;
    const size_t slash = m_base.find_last_of( "/\\" );
    return ( slash == std::string::npos ? std::string() : m_base.substr( 0, slash + 1 ) ) + "profil-" +
           std::to_string( id ) + "/progress.json";
}

std::string App::profilesPath() const
{
    const size_t slash = m_base.find_last_of( "/\\" );
    return ( slash == std::string::npos ? std::string() : m_base.substr( 0, slash + 1 ) ) + "profiles.json";
}

void App::saveProfileList() const
{
    std::ofstream out( profilesPath(), std::ios::binary | std::ios::trunc );
    out << trainer::saveProfiles( m_profiles );
}

std::string App::profileName( int id ) const
{
    const trainer::ProfileT *p = trainer::findProfile( m_profiles, id );
    return p && !p->m_name.empty() ? p->m_name : m_ui.text( "profile.me" );
}

void App::openProfiles()
{
    goArea( AreaE::MORE );
    m_morePage = MorePageE::PROFILES;
    m_screen   = ScreenE::HOME;
    m_profileLines.clear();
    for ( const trainer::ProfileT &p : m_profiles.m_list )
    {
        trainer::ProgressT other;
        if ( p.m_id != m_profiles.m_current )
        {
            std::ifstream     in( profileFile( p.m_id ), std::ios::binary );
            std::stringstream text;
            if ( in )
                text << in.rdbuf();
            if ( !in || !trainer::loadProgress( text.str(), other ) )
                other = trainer::ProgressT();
        }
        const trainer::ProgressT &of = p.m_id == m_profiles.m_current ? m_progress : other;
        int                       n  = 0;
        for ( const auto &[ id, s ] : of.m_lessons )
            n += s.m_mastered && id != "A0" ? 1 : 0;
        const std::string title = m_ui.text( trainer::titleKey( of ) );
        m_profileLines[ p.m_id ] =
            m_ui.text( n == 0 ? "profile.line0" : n == 1 ? "profile.line1" : "profile.line", { title, std::to_string( n ) } );
    }
}

void App::switchProfile( int id )
{
    if ( !trainer::findProfile( m_profiles, id ) || id == m_profiles.m_current )
        return;
    save();
    m_profiles.m_current = id;
    saveProfileList();
    m_restart = true;
}

void App::deleteProfile( int id )
{
    if ( !trainer::removeProfile( m_profiles, id ) )
        return;
    saveProfileList();
    // The files the app wrote, by name, then the folder if nothing else is in it.
    const std::filesystem::path file = profileFile( id );
    std::error_code             ignored;
    std::filesystem::remove( file, ignored );
    for ( const char *name : { "freegame.txt", "freegame-original.txt" } )
        std::filesystem::remove( file.parent_path() / name, ignored );
    if ( id != 0 )
        std::filesystem::remove( file.parent_path(), ignored );
    openProfiles();
}

float App::profilesPage( RectT page, bool wide )
{
    const float x = page.m_x, w = page.m_w, top = page.m_y;
    if ( m_ui.toolButton( { x + 26.0f, top + 28.0f }, IconE::CHEVRON_LEFT, "", false, 56.0f ) )
    {
        m_morePage   = MorePageE::MAIN;
        m_pageScroll = 0.0f;
        return 0.0f;
    }
    m_ui.draw( m_ui.text( "profile.title" ), x + 76.0f, top + 4.0f, wide ? 36.0f : 42.0f, theme::TitleGold,
               AlignE::LEFT, FontE::TITLE );
    const float sub = wide ? 17.0f : 21.0f;
    float       y   = top + ( wide ? 62.0f : 70.0f );
    y += m_ui.drawWrapped( m_ui.text( "profile.sub" ), x + 76.0f, y, w - 76.0f, sub, theme::Soft );
    y += wide ? 22.0f : 26.0f;

    // A profile a card: the initial, the name, how far it is; the actions at the right (portrait: below).
    const float pillH = wide ? 50.0f : 64.0f, h = wide ? 92.0f : 184.0f, gap = 14.0f, pad = 20.0f;
    int         rename = -1, change = -1, drop = -1;
    for ( const trainer::ProfileT &p : m_profiles.m_list )
    {
        const bool      plays = p.m_id == m_profiles.m_current;
        const Rectangle box   = { x, y, w, h };
        m_ui.glass( box, 20.0f, plays ? GlassE::HIGH : GlassE::PLAIN );
        const float   r  = wide ? 28.0f : 34.0f;
        const Vector2 c  = { x + pad + r, y + ( wide ? h * 0.5f : 18.0f + r ) };
        const std::string name = profileName( p.m_id );
        DrawCircleV( c, r, Discs[ p.m_id % ( sizeof( Discs ) / sizeof( Discs[ 0 ] ) ) ] );
        DrawRing( c, r - 2.0f, r, 0.0f, 360.0f, 48, plays ? theme::Gold : Fade( theme::Cream, 0.35f ) );
        m_ui.draw( initial( name ), c.x, c.y - r * 0.68f, r * 1.1f, theme::Cream, AlignE::CENTRE, FontE::TITLE );

        // The actions first: what they leave is the text's room.
        const std::vector<std::string> words = { m_ui.text( "profile.switch" ), m_ui.text( "profile.rename" ),
                                                 m_ui.text( "profile.delete" ) };
        const float actions = wide ? 3.0f * 150.0f + 2.0f * 10.0f : w - 2.0f * pad;
        const float bw      = ( actions - 20.0f ) / 3.0f;
        const float ax = wide ? x + w - pad - actions : x + pad, ay = wide ? c.y - pillH * 0.5f : y + h - 16.0f - pillH;
        if ( plays )
        {
            const std::string now = m_ui.text( "profile.now" );
            m_ui.chip( ax + bw * 0.5f, ay + ( pillH - 34.0f ) * 0.5f, now, IconE::NONE, ChipE::GOLDEN, AlignE::CENTRE );
        }
        else if ( m_ui.pill( { ax, ay, bw, pillH }, words[ 0 ], PillE::SECONDARY ) )
            change = p.m_id;
        if ( m_ui.pill( { ax + bw + 10.0f, ay, bw, pillH }, words[ 1 ], PillE::SECONDARY ) )
            rename = p.m_id;
        if ( !plays && m_ui.pill( { ax + 2.0f * ( bw + 10.0f ), ay, bw, pillH }, words[ 2 ], PillE::SECONDARY ) )
            drop = p.m_id;

        const float tx = c.x + r + 18.0f, room = ( wide ? ax - 16.0f : x + w - pad ) - tx;
        const float big = wide ? 24.0f : 30.0f;
        m_ui.draw( name, tx, c.y - big * 1.15f, m_ui.fitted( name, big, room, FontE::SEMIBOLD ), theme::Cream,
                   AlignE::LEFT, FontE::SEMIBOLD );
        const std::string line = m_profileLines.count( p.m_id ) ? m_profileLines.at( p.m_id ) : std::string();
        m_ui.draw( line, tx, c.y + 5.0f, m_ui.fitted( line, sub, room ), theme::Soft );
        y += h + gap;
    }

    const bool room = static_cast<int>( m_profiles.m_list.size() ) < trainer::ProfileMax;
    if ( m_ui.pill( { x, y, wide ? 320.0f : w, wide ? 56.0f : 72.0f }, m_ui.text( "profile.new" ), PillE::SECONDARY,
                    IconE::PLUS, room ) )
    {
        m_nameOf = -1;
        m_name.clear();
        m_screen = ScreenE::NAME;
    }
    y += wide ? 56.0f : 72.0f;
    if ( rename >= 0 )
    {
        m_nameOf = rename;
        m_name   = trainer::findProfile( m_profiles, rename )->m_name;
        m_screen = ScreenE::NAME;
    }
    else if ( change >= 0 )
        switchProfile( change );
    else if ( drop >= 0 )
    {
        m_profileAsk = drop;
        openConfirm( ConfirmE::DELETE_PROFILE );
    }
    return y - top;
}

void App::nameEntry()
{
    const CodeLayoutT l    = codeLayout( m_ui.fit() );
    const bool        wide = l.m_wide;
    if ( m_ui.toolButton( middleOf( l.m_back ), IconE::CHEVRON_LEFT, "", false, l.m_back.m_w ) )
    {
        m_screen = ScreenE::HOME;
        return;
    }
    const float title = wide ? 30.0f : 36.0f, small = wide ? 17.0f : 20.0f, body = wide ? 19.0f : 23.0f;
    const bool  fresh = m_nameOf < 0;
    m_ui.draw( m_ui.text( fresh ? "profile.new" : "profile.rename" ), l.m_title.m_x, l.m_title.m_y - 2.0f, title,
               theme::TitleGold, AlignE::LEFT, FontE::TITLE );
    m_ui.draw( m_ui.text( "name.sub" ), l.m_title.m_x, l.m_title.m_y + title * 1.25f, small, theme::Soft );

    std::string next = m_name + m_ui.letters();
    if ( m_ui.key( KEY_BACKSPACE ) )
        trainer::dropCharacter( next );

    // The name and the cursor behind it.
    {
        const Rectangle box = rectOf( l.m_code );
        m_ui.glass( box, 22.0f );
        const float size = m_ui.fitted( m_name.empty() ? "X" : m_name, wide ? 54.0f : 50.0f, box.width - 64.0f,
                                        FontE::SEMIBOLD );
        const float ty = box.y + ( box.height - size * 1.2f ) * 0.5f;
        m_ui.draw( m_name, box.x + 28.0f, ty, size, theme::Cream, AlignE::LEFT, FontE::SEMIBOLD );
        const float cx = box.x + 30.0f + ( m_name.empty() ? 0.0f : m_ui.width( m_name, size, FontE::SEMIBOLD ) );
        DrawRectangleRec( { cx, ty + size * 0.12f, 3.0f, size }, theme::Gold );
    }
    {
        const Rectangle info = rectOf( l.m_info );
        m_ui.glass( info, 22.0f );
        m_ui.drawWrapped( m_ui.text( fresh ? "name.about" : "name.about.rename" ), info.x + 20.0f, info.y + 20.0f,
                          info.width - 40.0f, body, theme::Soft );
    }

    // The keys, with the letters as they will be: a capital at the start of a word.
    const bool full = trainer::characterCount( m_name ) >= trainer::ProfileNameMax;
    const bool capital = m_name.empty() || m_name.back() == ' ' || m_name.back() == '-' || m_name.back() == '.';
    {
        const RectT k   = l.m_keys;
        const float gap = 8.0f, kw = ( k.m_w - 7.0f * gap ) / 8.0f, kh = ( k.m_h - 3.0f * gap ) / 4.0f;
        for ( int i = 0; i < 32; ++i )
        {
            const Rectangle   key  = { k.m_x + ( i % 8 ) * ( kw + gap ), k.m_y + ( i / 8 ) * ( kh + gap ), kw, kh };
            const std::string sign = NameKeys[ i ][ capital ? 0 : 1 ];
            const bool        can  = !full && !( m_name.empty() && i >= 29 ); // no name starts with ß, a dash, a dot
            const bool        hit  = m_ui.card( key, 14.0f, GlassE::HIGH, can );
            const float       size = std::min( kh * 0.46f, 34.0f );
            m_ui.draw( sign, key.x + kw * 0.5f, key.y + ( kh - size * 1.2f ) * 0.5f, size,
                       can ? theme::Cream : theme::Mute, AlignE::CENTRE, FontE::SEMIBOLD );
            if ( hit )
                next += sign;
        }
    }
    const RectT a    = l.m_actions;
    const float half = ( a.m_w - 12.0f ) * 0.5f, pillH = ( a.m_h - 12.0f ) * 0.5f;
    if ( m_ui.pill( { a.m_x, a.m_y, half, pillH }, m_ui.text( "name.space" ), PillE::SECONDARY, IconE::NONE,
                    !m_name.empty() && !full ) )
        next += ' ';
    if ( m_ui.pill( { a.m_x + half + 12.0f, a.m_y, half, pillH }, m_ui.text( "code.back" ), PillE::SECONDARY,
                    IconE::ARROW_BACK_UP, !m_name.empty() ) )
        trainer::dropCharacter( next );
    const bool ready = !trainer::tidyName( m_name ).empty();
    const bool go    = m_ui.pill( { a.m_x, a.m_y + pillH + 12.0f, a.m_w, pillH },
                                  m_ui.text( fresh ? "name.create" : "name.done" ), PillE::PRIMARY, IconE::CHECK,
                                  ready );
    if ( go && ready )
    {
        if ( fresh )
        {
            const int id = trainer::addProfile( m_profiles, m_name );
            if ( id >= 0 )
                switchProfile( id );
        }
        else
        {
            trainer::renameProfile( m_profiles, m_nameOf, m_name );
            saveProfileList();
            openProfiles();
        }
        return;
    }
    while ( trainer::characterCount( next ) > trainer::ProfileNameMax )
        trainer::dropCharacter( next );
    m_name = next;
    if ( wide && m_ui.hintsShown() )
        m_ui.hintLine( { { { PadE::A }, { m_ui.text( "key.enter" ) }, m_ui.text( "hint.press" ) },
                         { {}, { m_ui.text( "key.arrows" ), m_ui.text( "key.tab" ) }, m_ui.text( "hint.move" ) },
                         { { PadE::B }, { m_ui.text( "key.esc" ) }, m_ui.text( "hint.back" ) } },
                       l.m_hint.m_x );
}

} // namespace app
