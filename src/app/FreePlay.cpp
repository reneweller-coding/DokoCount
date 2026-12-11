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

/** The time a bot's move may take on this device, in milliseconds (the strong bot draws fewer samples above it). */
constexpr double BotBudgetMs = 400.0;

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

void App::startFreeGame()
{
    FreeT &f = m_free;
    m_screen = ScreenE::FREE;
    // Continue where the round was left: the reservation, the game, or its result.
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
    f.m_round.deal( m_progress.m_rules, m_options.m_autoplay ? f.m_round.m_games * 7919 + 13 : seed );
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
    else if ( m_options.m_autoplay && !fast() )
        m_autoAt = m_now + 4.5; // a video: the deal, then a look at the hand
    saveRound();
}

void App::beginFreeGame( doko::ReserveE reserve, doko::GameTypeE type )
{
    FreeT &f = m_free;
    f.m_round.begin( reserve, type, f.m_round.m_seed * 7 + 1 );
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
           m_ui.text( rules.m_specialPoints ? "stats.special" : "stats.no_special" );
}

void App::freePlay()
{
    FreeT       &f = m_free;
    doko::Round &r = f.m_round;
    DrawRectangle( 0, 0, static_cast<int>( CanvasW ), 96, ColorBrightness( m_ui.felt(), -0.25f ) );
    if ( m_ui.button( { 16.0f, 16.0f, 64.0f, 64.0f }, "<", 40.0f ) )
    {
        saveRound();
        m_screen = ScreenE::HOME;
        return;
    }
    m_ui.draw( m_ui.text( "free.title" ), 100.0f, 14.0f, 36.0f, colours::Light );
    // The game's number; on the result the game just written down.
    const std::string number = std::to_string( r.m_games + ( f.m_step == 2 && r.m_written ? 0 : 1 ) );
    std::string       line   = r.m_tournament ? m_ui.text( "free.tournament_game",
                                                           { number, std::to_string( doko::TournamentGames ) } )
                                              : m_ui.text( "free.games", { number } );
    line += " · " + m_ui.text( "free.rating", { std::to_string( static_cast<int>( m_progress.m_rating + 0.5 ) ) } );
    if ( r.m_practice )
        line = m_ui.text( "free.practice" );
    m_ui.draw( line, 100.0f, 56.0f, 24.0f, r.m_practice ? colours::Gold : colours::Soft );
    if ( f.m_step == 0 )
    {
        freeReserve();
        return;
    }
    if ( f.m_step == 1 )
    {
        freeTable();
        return;
    }
    freeResult();
}

void App::freeReserve()
{
    FreeT           &f       = m_free;
    doko::Round     &r       = f.m_round;
    const auto      &hand    = r.m_hands[ 0 ];
    const doko::Card queen   = { doko::SuitE::CLUBS, doko::RankE::QUEEN };
    const bool       wedding = std::count( hand.begin(), hand.end(), queen ) == 2;
    const int        shown   = r.presented();
    const bool       fresh   = r.m_games == 0;
    const bool       dealing = f.m_dealAt >= 0.0;
    // While the cards are dealt, only the table and the deal: a tap ends it.
    if ( !dealing && m_ui.button( { 40.0f, 110.0f, 310.0f, 64.0f },
                                  m_ui.text( "free.level", { m_ui.text( "level." + std::to_string( r.m_level ) ) } ),
                                  26.0f, !r.m_tournament || fresh ) )
    {
        r.m_level                            = ( r.m_level + 1 ) % doko::LevelCount;
        m_progress.m_choices[ "free.level" ] = std::to_string( r.m_level );
        save();
        saveRound();
    }
    if ( !dealing && m_ui.button( { 370.0f, 110.0f, 310.0f, 64.0f },
                                  m_ui.text( r.m_tournament ? "free.mode_tournament" : "free.mode_free" ), 26.0f ) )
    {
        // A new list either way.
        const int  level      = r.m_level;
        const bool tournament = !r.m_tournament;
        r                     = doko::Round();
        r.m_level             = level;
        r.m_tournament        = tournament;
        r.m_dealer            = 3;
        r.castFrom( m_options.m_autoplay ? 7 : static_cast<std::uint64_t>( std::time( nullptr ) ) + m_seed++ );
        dealFreeGame();
        m_toast      = m_ui.text( "free.new_list" );
        m_toastUntil = m_now + 1.5;
        return;
    }

    // Who sits at the table, how they play, who deals; in a list the points so far and the Pflichtsoli still open.
    m_ui.panel( { 30.0f, 190.0f, CanvasW - 60.0f, 196.0f } );
    for ( int p = 1; p < doko::PlayerCount; ++p )
    {
        const Vector2     c  = reserveSeat( p );
        const std::string id = doko::character( r.characterAt( p ) ).m_id;
        freeMedal( c, p, 30.0f, 0.0f );
        if ( r.m_dealer == p )
            m_ui.draw( m_ui.text( "free.deals" ), c.x + 40.0f, c.y - 30.0f, 18.0f, colours::Gold );
        m_ui.draw( seatName( p ), c.x, c.y + 38.0f, 24.0f, colours::Light, AlignE::CENTRE );
        m_ui.drawWrapped( m_ui.text( "char." + id + ".about" ), c.x, c.y + 68.0f, 196.0f, 18.0f, colours::Soft,
                          AlignE::CENTRE );
        std::string tag;
        if ( r.m_games > 0 && !r.m_practice )
            tag = m_ui.text( "free.list_points", { std::to_string( r.m_totals[ p ] ) } );
        if ( r.m_tournament && r.owesSolo( p ) )
            tag += ( tag.empty() ? "" : " · " ) + m_ui.text( "free.duty_tag" );
        m_ui.draw( tag, c.x, c.y + 100.0f, 18.0f, colours::Gold, AlignE::CENTRE );
    }

    // The own hand, sorted as in a normal game: the trumps first. The deal lays it out first.
    std::string label = m_ui.text( "ui.hand" );
    if ( r.m_dealer == 0 )
        label += " · " + m_ui.text( "free.you_deal" );
    if ( r.m_games > 0 && !r.m_practice )
        label += " · " + m_ui.text( "free.list_points", { std::to_string( r.m_totals[ 0 ] ) } );
    if ( r.m_tournament && r.owesSolo( 0 ) )
        label += " · " + m_ui.text( "free.duty_tag" );
    m_ui.draw( label, CanvasW * 0.5f, 398.0f, 26.0f, colours::Light, AlignE::CENTRE );
    const float handY = 436.0f, handW = 110.0f;
    const Rectangle reserve = { 30.0f, 712.0f, CanvasW - 60.0f, 540.0f };
    if ( freeDeal( handY, handW ) )
    {
        m_ui.panel( reserve, m_ui.text( "free.reserve" ) );
        return;
    }
    const doko::Game normal( r.m_rules, r.m_hands, 0 );
    drawHand( hand, handY, handW, {}, {}, &normal );

    // The counting question's setting.
    const std::string mode  = m_progress.m_choices[ "free.ask" ];
    int               index = 0;
    for ( int i = 0; i < 3; ++i )
        index = mode == AskModes[ i ] ? i : index;
    if ( m_ui.button( { 40.0f, 624.0f, CanvasW - 80.0f, 60.0f },
                      m_ui.text( std::string( "free.ask." ) + AskModes[ index ] ), 24.0f ) )
    {
        m_progress.m_choices[ "free.ask" ] = AskModes[ ( index + 1 ) % 3 ];
        save();
    }

    // The reservation, below the cut of the split view: gesund, a wedding, or a solo.
    float y = m_ui.panel( reserve, m_ui.text( "free.reserve" ) ) + 6.0f;
    if ( r.m_tournament && shown < 0 )
    {
        std::string open;
        for ( int p = 0; p < doko::PlayerCount; ++p )
            if ( r.owesSolo( p ) )
                open += ( open.empty() ? "" : ", " ) + seatName( p );
        const std::string duty = m_ui.text( "free.duty_open", { open.empty() ? m_ui.text( "kladde.none" ) : open } );
        y += m_ui.drawWrapped( duty, 50.0f, y, CanvasW - 100.0f, 22.0f, colours::Soft ) + 10.0f;
    }
    if ( shown > 0 )
    {
        // TSR 4.1.9: a bot is forced to play its Pflichtsolo; no reservations.
        y += m_ui.drawWrapped( m_ui.text( "free.shown", { seatName( shown ) } ), 50.0f, y, CanvasW - 100.0f, 26.0f,
                               colours::Gold ) +
             16.0f;
        if ( m_ui.button( { 50.0f, y, CanvasW - 100.0f, 76.0f }, m_ui.text( "free.go" ), 30.0f, true, colours::Gold ) ||
             ( m_options.m_autoplay && m_now > m_autoAt ) )
            beginFreeGame( doko::ReserveE::HEALTHY, doko::GameTypeE::NORMAL );
        return;
    }
    if ( shown == 0 )
        y += m_ui.drawWrapped( m_ui.text( "free.shown_you" ), 50.0f, y, CanvasW - 100.0f, 26.0f, colours::Gold ) +
             10.0f;
    else
    {
        if ( m_ui.button( { 50.0f, y, 300.0f, 72.0f }, m_ui.text( wedding ? "free.wedding_announce" : "free.healthy" ),
                          30.0f, true, colours::Gold ) ||
             ( m_options.m_autoplay && m_now > m_autoAt ) )
        {
            m_autoAt = m_now + pause( 0.05, 0.5 );
            beginFreeGame( doko::ReserveE::HEALTHY, doko::GameTypeE::NORMAL );
            return;
        }
        if ( wedding && m_ui.button( { 370.0f, y, 300.0f, 72.0f }, m_ui.text( "free.wedding_silent" ), 30.0f ) )
        {
            beginFreeGame( doko::ReserveE::SILENT, doko::GameTypeE::NORMAL );
            return;
        }
        y += 88.0f;
    }
    const char *soloLine = !r.m_tournament ? "free.solo" : r.owesSolo( 0 ) ? "free.solo_duty" : "free.solo_lust";
    m_ui.draw( m_ui.text( soloLine ), 50.0f, y, 24.0f, colours::Soft );
    y += 34.0f;
    for ( int i = 0; i < 7; ++i )
        if ( m_ui.button( { 50.0f + ( i % 2 ) * 320.0f, y + ( i / 2 ) * 70.0f, 300.0f, 60.0f },
                          m_ui.text( SoloKeys[ i ] ), 26.0f ) ||
             ( shown == 0 && i == 0 && m_options.m_autoplay && m_now > m_autoAt ) )
        {
            beginFreeGame( doko::ReserveE::SOLO, Solos[ i ] );
            return;
        }
}

void App::freeBotMove()
{
    FreeT       &f = m_free;
    doko::Round &r = f.m_round;
    doko::Game  &g = *r.m_game;
    const std::uint64_t moment =
        r.m_seed * 977 + static_cast<std::uint64_t>( g.trickIndex() * 4 + g.current().m_played ) + r.m_moves.size();
    // The strong bot's samples: the level's number, fewer when this device is too slow for it.
    const int own     = doko::levelSamples( r.m_level );
    int       samples = 0;
    if ( own > 0 && f.m_msPerSample > 0.0 )
        samples = std::clamp( static_cast<int>( BotBudgetMs / f.m_msPerSample ), 6, own );
    const double start = GetTime();
    if ( g.toPlay() == 0 && ( m_options.m_screen == "freestelle" || m_options.m_screen == "freepractice" ||
                                 m_options.m_screen == "freelist" ) &&
         !r.m_practice )
        r.play( doko::levelCard( g, 0, moment ) ); // the autoplay as a beginner, so that the review finds something
    else if ( g.toPlay() == 0 )
        r.play( doko::strongCard( g, 10, moment ) ); // the autoplay
    else
        r.botStep( moment, samples );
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
        if ( g.trickIndex() == 0 && g.current().m_played == 0 && calls == 0 && !r.m_practice )
        {
            if ( r.m_setup.m_kind == doko::ReserveE::SOLO )
                bubble( r.m_setup.m_soloist, m_ui.text( "say.call", { m_ui.text( soloKey( r.m_setup.m_type ) ) } ),
                        "solo" );
            else if ( g.contract() == doko::ContractE::WEDDING )
                bubble( g.declarer(), m_ui.text( "say.wedding" ), "wedding" );
            if ( g.swinesLive() )
                bubble( g.swinesSeat(), m_ui.text( "say.swines" ), "pigs" );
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
    FreeT       &f = m_free;
    doko::Round &r = f.m_round;
    doko::Game  &g = *r.m_game;
    const doko::PartyView view( g, 0 );
    freeMotion();
    freeSay();
    // What kind of game, and the announcements so far.
    std::string calls;
    if ( r.m_setup.m_kind == doko::ReserveE::SOLO )
        calls = m_ui.text( r.m_setup.m_duty ? "free.duty_of" : "ui.solo",
                           { seatName( r.m_setup.m_soloist ) } ) +
                ": " + m_ui.text( soloKey( r.m_setup.m_type ) );
    else if ( g.contract() == doko::ContractE::WEDDING )
        calls = m_ui.text( "free.wedding" );
    for ( const doko::PartyE p : { doko::PartyE::RE, doko::PartyE::KONTRA } )
        if ( g.calls( p ) != doko::CallE::NONE )
            calls += ( calls.empty() ? "" : " · " ) + doko::callName( doko::CallE::PARTY, p ) +
                     ( g.calls( p ) > doko::CallE::PARTY ? ", " + doko::callName( g.calls( p ), p ) : "" );
    if ( g.swinesLive() )
        calls += ( calls.empty() ? "" : " · " ) + m_ui.text( "free.swines" );
    // Below the trick: above it sits the opposite player's medallion.
    if ( !calls.empty() )
        m_ui.draw( calls, CanvasW * 0.5f, 658.0f, 24.0f, colours::Gold, AlignE::CENTRE );

    const bool showingLast = f.m_last && m_now < f.m_lastUntil;
    if ( g.isOver() && !showingLast && !f.m_asking )
    {
        freeFinish();
        return;
    }

    // A trick gliding to the player lies under the hand, a card coming from it over the hand; the medallions on top.
    freeTrick( showingLast, 0 );
    const bool mine  = g.toPlay() == 0 && !showingLast && !g.isOver() && !f.m_asking;
    const std::vector<doko::Card> legal = mine ? g.legal() : std::vector<doko::Card>();
    std::vector<bool>             raised;
    if ( f.m_tip && mine )
        for ( const doko::Card &c : g.hand( 0 ) )
            raised.push_back( c == *f.m_tip );
    const int hit = drawHand( g.hand( 0 ), 720.0f, 100.0f, legal, raised, &g, &f.m_motion.m_handBoxes );
    f.m_motion.m_handCards = g.hand( 0 );
    freeTrick( showingLast, 1 );
    freeSeats();
    freeBubbles();
    if ( mine )
        m_ui.draw( m_ui.text( "ui.your_turn" ), CanvasW * 0.5f, 900.0f, 30.0f, colours::Light, AlignE::CENTRE );
    if ( f.m_tip && mine )
    {
        m_ui.draw( m_ui.text( "tip.card", { cardName( *f.m_tip ) } ), CanvasW * 0.5f, 1052.0f, 28.0f, colours::Gold,
                   AlignE::CENTRE );
        const float h = m_ui.drawWrapped( tipLine(), CanvasW * 0.5f, 1088.0f, CanvasW - 80.0f, 24.0f, colours::Light,
                                          AlignE::CENTRE );
        if ( f.m_tipWhy.m_lead > 0.0 )
            m_ui.draw( tipLead(), CanvasW * 0.5f, 1094.0f + h, 22.0f, colours::Soft, AlignE::CENTRE );
    }

    // The next announcement the player may make.
    const doko::PartyE own  = g.partyOf( 0 );
    const doko::CallE  said = g.calls( own );
    if ( !f.m_asking && said != doko::CallE::NO_TRICK && g.contract() != doko::ContractE::WEDDING )
    {
        const auto next = static_cast<doko::CallE>( static_cast<int>( said ) + 1 );
        // The autoplay of "freeaids" announces once at its first card, for a photo of the player's own bubble.
        const bool autoSay = m_options.m_autoplay && m_options.m_screen == "freeaids" && mine &&
                             said == doko::CallE::NONE && g.trickIndex() == 0;
        const Rectangle box = { 40.0f, 960.0f, 270.0f, 80.0f };
        if ( g.mayCall( 0, next ) &&
             ( m_ui.button( box, doko::callName( next, own ), 32.0f, true, colours::Gold ) || autoSay ) )
            r.call( 0, next );
    }
    else if ( !f.m_asking && g.contract() == doko::ContractE::WEDDING && g.weddingSettled() && said == doko::CallE::NONE &&
              g.mayCall( 0, doko::CallE::PARTY ) &&
              m_ui.button( { 40.0f, 960.0f, 270.0f, 80.0f }, doko::callName( doko::CallE::PARTY, own ), 32.0f, true,
                           colours::Gold ) )
        r.call( 0, doko::CallE::PARTY );
    // The tip and taking a card back.
    // The autoplay of "freetip" asks for a tip at each of its cards and leaves it on the screen a while.
    const bool autoTip = m_options.m_autoplay && m_options.m_screen == "freetip" && mine && !f.m_tip;
    if ( m_ui.button( { 325.0f, 960.0f, 150.0f, 80.0f }, m_ui.text( "free.tip" ), 28.0f, mine && !f.m_tip ) || autoTip )
    {
        const std::vector<doko::CardValueT> values = doko::evaluateCards( g, TipSamples, r.m_seed * 31 + g.trickIndex(),
                                                                                  tipOptions() );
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
    bool played = false;
    for ( const doko::MoveT &m : r.m_moves )
        played = played || ( !m.m_call && m.m_player == 0 );
    if ( m_ui.button( { 490.0f, 960.0f, 190.0f, 80.0f }, m_ui.text( "free.undo" ), 24.0f, played && !f.m_asking ) )
    {
        r.undo();
        f.m_last.reset();
        f.m_tip.reset();
        f.m_botAt = m_now + 0.6;
        saveRound();
        return;
    }

    if ( f.m_asking )
    {
        freeQuestion();
        return;
    }
    freeCrib();
    if ( showingLast )
        return;
    // The autoplay of "freeaids" (for photos of the bubbles and the Spickzettel) waits while a bubble is shown.
    if ( m_options.m_autoplay && m_options.m_screen == "freeaids" && !f.m_say.m_bubbles.empty() )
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

void App::freeQuestion()
{
    FreeT &f = m_free;
    DrawRectangleRounded( { 30.0f, 500.0f, CanvasW - 60.0f, 740.0f }, 0.06f, 8, Fade( BLACK, 0.85f ) );
    m_ui.drawWrapped( m_ui.text( f.m_askOwn ? "free.ask_own" : "free.ask_mine" ), CanvasW * 0.5f, 520.0f, CanvasW - 120.0f,
                      30.0f, colours::Light, AlignE::CENTRE );
    if ( f.m_askRight )
    {
        m_ui.draw( m_ui.text( *f.m_askRight ? "free.ask_right" : "free.ask_wrong", { std::to_string( f.m_askValue ) } ),
                   CanvasW * 0.5f, 700.0f, 34.0f, *f.m_askRight ? colours::Good : colours::Bad, AlignE::CENTRE );
        if ( m_now > f.m_askUntil || m_ui.button( { 60.0f, 1120.0f, CanvasW - 120.0f, 90.0f }, m_ui.text( "ui.continue" ), 34.0f ) )
        {
            f.m_asking = false;
            f.m_botAt  = m_now + 0.3;
        }
        return;
    }
    const Rectangle field = { CanvasW * 0.5f - 120.0f, 600.0f, 240.0f, 84.0f };
    DrawRectangleRounded( field, 0.2f, 8, colours::Paper );
    m_ui.draw( f.m_entry.empty() ? "_" : f.m_entry, CanvasW * 0.5f, 612.0f, 54.0f, colours::Ink, AlignE::CENTRE );
    const char *keys[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "<", "0", "OK" };
    bool        done   = false;
    for ( int i = 0; i < 12; ++i )
    {
        const Rectangle box = { 70.0f + ( i % 3 ) * 200.0f, 710.0f + ( i / 3 ) * 84.0f, 180.0f, 72.0f };
        if ( m_ui.button( box, keys[ i ], 38.0f, i != 11 || !f.m_entry.empty(), i == 11 ? colours::Gold : colours::Paper ) )
        {
            if ( i == 9 && !f.m_entry.empty() )
                f.m_entry.pop_back();
            else if ( i == 11 )
                done = true;
            else if ( i != 9 && f.m_entry.size() < 3 )
                f.m_entry += keys[ i ];
        }
    }
    for ( int c = GetCharPressed(); c > 0; c = GetCharPressed() )
        if ( c >= '0' && c <= '9' && f.m_entry.size() < 3 )
            f.m_entry += static_cast<char>( c );
    if ( IsKeyPressed( KEY_ENTER ) && !f.m_entry.empty() )
        done = true;
    if ( m_ui.button( { 70.0f, 1060.0f, 580.0f, 70.0f }, m_ui.text( "free.ask_skip" ), 26.0f ) )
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
    FreeT             &f     = m_free;
    doko::Round       &r     = f.m_round;
    const doko::Game  &g     = *r.m_game;
    const doko::ScoreT score = g.score();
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
    const Color reColour = { 214, 160, 72, 255 }, kontraColour = { 92, 146, 186, 255 };

    // Who has won, and what kind of game it was.
    const std::string who = score.m_winner
                                ? m_ui.text( "party." + std::to_string( static_cast<int>( *score.m_winner ) ) )
                                : m_ui.text( "free.nobody" );
    m_ui.draw( m_ui.text( "free.won", { who } ), CanvasW * 0.5f, 106.0f, 44.0f, colours::Gold, AlignE::CENTRE );
    m_ui.draw( freeKind(), CanvasW * 0.5f, 158.0f, 22.0f, colours::Soft, AlignE::CENTRE );

    // The Augen: Re from the left, Kontra from the right, the marks at 30, 60, 90 for each side and at 120.
    {
        m_ui.panel( { 30.0f, 194.0f, CanvasW - 60.0f, 166.0f } );
        const float x0 = 60.0f, x1 = CanvasW - 60.0f, top = 254.0f, height = 36.0f;
        const float per = ( x1 - x0 ) / 240.0f;
        const int   re = score.m_points[ 0 ], kontra = score.m_points[ 1 ];
        const std::string reNow     = std::to_string( static_cast<int>( re * fill + 0.5f ) );
        const std::string kontraNow = std::to_string( static_cast<int>( kontra * fill + 0.5f ) );
        m_ui.draw( m_ui.text( "party.0" ) + " " + reNow, x0, 208.0f, 32.0f, reColour );
        m_ui.draw( kontraNow + " " + m_ui.text( "party.1" ), x1, 208.0f, 32.0f, kontraColour, AlignE::RIGHT );
        m_ui.draw( m_ui.text( "free.augen" ), CanvasW * 0.5f, 216.0f, 22.0f, colours::Soft, AlignE::CENTRE );
        DrawRectangleRounded( { x0, top, x1 - x0, height }, 0.3f, 8, Fade( BLACK, 0.3f ) );
        const float reW = re * per * fill, kontraW = kontra * per * fill;
        if ( reW > 1.0f )
            DrawRectangleRounded( { x0, top, reW, height }, 0.3f, 8, reColour );
        if ( kontraW > 1.0f )
            DrawRectangleRounded( { x1 - kontraW, top, kontraW, height }, 0.3f, 8, kontraColour );
        const int   marks[]  = { 30, 60, 90, 120, 150, 180, 210 };
        const char *labels[] = { "30", "60", "90", "120", "90", "60", "30" };
        for ( int i = 0; i < 7; ++i )
        {
            const float x    = x0 + marks[ i ] * per;
            const bool  half = marks[ i ] == 120;
            DrawRectangleRec( { x - ( half ? 1.5f : 0.75f ), top - ( half ? 8.0f : 0.0f ), half ? 3.0f : 1.5f,
                                height + ( half ? 16.0f : 6.0f ) },
                              half ? colours::Gold : Fade( colours::Light, 0.55f ) );
            m_ui.draw( half ? "120 | 121" : labels[ i ], x, top + height + 10.0f, 18.0f,
                       half ? colours::Gold : colours::Soft, AlignE::CENTRE );
        }
        m_ui.draw( m_ui.text( "free.tricks_of",
                              { std::to_string( score.m_tricks[ 0 ] ), std::to_string( score.m_tricks[ 1 ] ) } ),
                   CanvasW * 0.5f, 324.0f, 20.0f, colours::Soft, AlignE::CENTRE );
    }

    // The scoring: each item as a row (the same items together), then the game's value and a solo's factor.
    {
        std::vector<RowT> rows;
        for ( const doko::ScoreLineT &line : score.m_lines )
        {
            auto same = std::find_if( rows.begin(), rows.end(), [&]( const RowT &row )
                                      { return row.m_what == line.m_what && row.m_party == line.m_party; } );
            if ( same == rows.end() )
                rows.push_back( { line.m_what, line.m_party, line.m_points, 1 } );
            else
            {
                same->m_points += line.m_points;
                ++same->m_count;
            }
        }
        const float top    = m_ui.panel( { 30.0f, 372.0f, CanvasW - 60.0f, 318.0f }, m_ui.text( "free.scoring" ) );
        const float bottom = 690.0f - 14.0f - ( score.m_solo ? 64.0f : 36.0f );
        const float rowH   = rows.empty() ? 30.0f : std::clamp( ( bottom - top ) / rows.size(), 18.0f, 32.0f );
        const float size   = std::min( 24.0f, rowH - 6.0f );
        float       y      = top;
        for ( const RowT &row : rows )
        {
            if ( y + rowH > bottom + 0.5f )
                break;
            const bool        isRe = row.m_party == doko::PartyE::RE;
            const std::string what =
                m_ui.text( "line." + row.m_what ) + ( row.m_count > 1 ? " ×" + std::to_string( row.m_count ) : "" );
            m_ui.draw( what, 56.0f, y, size, colours::Light );
            // The party as a small chip in its colour.
            const std::string party = m_ui.text( "party." + std::to_string( static_cast<int>( row.m_party ) ) );
            const float       chip  = m_ui.width( party, size * 0.8f ) + 16.0f;
            DrawRectangleRounded( { 560.0f - chip, y + 1.0f, chip, size + 2.0f }, 1.0f, 10,
                                  Fade( isRe ? reColour : kontraColour, 0.85f ) );
            m_ui.draw( party, 560.0f - chip * 0.5f, y + size * 0.12f, size * 0.8f, colours::Ink, AlignE::CENTRE );
            m_ui.draw( "+" + std::to_string( row.m_points ), CanvasW - 56.0f, y, size, colours::Gold, AlignE::RIGHT );
            y += rowH;
        }
        if ( rows.empty() )
            m_ui.draw( m_ui.text( "free.no_points" ), 56.0f, y, 24.0f, colours::Soft );
        // The value: Re's items minus Kontra's.
        const float sum = bottom + 4.0f;
        DrawRectangleRec( { 56.0f, sum, CanvasW - 112.0f, 1.0f }, Fade( colours::Gold, 0.4f ) );
        const int   value = std::abs( score.m_value );
        std::string line  = std::to_string( value );
        if ( score.m_value != 0 )
            line = m_ui.text( "free.value_for", { line, m_ui.text( score.m_value > 0 ? "party.0" : "party.1" ) } );
        m_ui.draw( m_ui.text( "free.value" ), 56.0f, sum + 6.0f, 26.0f, colours::Light );
        m_ui.draw( line, CanvasW - 56.0f, sum + 6.0f, 26.0f, colours::Gold, AlignE::RIGHT );
        if ( score.m_solo )
            m_ui.draw( m_ui.text( "free.solo_factor" ), 56.0f, sum + 38.0f, 20.0f, colours::Soft );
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
        m_ui.panel( { 30.0f, 712.0f, CanvasW - 60.0f, 286.0f }, heading );
        const float colW = ( CanvasW - 60.0f ) / doko::PlayerCount;
        for ( int p = 0; p < doko::PlayerCount; ++p )
        {
            const float   cx     = 30.0f + colW * ( p + 0.5f );
            const Vector2 c      = { cx, 806.0f };
            const int     points = score.m_playerScores[ p ];
            freeMedal( c, p, 28.0f, points > 0 ? 0.7f : 0.0f );
            m_ui.draw( seatName( p ), cx, c.y + 36.0f, 22.0f, colours::Light, AlignE::CENTRE );
            const bool isRe = g.partyOf( p ) == doko::PartyE::RE;
            m_ui.draw( m_ui.text( isRe ? "party.0" : "party.1" ), cx, c.y + 62.0f, 18.0f,
                       isRe ? reColour : kontraColour, AlignE::CENTRE );
            const std::string gain = ( points > 0 ? "+" : "" ) + std::to_string( points );
            const Color tone = points > 0 ? colours::Good : points < 0 ? colours::Bad : colours::Soft;
            m_ui.draw( gain, cx, c.y + 84.0f, 34.0f, tone, AlignE::CENTRE );
            if ( list )
                m_ui.draw( m_ui.text( "free.list_points", { std::to_string( r.m_totals[ p ] ) } ) +
                               ( r.m_tournament && r.m_soloDone[ p ] ? " (P)" : "" ),
                           cx, c.y + 126.0f, 20.0f, colours::Soft, AlignE::CENTRE );
        }
        if ( !list )
            m_ui.drawWrapped( m_ui.text( "free.practice_note" ), CanvasW * 0.5f, 934.0f, CanvasW - 100.0f, 20.0f,
                              colours::Gold, AlignE::CENTRE );
        else if ( r.roundOver() )
        {
            int place = 1;
            for ( int p = 1; p < doko::PlayerCount; ++p )
                place += r.m_totals[ p ] > r.m_totals[ 0 ] ? 1 : 0;
            const std::string over =
                m_ui.text( "free.round_over", { std::to_string( place ), std::to_string( r.m_totals[ 0 ] ) } );
            m_ui.drawWrapped( over, CanvasW * 0.5f, 962.0f, CanvasW - 100.0f, 24.0f, colours::Gold, AlignE::CENTRE );
        }
        else if ( r.m_tournament )
            m_ui.draw( m_ui.text( "free.duty_mark" ), CanvasW * 0.5f, 964.0f, 18.0f, colours::Soft, AlignE::CENTRE );
    }

    if ( r.m_practice )
    {
        // Back to the review it came from, or on with a new game of the round set aside.
        if ( m_ui.button( { 40.0f, 1010.0f, 310.0f, 90.0f }, m_ui.text( "review.back_to" ), 30.0f ) )
        {
            endPractice();
            if ( m_reviewGame && m_review )
                m_screen = ScreenE::REVIEW;
            else if ( m_free.m_round.m_game && m_free.m_round.m_game->isOver() )
                openReview( *m_free.m_round.m_game, ScreenE::FREE, &m_free.m_round );
            return;
        }
        if ( m_ui.button( { 370.0f, 1010.0f, 310.0f, 90.0f }, m_ui.text( "free.new_game" ), 30.0f, true, colours::Gold ) ||
             ( m_options.m_autoplay && m_options.m_screen != "freepractice" && m_now > m_autoAt ) )
        {
            m_autoAt = m_now + pause( 0.05, 0.5 );
            endPractice();
            if ( m_free.m_step == 2 )
                dealFreeGame();
            return;
        }
        if ( m_ui.button( { 40.0f, 1130.0f, CanvasW - 80.0f, 90.0f }, m_ui.text( "ui.back" ), 36.0f ) )
            m_screen = ScreenE::HOME;
        return;
    }
    const float w = 200.0f, gap = 20.0f;
    if ( m_ui.button( { 40.0f, 1010.0f, w, 90.0f }, m_ui.text( "review.open" ), 26.0f ) ||
         ( m_options.m_autoplay && m_options.m_screen.rfind( "free", 0 ) == 0 && m_options.m_screen != "free" &&
           m_options.m_screen != "freedeal" && m_options.m_screen != "freetip" && m_options.m_screen != "freeaids" &&
           m_now > m_autoAt ) )
    {
        m_autoAt = m_now + pause( 0.05, 0.5 );
        openReview( g, ScreenE::FREE, &r );
        return;
    }
    if ( m_ui.button( { 40.0f + w + gap, 1010.0f, w, 90.0f }, m_ui.text( "free.text" ), 26.0f ) )
    {
        const std::string text = freeText();
        char              stamp[ 32 ];
        const std::time_t now = std::time( nullptr );
        std::strftime( stamp, sizeof( stamp ), "%Y%m%d-%H%M%S", std::localtime( &now ) );
        const std::string path = exportFolder() + "/DokoCount-Spiel-" + stamp + ".txt";
        std::ofstream     out( path, std::ios::binary | std::ios::trunc );
        out << text;
#if !defined( __ANDROID__ )
        SetClipboardText( text.c_str() );
#endif
        m_toast      = m_ui.text( out ? "free.text_saved" : "free.text_failed", { path } );
        m_toastUntil = m_now + 3.0;
    }
    if ( m_ui.button( { 40.0f + 2 * ( w + gap ), 1010.0f, w, 90.0f },
                      m_ui.text( r.roundOver() ? "free.new_round" : "free.next" ), 26.0f, true, colours::Gold ) ||
         ( m_options.m_autoplay && m_now > m_autoAt ) )
    {
        m_autoAt = m_now + pause( 0.05, 0.5 );
        dealFreeGame();
        return;
    }
    if ( m_ui.button( { 40.0f, 1130.0f, 310.0f, 90.0f }, m_ui.text( "stats.open" ), 32.0f ) )
    {
        m_statsBack = ScreenE::FREE;
        m_screen    = ScreenE::STATS;
    }
    if ( m_ui.button( { 370.0f, 1130.0f, 310.0f, 90.0f }, m_ui.text( "ui.back" ), 36.0f ) )
        m_screen = ScreenE::HOME;
}

void App::openReview( const doko::Game &game, ScreenE back, const doko::Round *round )
{
    m_reviewGame = game;
    m_review.reset();
    m_reviewBack  = back;
    m_reviewPick  = -1;
    m_reviewTrick = 0;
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

void App::reviewScreen()
{
    if ( m_review && m_reviewPick >= 0 && m_reviewPick < static_cast<int>( m_review->m_moves.size() ) )
    {
        reviewDetail();
        return;
    }
    m_ui.draw( m_ui.text( "review.title" ), CanvasW * 0.5f, 30.0f, 52.0f, colours::Gold, AlignE::CENTRE );
    if ( !m_review )
    {
        // Show the waiting line first; the review runs on the next frame.
        m_ui.draw( m_ui.text( "review.wait" ), CanvasW * 0.5f, 400.0f, 34.0f, colours::Light, AlignE::CENTRE );
        static int waited = 0;
        if ( ++waited >= 2 )
        {
            waited   = 0;
            m_review = trainer::reviewGame( *m_reviewGame, 0, 60, 4242 );
            // A counted free game still waiting for the error profile goes in now.
            auto      &pending = m_progress.m_profilePending;
            const auto it      = std::find( pending.begin(), pending.end(), m_reviewQueued );
            if ( !m_reviewQueued.empty() && it != pending.end() )
            {
                pending.erase( it );
                trainer::addReview( m_progress, *m_review );
                trainer::storeMistakes( m_progress.m_mistakes, *m_review, m_reviewQueued, today() );
                save();
            }
        }
        return;
    }
    m_reviewPick                  = -1;
    const trainer::GameReviewT &r = *m_review;
    float                       y = 110.0f;
    y += m_ui.drawWrapped( m_ui.text( "review.summary", { std::to_string( r.m_decisions ), std::to_string( r.m_moves.size() ),
                                                          std::to_string( static_cast<int>( r.m_total * 10 + 0.5 ) / 10 ) +
                                                              "," + std::to_string( static_cast<int>( r.m_total * 10 + 0.5 ) % 10 ) } ),
                           CanvasW * 0.5f, y, CanvasW - 80.0f, 28.0f, colours::Light, AlignE::CENTRE ) +
         8.0f;
    if ( r.m_moves.empty() )
        m_ui.drawWrapped( m_ui.text( "review.clean" ), CanvasW * 0.5f, y, CanvasW - 80.0f, 32.0f, colours::Good, AlignE::CENTRE );
    else
        y += m_ui.drawWrapped( m_ui.text( "review.tap" ), CanvasW * 0.5f, y, CanvasW - 80.0f, 22.0f, colours::Soft,
                               AlignE::CENTRE ) +
             12.0f;
    for ( size_t i = 0; i < r.m_moves.size() && y < 990.0f; ++i )
    {
        const trainer::ReviewMoveT &m = r.m_moves[ i ];
        const int tenths = static_cast<int>( m.m_loss * 10 + 0.5 );
        // The best card and the ones nearly as good: "Pik-Dame (fast so gut: Herz-Dame)".
        std::string best = cardName( m.m_best ), others;
        for ( const doko::Card &c : m.m_alsoGood )
            others += ( others.empty() ? "" : ", " ) + cardName( c );
        if ( !others.empty() )
            best += " " + m_ui.text( "review.also", { others } );
        const std::string moveText =
            m_ui.text( "review.move", { std::to_string( m.m_trick + 1 ), cardName( m.m_played ), best } );
        // Why the better card was better (one line, wrapped where it is long).
        const std::string reason = reviewReason( m );
        if ( m_ui.split() && y < m_ui.seam() )
        {
            // Landscape: the list goes on right of the cut where a row would not fit above it.
            const float headH =
                std::max( 0.0f, m_ui.measureWrapped( moveText, CanvasW - 260.0f, 24.0f ) - 24.0f * 1.15f );
            const float reasonH = reason.empty() ? 0.0f : m_ui.measureWrapped( reason, CanvasW - 260.0f, 22.0f );
            if ( y + headH + std::max( 70.0f * CardRatio, 86.0f + reasonH ) + 8.0f > m_ui.seam() )
                y = m_ui.seam() + 14.0f;
        }
        const float                 top = y;
        m_ui.drawCard( m.m_played, { 40.0f, y, 70.0f, 70.0f * CardRatio } );
        m_ui.drawCard( m.m_best, { 120.0f, y, 70.0f, 70.0f * CardRatio }, Color{ 255, 255, 200, 255 } );
        const float head = m_ui.drawWrapped( moveText, 210.0f, y + 4.0f, CanvasW - 260.0f, 24.0f, colours::Light ) -
                           24.0f * 1.15f;
        y += std::max( 0.0f, head );
        // Where the card was played: led, or onto which cards.
        std::string before;
        for ( const doko::Card &c : m.m_before )
            before += ( before.empty() ? "" : ", " ) + cardName( c );
        m_ui.draw( before.empty() ? m_ui.text( "review.led" ) : m_ui.text( "review.onto", { before } ), 210.0f, y + 34.0f,
                   22.0f, colours::Soft );
        m_ui.draw( m_ui.text( "review.cost", { std::to_string( tenths / 10 ) + "," + std::to_string( tenths % 10 ),
                                               std::to_string( static_cast<int>( m.m_augen + 0.5 ) ) } ),
                   210.0f, y + 60.0f, 22.0f, colours::Soft );
        float             reasonH = 0.0f;
        if ( !reason.empty() )
            reasonH = m_ui.drawWrapped( reason, 210.0f, y + 86.0f, CanvasW - 260.0f, 22.0f, colours::Gold );
        y += std::max( 70.0f * CardRatio, 86.0f + reasonH ) + 14.0f;
        // The whole row opens the moment.
        const Rectangle row = { 30.0f, top - 6.0f, CanvasW - 60.0f, y - top };
        m_ui.draw( ">", CanvasW - 40.0f, top + ( y - top ) * 0.5f - 30.0f, 40.0f, colours::Soft, AlignE::RIGHT );
        if ( m_ui.tapped( row ) ||
             ( i == 0 && m_options.m_autoplay &&
               ( m_options.m_screen == "freestelle" || m_options.m_screen == "freepractice" ) && m_now > m_autoAt ) )
        {
            m_autoAt      = m_now + pause( 0.05, 7.0 );
            m_reviewPick  = static_cast<int>( i );
            m_reviewTrick = m.m_trick;
        }
    }
    m_ui.drawWrapped( m_ui.text( "review.note" ), CanvasW * 0.5f, 1034.0f, CanvasW - 80.0f, 22.0f, colours::Soft, AlignE::CENTRE );
    if ( m_ui.button( { 40.0f, 1150.0f, CanvasW - 80.0f, 90.0f }, m_ui.text( "ui.back" ), 38.0f ) ||
         ( m_options.m_autoplay && m_options.m_screen.rfind( "free", 0 ) != 0 && m_now > m_autoAt ) )
    {
        m_autoAt = m_now + pause( 0.05, 1.0 );
        m_screen = m_reviewBack;
    }
}

void App::reviewDetail()
{
    const doko::Game           &game = *m_reviewGame;
    const trainer::ReviewMoveT &m    = m_review->m_moves[ m_reviewPick ];
    m_reviewTrick                    = std::clamp( m_reviewTrick, 0, m.m_trick );
    const bool       atMove          = m_reviewTrick == m.m_trick;
    const doko::Game at              = trainer::gameAt( game, atMove ? m.m_card : m_reviewTrick * doko::PlayerCount );
    m_ui.draw( m_ui.text( atMove ? "review.at_move" : "review.at_trick",
                          { std::to_string( m_reviewTrick + 1 ), std::to_string( m.m_trick + 1 ) } ),
               CanvasW * 0.5f, 24.0f, 34.0f, colours::Gold, AlignE::CENTRE );
    // The seats with the parties as the player knew them then.
    const doko::PartyView view( at, 0 );
    for ( int seat = 0; seat < doko::PlayerCount; ++seat )
    {
        const auto [ place, align ] = labelPlace( seat );
        std::string label           = seatName( seat );
        if ( view.partyOf( seat ).has_value() )
            label += " · " + m_ui.text( "party." + std::to_string( static_cast<int>( *view.partyOf( seat ) ) ) );
        m_ui.draw( label, place.x, place.y, 26.0f, colours::Light, align );
    }
    const doko::TrickT &trick = game.tricks()[ m_reviewTrick ];
    if ( atMove && m.m_before.empty() )
        m_ui.draw( m_ui.text( "review.your_lead" ), CanvasW * 0.5f, 300.0f, 28.0f, colours::Soft, AlignE::CENTRE );
    if ( atMove )
        drawTrick( m.m_before, trick.m_leader, static_cast<int>( m.m_before.size() ), -1, false );
    else
        drawTrick( { trick.m_cards.begin(), trick.m_cards.end() }, trick.m_leader, doko::PlayerCount, trick.m_winner,
                   false );
    // Through the tricks before, and back to the card.
    static bool browsed = false; // the autoplay of "freestelle" looks at the trick before once
    if ( m_ui.button( { 40.0f, 610.0f, 310.0f, 70.0f }, m_ui.text( "review.prev" ), 28.0f, m_reviewTrick > 0 ) ||
         ( m_options.m_autoplay && m_options.m_screen == "freestelle" && !browsed && m_reviewTrick > 0 &&
           m_now > m_autoAt + 0.5 ) )
    {
        browsed = true;
        --m_reviewTrick;
    }
    if ( m_ui.button( { 370.0f, 610.0f, 310.0f, 70.0f }, m_ui.text( "review.next" ), 28.0f, !atMove ) )
        ++m_reviewTrick;
    // The hand then; at the card the better ones raised, the ones not allowed grey.
    std::vector<bool>       raised;
    std::vector<doko::Card> marked = { m.m_best };
    marked.insert( marked.end(), m.m_alsoGood.begin(), m.m_alsoGood.end() );
    for ( const doko::Card &c : at.hand( 0 ) )
    {
        const auto it = std::find( marked.begin(), marked.end(), c );
        raised.push_back( atMove && it != marked.end() );
        if ( atMove && it != marked.end() )
            marked.erase( it ); // one copy of a card is enough
    }
    drawHand( at.hand( 0 ), 740.0f, 96.0f, atMove ? at.legal() : std::vector<doko::Card>(), raised, &at, nullptr, 0 );
    float y = 896.0f;
    if ( atMove )
    {
        std::string best = cardName( m.m_best ), others;
        for ( const doko::Card &c : m.m_alsoGood )
            others += ( others.empty() ? "" : ", " ) + cardName( c );
        if ( !others.empty() )
            best += " " + m_ui.text( "review.also", { others } );
        // The card played and the better one small, as in the list.
        m_ui.drawCard( m.m_played, { 40.0f, y, 56.0f, 56.0f * CardRatio } );
        m_ui.drawCard( m.m_best, { 104.0f, y, 56.0f, 56.0f * CardRatio }, Color{ 255, 255, 200, 255 } );
        y += m_ui.drawWrapped( m_ui.text( "review.played", { cardName( m.m_played ), best } ), 180.0f, y, CanvasW - 220.0f,
                               24.0f, colours::Light ) +
             4.0f;
        const int tenths = static_cast<int>( m.m_loss * 10 + 0.5 );
        y += m_ui.drawWrapped( m_ui.text( "review.cost", { std::to_string( tenths / 10 ) + "," + std::to_string( tenths % 10 ),
                                                           std::to_string( static_cast<int>( m.m_augen + 0.5 ) ) } ),
                               180.0f, y, CanvasW - 220.0f, 22.0f, colours::Soft ) +
             4.0f;
        const std::string reason = reviewReason( m );
        if ( !reason.empty() )
            m_ui.drawWrapped( reason, 180.0f, y, CanvasW - 220.0f, 22.0f, colours::Gold );
    }
    else
    {
        y += m_ui.drawWrapped( m_ui.text( "review.trick_won", { std::to_string( m_reviewTrick + 1 ),
                                                                seatName( trick.m_winner ),
                                                                std::to_string( trick.points() ) } ),
                               40.0f, y, CanvasW - 80.0f, 26.0f, colours::Light ) +
             4.0f;
        m_ui.drawWrapped( m_ui.text( "review.browse" ), 40.0f, y, CanvasW - 80.0f, 22.0f, colours::Soft );
    }
    // Play on from here: only a free game has a round to play on in.
    if ( m_reviewRound )
    {
        if ( m_ui.button( { 40.0f, 1054.0f, CanvasW - 80.0f, 82.0f }, m_ui.text( "review.replay" ), 34.0f, true,
                          colours::Gold ) ||
             ( m_options.m_autoplay && m_options.m_screen == "freepractice" && m_now > m_autoAt + 0.5 ) )
        {
            startPractice( m );
            return;
        }
    }
    else
        m_ui.drawWrapped( m_ui.text( "review.replay_free" ), CanvasW * 0.5f, 1060.0f, CanvasW - 80.0f, 22.0f, colours::Soft,
                          AlignE::CENTRE );
    if ( m_ui.button( { 40.0f, 1150.0f, CanvasW - 80.0f, 90.0f }, m_ui.text( "review.list" ), 34.0f ) )
        m_reviewPick = -1;
}

} // namespace app
