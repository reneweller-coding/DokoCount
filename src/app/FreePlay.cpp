/** @file FreePlay.cpp
 *  @brief The free game with the full rules against three bots of five levels, the tournament round of 24 games with
 *         Pflichtsoli, and the review of a played game.
 *
 *  Reservation (gesund, wedding announced or silent, any solo), announcements up to schwarz, a score sheet over the
 *  games. The round lives in doko::Round and is written to a file after every move, so a game goes on where it was
 *  left. During the game the player may ask for a tip, take a card back, and answer a counting question now and then.
 *  After each game the player's own cards can be reviewed by the strong bot (trainer::reviewGame), and the game can
 *  be written out as text.
 *  @author DokoCount
 */
#include "app/App.h"
#include "app/Layout.h"

#include "doko_core/Bot.h"
#include "doko_core/Strong.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <optional>
#include <sstream>

namespace app
{

namespace
{

/** The solos a player can declare, in the order of the buttons. */
const doko::GameTypeE Solos[] = { doko::GameTypeE::SOLO_QUEENS, doko::GameTypeE::SOLO_JACKS,  doko::GameTypeE::SOLO_CLUBS,
                                  doko::GameTypeE::SOLO_SPADES, doko::GameTypeE::SOLO_HEARTS, doko::GameTypeE::SOLO_DIAMONDS,
                                  doko::GameTypeE::SOLO_ACES };

/** The text keys of those solos. */
const char *const SoloKeys[] = { "solo.queens", "solo.jacks", "solo.clubs", "solo.spades", "solo.hearts", "solo.diamonds", "solo.aces" };

/** Samples for the tip: enough that its reason holds (40 were too noisy), a fraction of a second on all cores. */
constexpr int TipSamples = 120;

/** @brief How the tip thinks: like the strong bots at the table, reading the others' play.
 *  @return the settings
 */
doko::StrongOptionsT tipOptions()
{
    doko::StrongOptionsT options;
    options.m_miss = doko::ReadMiss;
    return options;
}

/** The settings of the counting question in the free game. */
const char *const AskModes[] = { "off", "some", "often" };

/** @brief The text key of a solo type.
 *  @param[in] type the kind of solo
 *  @return the key
 */
const char *soloKey( doko::GameTypeE type )
{
    for ( int i = 0; i < 7; ++i )
        if ( Solos[ i ] == type )
            return SoloKeys[ i ];
    return "solo.none";
}

/** @brief The Augen in the finished tricks won by some players.
 *  @param[in] game the game
 *  @param[in] seats whether each player counts
 *  @return the sum
 */
int augenOf( const doko::Game &game, const std::array<bool, doko::PlayerCount> &seats )
{
    int sum = 0;
    for ( const doko::TrickT &t : game.tricks() )
        sum += seats[ t.m_winner ] ? t.points() : 0;
    return sum;
}

/** A row of the scoring on the result screen: the same items of a party together. */
struct RowT
{
    std::string  m_what;   ///< the item's key
    doko::PartyE m_party;  ///< whom it goes to
    int          m_points; ///< its points
    int          m_count;  ///< how often it came
};

/** @brief Lays chips out in rows: in the order given, a new row when the width is used up; aligned to the left or
 *         to the right edge of the area.
 *  @param[in] ui the shared parts
 *  @param[in] area where the chips go (the top left corner, the width, the most height)
 *  @param[in] chips the text and look of each
 *  @param[in] right aligned to the right edge
 *  @param[in] high a chip's height
 */
void chipRows( const Ui &ui, RectT area, const std::vector<std::pair<std::string, ChipE>> &chips, bool right,
               float high )
{
    const float gap = 10.0f;
    std::vector<std::vector<size_t>> rows( 1 );
    float                            used = 0.0f;
    for ( size_t i = 0; i < chips.size(); ++i )
    {
        const float w = ui.chipWidth( chips[ i ].first, IconE::NONE, high );
        if ( !rows.back().empty() && used + gap + w > area.m_w )
        {
            rows.emplace_back();
            used = 0.0f;
        }
        used += ( rows.back().empty() ? 0.0f : gap ) + w;
        rows.back().push_back( i );
    }
    for ( size_t row = 0; row < rows.size(); ++row )
    {
        const float y = area.m_y + row * ( high + 8.0f );
        if ( y + high > area.m_y + area.m_h + 0.5f )
            break;
        float width = 0.0f;
        for ( const size_t i : rows[ row ] )
            width += ui.chipWidth( chips[ i ].first, IconE::NONE, high ) + gap;
        float x = right ? area.m_x + area.m_w - ( width - gap ) : area.m_x;
        for ( const size_t i : rows[ row ] )
            x += ui.chip( x, y, chips[ i ].first, IconE::NONE, chips[ i ].second, AlignE::LEFT, high ) + gap;
    }
}

} // namespace

std::string App::roundPath() const
{
    const size_t slash = m_path.find_last_of( "/\\" );
    return ( slash == std::string::npos ? std::string() : m_path.substr( 0, slash + 1 ) ) + "freegame.txt";
}

std::string App::originalPath() const
{
    const size_t slash = m_path.find_last_of( "/\\" );
    return ( slash == std::string::npos ? std::string() : m_path.substr( 0, slash + 1 ) ) + "freegame-original.txt";
}

void App::saveRound() const
{
    std::ofstream out( roundPath(), std::ios::binary | std::ios::trunc );
    out << m_free.m_round.save();
}

void App::loadRound()
{
    FreeT &f = m_free;
    if ( f.m_round.m_hands[ 0 ].empty() )
    {
        std::ifstream in( roundPath(), std::ios::binary );
        if ( in )
        {
            std::stringstream text;
            text << in.rdbuf();
            f.m_round.load( text.str() );
        }
    }
    if ( f.m_round.m_practice && !f.m_original )
    {
        // A practice position: the round set aside waits in its own file.
        std::ifstream in( originalPath(), std::ios::binary );
        doko::Round   original;
        std::stringstream text;
        if ( in )
            text << in.rdbuf();
        if ( in && original.load( text.str() ) )
            f.m_original = original;
    }
}

void App::startFreeGame()
{
    FreeT &f = m_free;
    m_screen = ScreenE::FREE;
    // Continue where the round was left: the reservation, the game, or its result.
    loadRound();
    if ( f.m_round.m_hands[ 0 ].empty() )
    {
        f.m_round.m_level = std::clamp( std::atoi( m_progress.m_choices[ "free.level" ].c_str() ), 0, doko::LevelCount - 1 );
        if ( m_progress.m_choices[ "free.level" ].empty() )
            f.m_round.m_level = 3;
        dealFreeGame();
        return;
    }
    freeResume();
}

void App::freeResume()
{
    FreeT             &f = m_free;
    const doko::Round &r = f.m_round;
    f.m_step   = !r.m_game ? 0 : r.m_game->isOver() ? 2 : 1;
    f.m_botAt  = m_now + 0.6;
    f.m_last.reset();
    f.m_tip.reset();
    f.m_asking = false;
    if ( f.m_step == 2 && !r.m_written )
        freeFinish();
}

std::string App::seatName( int seat ) const
{
    const int who = m_free.m_round.characterAt( seat );
    return who < 0 ? m_ui.text( "seat.0" ) : m_ui.text( std::string( "char." ) + doko::character( who ).m_id );
}

void App::dealFreeGame()
{
    FreeT &f = m_free;
    if ( f.m_round.roundOver() )
    {
        // A new tournament round.
        const int  level      = f.m_round.m_level;
        f.m_round             = doko::Round();
        f.m_round.m_level     = level;
        f.m_round.m_tournament = true;
        f.m_round.castFrom( static_cast<std::uint64_t>( std::time( nullptr ) ) + m_seed++ );
    }
    const std::uint64_t seed =
        static_cast<std::uint64_t>( std::time( nullptr ) ) * 31 + static_cast<std::uint64_t>( f.m_round.m_games ) + m_seed++;
    f.m_round.deal( m_progress.m_rules, m_options.automatic() ? f.m_round.m_games * 7919 + 13 : seed );
    if ( m_options.m_autoplay && m_options.m_screen.rfind( "freearmut", 0 ) == 0 )
        // Screenshots: a deal in which the player is asked to take an Armut, or (freearmutown…) has one.
        for ( std::uint64_t s = 1; s < 2000; ++s )
        {
            doko::Round look = f.m_round;
            look.m_dealAgain = true;
            look.deal( m_progress.m_rules, s );
            const bool own = m_options.m_screen.rfind( "freearmutown", 0 ) == 0;
            if ( own != look.mayPoverty( 0 ) )
                continue;
            doko::Round tried = look;
            tried.begin( own ? doko::ReserveE::POVERTY : doko::ReserveE::HEALTHY, doko::GameTypeE::NORMAL, s * 7 + 1 );
            if ( tried.m_setup.m_kind == doko::ReserveE::POVERTY &&
                 tried.m_stage == ( own ? doko::StageE::PLAYING : doko::StageE::ASKED ) )
            {
                f.m_round = look;
                break;
            }
        }
    f.m_step       = 0;
    f.m_last.reset();
    f.m_tip.reset();
    f.m_asking     = false;
    f.m_roundEnded = false;
    f.m_resultAt   = -1.0;
    m_tableCue     = f.m_round.m_games % 2 == 0 ? "table" : "table_2";
    m_screen       = ScreenE::FREE;
    // The cards are dealt in view (not in the autoplay, except for the picture of the deal).
    f.m_dealAt = !fast() || m_options.m_screen == "freedeal" ? m_now : -1.0;
    if ( f.m_dealAt >= 0.0 )
        m_ui.soundDeal();
    if ( m_options.m_autoplay && m_options.m_screen == "freedeal" )
        m_autoAt = m_now + 3.0; // the picture of the reservation: the autoplay waits a while after the deal
    else if ( m_options.m_screen == "freearmutownhold" )
        m_autoAt = m_now + 1000.0; // the reservation with an own Armut stays
    else if ( m_options.m_autoplay && !fast() )
        m_autoAt = m_now + 4.5; // a video: the deal, then a look at the hand
    saveRound();
}

void App::beginFreeGame( doko::ReserveE reserve, doko::GameTypeE type )
{
    FreeT &f = m_free;
    f.m_round.begin( reserve, type, f.m_round.m_seed * 7 + 1 );
    enterFreeGame();
}

void App::enterFreeGame()
{
    FreeT &f = m_free;
    m_autoAt = m_now + pause( 0.05, 2.5 );
    if ( f.m_round.m_stage == doko::StageE::ASKED || f.m_round.m_stage == doko::StageE::RETURNING )
    {
        // An Armut waits for the player's answer, or for the cards the player returns.
        f.m_giving.assign( f.m_round.takenHand().size(), false );
        return;
    }
    if ( f.m_round.m_stage == doko::StageE::NOBODY )
    {
        const bool shared = f.m_round.m_other.m_set;
        if ( shared )
            f.m_round.m_stage = doko::StageE::RESERVE; // a shared game has only this deal: another reservation
        else
            dealFreeGame();
        m_toast      = m_ui.text( shared ? "free.poverty.nobody_shared" : "free.poverty.nobody" );
        m_toastUntil = m_now + 3.5;
        return;
    }
    const doko::PovertyT &x = f.m_round.m_setup.m_poverty;
    if ( x.m_poor == 0 && !x.m_back.empty() )
    {
        // The player's own Armut: who takes it and what comes back.
        std::string cards;
        for ( const doko::Card &c : x.m_back )
            cards += ( cards.empty() ? "" : ", " ) + cardName( c );
        m_toast      = m_ui.text( "free.poverty.got", { seatName( x.m_taker ), cards } );
        m_toastUntil = m_now + 5.0;
    }
    f.m_step       = 1;
    f.m_botAt      = m_now + 0.6;
    f.m_asked      = 0;
    f.m_askedRight = 0;
    // The counting question: once at a random trick, or every third trick.
    f.m_askAfter.clear();
    const std::string mode   = m_progress.m_choices[ "free.ask" ];
    const int         tricks = f.m_round.m_rules.trickCount();
    doko::Rng         rng( f.m_round.m_seed + 5 );
    if ( mode == "some" )
        f.m_askAfter.push_back( 2 + rng.below( tricks - 4 ) );
    else if ( mode == "often" )
        for ( int t = 2; t < tricks - 1; t += 3 )
            f.m_askAfter.push_back( t );
    saveRound();
}

std::string App::rulesLine( const doko::RulesT &rules ) const
{
    const int swines = !rules.m_swines ? 0 : rules.m_swinesCovert ? 2 : 1;
    return m_ui.text( rules.m_nines ? "stats.nines" : "stats.no_nines" ) + " · " +
           m_ui.text( rules.m_secondTenBeatsFirst ? "stats.second_ten" : "stats.first_ten" ) + " · " +
           m_ui.text( "stats.swines" + std::to_string( swines ) ) + " · " +
           m_ui.text( rules.m_specialPoints ? "stats.special" : "stats.no_special" ) +
           ( rules.m_karlchenCaught ? " · " + m_ui.text( "set.row.karlchen" ) : "" ) +
           ( rules.m_swines && rules.m_hyper ? " · " + m_ui.text( "set.row.hyper" ) : "" ) +
           ( rules.m_duty ? " · " + m_ui.text( "set.row.duty" ) : "" ) +
           ( rules.m_poverty ? " · " + m_ui.text( "set.row.poverty" ) : "" );
}

bool App::freeHead( RectT back, RectT title, const std::string &heading, bool big, const std::string &line,
                    Color lineColour )
{
    const bool wide = m_ui.layer() == CanvasE::LANDSCAPE;
    if ( m_ui.toolButton( middleOf( back ), IconE::CHEVRON_LEFT, "", false, back.m_w ) )
    {
        // Like Esc and B: a running game asks first (the round is saved either way).
        goBack();
        return true;
    }
    const float size = big ? ( wide ? 32.0f : 36.0f ) : ( wide ? 22.0f : 28.0f );
    const FontE font = big ? FontE::TITLE : FontE::SEMIBOLD;
    m_ui.draw( heading, title.m_x, title.m_y + ( big ? -2.0f : 2.0f ), m_ui.fitted( heading, size, title.m_w, font ),
               big ? theme::TitleGold : theme::Cream, AlignE::LEFT, font );
    const float small = wide ? 16.0f : 20.0f;
    m_ui.draw( line, title.m_x, title.m_y + size * 1.25f + ( big ? 0.0f : 2.0f ), m_ui.fitted( line, small, title.m_w ),
               lineColour );
    return false;
}

void App::freeHints( RectT hint, bool cards, bool table )
{
    if ( m_ui.layer() != CanvasE::LANDSCAPE || !m_ui.hintsShown() )
        return;
    // At the table: A or a card's key and Enter play, L1/R1 go along the hand, X/T the tip, Y/S the Spickzettel,
    // View/Z take back, A the announcement, Start the pause; elsewhere A presses, the arrows move the focus.
    std::vector<HintT> line;
    if ( cards )
    {
        line.push_back(
            { { PadE::A }, { m_ui.text( "key.cards" ), m_ui.text( "key.enter" ) }, m_ui.text( "hint.play" ) } );
        line.push_back( { { PadE::L1, PadE::R1 }, {}, m_ui.text( "hint.card" ) } );
    }
    else
        line.push_back( { { PadE::A }, { m_ui.text( "key.enter" ) }, m_ui.text( "hint.press" ) } );
    if ( table )
    {
        line.push_back( { { PadE::X }, { "T" }, m_ui.text( "hint.tip" ) } );
        line.push_back( { { PadE::Y }, { "S" }, m_ui.text( "hint.crib" ) } );
        line.push_back( { { PadE::SELECT }, { "Z" }, m_ui.text( "hint.undo" ) } );
        line.push_back( { {}, { "A" }, m_ui.text( "hint.call" ) } );
        line.push_back( { { PadE::START }, {}, m_ui.text( "hint.pause" ) } );
    }
    else
        line.push_back( { {}, { m_ui.text( "key.arrows" ) }, m_ui.text( "hint.move" ) } );
    if ( m_free.m_step == 2 && !m_free.m_round.m_practice )
        line.push_back( { {}, { "N" }, m_ui.text( "hint.next" ) } );
    line.push_back( { { PadE::B }, { m_ui.text( "key.esc" ) }, m_ui.text( "hint.back" ) } );
    m_ui.hintLine( line, hint.m_x );
}

void App::freePlay()
{
    FreeT             &f = m_free;
    const doko::Round &r = f.m_round;
    if ( f.m_step == 2 )
    {
        freeResult();
        return;
    }
    // The head: the game's number (in a game also the trick), the rating before a game.
    const TableLayoutT l      = tableLayout( m_ui.fit() );
    const std::string  number = std::to_string( r.m_games + 1 );
    std::string        line   = r.m_tournament ? m_ui.text( "free.tournament_game",
                                                            { number, std::to_string( doko::TournamentGames ) } )
                                               : m_ui.text( "free.games", { number } );
    if ( f.m_step == 1 && r.m_game )
    {
        const int tricks = r.m_game->rules().trickCount();
        line += " · " + m_ui.text( "free.trick_of", { std::to_string( std::min( r.m_game->trickIndex() + 1, tricks ) ),
                                                      std::to_string( tricks ) } );
    }
    else
        line += " · " + m_ui.text( "free.rating", { std::to_string( static_cast<int>( m_progress.m_rating + 0.5 ) ) } );
    if ( r.m_practice )
        line = m_ui.text( r.m_other.m_set ? "share.kind" : "free.practice" );
    if ( freeHead( l.m_back, l.m_title, m_ui.text( "free.title" ), false, line,
                   r.m_practice ? theme::GoldText : theme::Soft ) )
        return;
    if ( f.m_step == 0 )
        freeReserve();
    else
        freeTable();
}

void App::freeReserve()
{
    FreeT               &f       = m_free;
    doko::Round         &r       = f.m_round;
    const bool           calm    = r.m_stage == doko::StageE::RESERVE; // no Armut under way
    const bool           giving  = r.m_stage == doko::StageE::RETURNING;
    const auto           hand    = giving ? r.takenHand() : r.m_hands[ 0 ];
    const doko::Card     queen   = { doko::SuitE::CLUBS, doko::RankE::QUEEN };
    const bool           wedding = std::count( hand.begin(), hand.end(), queen ) == 2;
    const int            shown   = r.presented();
    const bool           fresh   = r.m_games == 0;
    const bool           dealing = f.m_dealAt >= 0.0;
    const ReserveLayoutT l       = reserveLayout( m_ui.fit() );
    const bool           wide    = l.m_wide;
    const float          labelSize = wide ? 18.0f : 22.0f;

    // A label and a segmented control in a row (the level, the kind of list, the counting question).
    auto choiceRow = [&]( RectT row, const std::string &label, const std::vector<std::string> &options, int current,
                          bool enabled )
    {
        const float labelW = wide ? 112.0f : 150.0f, segH = std::min( row.m_h, wide ? 48.0f : 56.0f );
        m_ui.draw( label, row.m_x, row.m_y + ( row.m_h - labelSize ) * 0.5f, labelSize, theme::Cream, AlignE::LEFT,
                   FontE::MEDIUM );
        return m_ui.segmented( { row.m_x + labelW, row.m_y + ( row.m_h - segH ) * 0.5f, row.m_w - labelW, segH },
                               options, current, enabled );
    };
    // While the cards are dealt, only the table and the deal: a tap ends it.
    if ( !dealing )
    {
        const float rowH = l.m_settings.m_h * 0.5f;
        std::vector<std::string> levels;
        for ( int i = 0; i < doko::LevelCount; ++i )
            levels.push_back( m_ui.text( "level." + std::to_string( i ) ) );
        const int level = choiceRow( { l.m_settings.m_x, l.m_settings.m_y, l.m_settings.m_w, rowH },
                                     m_ui.text( "play.level" ), levels, r.m_level,
                                     ( !r.m_tournament || fresh ) && !r.m_practice && calm );
        if ( level != r.m_level )
        {
            r.m_level                            = level;
            m_progress.m_choices[ "free.level" ] = std::to_string( level );
            save();
            saveRound();
        }
        const int mode = choiceRow( { l.m_settings.m_x, l.m_settings.m_y + rowH, l.m_settings.m_w, rowH },
                                    m_ui.text( "play.mode" ),
                                    { m_ui.text( "play.mode.free" ), m_ui.text( "play.mode.tournament" ) },
                                    r.m_tournament ? 1 : 0, !r.m_practice && calm );
        if ( mode != ( r.m_tournament ? 1 : 0 ) )
        {
            // A new list either way.
            const int  level0     = r.m_level;
            const bool tournament = mode == 1;
            r                     = doko::Round();
            r.m_level             = level0;
            r.m_tournament        = tournament;
            r.m_dealer            = 3;
            r.castFrom( m_options.automatic() ? 7 : static_cast<std::uint64_t>( std::time( nullptr ) ) + m_seed++ );
            dealFreeGame();
            m_toast      = m_ui.text( "free.new_list" );
            m_toastUntil = m_now + 1.5;
            return;
        }
    }

    // Who sits at the table, how they play, who deals; in a list the points so far and the Pflichtsoli still open.
    m_ui.glass( rectOf( l.m_seats ) );
    for ( int p = 1; p < doko::PlayerCount; ++p )
    {
        const RectT       m  = l.m_seat[ p ];
        const Vector2     c  = middleOf( m );
        const std::string id = doko::character( r.characterAt( p ) ).m_id;
        freeMedal( c, p, m.m_w * 0.5f, 0.0f );
        std::string tag;
        if ( r.m_games > 0 && !r.m_practice )
            tag = m_ui.text( "free.list_points", { std::to_string( r.m_totals[ p ] ) } );
        const bool duty = r.owesSolo( p );
        if ( wide )
        {
            // A row: the medallion left, beside it the name, „gibt“, the style, the list and the duty.
            const float x = m.m_x + m.m_w + 16.0f, w = l.m_seats.m_x + l.m_seats.m_w - 16.0f - x;
            float       y = m.m_y + 2.0f;
            m_ui.draw( seatName( p ), x, y, 24.0f, theme::Cream, AlignE::LEFT, FontE::SEMIBOLD );
            if ( r.m_dealer == p )
                m_ui.chip( x + m_ui.width( seatName( p ), 24.0f, FontE::SEMIBOLD ) + 10.0f, y + 1.0f,
                           m_ui.text( "free.deals" ), IconE::CARDS, ChipE::GOLDEN, AlignE::LEFT, 28.0f );
            y += 34.0f;
            y += m_ui.drawWrapped( m_ui.text( "char." + id + ".about" ), x, y, w, 18.0f, theme::Soft ) + 4.0f;
            if ( !tag.empty() )
            {
                m_ui.draw( tag, x, y, 18.0f, theme::GoldText, AlignE::LEFT, FontE::MEDIUM );
                y += 24.0f;
            }
            if ( duty )
                m_ui.chip( x, y + 2.0f, m_ui.text( "free.duty_tag" ), IconE::NONE, ChipE::AMBER, AlignE::LEFT, 28.0f );
        }
        else
        {
            // A column: the medallion on top, the name, the style, the list and the duty under it.
            const float colW = l.m_seats.m_w / 3.0f, cx = c.x;
            float       y    = m.m_y + m.m_h + 8.0f;
            if ( r.m_dealer == p )
                m_ui.chip( c.x + m.m_w * 0.5f + 4.0f, m.m_y, m_ui.text( "free.deals" ), IconE::NONE, ChipE::GOLDEN,
                           AlignE::LEFT, 28.0f );
            m_ui.draw( seatName( p ), cx, y, 22.0f, theme::Cream, AlignE::CENTRE, FontE::SEMIBOLD );
            y += 30.0f;
            y += m_ui.drawWrapped( m_ui.text( "char." + id + ".about" ), cx, y, colW - 20.0f, 18.0f, theme::Soft,
                                   AlignE::CENTRE ) +
                 4.0f;
            if ( duty )
                tag += ( tag.empty() ? "" : " · " ) + m_ui.text( "free.duty_tag" );
            m_ui.draw( tag, cx, y, m_ui.fitted( tag, 18.0f, colW - 12.0f ), theme::GoldText, AlignE::CENTRE,
                       FontE::MEDIUM );
        }
    }

    // The own hand, sorted as in a normal game: the trumps first. The deal lays it out first.
    std::string label = m_ui.text( "ui.hand" );
    if ( r.m_dealer == 0 )
        label += " · " + m_ui.text( "free.you_deal" );
    if ( r.m_games > 0 && !r.m_practice )
        label += " · " + m_ui.text( "free.list_points", { std::to_string( r.m_totals[ 0 ] ) } );
    if ( r.owesSolo( 0 ) )
        label += " · " + m_ui.text( "free.duty_tag" );
    const float handSize = wide ? 20.0f : 24.0f;
    m_ui.draw( label, l.m_handLabel.m_x + l.m_handLabel.m_w * 0.5f, l.m_handLabel.m_y,
               m_ui.fitted( label, handSize, l.m_handLabel.m_w, FontE::SEMIBOLD ), theme::Cream, AlignE::CENTRE,
               FontE::SEMIBOLD );
    const FanT fan = fanLayout( static_cast<int>( hand.size() ), l.m_hand, l.m_widest, l.m_narrowest );
    if ( freeDeal( fan, l.m_seat ) )
    {
        m_ui.panel( rectOf( l.m_choice ), m_ui.text( "free.reserve" ) );
        freeHints( l.m_hint, false );
        return;
    }
    auto hands = r.m_hands;
    hands[ 0 ] = hand;
    const doko::Game normal( r.m_rules, hands, 0 );
    if ( giving )
    {
        // Armut: the cards to return are tapped; they stand up in the hand.
        f.m_giving.resize( hand.size(), false );
        const int hit    = freeHand( hand, fan, {}, f.m_giving, normal, nullptr, true );
        const int chosen = static_cast<int>( std::count( f.m_giving.begin(), f.m_giving.end(), true ) );
        if ( hit >= 0 && ( f.m_giving[ hit ] || chosen < static_cast<int>( r.m_setup.m_poverty.m_given.size() ) ) )
            f.m_giving[ hit ] = !f.m_giving[ hit ];
    }
    else
        freeHand( hand, fan, {}, {}, normal, nullptr );

    // The counting question's setting.
    {
        const std::string asked = m_progress.m_choices[ "free.ask" ];
        int               index = 0;
        for ( int i = 0; i < 3; ++i )
            index = asked == AskModes[ i ] ? i : index;
        const std::vector<std::string> modes = { m_ui.text( "play.ask.0" ), m_ui.text( "play.ask.1" ),
                                                 m_ui.text( "play.ask.2" ) };
        const int chosen = choiceRow( l.m_ask, m_ui.text( "play.ask" ), modes, index, true );
        if ( chosen != index )
        {
            m_progress.m_choices[ "free.ask" ] = AskModes[ chosen ];
            save();
        }
    }
    freeHints( l.m_hint, false );
    if ( !calm )
    {
        freePoverty( l.m_choice, wide );
        return;
    }

    // The reservation: gesund (the main action), a wedding, an Armut, or a solo.
    const RectT  box   = l.m_choice;
    const float  pad   = 20.0f, inner = box.m_w - 2.0f * pad, x = box.m_x + pad;
    const float  text  = wide ? 18.0f : 21.0f;
    const float  mainH = wide ? 56.0f : 64.0f, soloH = wide ? 48.0f : 52.0f;
    float        y     = m_ui.panel( rectOf( box ), m_ui.text( "free.reserve" ) ) + 4.0f;
    if ( r.dutyOn() && shown < 0 )
    {
        std::string open;
        for ( int p = 0; p < doko::PlayerCount; ++p )
            if ( r.owesSolo( p ) )
                open += ( open.empty() ? "" : ", " ) + seatName( p );
        const std::string duty = m_ui.text( "free.duty_open", { open.empty() ? m_ui.text( "kladde.none" ) : open } );
        y += m_ui.drawWrapped( duty, x, y, inner, text, theme::Soft ) + 10.0f;
    }
    if ( shown > 0 )
    {
        // TSR 4.1.9: a bot is forced to play its Pflichtsolo; no reservations.
        y += m_ui.drawWrapped( m_ui.text( "free.shown", { seatName( shown ) } ), x, y, inner, text + 2.0f,
                               theme::GoldText ) +
             16.0f;
        m_ui.preferFocus();
        if ( m_ui.pill( { x, y, inner, mainH }, m_ui.text( "free.go" ), PillE::PRIMARY, IconE::PLAYER_PLAY ) ||
             ( m_options.m_autoplay && m_now > m_autoAt ) )
            beginFreeGame( doko::ReserveE::HEALTHY, doko::GameTypeE::NORMAL );
        return;
    }
    if ( shown == 0 )
        y += m_ui.drawWrapped( m_ui.text( "free.shown_you" ), x, y, inner, text + 2.0f, theme::GoldText ) + 10.0f;
    else
    {
        // In portrait a silent wedding or an Armut sits beside the main action; in landscape below it.
        const bool  poor  = r.mayPoverty( 0 );
        const bool  autom = m_options.m_autoplay && m_now > m_autoAt;
        const bool  say   = autom && m_options.m_screen.rfind( "freearmutown", 0 ) == 0; // the autoplay's Armut
        const int   more  = ( wedding ? 1 : 0 ) + ( poor ? 1 : 0 );
        const float mainW = !wide ? ( inner - more * 12.0f ) / ( 1.0f + more ) : inner;
        m_ui.preferFocus();
        if ( m_ui.pill( { x, y, mainW, mainH }, m_ui.text( wedding ? "free.wedding_announce" : "free.healthy" ),
                        PillE::PRIMARY, IconE::CHECK ) ||
             ( autom && !say ) )
        {
            m_autoAt = m_now + pause( 0.05, 0.5 );
            beginFreeGame( doko::ReserveE::HEALTHY, doko::GameTypeE::NORMAL );
            return;
        }
        const float sideW = wide ? ( inner - ( more - 1 ) * 12.0f ) / std::max( 1, more ) : mainW;
        for ( int i = 0; i < more; ++i )
        {
            const bool      silent = wedding && i == 0;
            const Rectangle at     = wide ? Rectangle{ x + i * ( sideW + 12.0f ), y + mainH + 12.0f, sideW, soloH }
                                          : Rectangle{ x + ( i + 1 ) * ( mainW + 12.0f ), y, mainW, mainH };
            if ( m_ui.pill( at, m_ui.text( silent ? "free.wedding_silent" : "free.poverty.announce" ),
                            PillE::SECONDARY ) ||
                 ( !silent && say ) )
            {
                beginFreeGame( silent ? doko::ReserveE::SILENT : doko::ReserveE::POVERTY, doko::GameTypeE::NORMAL );
                return;
            }
        }
        if ( wide && more > 0 )
            y += soloH + 12.0f;
        y += mainH + 16.0f;
    }
    const char *soloLine = !r.dutyOn() ? "free.solo" : r.owesSolo( 0 ) ? "free.solo_duty" : "free.solo_lust";
    m_ui.draw( m_ui.text( soloLine ), x, y, m_ui.fitted( m_ui.text( soloLine ), text, inner ), theme::Soft );
    y += text + 12.0f;
    const float colW = ( inner - 12.0f ) * 0.5f;
    for ( int i = 0; i < 7; ++i )
        if ( m_ui.pill( { x + ( i % 2 ) * ( colW + 12.0f ), y + ( i / 2 ) * ( soloH + 10.0f ), colW, soloH },
                        m_ui.text( SoloKeys[ i ] ), PillE::SECONDARY ) ||
             ( shown == 0 && i == 0 && m_options.m_autoplay && m_now > m_autoAt ) )
        {
            beginFreeGame( doko::ReserveE::SOLO, Solos[ i ] );
            return;
        }
}

void App::freePoverty( RectT box, bool wide )
{
    FreeT                &f     = m_free;
    doko::Round          &r     = f.m_round;
    const doko::PovertyT &x     = r.m_setup.m_poverty;
    const std::string     who   = seatName( x.m_poor ), count = std::to_string( x.m_given.size() );
    const bool            one   = x.m_given.size() == 1;
    const bool            autom = m_options.m_autoplay && m_now > m_autoAt && m_options.m_screen != "freearmutask" &&
                       m_options.m_screen != "freearmutgive";
    const float           pad   = 20.0f, inner = box.m_w - 2.0f * pad, left = box.m_x + pad;
    const float           text  = wide ? 20.0f : 23.0f, mainH = wide ? 56.0f : 64.0f, sideH = wide ? 48.0f : 56.0f;
    float                 y     = m_ui.panel( rectOf( box ), m_ui.text( "free.poverty.title", { who } ) ) + 4.0f;
    if ( r.m_stage == doko::StageE::ASKED )
    {
        y += m_ui.drawWrapped( m_ui.text( one ? "free.poverty.ask1" : "free.poverty.ask", { who, count } ), left, y,
                               inner, text, theme::Cream ) +
             18.0f;
        m_ui.preferFocus();
        const bool take = m_ui.pill( { left, y, inner, mainH }, m_ui.text( "free.poverty.take" ), PillE::PRIMARY,
                                     IconE::CHECK ) ||
                          autom || ( m_options.m_autoplay && m_options.m_screen == "freearmutgive" );
        const bool leave = m_ui.pill( { left, y + mainH + 12.0f, inner, sideH }, m_ui.text( "free.poverty.leave" ),
                                      PillE::SECONDARY );
        if ( take || leave )
        {
            r.answerPoverty( take );
            enterFreeGame();
        }
        return;
    }
    // The cards to return: how many are chosen, how many of them are trumps (all will hear that), a suggestion.
    const std::vector<doko::Card> hand = r.takenHand();
    std::vector<doko::Card>       back;
    int                           trumps = 0;
    for ( size_t i = 0; i < hand.size() && i < f.m_giving.size(); ++i )
        if ( f.m_giving[ i ] )
        {
            back.push_back( hand[ i ] );
            trumps += doko::isTrump( hand[ i ], doko::GameTypeE::NORMAL ) ? 1 : 0;
        }
    y += m_ui.drawWrapped( m_ui.text( one ? "free.poverty.give1" : "free.poverty.give", { who, count } ), left, y, inner,
                           text, theme::Cream ) +
         12.0f;
    y += m_ui.drawWrapped( m_ui.text( "free.poverty.chosen",
                                      { std::to_string( back.size() ), count, std::to_string( trumps ) } ),
                           left, y, inner, text, theme::GoldText ) +
         18.0f;
    const bool done = back.size() == x.m_given.size();
    const bool give = m_ui.pill( { left, y, inner, mainH }, m_ui.text( "free.poverty.back" ), PillE::PRIMARY,
                                 IconE::CHECK, done );
    if ( m_ui.pill( { left, y + mainH + 12.0f, inner, sideH }, m_ui.text( "free.poverty.suggest" ), PillE::SECONDARY,
                    IconE::BULB ) ||
         ( autom && !done ) || ( m_options.m_autoplay && m_options.m_screen == "freearmutgive" && !done ) )
    {
        f.m_giving.assign( hand.size(), false );
        for ( const doko::Card &c : doko::povertyReturn( hand, static_cast<int>( x.m_given.size() ) ) )
            for ( size_t i = 0; i < hand.size(); ++i )
                if ( hand[ i ] == c && !f.m_giving[ i ] )
                {
                    f.m_giving[ i ] = true;
                    break;
                }
        return;
    }
    if ( done && ( give || autom ) && r.returnCards( back ) )
        enterFreeGame();
}

void App::freeBotMove()
{
    FreeT       &f = m_free;
    doko::Round &r = f.m_round;
    doko::Game  &g = *r.m_game;
    const std::uint64_t moment =
        r.m_seed * 977 + static_cast<std::uint64_t>( g.trickIndex() * 4 + g.current().m_played ) + r.m_moves.size();
    // The strong bot's samples: the level's number, fewer when this device is too slow for it (trainer::BotBudgetMs).
    const int own     = doko::levelSamples( r.m_level );
    const int samples = trainer::budgetSamples( own, f.m_msPerSample );
    const double start = GetTime();
    if ( g.toPlay() == 0 && ( m_options.m_screen == "freestelle" || m_options.m_screen == "freewarum" || m_options.m_screen == "freepractice" ||
                                 m_options.m_screen == "freelist" ) &&
         !r.m_practice )
        r.play( doko::levelCard( g, 0, moment ) ); // the autoplay as a beginner, so that the review finds something
    else if ( g.toPlay() == 0 )
        r.play( doko::strongCard( g, 10, moment ) ); // the autoplay
    else
        // A shared game: the figures play as they do for everybody, so that the results compare.
        r.botStep( moment, samples, r.m_other.m_set ? doko::HabitsT() : habits() );
    const double ms = ( GetTime() - start ) * 1000.0;
    if ( own > 0 && g.toPlay() != 0 && !g.isOver() )
    {
        const double per = ms / ( samples > 0 ? samples : own );
        f.m_msPerSample  = f.m_msPerSample > 0.0 ? 0.8 * f.m_msPerSample + 0.2 * per : per;
    }
}

std::string App::tipLine() const
{
    const trainer::ExplainT &why = m_free.m_tipWhy;
    return m_ui.text( why.m_key, { cardName( why.m_best ), cardName( why.m_next ), std::to_string( why.m_percent ),
                                   m_ui.text( "suit." + std::to_string( why.m_suit ) ) } );
}

std::string App::tipLead() const
{
    const trainer::ExplainT &why    = m_free.m_tipWhy;
    const long               tenths = std::max( 1L, std::lround( why.m_lead * 10.0 ) );
    return m_ui.text( "tip.lead_by", { std::to_string( tenths / 10 ) + "," + std::to_string( tenths % 10 ),
                                       cardName( why.m_second ) } );
}

void App::freeSay()
{
    FreeT             &f     = m_free;
    const doko::Round &r     = f.m_round;
    const doko::Game  &g     = *r.m_game;
    SayT              &say   = f.m_say;
    const int          calls = static_cast<int>( g.callEvents().size() );
    // A bubble at a seat; a second one at the same seat waits until the first is gone.
    auto bubble = [&]( int seat, const std::string &text, const std::string &line )
    {
        double at = m_now;
        for ( const BubbleT &b : say.m_bubbles )
            if ( b.m_seat == seat )
                at = std::max( at, b.m_at + BubbleTime );
        say.m_bubbles.push_back( { seat, text, at, false, line } );
    };
    if ( say.m_calls < 0 || say.m_seed != r.m_seed )
    {
        // A game not looked at yet. Only one just begun says how it came about: the solo, the wedding, Schweine
        // announced openly. One that goes on (loaded, a practice position) stays quiet.
        say          = SayT();
        say.m_seed   = r.m_seed;
        say.m_calls  = calls;
        say.m_swines = g.swinesLive();
        say.m_hyper  = g.hyperLive();
        if ( g.trickIndex() == 0 && g.current().m_played == 0 && calls == 0 && !r.m_practice )
        {
            if ( r.m_setup.m_kind == doko::ReserveE::SOLO )
                bubble( r.m_setup.m_soloist, m_ui.text( "say.call", { m_ui.text( soloKey( r.m_setup.m_type ) ) } ),
                        "solo" );
            else if ( g.contract() == doko::ContractE::WEDDING )
                bubble( g.declarer(), m_ui.text( "say.wedding" ), "wedding" );
            else if ( g.contract() == doko::ContractE::POVERTY )
            {
                bubble( g.poverty().m_poor, m_ui.text( "say.poverty" ), "poverty" );
                bubble( g.poverty().m_taker, m_ui.text( "say.take", { trumpsBack( g ) } ), "take" );
            }
            if ( g.swinesLive() )
                bubble( g.swinesSeat(), m_ui.text( "say.swines" ), "pigs" );
            if ( g.hyperLive() )
                bubble( g.hyperSeat(), m_ui.text( "say.hyper" ), "hyper" );
        }
        return;
    }
    // Announcements since the last frame (fewer after a card was taken back: nothing to say).
    for ( int i = std::min( say.m_calls, calls ); i < calls; ++i )
    {
        const doko::CallEventT &e    = g.callEvents()[ i ];
        std::string             word = doko::callName( e.m_level, e.m_party );
        if ( !word.empty() && word[ 0 ] >= 'a' && word[ 0 ] <= 'z' )
            word[ 0 ] = static_cast<char>( word[ 0 ] - 'a' + 'A' );
        static const char *lines[] = { "", "re", "no90", "no60", "no30", "black" };
        std::string        line    = lines[ static_cast<int>( e.m_level ) ];
        if ( e.m_level == doko::CallE::PARTY && e.m_party == doko::PartyE::KONTRA )
            line = "kontra";
        bubble( e.m_player, m_ui.text( "say.call", { word } ), line );
    }
    say.m_calls = calls;
    // The hidden Schweine show themselves with the first of them played.
    if ( g.swinesLive() && !say.m_swines )
        bubble( g.swinesSeat(), m_ui.text( "say.swines" ), "pigs" );
    say.m_swines = g.swinesLive();
    if ( g.hyperLive() && !say.m_hyper )
        bubble( g.hyperSeat(), m_ui.text( "say.hyper" ), "hyper" );
    say.m_hyper = g.hyperLive();
}

std::string App::trumpsBack( const doko::Game &g ) const
{
    int trumps = 0;
    for ( const doko::Card &c : g.poverty().m_back )
        trumps += doko::isTrump( c, g.type() ) ? 1 : 0;
    return trumps == 0 ? m_ui.text( "free.poverty.no_trump" )
                       : m_ui.text( trumps == 1 ? "free.poverty.one_trump" : "free.poverty.trumps", { std::to_string( trumps ) } );
}

void App::freeSounds()
{
    const doko::Round &r = m_free.m_round;
    if ( r.m_practice )
        return;
    Audio             &audio = m_ui.audio();
    const doko::ScoreT score = r.m_game->score();
    double             delay = 0.3;
    if ( r.roundOver() )
        delay = audio.sting( "tournament" ) + 0.3;
    else if ( score.m_playerScores[ 0 ] > 0 )
        delay = audio.sting( "win" ) + 0.3;
    // One game in three an opponent says something: cheer when his side has won, grumble when it has lost; never
    // the same seat twice in a row.
    if ( audio.roll( 3 ) != 0 )
        return;
    std::vector<int> seats;
    for ( int s = 1; s < doko::PlayerCount; ++s )
        if ( s != m_cheerSeat && score.m_playerScores[ s ] != 0 )
            seats.push_back( s );
    if ( seats.empty() )
        return;
    const int seat = seats[ static_cast<size_t>( audio.roll( static_cast<int>( seats.size() ) ) ) ];
    m_cheerSeat    = seat;
    audio.voiceLater( delay, doko::character( r.characterAt( seat ) ).m_id,
                      score.m_playerScores[ seat ] > 0 ? "cheer" : "grumble" );
}

void App::freeTable()
{
    FreeT                &f = m_free;
    doko::Round          &r = f.m_round;
    doko::Game           &g = *r.m_game;
    const doko::PartyView view( g, 0 );
    const TableLayoutT    l    = tableLayout( m_ui.fit() );
    const bool            wide = l.m_wide;
    freeMotion();
    freeSay();
    const bool showingLast = f.m_last && m_now < f.m_lastUntil;
    if ( g.isOver() && !showingLast && !f.m_asking )
    {
        freeFinish();
        return;
    }

    // The chips at the top: the announcements (who made the last of each party), Schweine, the kind of game.
    std::vector<std::pair<std::string, ChipE>> chips;
    for ( const doko::PartyE p : { doko::PartyE::RE, doko::PartyE::KONTRA } )
    {
        if ( g.calls( p ) == doko::CallE::NONE )
            continue;
        int who = -1;
        for ( const doko::CallEventT &e : g.callEvents() )
            who = e.m_party == p ? e.m_player : who;
        const std::string what = m_ui.text( "party.call." + std::to_string( static_cast<int>( p ) ) + "." +
                                            std::to_string( static_cast<int>( g.calls( p ) ) ) );
        chips.push_back( { who < 0 ? what : m_ui.text( "free.chip_by", { what, seatName( who ) } ),
                           p == doko::PartyE::RE ? ChipE::GOLDEN : ChipE::NEUTRAL } );
    }
    if ( g.swinesLive() )
        chips.push_back( { m_ui.text( "free.swines" ), ChipE::GOLDEN } );
    if ( g.hyperLive() )
        chips.push_back( { m_ui.text( "say.hyper" ), ChipE::GOLDEN } );
    chips.push_back( { freeKind(), ChipE::NEUTRAL } );
    chipRows( m_ui, l.m_chips, chips, wide, wide ? 34.0f : 38.0f );

    // A trick gliding to the player lies under the hand, a card coming from it over the hand; the medallions on top.
    freeTrick( showingLast, 0 );
    const bool mine = g.toPlay() == 0 && !showingLast && !g.isOver() && !f.m_asking;
    const std::vector<doko::Card> legal = mine ? g.legal() : std::vector<doko::Card>();
    std::vector<bool>             raised;
    if ( f.m_tip && mine )
        for ( const doko::Card &c : g.hand( 0 ) )
            raised.push_back( c == *f.m_tip );
    int hit = -1;
    // In portrait the counting question lies over the hand.
    if ( wide || !f.m_asking )
    {
        const FanT fan = fanLayout( static_cast<int>( g.hand( 0 ).size() ), l.m_hand, l.m_widest, l.m_narrowest );
        hit            = freeHand( g.hand( 0 ), fan, legal, raised, g, &f.m_motion.m_handBoxes );
    }
    f.m_motion.m_handCards = g.hand( 0 );
    freeTrick( showingLast, 1 );
    freeSeats();
    freeBubbles();

    // Above the hand: whose turn it is, and with whom the player plays as far as the player knows.
    if ( !g.isOver() && !f.m_asking )
    {
        std::string with;
        for ( int p = doko::PlayerCount - 1; p >= 1; --p )
            with = view.isPartner( p ) ? seatName( p ) : with;
        std::string line = mine ? m_ui.text( "free.your_turn" )
                                : m_ui.text( "free.their_turn", { seatName( g.toPlay() ) } );
        if ( mine && m_picked )
            line = m_ui.text( "hand.again" ); // a card picked by a first tap
        else if ( !with.empty() )
            line += " · " + m_ui.text( "free.with", { with } );
        else if ( r.m_setup.m_kind == doko::ReserveE::SOLO && r.m_setup.m_soloist == 0 )
            line += " · " + m_ui.text( "free.alone" );
        else
        {
            const std::string party = m_ui.text( "party." + std::to_string( static_cast<int>( g.partyOf( 0 ) ) ) );
            line += " · " + m_ui.text( "free.you_are", { party } );
        }
        // On a soft dark pill: readable even when a card in flight crosses it.
        const FontE font = mine ? FontE::SEMIBOLD : FontE::MEDIUM;
        const float size = m_ui.fitted( line, wide ? 20.0f : 26.0f, l.m_turn.m_w - 40.0f, font );
        const float w    = m_ui.width( line, size, font ) + 36.0f;
        const float cx   = l.m_turn.m_x + l.m_turn.m_w * 0.5f;
        DrawRectangleRounded( { cx - w * 0.5f, l.m_turn.m_y, w, l.m_turn.m_h }, 1.0f, 16,
                              Fade( theme::FeltDark, 0.55f ) );
        m_ui.draw( line, cx, l.m_turn.m_y + ( l.m_turn.m_h - size ) * 0.5f - 1.0f, size,
                   mine ? theme::TitleGold : theme::Soft, AlignE::CENTRE, font );
    }

    if ( !f.m_asking )
    {
        // The next announcement the player may make: the main action, only when one is allowed.
        const doko::PartyE         own  = g.partyOf( 0 );
        const doko::CallE          said = g.calls( own );
        std::optional<doko::CallE> next;
        bool                       autoSay = false;
        if ( said != doko::CallE::NO_TRICK && g.contract() != doko::ContractE::WEDDING )
        {
            const auto n = static_cast<doko::CallE>( static_cast<int>( said ) + 1 );
            if ( g.mayCall( 0, n ) )
                next = n;
            // The autoplay of "freeaids" announces once at its first card, for a photo of the player's own bubble.
            autoSay = m_options.m_autoplay && m_options.m_screen == "freeaids" && mine && said == doko::CallE::NONE &&
                      g.trickIndex() == 0;
        }
        else if ( g.contract() == doko::ContractE::WEDDING && g.weddingSettled() && said == doko::CallE::NONE &&
                  g.mayCall( 0, doko::CallE::PARTY ) )
            next = doko::CallE::PARTY;
        // The table's keys (T, S, Z, A) and the gamepad's X, Y and View.
        TableKeyE key = TableKeyE::NONE;
        for ( const int k : { KEY_T, KEY_S, KEY_Z, KEY_Y, KEY_BACKSPACE, KEY_A } )
            key = m_ui.key( k ) ? tableKey( k ) : key;
        if ( next )
        {
            std::string word = doko::callName( *next, own );
            if ( !word.empty() && word[ 0 ] >= 'a' && word[ 0 ] <= 'z' )
                word[ 0 ] = static_cast<char>( word[ 0 ] - 'a' + 'A' );
            // The main action, but not for Enter: Enter plays the card chosen, it must not announce by mistake.
            m_ui.notPrimary();
            if ( m_ui.pill( rectOf( l.m_call ), word, PillE::PRIMARY, IconE::NONE, true, wide ? 20.0f : 28.0f ) ||
                 autoSay )
                r.call( 0, *next );
            else if ( key == TableKeyE::CALL )
            {
                // A on the keyboard asks first: an announcement is not simply taken back.
                m_confirmCall = static_cast<int>( *next );
                openConfirm( ConfirmE::CALL );
            }
        }

        // The tools: the tip, the Spickzettel on and off, taking a card back. Their words are drawn here, larger
        // than the block's own.
        const bool  on    = cribOn();
        bool        played = false;
        for ( const doko::MoveT &m : r.m_moves )
            played = played || ( !m.m_call && m.m_player == 0 );
        const IconE icons[]   = { IconE::BULB, IconE::NOTE, IconE::ARROW_BACK_UP };
        const char *words[]   = { "tool.tip", "tool.crib", "tool.undo" };
        const bool  enabled[] = { mine && !f.m_tip, true, played };
        bool        pressed[ 3 ] = {};
        for ( int i = 0; i < 3; ++i )
        {
            const RectT   t = l.m_tools[ i ];
            const Vector2 c = middleOf( t );
            pressed[ i ]    = m_ui.toolButton( c, icons[ i ], "", i == 1 && on, t.m_w, enabled[ i ] );
            const bool keyed = ( i == 0 && ( key == TableKeyE::TIP || m_ui.padPressed( PadE::X ) ) ) ||
                               ( i == 1 && ( key == TableKeyE::CRIB || m_ui.padPressed( PadE::Y ) ) ) ||
                               ( i == 2 && ( key == TableKeyE::UNDO || m_ui.padPressed( PadE::SELECT ) ) );
            pressed[ i ] = pressed[ i ] || ( keyed && enabled[ i ] );
            const float k   = enabled[ i ] ? 1.0f : 0.45f;
            m_ui.draw( m_ui.text( words[ i ] ), c.x, t.m_y + t.m_h + 4.0f, wide ? 16.0f : 20.0f,
                       Fade( i == 1 && on ? theme::GoldText : theme::Soft, k ), AlignE::CENTRE, FontE::MEDIUM );
        }
        // The autoplay of "freetip" asks for a tip at each of its cards and leaves it on the screen a while.
        const bool autoTip = m_options.m_autoplay && m_options.m_screen == "freetip" && mine && !f.m_tip;
        if ( pressed[ 0 ] || autoTip )
        {
            const std::vector<doko::CardValueT> values =
                doko::evaluateCards( g, TipSamples, r.m_seed * 31 + g.trickIndex(), tipOptions() );
            if ( !values.empty() )
            {
                f.m_tip    = values.front().m_card;
                f.m_tipWhy = trainer::explainChoice( g, 0, values );
                ++r.m_tips;
                if ( autoTip )
                {
                    m_autoAt = m_now + pause( 1.5, 3.5 );
                    std::printf( "tip: trick %d, %s | %s | %s\n", g.trickIndex() + 1, cardName( *f.m_tip ).c_str(),
                                 tipLine().c_str(),
                                 f.m_tipWhy.m_lead > 0.0 ? tipLead().c_str() : "-" );
                    // The moment for checking the reasons by hand: the trick so far, the hand, the parties known, the
                    // values of the cards.
                    std::string seen = "trick:";
                    for ( int i = 0; i < g.current().m_played; ++i )
                        seen += " " + std::to_string( g.current().playerAt( i ) ) + "=" +
                                doko::code( g.current().m_cards[ i ] );
                    seen += " | hand:";
                    for ( const doko::Card &c : g.hand( 0 ) )
                        seen += " " + doko::code( c );
                    const trainer::detail::SidesT sides = trainer::detail::knownSides( g );
                    seen += " | sides: " + std::to_string( sides[ 1 ] ) + std::to_string( sides[ 2 ] ) +
                            std::to_string( sides[ 3 ] ) + " | values:";
                    for ( const doko::CardValueT &v : values )
                    {
                        char one[ 64 ];
                        std::snprintf( one, sizeof( one ), " %s %.1f/%.2f", doko::code( v.m_card ).c_str(), v.m_value,
                                       v.m_score );
                        seen += one;
                    }
                    std::printf( "     %s\n", seen.c_str() );
                    std::fflush( stdout );
                }
            }
        }
        if ( pressed[ 1 ] )
        {
            m_progress.m_choices[ "free.crib" ] = on ? "0" : "1";
            save();
        }
        if ( pressed[ 2 ] )
        {
            r.undo();
            f.m_last.reset();
            f.m_tip.reset();
            f.m_botAt = m_now + 0.6;
            saveRound();
            return;
        }

        // The tip and its reason as a panel below the tools; in portrait the Spickzettel below it.
        float tipH = 0.0f;
        if ( f.m_tip && mine )
            tipH = freeTipPanel( l.m_tip );
        if ( wide )
            freeCrib( l.m_crib );
        else
        {
            RectT area = l.m_tip;
            if ( tipH > 0.0f )
            {
                area.m_y += tipH + 12.0f;
                area.m_h -= tipH + 12.0f;
            }
            freeCrib( area );
        }
    }
    freeHints( l.m_hint, mine, !f.m_asking );

    if ( f.m_asking )
    {
        freeQuestion( l.m_ask );
        return;
    }
    if ( showingLast )
        return;
    // The autoplay of "freeaids" (for photos of the bubbles and the Spickzettel) waits while a bubble is shown.
    if ( m_options.m_autoplay && ( m_options.m_screen == "freeaids" || m_options.m_screen == "freearmutowntable" ) &&
         !f.m_say.m_bubbles.empty() )
        return;
    const bool autoNow = m_options.m_autoplay && m_now > m_autoAt;
    if ( mine && !autoNow )
    {
        if ( hit < 0 || std::find( legal.begin(), legal.end(), g.hand( 0 )[ hit ] ) == legal.end() )
            return;
        r.play( g.hand( 0 )[ hit ] );
        f.m_tip.reset();
        m_ui.soundCard();
    }
    else if ( ( mine && autoNow ) || ( g.toPlay() != 0 && ( m_now >= f.m_botAt || fast() ) ) )
    {
        freeBotMove();
        if ( mine )
            f.m_tip.reset();
        m_ui.soundCard();
        m_autoAt = m_now + pause( 0.02, 2.6 );
    }
    else
        return;
    f.m_botAt = m_now + pause( 0.55, 1.3 );
    saveRound();
    if ( g.current().m_played == 0 && !g.tricks().empty() )
    {
        f.m_last      = g.tricks().back();
        f.m_lastUntil = m_now + ( fast() ? 0.0 : 1.1 );
        const int done = g.trickIndex() - 1;
        if ( std::find( f.m_askAfter.begin(), f.m_askAfter.end(), done ) != f.m_askAfter.end() )
        {
            // The counting question: the own party when the player knows the partner (or plays alone), else the
            // player's own tricks.
            const doko::PartyE                  own   = g.partyOf( 0 );
            std::array<bool, doko::PlayerCount> seats = { true, false, false, false };
            f.m_askOwn                                = false;
            for ( int p = 1; p < doko::PlayerCount; ++p )
                if ( view.isPartner( p ) || ( g.contract() == doko::ContractE::SOLO && g.partyOf( p ) == own ) )
                {
                    seats[ p ] = true;
                    f.m_askOwn = true;
                }
            f.m_askValue = augenOf( g, seats );
            f.m_asking   = true;
            f.m_entry.clear();
            f.m_askRight.reset();
            f.m_askAfter.erase( std::find( f.m_askAfter.begin(), f.m_askAfter.end(), done ) );
        }
    }
}

float App::freeTipPanel( RectT area )
{
    const FreeT &f    = m_free;
    const bool   wide = m_ui.layer() == CanvasE::LANDSCAPE;
    const float  pad  = wide ? 16.0f : 20.0f, inner = area.m_w - 2.0f * pad;
    const float  head = wide ? 20.0f : 26.0f, body = wide ? 18.0f : 24.0f, small = wide ? 16.0f : 21.0f;
    const std::string title  = m_ui.text( "tip.card", { cardName( *f.m_tip ) } );
    const std::string reason = tipLine();
    const std::string lead   = f.m_tipWhy.m_lead > 0.0 ? tipLead() : std::string();
    const float reasonH = m_ui.measureWrapped( reason, inner, body );
    const float leadH   = lead.empty() ? 0.0f : m_ui.measureWrapped( lead, inner, small ) + 6.0f;
    // The words of the reason to look up (Begriffe und Regeln), as chips at the foot.
    const std::vector<std::string> terms = termsIn( reason, 3 );
    const float chipH  = wide ? 36.0f : 44.0f;
    const float termsH = terms.empty() ? 0.0f : 10.0f + termChipsHeight( terms, inner, chipH );
    const float h      = std::min( area.m_h, pad + head * 1.3f + 8.0f + reasonH + leadH + termsH + pad );
    m_ui.glass( { area.m_x, area.m_y, area.m_w, h }, 18.0f, GlassE::FLOATING );
    float y = area.m_y + pad;
    m_ui.icon( IconE::BULB, { area.m_x + pad + head * 0.5f, y + head * 0.6f }, head * 1.1f, theme::GoldText );
    m_ui.draw( title, area.m_x + pad + head * 1.4f, y, m_ui.fitted( title, head, inner - head * 1.4f, FontE::SEMIBOLD ),
               theme::TitleGold, AlignE::LEFT, FontE::SEMIBOLD );
    y += head * 1.3f + 8.0f;
    y += m_ui.drawWrapped( reason, area.m_x + pad, y, inner, body, theme::Cream );
    if ( !lead.empty() )
        y += 6.0f + m_ui.drawWrapped( lead, area.m_x + pad, y + 6.0f, inner, small, theme::Soft );
    if ( !terms.empty() && y + 10.0f + chipH <= area.m_y + h )
        termChips( terms, area.m_x + pad, y + 10.0f, inner, chipH );
    return h;
}

void App::freeQuestion( RectT panel )
{
    FreeT          &f    = m_free;
    const bool      wide = m_ui.layer() == CanvasE::LANDSCAPE;
    const Rectangle box  = rectOf( panel );
    // A dark ground under the glass: in portrait the panel lies over the hand.
    m_ui.shadow( box, 22.0f, 22.0f, 0.35f, 8.0f );
    m_ui.fillRounded( box, 22.0f, Fade( theme::FeltDeep, 0.94f ), Fade( theme::FeltDark, 0.96f ) );
    m_ui.glass( box, 22.0f, GlassE::PLAIN );
    const float pad = wide ? 16.0f : 28.0f, inner = panel.m_w - 2.0f * pad, x = panel.m_x + pad;
    float       y   = panel.m_y + pad;
    m_ui.heading( m_ui.text( "free.ask_head" ), x, y, wide ? 16.0f : 20.0f, theme::GoldText );
    y += wide ? 28.0f : 34.0f;
    const std::string question = m_ui.text( f.m_askOwn ? "free.ask_own" : "free.ask_mine" );
    y += m_ui.drawWrapped( question, x, y, inner, wide ? 20.0f : 26.0f, theme::Cream, AlignE::LEFT, FontE::MEDIUM ) +
         14.0f;
    const float pillH = wide ? 50.0f : 68.0f;
    if ( f.m_askRight )
    {
        const bool right = *f.m_askRight;
        m_ui.chip( x, y, m_ui.text( right ? "free.ask_right" : "free.ask_wrong", { std::to_string( f.m_askValue ) } ),
                   right ? IconE::CHECK : IconE::ARROW_BACK_UP, right ? ChipE::MINT : ChipE::AMBER, AlignE::LEFT,
                   wide ? 40.0f : 52.0f );
        y += ( wide ? 40.0f : 52.0f ) + 20.0f;
        if ( m_now > f.m_askUntil ||
             m_ui.pill( { x, y, inner, pillH }, m_ui.text( "ui.continue" ), PillE::PRIMARY, IconE::PLAYER_PLAY ) )
        {
            f.m_asking = false;
            f.m_botAt  = m_now + 0.3;
        }
        return;
    }
    // The number typed so far, with a gold caret.
    const Rectangle field = { x, y, inner, wide ? 60.0f : 76.0f };
    DrawRectangleRounded( field, 0.4f, 12, Fade( theme::FeltDark, 0.8f ) );
    DrawRectangleRoundedLinesEx( field, 0.4f, 12, 1.0f, theme::Line );
    const float digits = wide ? 36.0f : 46.0f;
    const float tw     = m_ui.width( f.m_entry, digits, FontE::MEDIUM );
    m_ui.draw( f.m_entry, field.x + field.width * 0.5f, field.y + ( field.height - digits ) * 0.5f - 2.0f, digits,
               theme::Cream, AlignE::CENTRE, FontE::MEDIUM );
    if ( std::fmod( m_now, 1.0 ) < 0.6 )
        DrawRectangleRec( { field.x + field.width * 0.5f + tw * 0.5f + 4.0f, field.y + field.height * 0.22f, 3.0f,
                            field.height * 0.56f },
                          theme::Gold );
    y += field.height + 16.0f;
    // The keys: 1 to 9, then the rubber, 0 and OK; as large as the room allows.
    const float skipTop = panel.m_y + panel.m_h - pad - pillH;
    const float step    = std::min( wide ? 70.0f : 96.0f, ( skipTop - 10.0f - y ) / 4.0f );
    const float d       = std::min( wide ? 60.0f : 84.0f, step - 8.0f );
    const float gapX    = std::min( 24.0f, ( inner - 3.0f * d ) * 0.5f );
    const float left    = x + ( inner - 3.0f * d - 2.0f * gapX ) * 0.5f;
    bool        done    = false;
    for ( int i = 0; i < 12; ++i )
    {
        const Vector2 c = { left + d * 0.5f + ( i % 3 ) * ( d + gapX ), y + d * 0.5f + ( i / 3 ) * step };
        if ( i == 9 )
        {
            if ( m_ui.numberKey( c, "", IconE::BACKSPACE, false, d, !f.m_entry.empty() ) )
                f.m_entry.pop_back();
        }
        else if ( i == 11 )
        {
            if ( !f.m_entry.empty() )
                m_ui.markPrimary();
            done = m_ui.numberKey( c, "", IconE::CHECK, true, d, !f.m_entry.empty() );
        }
        else
        {
            const std::string key = std::to_string( i == 10 ? 0 : i + 1 );
            if ( m_ui.numberKey( c, key, IconE::NONE, false, d ) && f.m_entry.size() < 3 )
                f.m_entry += key;
        }
    }
    // The keyboard: digits, the rubber (and X on the gamepad); Enter taps OK, the main action here.
    for ( const char c : m_ui.typed() )
        if ( c >= '0' && c <= '9' && f.m_entry.size() < 3 )
            f.m_entry += c;
    if ( ( m_ui.key( KEY_BACKSPACE ) || m_ui.padPressed( PadE::X ) ) && !f.m_entry.empty() )
        f.m_entry.pop_back();
    if ( m_ui.pill( { x, skipTop, inner, pillH }, m_ui.text( "free.ask_skip" ), PillE::SECONDARY ) )
    {
        f.m_asking = false;
        return;
    }
    if ( fast() )
    {
        f.m_entry = std::to_string( f.m_askValue );
        done      = true;
    }
    else if ( m_options.m_autoplay && m_now > m_autoAt )
    {
        // A video: the number is typed, a moment later it is confirmed.
        if ( f.m_entry != std::to_string( f.m_askValue ) )
        {
            f.m_entry = std::to_string( f.m_askValue );
            m_autoAt  = m_now + 1.4;
        }
        else
            done = true;
    }
    if ( !done )
        return;
    const bool right = std::atoi( f.m_entry.c_str() ) == f.m_askValue;
    f.m_askRight     = right;
    f.m_askUntil     = m_now + ( fast() ? 0.0 : right ? 1.2 : 3.0 );
    ++f.m_asked;
    f.m_askedRight += right ? 1 : 0;
    std::array<int, 4> &day = m_progress.m_countDays[ today() ];
    ++day[ 2 ];
    day[ 3 ] += right ? 1 : 0;
}

void App::freeFinish()
{
    FreeT       &f = m_free;
    doko::Round &r = f.m_round;
    if ( !r.m_written && r.m_practice )
    {
        // A practice position counts nowhere.
        r.finish();
        saveRound();
    }
    if ( !r.m_written )
    {
        r.finish();
        trainer::queueReview( m_progress, r.save() );
        trainer::countGame( m_progress, *r.m_game, r.m_level, r.m_undos, r.m_tips );
        trainer::countCharacters( m_progress, *r.m_game,
                                  { -1, r.characterAt( 1 ), r.characterAt( 2 ), r.characterAt( 3 ) } );
        trainer::GameStatsT &s = m_progress.m_gameStats[ trainer::rulesKey( r.m_game->rules(), r.m_level ) ];
        s.m_asked += f.m_asked;
        s.m_askedRight += f.m_askedRight;
        // The Spickzettel was open in this game (freeCrib() noted its deal).
        const auto crib = m_progress.m_choices.find( "free.cribGame" );
        s.m_crib += crib != m_progress.m_choices.end() && crib->second == std::to_string( r.m_seed ) ? 1 : 0;
        f.m_asked = f.m_askedRight = 0;
        if ( r.roundOver() )
        {
            int place = 1;
            for ( int p = 1; p < doko::PlayerCount; ++p )
                place += r.m_totals[ p ] > r.m_totals[ 0 ] ? 1 : 0;
            m_progress.m_tournaments.push_back( { today(), r.m_level, r.m_totals[ 0 ], place } );
        }
        save();
        saveRound();
    }
    f.m_step = 2;
}

std::string App::freeKind() const
{
    const doko::Round &r = m_free.m_round;
    const doko::Game  &g = *r.m_game;
    if ( r.m_setup.m_kind == doko::ReserveE::SOLO )
        return m_ui.text( r.m_setup.m_duty ? "free.duty_of" : "ui.solo", { seatName( r.m_setup.m_soloist ) } ) + ": " +
               m_ui.text( soloKey( r.m_setup.m_type ) );
    if ( g.contract() == doko::ContractE::POVERTY )
        return m_ui.text( "free.poverty.kind", { seatName( g.poverty().m_poor ), seatName( g.poverty().m_taker ) } ) +
               ", " + trumpsBack( g );
    if ( g.contract() == doko::ContractE::WEDDING )
        return m_ui.text( "free.wedding" );
    if ( g.contract() == doko::ContractE::SILENT_WEDDING )
        return m_ui.text( "free.wedding_silent" );
    return m_ui.text( "free.normal" );
}

std::string App::freeText() const
{
    const doko::Round &r = m_free.m_round;
    const doko::Game  &g = *r.m_game;
    auto seat = [&]( int p ) { return seatName( p ); };
    std::ostringstream out;
    out << "DokoCount – " << ( r.m_tournament ? m_ui.text( "free.tournament_game", { std::to_string( r.m_games ),
                                                                                     std::to_string( doko::TournamentGames ) } )
                                              : m_ui.text( "free.games", { std::to_string( r.m_games ) } ) )
        << "\n";
    out << m_ui.text( "text.rules" ) << ": " << rulesLine( g.rules() ) << "\n";
    out << m_ui.text( "free.level", { m_ui.text( "level." + std::to_string( r.m_level ) ) } ) << "\n";
    out << m_ui.text( "text.dealer" ) << ": " << seat( r.m_dealer ) << "\n";
    out << m_ui.text( "text.game" ) << ": " << freeKind() << "\n\n" << m_ui.text( "text.hands" ) << ":\n";
    for ( int p = 0; p < doko::PlayerCount; ++p )
    {
        out << "  " << seat( p ) << " (" << m_ui.text( "party." + std::to_string( static_cast<int>( g.partyOf( p ) ) ) )
            << "): ";
        for ( size_t i = 0; i < g.dealt( p ).size(); ++i )
            out << ( i ? ", " : "" ) << cardName( g.dealt( p )[ i ] );
        out << "\n";
    }
    if ( const doko::PovertyT &x = g.poverty(); x.m_poor >= 0 && !x.m_given.empty() )
    {
        auto list = [&]( const std::vector<doko::Card> &cards )
        {
            std::string s;
            for ( const doko::Card &c : cards )
                s += ( s.empty() ? "" : ", " ) + cardName( c );
            return s;
        };
        out << "\n" << m_ui.text( "text.poverty", { seat( x.m_poor ), list( x.m_given ), seat( x.m_taker ),
                                                    list( x.m_back ) } )
            << "\n";
    }
    if ( !g.callEvents().empty() )
    {
        out << "\n" << m_ui.text( "text.calls" ) << ":\n";
        for ( const doko::CallEventT &c : g.callEvents() )
            out << "  " << seat( c.m_player ) << ": " << doko::callName( c.m_level, c.m_party ) << " ("
                << m_ui.text( "text.trick", { std::to_string( c.m_trick + 1 ) } ) << ")\n";
    }
    out << "\n" << m_ui.text( "text.tricks" ) << ":\n";
    for ( size_t t = 0; t < g.tricks().size(); ++t )
    {
        const doko::TrickT &trick = g.tricks()[ t ];
        out << "  " << ( t + 1 ) << ". ";
        for ( int i = 0; i < doko::PlayerCount; ++i )
            out << ( i ? " · " : "" ) << seat( trick.playerAt( i ) ) << " " << cardName( trick.m_cards[ i ] );
        out << "  → " << seat( trick.m_winner ) << " (" << trick.points() << ")\n";
    }
    const doko::ScoreT score = g.score();
    out << "\n" << m_ui.text( "free.points", { std::to_string( score.m_points[ 0 ] ), std::to_string( score.m_points[ 1 ] ) } )
        << "\n";
    for ( const doko::ScoreLineT &line : score.m_lines )
        out << "  " << m_ui.text( "line." + line.m_what ) << " ("
            << m_ui.text( "party." + std::to_string( static_cast<int>( line.m_party ) ) ) << ") +" << line.m_points << "\n";
    out << m_ui.text( "free.you", { std::to_string( score.m_playerScores[ 0 ] ) } ) << "\n";
    return out.str();
}

void App::freeResult()
{
    FreeT              &f     = m_free;
    doko::Round        &r     = f.m_round;
    const doko::Game   &g     = *r.m_game;
    const doko::ScoreT  score = g.score();
    const ResultLayoutT l     = resultLayout( m_ui.fit() );
    const bool          wide  = l.m_wide;
    if ( f.m_resultAt < 0.0 )
    {
        f.m_resultAt = m_now;
        freeSounds();
        if ( m_options.m_autoplay && m_options.m_screen == "freedeal" )
            m_autoAt = m_now + 3.0; // the picture of the result: the autoplay waits a while
        else if ( m_options.m_autoplay && !fast() )
            m_autoAt = m_now + 9.0; // a video: time to read the result
    }
    // The Augen bar fills in a moment (at once in the autoplay).
    const float rise = static_cast<float>( std::clamp( ( m_now - f.m_resultAt ) / 0.8, 0.0, 1.0 ) );
    const float fill = fast() ? 1.0f : 1.0f - std::pow( 1.0f - rise, 3.0f );

    // The head: who has won, the kind of game and its number.
    const std::string who = score.m_winner
                                ? m_ui.text( "party." + std::to_string( static_cast<int>( *score.m_winner ) ) )
                                : m_ui.text( "free.nobody" );
    std::string line = freeKind();
    if ( r.m_practice )
        line += " · " + m_ui.text( r.m_other.m_set ? "share.kind" : "free.practice" );
    else
        line += " · " + ( r.m_tournament
                              ? m_ui.text( "free.tournament_game",
                                           { std::to_string( r.m_games ), std::to_string( doko::TournamentGames ) } )
                              : m_ui.text( "free.games", { std::to_string( r.m_games ) } ) );
    if ( freeHead( l.m_back, l.m_title, m_ui.text( "free.won", { who } ), true, line,
                   r.m_practice ? theme::GoldText : theme::Soft ) )
        return;

    // The Augen: Re gold from the left, Kontra blue from the right, the marks at 30, 60, 90 for each side and 120.
    {
        m_ui.glass( rectOf( l.m_augen ) );
        const float pad = 22.0f, x0 = l.m_augen.m_x + pad, x1 = l.m_augen.m_x + l.m_augen.m_w - pad;
        const float y0  = l.m_augen.m_y + 16.0f;
        const float top = y0 + 50.0f, height = 32.0f, per = ( x1 - x0 ) / 240.0f;
        const int   re = score.m_points[ 0 ], kontra = score.m_points[ 1 ];
        const std::string reNow     = std::to_string( static_cast<int>( re * fill + 0.5f ) );
        const std::string kontraNow = std::to_string( static_cast<int>( kontra * fill + 0.5f ) );
        const float big = wide ? 28.0f : 30.0f;
        m_ui.draw( m_ui.text( "party.0" ) + " " + reNow, x0, y0, big, theme::Gold, AlignE::LEFT, FontE::SEMIBOLD );
        m_ui.draw( kontraNow + " " + m_ui.text( "party.1" ), x1, y0, big, theme::Kontra, AlignE::RIGHT,
                   FontE::SEMIBOLD );
        m_ui.draw( m_ui.text( "free.augen" ), ( x0 + x1 ) * 0.5f, y0 + 8.0f, wide ? 18.0f : 20.0f, theme::Soft,
                   AlignE::CENTRE );
        DrawRectangleRounded( { x0, top, x1 - x0, height }, 0.5f, 12, theme::Track );
        const float reW = re * per * fill, kontraW = kontra * per * fill;
        if ( reW > 1.0f )
            m_ui.fillRounded( { x0, top, reW, height }, std::min( 10.0f, reW * 0.5f ), theme::GoldLight, theme::Gold );
        if ( kontraW > 1.0f )
            m_ui.fillRounded( { x1 - kontraW, top, kontraW, height }, std::min( 10.0f, kontraW * 0.5f ),
                              ColorBrightness( theme::Kontra, 0.12f ), theme::Kontra );
        const int   marks[]  = { 30, 60, 90, 120, 150, 180, 210 };
        const char *labels[] = { "30", "60", "90", "120 | 121", "90", "60", "30" };
        for ( int i = 0; i < 7; ++i )
        {
            const float x    = x0 + marks[ i ] * per;
            const bool  half = marks[ i ] == 120;
            DrawRectangleRec( { x - ( half ? 1.5f : 0.75f ), top - ( half ? 8.0f : 0.0f ), half ? 3.0f : 1.5f,
                                height + ( half ? 16.0f : 4.0f ) },
                              half ? theme::Gold : Fade( theme::Cream, 0.5f ) );
            m_ui.draw( labels[ i ], x, top + height + 10.0f, wide ? 16.0f : 18.0f, half ? theme::GoldText : theme::Soft,
                       AlignE::CENTRE, half ? FontE::SEMIBOLD : FontE::TEXT );
        }
        m_ui.draw( m_ui.text( "free.tricks_of",
                              { std::to_string( score.m_tricks[ 0 ] ), std::to_string( score.m_tricks[ 1 ] ) } ),
                   ( x0 + x1 ) * 0.5f, top + height + 36.0f, wide ? 17.0f : 20.0f, theme::Soft, AlignE::CENTRE );
    }

    // The scoring: each item as a row (the same items together), then the game's value and a solo's factor.
    {
        std::vector<RowT> rows;
        for ( const doko::ScoreLineT &item : score.m_lines )
        {
            auto same = std::find_if( rows.begin(), rows.end(), [&]( const RowT &row )
                                      { return row.m_what == item.m_what && row.m_party == item.m_party; } );
            if ( same == rows.end() )
                rows.push_back( { item.m_what, item.m_party, item.m_points, 1 } );
            else
            {
                same->m_points += item.m_points;
                ++same->m_count;
            }
        }
        const RectT box    = l.m_scoring;
        const float x0     = box.m_x + 22.0f, x1 = box.m_x + box.m_w - 22.0f;
        const float top    = m_ui.panel( rectOf( box ), m_ui.text( "free.scoring" ) );
        const float foot   = box.m_y + box.m_h - 14.0f - ( score.m_solo ? 60.0f : 38.0f );
        const float rowH   = rows.empty() ? 30.0f : std::clamp( ( foot - top ) / rows.size(), 22.0f, 36.0f );
        const float size   = std::min( wide ? 19.0f : 24.0f, rowH - 8.0f );
        float       y      = top;
        for ( const RowT &row : rows )
        {
            if ( y + rowH > foot + 0.5f )
                break;
            const bool        isRe = row.m_party == doko::PartyE::RE;
            const std::string what =
                m_ui.text( "line." + row.m_what ) + ( row.m_count > 1 ? " ×" + std::to_string( row.m_count ) : "" );
            m_ui.draw( what, x0, y + ( rowH - size ) * 0.5f - 2.0f, size, theme::Cream );
            // The party as a small chip in its colour, the points at the right.
            const std::string party = m_ui.text( "party." + std::to_string( static_cast<int>( row.m_party ) ) );
            const float       chipH = std::min( 30.0f, rowH - 4.0f );
            m_ui.chip( x1 - 70.0f, y + ( rowH - chipH ) * 0.5f - 2.0f, party, IconE::NONE,
                       isRe ? ChipE::GOLDEN : ChipE::NEUTRAL, AlignE::RIGHT, chipH );
            m_ui.draw( "+" + std::to_string( row.m_points ), x1, y + ( rowH - size ) * 0.5f - 2.0f, size,
                       isRe ? theme::GoldText : theme::Kontra, AlignE::RIGHT, FontE::SEMIBOLD );
            y += rowH;
        }
        if ( rows.empty() )
            m_ui.draw( m_ui.text( "free.no_points" ), x0, y, size, theme::Soft );
        // The value: Re's items minus Kontra's.
        const float sum = foot + 4.0f;
        DrawRectangleRec( { x0, sum, x1 - x0, 1.0f }, theme::Line );
        const int   value = std::abs( score.m_value );
        std::string text  = std::to_string( value );
        if ( score.m_value != 0 )
            text = m_ui.text( "free.value_for", { text, m_ui.text( score.m_value > 0 ? "party.0" : "party.1" ) } );
        m_ui.draw( m_ui.text( "free.value" ), x0, sum + 8.0f, wide ? 22.0f : 24.0f, theme::Cream, AlignE::LEFT,
                   FontE::SEMIBOLD );
        m_ui.draw( text, x1, sum + 8.0f, wide ? 22.0f : 24.0f, theme::TitleGold, AlignE::RIGHT, FontE::SEMIBOLD );
        if ( score.m_solo )
            m_ui.draw( m_ui.text( "free.solo_factor" ), x0, sum + 38.0f, m_ui.fitted( m_ui.text( "free.solo_factor" ),
                                                                                      17.0f, x1 - x0 ),
                       theme::Soft );
    }

    // The players: their medallions, what the game brings each, and the list.
    {
        const bool  list    = !r.m_practice;
        std::string heading = m_ui.text( "free.this_game" );
        if ( list )
            heading = m_ui.text( r.m_tournament ? "free.list_tournament"
                                 : r.m_games == 1 ? "free.list_one"
                                                  : "free.list",
                                 { std::to_string( r.m_games ), std::to_string( doko::TournamentGames ) } );
        const RectT box = l.m_list;
        const float top = m_ui.panel( rectOf( box ), heading );
        // The note at the foot: a practice position, the tournament's end, the mark of a Pflichtsolo.
        std::string note;
        Color       noteInk = theme::Soft;
        if ( !list )
        {
            note    = m_ui.text( "free.practice_note" );
            noteInk = theme::GoldText;
            if ( r.m_other.m_set )
            {
                // A shared game: how it went for the other beside the own result.
                auto side = [&]( doko::PartyE party, int augen, int points )
                {
                    return m_ui.text( "share.side", { m_ui.text( "party." + std::to_string( static_cast<int>( party ) ) ),
                                                      std::to_string( augen ),
                                                      ( points > 0 ? "+" : "" ) + std::to_string( points ) } );
                };
                const doko::PartyE own = g.partyOf( 0 );
                note = m_ui.text( "share.compare",
                                  { side( r.m_other.m_party, r.m_other.m_augen, r.m_other.m_points ),
                                    side( own, g.pointsOf( own ), score.m_playerScores[ 0 ] ) } );
            }
        }
        else if ( r.roundOver() )
        {
            int place = 1;
            for ( int p = 1; p < doko::PlayerCount; ++p )
                place += r.m_totals[ p ] > r.m_totals[ 0 ] ? 1 : 0;
            note    = m_ui.text( "free.round_over", { std::to_string( place ), std::to_string( r.m_totals[ 0 ] ) } );
            noteInk = theme::GoldText;
        }
        else if ( r.dutyOn() )
            note = m_ui.text( "free.duty_mark" );
        const float noteSize = wide ? 17.0f : 19.0f, inner = box.m_w - 44.0f;
        const float noteH    = note.empty() ? 0.0f : m_ui.measureWrapped( note, inner, noteSize ) + 12.0f;
        const float bottom   = box.m_y + box.m_h - 14.0f - noteH;
        if ( !note.empty() )
            m_ui.drawWrapped( note, box.m_x + 22.0f, bottom + 6.0f, inner, noteSize, noteInk );
        for ( int p = 0; p < doko::PlayerCount; ++p )
        {
            const int         points = score.m_playerScores[ p ];
            const bool        isRe   = g.partyOf( p ) == doko::PartyE::RE;
            const std::string gain   = ( points > 0 ? "+" : "" ) + std::to_string( points );
            const Color       tone   = points > 0 ? theme::Mint : points < 0 ? theme::Amber : theme::Soft;
            const std::string total  = list ? m_ui.text( "free.list_points", { std::to_string( r.m_totals[ p ] ) } ) +
                                                 ( r.dutyOn() && r.m_soloDone[ p ] ? " (P)" : "" )
                                            : std::string();
            if ( wide )
            {
                // A row each: the medallion, the name and the party, the points and the list at the right.
                const float   rowH = ( bottom - top ) / doko::PlayerCount;
                const float   y    = top + p * rowH;
                const Vector2 c    = { box.m_x + 50.0f, y + rowH * 0.5f };
                const float   rad  = std::min( 28.0f, rowH * 0.36f );
                if ( p > 0 )
                    DrawRectangleRec( { box.m_x + 22.0f, y, box.m_w - 44.0f, 1.0f }, theme::Line );
                freeMedal( c, p, rad, points > 0 ? 0.7f : 0.0f );
                m_ui.draw( seatName( p ), c.x + rad + 18.0f, c.y - 24.0f, 21.0f, theme::Cream, AlignE::LEFT,
                           FontE::SEMIBOLD );
                m_ui.draw( m_ui.text( isRe ? "party.0" : "party.1" ), c.x + rad + 18.0f, c.y + 2.0f, 17.0f,
                           isRe ? theme::GoldText : theme::Kontra, AlignE::LEFT, FontE::MEDIUM );
                const float right = box.m_x + box.m_w - 24.0f;
                m_ui.draw( gain, right, c.y - ( total.empty() ? 16.0f : 26.0f ), 30.0f, tone, AlignE::RIGHT,
                           FontE::SEMIBOLD );
                if ( !total.empty() )
                    m_ui.draw( total, right, c.y + 8.0f, 17.0f, theme::Soft, AlignE::RIGHT );
            }
            else
            {
                const float   colW = box.m_w / doko::PlayerCount;
                const float   cx   = box.m_x + colW * ( p + 0.5f );
                const Vector2 c    = { cx, top + 40.0f };
                freeMedal( c, p, 30.0f, points > 0 ? 0.7f : 0.0f );
                m_ui.draw( seatName( p ), cx, c.y + 38.0f, 22.0f, theme::Cream, AlignE::CENTRE, FontE::SEMIBOLD );
                m_ui.draw( m_ui.text( isRe ? "party.0" : "party.1" ), cx, c.y + 66.0f, 19.0f,
                           isRe ? theme::GoldText : theme::Kontra, AlignE::CENTRE, FontE::MEDIUM );
                m_ui.draw( gain, cx, c.y + 92.0f, 34.0f, tone, AlignE::CENTRE, FontE::SEMIBOLD );
                if ( !total.empty() )
                    m_ui.draw( total, cx, c.y + 134.0f, 20.0f, theme::Soft, AlignE::CENTRE );
            }
        }
    }

    // The actions: the next game as the main action, the rest as glass pills.
    const RectT a = l.m_actions;
    std::vector<Rectangle> boxes;
    const bool  shared   = r.m_practice && r.m_other.m_set;
    const bool  sharable = trainer::sharedGame( r ).has_value();
    const int   count    = shared ? 4 : r.m_practice ? 3 : 6;
    if ( wide )
    {
        const float h = 56.0f, gap = 12.0f;
        for ( int i = 0; i < count; ++i )
            boxes.push_back( { a.m_x, a.m_y + i * ( h + gap ), a.m_w, h } );
    }
    else
    {
        const float h = 68.0f, gap = 12.0f, half = ( a.m_w - gap ) * 0.5f;
        boxes.push_back( { a.m_x, a.m_y, a.m_w, h + 6.0f } );
        // Two in the first row, the rest (one to three) in the second.
        const float y1 = a.m_y + h + 6.0f + gap;
        for ( int i = 1; i < std::min( count, 3 ); ++i )
            boxes.push_back( { a.m_x + ( i - 1 ) * ( half + gap ), y1, half, h } );
        const int   rest  = count - 3;
        const float third = rest > 0 ? ( a.m_w - ( rest - 1 ) * gap ) / rest : 0.0f;
        for ( int i = 0; i < rest; ++i )
            boxes.push_back( { a.m_x + i * ( third + gap ), y1 + h + gap, third, h } );
    }
    freeHints( l.m_hint, false );
    if ( r.m_practice )
    {
        // On with a new game of the round set aside, back to the review it came from, or home.
        m_ui.preferFocus();
        if ( m_ui.pill( boxes[ 0 ], m_ui.text( "free.new_game" ), PillE::PRIMARY, IconE::PLAYER_PLAY ) ||
             ( m_options.m_autoplay && m_options.m_screen != "freepractice" && m_options.m_screen != "codeplay" &&
               m_now > m_autoAt ) )
        {
            m_autoAt = m_now + pause( 0.05, 0.5 );
            endPractice();
            if ( m_free.m_step == 2 )
                dealFreeGame();
            return;
        }
        if ( shared )
        {
            // Its own review, the own result sent back, home.
            if ( m_ui.pill( boxes[ 1 ], m_ui.text( "review.open" ), PillE::SECONDARY, IconE::TARGET_ARROW ) )
            {
                openReview( g, ScreenE::FREE, &r );
                return;
            }
            if ( m_ui.pill( boxes[ 2 ], m_ui.text( "share.back" ), PillE::SECONDARY, IconE::USERS, sharable ) )
                shareGame( r );
            if ( m_ui.pill( boxes[ 3 ], m_ui.text( "ui.back" ), PillE::SECONDARY, IconE::CHEVRON_LEFT ) )
                m_screen = ScreenE::HOME;
            return;
        }
        if ( m_ui.pill( boxes[ 1 ], m_ui.text( "review.back_to" ), PillE::SECONDARY, IconE::TARGET_ARROW ) )
        {
            endPractice();
            if ( m_reviewGame && m_review )
                m_screen = ScreenE::REVIEW;
            else if ( m_free.m_round.m_game && m_free.m_round.m_game->isOver() )
                openReview( *m_free.m_round.m_game, ScreenE::FREE, &m_free.m_round );
            return;
        }
        if ( m_ui.pill( boxes[ 2 ], m_ui.text( "ui.back" ), PillE::SECONDARY, IconE::CHEVRON_LEFT ) )
            m_screen = ScreenE::HOME;
        return;
    }
    m_ui.preferFocus();
    if ( m_ui.pill( boxes[ 0 ], m_ui.text( r.roundOver() ? "free.new_round" : "free.next" ), PillE::PRIMARY,
                    IconE::PLAYER_PLAY ) ||
         tableKey( m_ui.key( KEY_N ) ? KEY_N : 0 ) == TableKeyE::NEXT ||
         ( m_options.m_autoplay && m_now > m_autoAt &&
           !( m_options.m_screen.rfind( "free", 0 ) == 0 && m_options.m_screen != "free" &&
              m_options.m_screen != "freedeal" && m_options.m_screen != "freetip" &&
              m_options.m_screen != "freeaids" ) ) )
    {
        m_autoAt = m_now + pause( 0.05, 0.5 );
        dealFreeGame();
        return;
    }
    if ( m_ui.pill( boxes[ 1 ], m_ui.text( "review.open" ), PillE::SECONDARY, IconE::TARGET_ARROW ) ||
         ( m_options.m_autoplay && m_options.m_screen.rfind( "free", 0 ) == 0 && m_options.m_screen != "free" &&
           m_options.m_screen != "freedeal" && m_options.m_screen != "freetip" && m_options.m_screen != "freeaids" &&
           m_now > m_autoAt ) )
    {
        m_autoAt = m_now + pause( 0.05, 0.5 );
        openReview( g, ScreenE::FREE, &r );
        return;
    }
    if ( m_ui.pill( boxes[ 2 ], m_ui.text( "share.open" ), PillE::SECONDARY, IconE::USERS, sharable ) )
        shareGame( r );
    if ( m_ui.pill( boxes[ 3 ], m_ui.text( "free.text" ), PillE::SECONDARY, IconE::DOWNLOAD ) )
    {
        const std::string text = freeText();
        char              stamp[ 32 ];
        const std::time_t now = std::time( nullptr );
        std::strftime( stamp, sizeof( stamp ), "%Y%m%d-%H%M%S", std::localtime( &now ) );
        const std::string path = exportFolder() + "/DokoCount-Spiel-" + stamp + ".txt";
        std::ofstream     out( path, std::ios::binary | std::ios::trunc );
        out << text;
#if !defined( __ANDROID__ )
        if ( !m_options.automatic() ) // an automatic run leaves the user's clipboard alone
            SetClipboardText( text.c_str() );
#endif
        m_toast      = m_ui.text( out ? "free.text_saved" : "free.text_failed", { path } );
        m_toastUntil = m_now + 3.0;
    }
    if ( m_ui.pill( boxes[ 4 ], m_ui.text( "stats.open" ), PillE::SECONDARY, IconE::CHART_LINE ) )
    {
        goArea( AreaE::STATS );
        m_statsBack = ScreenE::FREE; // its back button and B lead back here
    }
    if ( m_ui.pill( boxes[ 5 ], m_ui.text( "ui.back" ), PillE::SECONDARY, IconE::CHEVRON_LEFT ) )
        m_screen = ScreenE::HOME;
}

void App::openReview( const doko::Game &game, ScreenE back, const doko::Round *round )
{
    m_reviewGame = game;
    m_review.reset();
    m_reviewBack  = back;
    m_reviewPick  = -1;
    m_reviewTrick = 0;
    m_reviewWhy   = -1;
    m_reviewPlayed.reset();
    if ( m_options.m_autoplay && !fast() )
        m_autoAt = m_now + 5.0; // a video: the list is looked at before the first moment opens
    m_reviewRound.reset();
    m_reviewQueued.clear();
    if ( round )
    {
        m_reviewRound  = *round;
        m_reviewQueued = round->save();
    }
    m_screen = ScreenE::REVIEW;
}

std::string App::whyLine( const trainer::ExplainT &why ) const
{
    return m_ui.text( why.m_key, { cardName( why.m_best ), cardName( why.m_next ), std::to_string( why.m_percent ),
                                   m_ui.text( "suit." + std::to_string( why.m_suit ) ) } );
}

std::string App::reviewReason( const trainer::ReviewMoveT &move ) const
{
    if ( trainer::hasPrinciple( move.m_why ) )
        return whyLine( move.m_why );
    return move.m_reason.empty() ? std::string() : m_ui.text( move.m_reason );
}

void App::reviewQueued()
{
    std::vector<std::string> &pending = m_progress.m_profilePending;
    if ( pending.empty() )
        return;
    doko::Round round;
    if ( round.load( pending.front() ) && round.m_game && round.m_game->isOver() )
    {
        const trainer::GameReviewT review = trainer::reviewGame( *round.m_game, 0, 60, 4242 );
        trainer::addReview( m_progress, review );
        trainer::storeMistakes( m_progress.m_mistakes, review, pending.front(), today() );
    }
    pending.erase( pending.begin() );
    save();
}

void App::startPractice( const trainer::ReviewMoveT &move )
{
    FreeT &f = m_free;
    if ( !m_reviewRound )
        return;
    doko::Round practice = *m_reviewRound;
    if ( !practice.practiceFrom( move.m_card ) )
        return;
    if ( !f.m_original && !f.m_round.m_practice )
    {
        // The running round is set aside, also in a file, so that it survives the app being closed.
        f.m_original = f.m_round;
        std::ofstream out( originalPath(), std::ios::binary | std::ios::trunc );
        out << f.m_round.save();
    }
    f.m_round = practice;
    f.m_step  = 1;
    f.m_botAt = m_now + 0.6;
    f.m_last.reset();
    f.m_tip.reset();
    f.m_asking = false;
    f.m_askAfter.clear();
    f.m_asked = f.m_askedRight = 0;
    f.m_resultAt               = -1.0;
    m_autoAt                   = m_now + 0.05;
    saveRound();
    m_screen = ScreenE::FREE;
}

void App::endPractice()
{
    FreeT &f = m_free;
    if ( f.m_original )
    {
        f.m_round = *f.m_original;
        f.m_original.reset();
    }
    else if ( f.m_round.m_practice )
    {
        // The round set aside is lost: go on from this one, its list is the old one.
        f.m_round.m_practice = false;
        f.m_round.m_written  = true;
    }
    std::remove( originalPath().c_str() );
    saveRound();
    freeResume();
}

} // namespace app
