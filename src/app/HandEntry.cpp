/** @file HandEntry.cpp
 *  @brief The screen „Blatt eingeben“: the player taps together a hand from the real table (every card of the deck,
 *         each up to twice, sorted like the hand in a game), says who leads, and gets what the hand is worth against
 *         the bots of this app: its pattern, nothing / Re or Kontra / keine 90 (or Hochzeit and stille Hochzeit with
 *         both Kreuz-Damen) and the best solo, each with a short verdict (trainer::adviseHand).
 *
 *  The counting runs on a thread of its own, so that the screen keeps drawing. The upper half (to y = 700) holds the
 *  cards, the lower one the lead, the buttons and the result: in the wide window they stand side by side.
 *
 *  @author DokoCount
 */
#include "app/App.h"

#include "trainer_core/HandAdvice.h"

#include <algorithm>
#include <cmath>
#include <future>
#include <thread>

namespace app
{

/** The state of the screen: the cards to choose from, the hand tapped in, and the judging. */
struct HandEntryT
{
    bool                                m_nines = false; ///< the deck the grid was built for
    std::vector<doko::Card>             m_kinds;         ///< every card of the deck once, in the order of a hand
    std::vector<int>                    m_count;         ///< per card how often it is in the hand, 0 to 2
    int                                 m_leader = 0;    ///< who leads to the first trick
    std::future<trainer::HandAdviceT>   m_job;           ///< the judging while it runs
    std::optional<trainer::HandAdviceT> m_result;        ///< the judging when done
    std::uint64_t                       m_seed = 1;      ///< the next judging's random numbers
};

namespace
{

constexpr int   Columns = 6;      ///< cards per row
constexpr float CardW   = 84.0f;  ///< a card's width in the grid
constexpr float PitchX  = 114.0f; ///< from one column to the next
constexpr float PitchY  = 140.0f; ///< from one row to the next
constexpr float GridTop = 118.0f; ///< the grid's top
constexpr int   Deals   = 300;    ///< deals per option

/** @brief Every card of the deck once, as a hand is sorted in a game: the trumps from the highest, then Kreuz, Pik and
 *         Herz from the ace down.
 *  @param[in] rules the settings
 *  @return the cards
 */
std::vector<doko::Card> handOrder( const doko::RulesT &rules )
{
    std::vector<doko::Card> out = doko::trumpOrder( doko::GameTypeE::NORMAL, rules );
    std::vector<doko::Card> plain;
    for ( const doko::Card &c : doko::makeDeck( rules.m_nines ) )
        if ( !doko::isTrump( c, doko::GameTypeE::NORMAL ) && std::find( plain.begin(), plain.end(), c ) == plain.end() )
            plain.push_back( c );
    std::stable_sort( plain.begin(), plain.end(),
                      []( doko::Card a, doko::Card b )
                      {
                          if ( a.m_suit != b.m_suit )
                              return a.m_suit < b.m_suit;
                          return doko::strength( a, doko::GameTypeE::NORMAL ) >
                                 doko::strength( b, doko::GameTypeE::NORMAL );
                      } );
    out.insert( out.end(), plain.begin(), plain.end() );
    return out;
}

/** @brief A number of game points with one decimal and its sign.
 *  @param[in] value the number
 *  @return the text, "+1,5" or "-0,3"
 */
std::string points( double value )
{
    const long  tenths = std::lround( value * 10.0 );
    std::string s      = std::to_string( std::labs( tenths ) / 10 ) + "," + std::to_string( std::labs( tenths ) % 10 );
    return tenths > 0 ? "+" + s : tenths < 0 ? "-" + s : s;
}

/** @brief The text key of a solo's name.
 *  @param[in] kind the solo
 *  @return the key
 */
std::string soloName( doko::GameTypeE kind )
{
    switch ( kind )
    {
    case doko::GameTypeE::SOLO_QUEENS: return "solo.queens";
    case doko::GameTypeE::SOLO_JACKS: return "solo.jacks";
    case doko::GameTypeE::SOLO_CLUBS: return "solo.clubs";
    case doko::GameTypeE::SOLO_SPADES: return "solo.spades";
    case doko::GameTypeE::SOLO_HEARTS: return "solo.hearts";
    case doko::GameTypeE::SOLO_DIAMONDS: return "solo.diamonds";
    default: return "solo.aces";
    }
}

} // namespace

void App::handEntry()
{
    const doko::RulesT &rules = m_progress.m_rules;
    if ( !m_handEntry || m_handEntry->m_nines != rules.m_nines )
    {
        m_handEntry          = std::make_shared<HandEntryT>();
        m_handEntry->m_nines = rules.m_nines;
        m_handEntry->m_kinds = handOrder( rules );
        m_handEntry->m_count.assign( m_handEntry->m_kinds.size(), 0 );
        if ( m_options.m_autoplay )
        {
            // Automatic runs (screenshots): a hand already tapped in.
            for ( const doko::Card &c : doko::parseCards( rules.m_nines ? "CQ HT HT SQ HQ DJ CA SA HA DK C9 S9"
                                                                        : "CQ HT HT SQ HQ DJ CA SA HA DK" ) )
                ++m_handEntry->m_count[ std::find( m_handEntry->m_kinds.begin(), m_handEntry->m_kinds.end(), c ) -
                                        m_handEntry->m_kinds.begin() ];
        }
    }
    HandEntryT &e     = *m_handEntry;
    const int   want  = rules.handSize();
    int         total = 0;
    for ( const int n : e.m_count )
        total += n;
    const bool running = e.m_job.valid();
    if ( running && e.m_job.wait_for( std::chrono::seconds( 0 ) ) == std::future_status::ready )
        e.m_result = e.m_job.get();

    // The upper half: the cards.
    m_ui.draw( m_ui.text( "hand.title" ), CanvasW * 0.5f, 18.0f, 48.0f, colours::Gold, AlignE::CENTRE );
    m_ui.draw( m_ui.text( "hand.count", { std::to_string( total ), std::to_string( want ) } ), CanvasW * 0.5f, 78.0f,
               24.0f, total == want ? colours::Good : colours::Soft, AlignE::CENTRE );
    const float left = ( CanvasW - ( Columns - 1 ) * PitchX - CardW ) * 0.5f;
    for ( size_t i = 0; i < e.m_kinds.size(); ++i )
    {
        const Rectangle box = { left + ( i % Columns ) * PitchX, GridTop + ( i / Columns ) * PitchY, CardW,
                                CardW * CardRatio };
        const int       n   = e.m_count[ i ];
        m_ui.drawCard( e.m_kinds[ i ], box, n > 0 ? WHITE : Color{ 120, 120, 120, 255 } );
        if ( n > 0 )
        {
            const Vector2 c = { box.x + box.width - 4.0f, box.y + 4.0f };
            DrawCircleV( c, 17.0f, colours::Gold );
            m_ui.draw( std::to_string( n ), c.x, c.y - 13.0f, 26.0f, colours::Ink, AlignE::CENTRE );
        }
        // A tap adds the card once more, the third tap takes it out again; a full hand takes no more cards.
        if ( !running && m_ui.tapped( box ) )
        {
            if ( n < 2 && total < want )
                ++e.m_count[ i ];
            else
                e.m_count[ i ] = 0;
            e.m_result.reset();
        }
    }

    // The lower half: who leads, the buttons, the result.
    m_ui.draw( m_ui.text( "hand.leader" ), 40.0f, 712.0f, 24.0f, colours::Soft );
    for ( int seat = 0; seat < doko::PlayerCount; ++seat )
    {
        const Rectangle box = { 40.0f + seat * 162.0f, 746.0f, 152.0f, 62.0f };
        if ( m_ui.button( box, m_ui.text( "seat." + std::to_string( seat ) ), 26.0f, !running,
                          e.m_leader == seat ? colours::Gold : colours::Paper ) )
        {
            e.m_leader = seat;
            e.m_result.reset();
        }
    }
    const bool start = m_ui.button( { 40.0f, 826.0f, 310.0f, 80.0f }, m_ui.text( "hand.judge" ), 32.0f,
                                    total == want && !running, colours::Gold ) ||
                       ( m_options.m_autoplay && total == want && !running && !e.m_result );
    if ( start )
    {
        std::vector<doko::Card> hand;
        for ( size_t i = 0; i < e.m_kinds.size(); ++i )
            for ( int k = 0; k < e.m_count[ i ]; ++k )
                hand.push_back( e.m_kinds[ i ] );
        const int           leader = e.m_leader;
        const std::uint64_t seed   = e.m_seed++;
        e.m_result.reset();
        // A detached thread rather than std::async: the future of std::async blocks in its destructor, so switching
        // the nines or quitting while it counts would stall the screen until the count ends.
        auto judge = [rules, hand, leader, seed]() { return trainer::adviseHand( rules, hand, leader, Deals, seed ); };
        std::packaged_task<trainer::HandAdviceT()> task( judge );
        e.m_job = task.get_future();
        std::thread( std::move( task ) ).detach();
    }
    if ( m_ui.button( { 370.0f, 826.0f, 310.0f, 80.0f }, m_ui.text( "hand.clear" ), 30.0f, total > 0 && !running ) )
    {
        std::fill( e.m_count.begin(), e.m_count.end(), 0 );
        e.m_result.reset();
    }

    float y = 930.0f;
    if ( e.m_job.valid() )
        m_ui.draw( m_ui.text( "hand.busy" ), CanvasW * 0.5f, y, 28.0f, colours::Soft, AlignE::CENTRE );
    else if ( e.m_result )
    {
        const trainer::HandAdviceT &a    = *e.m_result;
        auto                        line = [&]( const std::string &text, Color colour )
        { y += m_ui.drawWrapped( text, 40.0f, y, CanvasW - 80.0f, 24.0f, colour ) + 8.0f; };
        // The party: a Kreuz-Dame in the hand is Re.
        int queens = 0;
        for ( size_t i = 0; i < e.m_kinds.size(); ++i )
            queens += e.m_kinds[ i ] == doko::Card{ doko::SuitE::CLUBS, doko::RankE::QUEEN } ? e.m_count[ i ] : 0;
        const std::string party = m_ui.text( queens > 0 ? "party.0" : "party.1" );
        line( m_ui.text( "hand.pattern", { std::to_string( a.m_trumps ), std::to_string( a.m_high ),
                                           std::to_string( a.m_aces ), std::to_string( a.m_missing ) } ),
              colours::Light );
        double normal = 0.0; // the best without a solo
        if ( a.m_wedding )
        {
            normal = std::max( a.m_evPass, a.m_evNo90 );
            line( m_ui.text( "hand.wedding", { points( a.m_evPass ), points( a.m_evNo90 ) } ) + " " +
                      m_ui.text( a.m_evPass >= a.m_evNo90 ? "hand.say_wedding" : "hand.say_silent" ),
                  colours::Gold );
        }
        else
        {
            normal = std::max( { a.m_evPass, a.m_evCall, a.m_evNo90 } );
            // An announcement only when it brings clearly more (a quarter point: the noise of the count).
            const std::string verdict = a.m_evNo90 >= normal - 1e-9 && a.m_evNo90 > a.m_evPass + 0.25 ? "hand.say_no90"
                                        : a.m_evCall >= normal - 1e-9 && a.m_evCall > a.m_evPass + 0.25
                                            ? "hand.say_call"
                                            : "hand.say_none";
            line( m_ui.text( "hand.normal",
                             { party, points( a.m_evPass ), points( a.m_evCall ), points( a.m_evNo90 ) } ) +
                      " " + m_ui.text( verdict, { party } ),
                  colours::Gold );
        }
        if ( a.m_hasSolo )
            line( m_ui.text( "hand.solo", { m_ui.text( soloName( a.m_solo ) ), points( a.m_evSolo ) } ) + " " +
                      m_ui.text( a.m_evSolo > normal + 0.5 ? "hand.solo_yes" : "hand.solo_no" ),
                  colours::Light );
        else
            line( m_ui.text( "hand.no_solo" ), colours::Light );
        line( m_ui.text( "ui.bots_note" ), colours::Soft );
    }
    else
        m_ui.drawWrapped( m_ui.text( "hand.about" ), 40.0f, y, CanvasW - 80.0f, 24.0f, colours::Soft );

    if ( m_ui.button( { 40.0f, 1180.0f, CanvasW - 80.0f, 80.0f }, m_ui.text( "ui.back" ), 34.0f, !e.m_job.valid() ) )
        m_screen = ScreenE::LOG;
}

} // namespace app
