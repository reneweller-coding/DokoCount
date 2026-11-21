/** @file FreePlay.cpp
 *  @brief The free game with the full rules against three bots (simple or strong), and the review of a played game.
 *
 *  Reservation (gesund, wedding announced or silent, any solo), announcements up to schwarz, a score sheet over the
 *  games. The strong bots also play solos when a rollout says one pays. After each game the player's own cards can
 *  be reviewed by the strong bot (trainer::reviewGame).
 *  @author DokoCount
 */
#include "app/App.h"
#include "app/Layout.h"

#include "doko_core/Bot.h"
#include "doko_core/Strong.h"

#include <algorithm>
#include <ctime>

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

} // namespace

void App::startFreeGame()
{
    FreeT &f   = m_free;
    f.m_dealer = ( f.m_dealer + 1 ) % doko::PlayerCount;
    f.m_seed   = static_cast<std::uint64_t>( std::time( nullptr ) ) * 31 + static_cast<std::uint64_t>( f.m_games );
    doko::Rng rng( f.m_seed );
    f.m_hands = doko::dealHands( m_progress.m_rules, rng );
    f.m_game.reset();
    f.m_last.reset();
    f.m_note.clear();
    f.m_step   = 0;
    m_screen   = ScreenE::FREE;
}

void App::freePlay()
{
    FreeT &f = m_free;
    DrawRectangle( 0, 0, static_cast<int>( CanvasW ), 96, ColorBrightness( m_ui.felt(), -0.25f ) );
    if ( m_ui.button( { 16.0f, 16.0f, 64.0f, 64.0f }, "<", 40.0f ) )
    {
        m_screen = ScreenE::HOME;
        return;
    }
    m_ui.draw( m_ui.text( "free.title" ), 100.0f, 14.0f, 36.0f, colours::Light );
    m_ui.draw( m_ui.text( "free.games", { std::to_string( f.m_games ) } ) + ( f.m_note.empty() ? "" : " · " + f.m_note ),
               100.0f, 56.0f, 24.0f, colours::Soft );
    if ( f.m_step == 0 )
    {
        // The reservation: the hand, then gesund, a wedding or a solo.
        const int  leader = ( f.m_dealer + 1 ) % doko::PlayerCount;
        const auto &hand  = f.m_hands[ 0 ];
        const doko::Card queen = { doko::SuitE::CLUBS, doko::RankE::QUEEN };
        const bool wedding = std::count( hand.begin(), hand.end(), queen ) == 2;
        m_ui.draw( m_ui.text( "ui.hand" ), CanvasW * 0.5f, 120.0f, 32.0f, colours::Light, AlignE::CENTRE );
        drawHand( hand, 170.0f, 110.0f, {} );
        if ( m_ui.button( { 40.0f, 380.0f, CanvasW - 80.0f, 70.0f },
                          m_ui.text( f.m_strong ? "free.strong" : "free.simple" ), 30.0f ) )
            f.m_strong = !f.m_strong;
        auto begin = [&]( std::optional<doko::GameTypeE> solo, bool silent )
        {
            const doko::RulesT &rules = m_progress.m_rules;
            if ( solo )
            {
                f.m_game = doko::Game::solo( rules, f.m_hands, leader, 0, *solo );
                f.m_note = m_ui.text( soloKey( *solo ) );
            }
            else
            {
                // A strong bot may declare a solo (in seat order from the leader).
                for ( int k = 0; k < doko::PlayerCount && !f.m_game && f.m_strong; ++k )
                {
                    const int seat = ( leader + k ) % doko::PlayerCount;
                    doko::GameTypeE type;
                    if ( seat != 0 && doko::bestSolo( rules, f.m_hands[ seat ], seat, leader, f.m_seed + seat, type ) )
                    {
                        f.m_game = doko::Game::solo( rules, f.m_hands, leader, seat, type );
                        f.m_note = m_ui.text( "ui.solo", { m_ui.text( "seat." + std::to_string( seat ) ) } ) + ": " +
                                   m_ui.text( soloKey( type ) );
                    }
                }
                if ( !f.m_game )
                {
                    f.m_game = doko::Game( rules, f.m_hands, leader, silent );
                    f.m_note = m_ui.text( f.m_game->contract() == doko::ContractE::WEDDING ? "free.wedding" : "free.normal" );
                }
            }
            f.m_step  = 1;
            f.m_botAt = m_now + 0.6;
        };
        float y = 480.0f;
        if ( m_ui.button( { 40.0f, y, 310.0f, 76.0f }, m_ui.text( wedding ? "free.wedding_announce" : "free.healthy" ), 30.0f,
                          true, colours::Gold ) )
            begin( std::nullopt, false );
        if ( wedding && m_ui.button( { 370.0f, y, 310.0f, 76.0f }, m_ui.text( "free.wedding_silent" ), 30.0f ) )
            begin( std::nullopt, true );
        y += 100.0f;
        m_ui.draw( m_ui.text( "free.solo" ), 40.0f, y, 28.0f, colours::Soft );
        y += 40.0f;
        for ( int i = 0; i < 7; ++i )
            if ( m_ui.button( { 40.0f + ( i % 2 ) * 330.0f, y + ( i / 2 ) * 84.0f, 310.0f, 72.0f }, m_ui.text( SoloKeys[ i ] ),
                              28.0f ) )
                begin( Solos[ i ], false );
        if ( m_options.m_autoplay && m_now > m_autoAt )
        {
            m_autoAt = m_now + 0.05;
            begin( std::nullopt, false );
        }
        return;
    }
    if ( f.m_step == 1 )
    {
        freeTable();
        return;
    }
    freeResult();
}

void App::freeTable()
{
    FreeT      &f  = m_free;
    doko::Game &g  = *f.m_game;
    const doko::PartyView view( g, 0 );
    for ( int seat = 0; seat < doko::PlayerCount; ++seat )
    {
        const auto [ at, align ] = labelPlace( seat );
        std::string label        = m_ui.text( "seat." + std::to_string( seat ) );
        if ( view.partyOf( seat ).has_value() )
            label += " · " + m_ui.text( "party." + std::to_string( static_cast<int>( *view.partyOf( seat ) ) ) );
        m_ui.draw( label, at.x, at.y, 26.0f, seat == g.toPlay() && !g.isOver() ? colours::Gold : colours::Light, align );
    }
    // The announcements so far.
    std::string calls;
    for ( const doko::PartyE p : { doko::PartyE::RE, doko::PartyE::KONTRA } )
        if ( g.calls( p ) != doko::CallE::NONE )
            calls += ( calls.empty() ? "" : " · " ) + doko::callName( doko::CallE::PARTY, p ) +
                     ( g.calls( p ) > doko::CallE::PARTY ? ", " + doko::callName( g.calls( p ), p ) : "" );
    if ( g.swinesLive() )
        calls += ( calls.empty() ? "" : " · " ) + m_ui.text( "free.swines" );
    if ( !calls.empty() )
        m_ui.draw( calls, CanvasW * 0.5f, 104.0f, 26.0f, colours::Gold, AlignE::CENTRE );

    const bool showingLast = f.m_last && m_now < f.m_lastUntil;
    if ( showingLast )
        drawTrick( { f.m_last->m_cards.begin(), f.m_last->m_cards.end() }, f.m_last->m_leader, 4, f.m_last->m_winner, false );
    else
        drawTrick( { g.current().m_cards.begin(), g.current().m_cards.end() }, g.current().m_leader, g.current().m_played,
                   -1, false );
    if ( g.isOver() && !showingLast )
    {
        const doko::ScoreT score = g.score();
        for ( int p = 0; p < doko::PlayerCount; ++p )
            f.m_totals[ p ] += score.m_playerScores[ p ];
        ++f.m_games;
        trainer::countGame( m_progress, g, f.m_strong );
        save();
        f.m_step = 2;
        return;
    }

    const bool mine  = g.toPlay() == 0 && !showingLast && !g.isOver();
    const std::vector<doko::Card> legal = mine ? g.legal() : std::vector<doko::Card>();
    const int  hit   = drawHand( g.hand( 0 ), 720.0f, 100.0f, legal );
    if ( mine )
        m_ui.draw( m_ui.text( "ui.your_turn" ), CanvasW * 0.5f, 900.0f, 30.0f, colours::Light, AlignE::CENTRE );

    // The next announcement the player may make.
    const doko::PartyE own  = g.partyOf( 0 );
    const doko::CallE  said = g.calls( own );
    if ( said != doko::CallE::NO_TRICK && g.contract() != doko::ContractE::WEDDING )
    {
        const auto next = static_cast<doko::CallE>( static_cast<int>( said ) + 1 );
        if ( g.mayCall( 0, next ) &&
             m_ui.button( { 60.0f, 960.0f, 300.0f, 80.0f }, doko::callName( next, own ), 32.0f, true, colours::Gold ) )
            g.call( 0, next );
    }
    else if ( g.contract() == doko::ContractE::WEDDING && g.weddingSettled() && said == doko::CallE::NONE &&
              g.mayCall( 0, doko::CallE::PARTY ) &&
              m_ui.button( { 60.0f, 960.0f, 300.0f, 80.0f }, doko::callName( doko::CallE::PARTY, own ), 32.0f, true,
                           colours::Gold ) )
        g.call( 0, doko::CallE::PARTY );

    if ( showingLast )
        return;
    const bool autoNow = m_options.m_autoplay && m_now > m_autoAt;
    if ( mine )
    {
        doko::Card card;
        if ( autoNow )
            card = doko::strongCard( g, 10, f.m_seed + static_cast<std::uint64_t>( g.trickIndex() ) );
        else if ( hit >= 0 && std::find( legal.begin(), legal.end(), g.hand( 0 )[ hit ] ) != legal.end() )
            card = g.hand( 0 )[ hit ];
        else
            return;
        g.play( card );
        m_ui.soundCard();
        m_autoAt = m_now + 0.02;
    }
    else if ( m_now >= f.m_botAt || m_options.m_autoplay )
    {
        const std::uint64_t moment = f.m_seed * 977 + static_cast<std::uint64_t>( g.trickIndex() * 4 + g.current().m_played );
        if ( f.m_strong )
        {
            doko::strongCalls( g, moment );
            g.play( doko::strongCard( g, 30, moment ) );
        }
        else
        {
            doko::Rng rng( moment );
            doko::botCalls( g, doko::BotStyleT(), rng );
            g.play( doko::botCard( g, doko::BotStyleT(), rng ) );
        }
        m_ui.soundCard();
    }
    else
        return;
    f.m_botAt = m_now + 0.55;
    if ( g.current().m_played == 0 )
    {
        f.m_last      = g.tricks().back();
        f.m_lastUntil = m_now + ( m_options.m_autoplay ? 0.0 : 1.1 );
    }
}

void App::freeResult()
{
    FreeT              &f     = m_free;
    const doko::Game   &g     = *f.m_game;
    const doko::ScoreT  score = g.score();
    float               y     = 120.0f;
    const std::string   who   = score.m_winner ? m_ui.text( "party." + std::to_string( static_cast<int>( *score.m_winner ) ) )
                                               : m_ui.text( "free.nobody" );
    m_ui.draw( m_ui.text( "free.won", { who } ), CanvasW * 0.5f, y, 48.0f, colours::Gold, AlignE::CENTRE );
    y += 70.0f;
    m_ui.draw( m_ui.text( "free.points", { std::to_string( score.m_points[ 0 ] ), std::to_string( score.m_points[ 1 ] ) } ),
               CanvasW * 0.5f, y, 32.0f, colours::Light, AlignE::CENTRE );
    y += 56.0f;
    for ( const doko::ScoreLineT &line : score.m_lines )
    {
        m_ui.draw( m_ui.text( "line." + line.m_what ) + " (" +
                       m_ui.text( "party." + std::to_string( static_cast<int>( line.m_party ) ) ) + ")",
                   80.0f, y, 26.0f, colours::Soft );
        m_ui.draw( "+" + std::to_string( line.m_points ), CanvasW - 80.0f, y, 26.0f, colours::Soft, AlignE::RIGHT );
        y += 32.0f;
    }
    y += 16.0f;
    m_ui.draw( m_ui.text( "free.you", { std::to_string( score.m_playerScores[ 0 ] ) } ), CanvasW * 0.5f, y, 34.0f,
               score.m_playerScores[ 0 ] >= 0 ? colours::Good : colours::Bad, AlignE::CENTRE );
    y += 60.0f;
    // The score sheet.
    m_ui.draw( m_ui.text( "free.sheet", { std::to_string( f.m_games ) } ), 60.0f, y, 26.0f, colours::Light );
    y += 36.0f;
    for ( int p = 0; p < doko::PlayerCount; ++p )
        m_ui.draw( m_ui.text( "seat." + std::to_string( p ) ) + ": " + std::to_string( f.m_totals[ p ] ),
                   60.0f + ( p % 2 ) * 320.0f, y + ( p / 2 ) * 34.0f, 28.0f, colours::Soft );
    if ( m_ui.button( { 40.0f, 1010.0f, 310.0f, 90.0f }, m_ui.text( "review.open" ), 32.0f ) ||
         ( m_options.m_autoplay && m_options.m_screen == "freereview" && m_now > m_autoAt ) )
    {
        m_autoAt = m_now + 0.05;
        openReview( g, ScreenE::FREE );
        return;
    }
    if ( m_ui.button( { 370.0f, 1010.0f, 310.0f, 90.0f }, m_ui.text( "free.next" ), 32.0f, true, colours::Gold ) ||
         ( m_options.m_autoplay && m_now > m_autoAt ) )
    {
        m_autoAt = m_now + 0.05;
        startFreeGame();
    }
    if ( m_ui.button( { 40.0f, 1130.0f, 310.0f, 90.0f }, m_ui.text( "stats.open" ), 32.0f ) )
    {
        m_statsBack = ScreenE::FREE;
        m_screen    = ScreenE::STATS;
    }
    if ( m_ui.button( { 370.0f, 1130.0f, 310.0f, 90.0f }, m_ui.text( "ui.back" ), 36.0f ) )
        m_screen = ScreenE::HOME;
}

void App::openReview( const doko::Game &game, ScreenE back )
{
    m_reviewGame = game;
    m_review.reset();
    m_reviewBack = back;
    m_screen     = ScreenE::REVIEW;
}

void App::reviewScreen()
{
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
        }
        return;
    }
    const trainer::GameReviewT &r = *m_review;
    float                       y = 110.0f;
    y += m_ui.drawWrapped( m_ui.text( "review.summary", { std::to_string( r.m_decisions ), std::to_string( r.m_moves.size() ),
                                                          std::to_string( static_cast<int>( r.m_total * 10 + 0.5 ) / 10 ) +
                                                              "," + std::to_string( static_cast<int>( r.m_total * 10 + 0.5 ) % 10 ) } ),
                           CanvasW * 0.5f, y, CanvasW - 80.0f, 28.0f, colours::Light, AlignE::CENTRE ) +
         20.0f;
    if ( r.m_moves.empty() )
        m_ui.drawWrapped( m_ui.text( "review.clean" ), CanvasW * 0.5f, y, CanvasW - 80.0f, 32.0f, colours::Good, AlignE::CENTRE );
    for ( size_t i = 0; i < r.m_moves.size() && y < 1000.0f; ++i )
    {
        const trainer::ReviewMoveT &m = r.m_moves[ i ];
        m_ui.drawCard( m.m_played, { 40.0f, y, 70.0f, 70.0f * CardRatio } );
        m_ui.drawCard( m.m_best, { 120.0f, y, 70.0f, 70.0f * CardRatio }, Color{ 255, 255, 200, 255 } );
        const int tenths = static_cast<int>( m.m_loss * 10 + 0.5 );
        m_ui.draw( m_ui.text( "review.move", { std::to_string( m.m_trick + 1 ), cardName( m.m_played ), cardName( m.m_best ) } ),
                   210.0f, y + 4.0f, 24.0f, colours::Light );
        m_ui.draw( m_ui.text( "review.cost", { std::to_string( tenths / 10 ) + "," + std::to_string( tenths % 10 ),
                                               std::to_string( static_cast<int>( m.m_augen + 0.5 ) ) } ),
                   210.0f, y + 36.0f, 22.0f, colours::Soft );
        if ( !m.m_reason.empty() )
            m_ui.draw( m_ui.text( m.m_reason ), 210.0f, y + 64.0f, 22.0f, colours::Gold );
        y += 70.0f * CardRatio + 14.0f;
    }
    m_ui.drawWrapped( m_ui.text( "review.note" ), CanvasW * 0.5f, 1050.0f, CanvasW - 80.0f, 22.0f, colours::Soft, AlignE::CENTRE );
    if ( m_ui.button( { 40.0f, 1150.0f, CanvasW - 80.0f, 90.0f }, m_ui.text( "ui.back" ), 38.0f ) ||
         ( m_options.m_autoplay && m_options.m_screen != "freereview" && m_now > m_autoAt ) )
    {
        m_autoAt = m_now + 0.05;
        m_screen = m_reviewBack;
    }
}

} // namespace app
